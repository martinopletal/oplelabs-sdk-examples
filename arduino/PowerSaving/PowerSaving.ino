/*
 * OpleLabs SDK - battery device: the SDK runs the energy saving of the modem AND the MCU.
 *  - the modem negotiates power saving (PSM) with the network; the SDK checks it really
 *    sleeps and switches it off between reports where it does not;
 *  - the ESP32 deep sleeps between reports (~10 uA), setup() runs again after it;
 *  - with the modem's wake signal wired (MODEM_RI) and "Report mode: by network" in the
 *    portal, reports ride on the modem's own network updates: no extra radio wake.
 * Example for an ESP32-S3 with a SIM7080G modem (board "ESP32S3 Dev Module"): set the pins
 * below to match your board.
 * MIT No Attribution - copy freely.
 */
#include <OpleLabsSDK.h>
#include <OpleLabsPower.h>

const char *DID = "ext_0123456789";                                                   // from the portal
const char *KEY = "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f";  // from the portal
const uint32_t PERIOD_S = 900;           // report every 15 min

const int MODEM_PWRKEY = 46, MODEM_RX = 5, MODEM_TX = 4, MODEM_RI = 6;   // RI: an RTC GPIO, -1 = not wired
const int POWER_FULL = 42;               // this board's supply: HIGH = full current for the modem

OpleLabsModem modem(Serial1, MODEM_PWRKEY, ol_modem_sim7080);
ol_device_t dev;

void supply(bool asleep) { digitalWrite(POWER_FULL, asleep ? LOW : HIGH); }   // power-save while asleep

void setup() {
  OlPower::begin(modem, MODEM_RI);  // first: deep sleep, wake signal, clock
  OlPower::onSleep(supply);
  pinMode(POWER_FULL, OUTPUT);
  supply(false);
  Serial.begin(115200);
  Serial1.begin(115200, SERIAL_8N1, MODEM_RX, MODEM_TX);

  uint8_t key[OL_KEY_LEN];
  if (ol_key_from_hex(KEY, key) || ol_device_init(&dev, DID, key)) { Serial.println("bad DID / KEY"); for (;;) delay(1000); }
  modem.setPowerSaving(PERIOD_S);        // the network update period you ask for
  // modem.setReportMode(OL_REPORT_NETWORK);   // or from the portal (Settings -> Report mode)
}

void loop() {                            // after a deep sleep: setup() + loop() again
  int e = modem.begin();                 // first start: register; after a sleep: wake the modem
  if (e == 0) {
    int n = modem.sendValue(dev, "t", temperatureRead(), 1, PERIOD_S);   // your sensor here
    Serial.printf("sent: %d\n", n);
  }
  // modem rests, MCU sleeps (deep where it can); no network / SIM: the SDK paces retries
  modem.sleepUntilNext(e == 0 ? PERIOD_S : modem.retryAfter(e));
}
