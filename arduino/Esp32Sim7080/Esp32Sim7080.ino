/*
 * OpleLabs SDK - example for an ESP32-S3 with a SIM7080G modem: a report every 15 minutes over LTE-M / NB-IoT.
 * The SDK runs the modem (power, network, APN, power saving, time); you measure.
 * Set the pins below to match your board. Board: "ESP32S3 Dev Module". MIT No Attribution - copy freely.
 */
#include <OpleLabsSDK.h>
#include <OpleLabsOtaEsp32.h>          // firmware updates from the portal

const char *DID = "ext_0123456789";                                                   // from the portal
const char *KEY = "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f";  // from the portal
const char *APN = "";                    // your SIM's APN, "" = network default
const uint32_t PERIOD_S = 900;           // report every 15 min
const char *FW_TARGET = "my-device-v1";   // your device type: the portal signs images for it
const char *FW_VERSION = "1.0.0";        // the version you upload in the portal
static const uint8_t FW_PUBLIC_KEY[64] = {0};   // portal: Profiles -> Firmware: paste your key here

// your board's pins: modem power key, UART, supply switch (remove POWER_FULL if it has none)
const int MODEM_PWRKEY = 46, MODEM_RX = 5, MODEM_TX = 4, POWER_FULL = 42;

OpleLabsModem modem(Serial1, MODEM_PWRKEY, ol_modem_sim7080);
ol_device_t dev;
static ol_ota_t ota;                     // firmware download state (~4 KB, not on the stack)
bool up;

void setup() {
  Serial.begin(115200);
  pinMode(POWER_FULL, OUTPUT);
  digitalWrite(POWER_FULL, HIGH);        // full supply current for the modem
  Serial1.begin(115200, SERIAL_8N1, MODEM_RX, MODEM_TX);

  uint8_t key[OL_KEY_LEN];
  if (ol_key_from_hex(KEY, key) || ol_device_init(&dev, DID, key)) { Serial.println("bad DID / KEY"); for (;;) delay(1000); }

  if (ol_ota_init(&ota, olEsp32OtaConfig(FW_TARGET, FW_VERSION, FW_PUBLIC_KEY))) Serial.println("firmware updates off: set FW_PUBLIC_KEY");

  modem.setApn(APN);
  modem.setPowerSaving(PERIOD_S * 2);    // network update period >= report period
  // modem.setDebug(Serial);             // uncomment: AT command trace
  int e = modem.begin();
  Serial.printf("modem: %d\n", e);       // 0 = registered
  up = e == 0;
}

void loop() {
  if (!up) up = modem.wake() == 0;
  uint32_t ts = modem.time();
  if (up && ts) {
    char json[300];
    ol_report_t r;
    ol_report_begin(&r, json, sizeof json, &dev, ts, 1, 0, PERIOD_S, 0, 1);
    ol_report_int(&r, "wakeSec", PERIOD_S);
    ol_report_str(&r, "fwVer", FW_VERSION);   // the platform offers updates against it
    modem.reportMeta(r);                 // signal + cell -> shown in the portal
    ol_report_node_begin(&r, DID);
    ol_report_sample_begin(&r);
    ol_report_value(&r, "t", temperatureRead(), 1);   // your sensor here
    ol_report_sample_end(&r);
    ol_report_node_end(&r);
    char reply[400];
    int n = modem.send(dev, json, ol_report_end(&r), ts, reply, sizeof reply);
    Serial.printf("sent: %d (%s)\n", n, n > 0 ? "stored" : "not acknowledged");
    if (n > 0 && ol_ota_offer(&ota, reply) == 1) {   // a newer version for this device type
      Serial.printf("firmware %s offered, downloading\n", ol_ota_version(&ota));
      int e = modem.updateFirmware(dev, ota);
      Serial.printf("update: %d\n", e);  // 0 = verified, 1 = resumes next time
      if (e == 0) ESP.restart();
    }
    modem.sleep();
  }
  delay(PERIOD_S * 1000UL);              // or deep sleep, then modem.wake() after it
  up = modem.wake() == 0;
}
