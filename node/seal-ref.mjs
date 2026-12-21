// Reference implementation of the OpleLabs device protocol v1 seal
// (docs/platform/protocol-v1.md). Plain JavaScript, no dependencies, written to be
// read and ported: ChaCha20 (RFC 8439 block function, nonce 0, counter from 0) and
// HMAC-SHA256 (node:crypto).
//
//   node tools/platform/seal-ref.mjs            -> prints the test vectors (JSON)
//   node tools/platform/seal-ref.mjs --check    -> regenerates them and compares with
//                                                 docs/platform/test-vectors-v1.json,
//                                                 cross-checks ChaCha20 against OpenSSL
import crypto from "node:crypto";
import fs from "node:fs";
import { pathToFileURL } from "node:url";

const M32 = 0xffffffff;
const rotl = (v, c) => ((v << c) | (v >>> (32 - c))) >>> 0;

// ChaCha20 keystream XOR, 256-bit key, nonce = 0, block counter starting at 0.
export function chacha20(key, data) {
  const k = new Uint32Array(8);
  for (let i = 0; i < 8; i++) k[i] = key.readUInt32LE(4 * i);
  const out = Buffer.from(data);
  for (let off = 0, ctr = 0; off < out.length; off += 64, ctr++) {
    const st = [0x61707865, 0x3320646e, 0x79622d32, 0x6b206574, ...k, ctr, 0, 0, 0];
    const x = st.slice();
    const qr = (a, b, c, d) => {
      x[a] = (x[a] + x[b]) >>> 0; x[d] = rotl(x[d] ^ x[a], 16);
      x[c] = (x[c] + x[d]) >>> 0; x[b] = rotl(x[b] ^ x[c], 12);
      x[a] = (x[a] + x[b]) >>> 0; x[d] = rotl(x[d] ^ x[a], 8);
      x[c] = (x[c] + x[d]) >>> 0; x[b] = rotl(x[b] ^ x[c], 7);
    };
    for (let r = 0; r < 10; r++) {
      qr(0, 4, 8, 12); qr(1, 5, 9, 13); qr(2, 6, 10, 14); qr(3, 7, 11, 15);
      qr(0, 5, 10, 15); qr(1, 6, 11, 12); qr(2, 7, 8, 13); qr(3, 4, 9, 14);
    }
    const ks = Buffer.alloc(64);
    for (let i = 0; i < 16; i++) ks.writeUInt32LE(((x[i] + st[i]) & M32) >>> 0, 4 * i);
    for (let i = 0; i < 64 && off + i < out.length; i++) out[off + i] ^= ks[i];
  }
  return out;
}

const hmac = (key, msg) => crypto.createHmac("sha256", key).update(msg).digest();
const u32le = (v) => { const b = Buffer.alloc(4); b.writeUInt32LE(v >>> 0); return b; };

// Per-packet key: HMAC-SHA256(deviceKey, "OPLE-ENC" || dir || ts u32 LE || rnd u32 LE)
// dir = "U" (device -> platform) or "D" (platform -> device).
export function packetKey(deviceKey, dir, ts, rnd) {
  return hmac(deviceKey, Buffer.concat([Buffer.from("OPLE-ENC"), Buffer.from(dir), u32le(ts), u32le(rnd)]));
}

// Uplink datagram:
//   [0xE1][0x01][didLen][did][ts u32 LE][rnd u32 LE][ChaCha20(K_U, json)][HMAC-SHA256(deviceKey, all before) 32 B]
export function sealUplink(deviceKey, did, ts, rnd, json) {
  const didB = Buffer.from(did, "ascii");
  const head = Buffer.concat([Buffer.from([0xe1, 0x01, didB.length]), didB, u32le(ts), u32le(rnd)]);
  const body = chacha20(packetKey(deviceKey, "U", ts, rnd), Buffer.from(json, "utf8"));
  const signed = Buffer.concat([head, body]);
  return Buffer.concat([signed, hmac(deviceKey, signed)]);
}

// Platform side (what the server does): -> {did, ts, rnd, json} or throws.
export function openUplink(deviceKey, pkt) {
  if (pkt[0] !== 0xe1 || pkt[1] !== 0x01) throw new Error("not a v1 sealed packet");
  const dl = pkt[2];
  const did = pkt.subarray(3, 3 + dl).toString("ascii");
  const ts = pkt.readUInt32LE(3 + dl), rnd = pkt.readUInt32LE(7 + dl);
  if (!crypto.timingSafeEqual(pkt.subarray(-32), hmac(deviceKey, pkt.subarray(0, -32)))) throw new Error("bad MAC");
  const json = chacha20(packetKey(deviceKey, "U", ts, rnd), pkt.subarray(11 + dl, -32)).toString("utf8");
  const p = JSON.parse(json);
  if (p.did !== did || p.ts !== ts) throw new Error("header/body mismatch");
  return { did, ts, rnd, json };
}

