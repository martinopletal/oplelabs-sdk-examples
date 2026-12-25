/*
 * OpleLabs SDK - example for an Arduino SAMD21 with a SARA-R4 modem: a report every 15 minutes over LTE-M / NB-IoT.
 * The SDK runs the modem (power, network, APN, power saving, time); you measure, no other
 * modem library needed. SerialSARA and SARA_* come from the board's core: set your own
 * UART and pins if it has none. MIT No Attribution - copy freely.
 */
#include <OpleLabsSDK.h>

const char *DID = "ext_0123456789";                                                   // from the portal
const char *KEY = "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f";  // from the portal
const char *APN = "";                    // your SIM's APN, "" = network default
const uint32_t PERIOD_S = 900;           // report every 15 min

OpleLabsModem modem(SerialSARA, SARA_PWR_ON, ol_modem_sara_r4);
ol_device_t dev;
bool up;

void setup() {
  Serial.begin(115200);
  pinMode(SARA_RESETN, OUTPUT);
  digitalWrite(SARA_RESETN, LOW);        // keep the modem out of reset (never pulse it)
  SerialSARA.begin(115200);

  uint8_t key[OL_KEY_LEN];
  if (ol_key_from_hex(KEY, key) || ol_device_init(&dev, DID, key)) { Serial.println("bad DID / KEY"); for (;;) delay(1000); }

  modem.setApn(APN);
  modem.setPowerSaving(PERIOD_S * 2);    // network update period >= report period
  // modem.setDebug(Serial);             // uncomment: AT command trace
  int e = modem.begin();
  Serial.print("modem: "); Serial.println(e);   // 0 = registered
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
    modem.reportMeta(r);                 // signal + cell -> shown in the portal
    ol_report_node_begin(&r, DID);
    ol_report_sample_begin(&r);
    ol_report_value(&r, "v", analogRead(ADC_BATTERY) * 4.2 / 1023, 2);   // your sensor here
    ol_report_sample_end(&r);
    ol_report_node_end(&r);
    int n = modem.send(dev, json, ol_report_end(&r), ts);
    Serial.print("sent: "); Serial.println(n);   // > 0 = stored
    modem.sleep();
  }
  delay(PERIOD_S * 1000UL);
  up = modem.wake() == 0;
}
