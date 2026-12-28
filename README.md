# OpleLabs SDK – examples

Examples for the [OpleLabs SDK](https://oplelabs.cz/sdk.html) 2.3.0: send data from your own
LTE-M / NB-IoT device to the [OpleLabs IoT platform](https://oplelabs.cz) – dashboard, charts,
alerts, API and webhooks without a server of your own.

| Folder | What |
|---|---|
| [arduino/Esp32Sim7080](arduino/Esp32Sim7080) | ESP32-S3 with a SIM7080G modem: report every 15 min, PSM, remote firmware update |
| [arduino/SamdSaraR4](arduino/SamdSaraR4) | Arduino SAMD21 with a SARA-R4 modem: report every 15 min with PSM |
| [arduino/PowerSaving](arduino/PowerSaving) | battery device: deep sleep of the ESP32, reports on the modem's own wake-ups |
| [arduino/SealToSerial](arduino/SealToSerial) | build and seal a report, print it (no network) |
| [c/basic_report.c](c/basic_report.c) | plain C: build and seal a report |
| [node/send-report.mjs](node/send-report.mjs) | send a report from your computer, no hardware (Node.js 18+) |

**Getting started:** [first data without hardware](https://oplelabs.cz/docs/tutorial-first-data-without-hardware.html) ·
[ESP32-S3 + LTE-M in 15 minutes](https://oplelabs.cz/docs/tutorial-esp32-lte-m-nb-iot.html) ·
[Arduino SAMD21 with PSM](https://oplelabs.cz/docs/tutorial-arduino-mkr-nb-1500-psm.html) ·
[SDK documentation](https://oplelabs.cz/docs/sdk.html) · [protocol](https://oplelabs.cz/docs/protocol-v1.html)

The SDK library itself (Arduino, ESP-IDF, Zephyr, plain C) is downloaded from
[oplelabs.cz/sdk.html](https://oplelabs.cz/sdk.html#downloads) – free, also in products you sell,
for use with the OpleLabs platform. Releases: [Atom feed](https://oplelabs.cz/sdk-feed.xml).

**Install from a registry:** Arduino IDE → *Library Manager* → **OpleLabsSDK** ([repository](https://github.com/martinopletal/oplelabs-sdk-arduino)) ·
PlatformIO `lib_deps = oplelabs/OpleLabsSDK` ([PlatformIO Registry](https://registry.platformio.org/libraries/oplelabs/OpleLabsSDK)) ·
ESP-IDF `idf.py add-dependency "martinopletal/oplelabs-sdk"` ([ESP Component Registry](https://components.espressif.com/components/martinopletal/oplelabs-sdk)).

**Česky:** příklady k OpleLabs SDK – vlastní zařízení s LTE-M / NB-IoT do portálu OpleLabs.
Návody: [první data bez hardwaru](https://oplelabs.cz/docs/tutorial-first-data-without-hardware-cs.html),
[ESP32-S3 za 15 minut](https://oplelabs.cz/docs/tutorial-esp32-lte-m-nb-iot-cs.html),
[Arduino SAMD21 s PSM](https://oplelabs.cz/docs/tutorial-arduino-mkr-nb-1500-psm-cs.html).

Security issues: [oplelabs.cz/security.html](https://oplelabs.cz/security-en.html).
Examples are licensed under MIT No Attribution ([LICENSE](LICENSE)) – copy them freely.