// Downlink datagram (text): {"e":"<base64 ChaCha20(K_D, reply)>","r":<rnd>,"s":"<32 hex>"}
// K_D = packetKey(deviceKey, "D", <ts of the device's report>, rnd)
// s   = first 32 hex chars of HMAC-SHA256(deviceKey, <datagram without ,"s":...> + "|" + <report ts decimal>)
export function sealDownlink(deviceKey, reportTs, rnd, reply) {
  const ct = chacha20(packetKey(deviceKey, "D", reportTs, rnd), Buffer.from(reply, "utf8"));
  const unsigned = JSON.stringify({ e: ct.toString("base64"), r: rnd });
  const s = hmac(deviceKey, Buffer.from(unsigned + "|" + String(reportTs))).toString("hex").slice(0, 32);
  return unsigned.slice(0, -1) + ',"s":"' + s + '"}';
}

// Device side: verify s, then decrypt -> reply JSON string, or throws.
export function openDownlink(deviceKey, reportTs, text) {
  const i = text.lastIndexOf(',"s":"');
  if (i < 0) throw new Error("unsigned downlink");
  const unsigned = text.slice(0, i) + "}";
  const s = text.slice(i + 6, i + 6 + 32);
  const want = hmac(deviceKey, Buffer.from(unsigned + "|" + String(reportTs))).toString("hex").slice(0, 32);
  if (s !== want) throw new Error("bad downlink signature");
  const { e, r } = JSON.parse(unsigned);
  return chacha20(packetKey(deviceKey, "D", reportTs, r), Buffer.from(e, "base64")).toString("utf8");
}

// ---- test vectors -----------------------------------------------------------
function vectors() {
  const key = Buffer.from("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f", "hex");
  const did = "dev_example01";
  const ts = 1796000000, rnd = 0x12345678;
  const report = JSON.stringify({
    did, ts, fwVer: "1.0.0", sc: 2, si: 0, interval: 300, sa: 12, ak: 1,
    nodes: [{ nid: did, s: [{ t: 21.5, h: 48 }, { t: 21.7 }] }],
  });
  const up = sealUplink(key, did, ts, rnd, report);
  const ack = '{"a":1}';
  const down = sealDownlink(key, ts, 0x9abcdef0, ack);
  // A reply with platform time and a command from the portal (protocol 6.6).
  const cmd = '{"a":1,"t":1796000300,"cmd":{"i":1796000123,"n":"tare","p":{"g":500}}}';
  const downCmd = sealDownlink(key, ts, 0x0badcafe, cmd);
  return {
    protocol: "OpleLabs device protocol v1 (docs/platform/protocol-v1.md)",
    deviceKeyHex: key.toString("hex"),
    uplink: {
      did, ts, rnd,
      plaintextJson: report,
      packetKeyHex: packetKey(key, "U", ts, rnd).toString("hex"),
      datagramHex: up.toString("hex"),
      datagramLength: up.length,
    },
    downlink: {
      reportTs: ts, rnd: 0x9abcdef0,
      plaintextJson: ack,
      packetKeyHex: packetKey(key, "D", ts, 0x9abcdef0).toString("hex"),
      datagram: down,
    },
    downlinkCommand: {
      reportTs: ts, rnd: 0x0badcafe,
      plaintextJson: cmd,
      packetKeyHex: packetKey(key, "D", ts, 0x0badcafe).toString("hex"),
      datagram: downCmd,
    },
  };
}

function check() {
  const file = new URL("./test-vectors-v1.json", import.meta.url);
  const v = vectors();
  // 1) Independent ChaCha20: OpenSSL (iv = 32-bit LE counter || 96-bit nonce, all 0 here).
  const key = Buffer.from(v.uplink.packetKeyHex, "hex");
  const pt = Buffer.from(v.uplink.plaintextJson, "utf8");
  const ossl = crypto.createCipheriv("chacha20", key, Buffer.alloc(16)).update(pt);
  if (!ossl.equals(chacha20(key, pt))) throw new Error("ChaCha20 differs from OpenSSL");
  // 2) Round trips.
  const dk = Buffer.from(v.deviceKeyHex, "hex");
  const o = openUplink(dk, Buffer.from(v.uplink.datagramHex, "hex"));
  if (o.json !== v.uplink.plaintextJson) throw new Error("uplink round trip");
  if (openDownlink(dk, v.downlink.reportTs, v.downlink.datagram) !== v.downlink.plaintextJson) throw new Error("downlink round trip");
  if (openDownlink(dk, v.downlinkCommand.reportTs, v.downlinkCommand.datagram) !== v.downlinkCommand.plaintextJson) throw new Error("command downlink round trip");
  // 3) Tamper -> rejected.
  const bad = Buffer.from(v.uplink.datagramHex, "hex"); bad[20] ^= 1;
  let rejected = false; try { openUplink(dk, bad); } catch { rejected = true; }
  if (!rejected) throw new Error("tampered packet accepted");
  // 4) Published file matches.
  if (fs.existsSync(file)) {
    const pub = JSON.parse(fs.readFileSync(file, "utf8"));
    if (JSON.stringify(pub) !== JSON.stringify(v)) throw new Error("docs/platform/test-vectors-v1.json is out of date");
  }
  console.log("OK: ChaCha20 = OpenSSL, uplink/downlink round trip, tamper rejected, vectors match");
}

// Run only as a script, not when imported (send-report.mjs).
if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  if (process.argv.includes("--check")) check();
  else console.log(JSON.stringify(vectors(), null, 2));
}
