---
name: Bug report
about: Create a report to help us improve
title: ''
labels: ''
assignees: gi0rg0sPapamichail

---

**Describe the bug**
A clear and concise description of what went wrong.

**Hardware & Setup**
* **Library version:** (e.g., 1.2.0)
* **Transceiver IC:** TCAN4550 / TCAN4551
* **Crystal frequency:** 40 MHz / 20 MHz
* **MCU & board:** (e.g., RP2350, ESP32-S3, Teensy 4.1, STM32)
* **Arduino core & IDE version:** (e.g., arduino-pico, Arduino IDE)
* **SPI bus & pins:** (e.g., SPI0 / SPI1 — CS, MISO, MOSI, SCK)
* **API / mode used:** `HardwareCAN` (`CanMsg`), `send()`/`read()` polling, ISRs (`handleReceiveISR()`/`handleGPOISR()`), whitelist/filters, or direct `MCAN_*` / `Device_*` calls

**To reproduce**
Minimal sketch or steps that trigger the issue:
1. Configure timing, MRAM (`setMRAMConfig()`), or filters (`MCAN_SetWhitelist()` / `MCAN_RoutePriorityID()`)
2. Call `begin()`
3. Send/receive frames or check status (`isBusOff()`, `getTxErrorCount()`, `getRxErrorCount()`)

**Expected behavior**
What you expected to happen.

**Actual behavior / logs**
What actually happened, including any compiler warnings/errors or Serial / `Device_ReadInterrupts()` / `MCAN_ReadInterrupts()` output.
