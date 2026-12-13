// Example device client for the OpleLabs device protocol v1
// (docs/platform/protocol-v1.md): seals one report, sends it over UDP and waits
// for the platform's acknowledgement.
//
//   node tools/platform/send-report.mjs <did> <keyHex> [samplesJson] [host] [port]
//
//   samplesJson  e.g. '[{"t":21.5,"h":48}]'  (oldest first; default one sample)
//   env OL_CV=<n> settings version held, OL_LOG='[["tag","detail",age,1]]' device log,
//       OL_Q=1 settings request instead of a report (protocol 6.4)
//
// Exit code 0 = report acknowledged ({"a":N}), 1 = no / bad answer.
import dgram from "node:dgram";
import crypto from "node:crypto";
import { sealUplink, openDownlink } from "./seal-ref.mjs";

const [did, keyHex, samplesArg, host = "ingest.oplelabs.cz", port = "5000"] = process.argv.slice(2);
if (!did || !/^[0-9a-f]{64}$/i.test(keyHex || "")) {
  console.error("usage: send-report.mjs <did> <keyHex(64)> [samplesJson] [host] [port]");
  process.exit(2);
}
const key = Buffer.from(keyHex, "hex");
const samples = samplesArg ? JSON.parse(samplesArg) : [{ t: 21.5 }];
const ts = Math.floor(Date.now() / 1000);
const rnd = crypto.randomBytes(4).readUInt32LE();
const report = process.env.OL_Q ? JSON.stringify({   // settings request: no samples (protocol 6.4)
  did, ts, q: 1, fwVer: "0.0.1", ...(process.env.OL_CV ? { cv: Number(process.env.OL_CV) } : {}),
}) : JSON.stringify({
  did, ts, sc: samples.length, si: 0, interval: 300, sa: 0, ak: 1, fwVer: "0.0.1",
  ...(process.env.OL_CV ? { cv: Number(process.env.OL_CV) } : {}),   // settings version held (protocol 6.2)
  ...(process.env.OL_LOG ? { log: JSON.parse(process.env.OL_LOG) } : {}),   // device log entries (protocol 5.5)
  nodes: [{ nid: did, s: samples }],
});
const pkt = sealUplink(key, did, ts, rnd, report);
console.log(`report ${report.length} B -> datagram ${pkt.length} B to ${host}:${port}`);

const sock = dgram.createSocket("udp4");
const timer = setTimeout(() => { console.error("no reply within 5 s"); sock.close(); process.exit(1); }, 5000);
sock.on("message", (msg) => {
  try {
    const reply = openDownlink(key, ts, msg.toString("utf8"));
    console.log("reply:", reply);
    const ok = process.env.OL_Q ? JSON.parse(reply).q === 1 : JSON.parse(reply).a === 1;
    clearTimeout(timer); sock.close(); process.exit(ok ? 0 : 1);
  } catch (e) {
    console.error("bad downlink:", e.message, msg.toString("utf8"));
  }
});
sock.send(pkt, Number(port), host);
