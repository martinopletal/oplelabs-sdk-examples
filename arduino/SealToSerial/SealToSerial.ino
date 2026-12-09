/*
 * OpleLabs SDK - build and seal a report, print it to Serial (no network needed).
 * MIT No Attribution - copy freely.
 */
#include <OpleLabsSDK.h>

const char *DID = "ext_0123456789";                                                   // from the portal
const char *KEY = "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f";  // from the portal

ol_device_t dev;

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000) {}
  uint8_t key[OL_KEY_LEN];
  if (ol_key_from_hex(KEY, key) || ol_device_init(&dev, DID, key)) {
    Serial.println("bad did or key");
    return;
  }

  uint32_t ts = 1796000000UL;   // use real UNIX time that never decreases
  char json[300];
  ol_report_t r;
  ol_report_begin(&r, json, sizeof json, &dev, ts, 1, 0, 900, 0, 1);
  ol_report_int(&r, "wakeSec", 900);
  ol_report_node_begin(&r, DID);
  ol_report_sample_begin(&r);
  ol_report_value(&r, "t", 21.54, 2);
  ol_report_value(&r, "b", 3.71, 2);
  ol_report_sample_end(&r);
  ol_report_node_end(&r);
  int jlen = ol_report_end(&r);
  Serial.print("report: ");
  Serial.println(json);

  uint8_t dgram[OL_MAX_DATAGRAM];
  int n = ol_seal(&dev, json, jlen, ts, (uint32_t)random(0x7FFFFFFF), dgram, sizeof dgram);
  Serial.print("datagram bytes: ");
  Serial.println(n);
  Serial.print("SDK ");
  Serial.println(ol_sdk_version());
}

void loop() {}
