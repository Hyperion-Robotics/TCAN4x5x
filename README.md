# TCAN4x5x CAN-FD Library for Arduino

> **WARNING — DO NOT USE `v1.2.1` (or `v1.2.0`):**  
> Version **`1.2.1`** is **not a working release**—register readback verification masks inside `begin()` cause initialization to fail on TCAN4551 hardware. Always install **`v1.2.2` or newer**.

A hardware-agnostic C++ library for the Texas Instruments **TCAN4550** and **TCAN4551** CAN-FD controllers.

This library wraps Texas Instruments' low-level ANSI-C driver into a modern Arduino interface that implements **`arduino::HardwareCAN`**—making it plug-and-play with unchanged **ODriveArduino** (`ODriveHardwareCAN.hpp`) across ODrive v3.6, Pro, S1, and Micro, while keeping full access to 64-byte CAN-FD frames, hardware whitelisting, dual RX FIFOs, hardware interrupt routing, and low-level `MCAN_*` / `Device_*` registers.

> **Supported Architectures & Custom SPI Routing:**  
> Works on all standard Arduino architectures (AVR, SAMD, Renesas UNO R4) with built-in automatic SPI pin multiplexing (`TCAN4x5x(CS, MISO, MOSI, SCK)`) and multi-bus selection (`SPI`, `SPI1`, `SPI2`, `SPI3`) for **ESP32**, **RP2040 / RP2350**, **STM32**, and **Teensy**. Includes bundled `HardwareCAN.h` / `CanMsg.h` fallback headers (`src/api/`) for cores that do not ship `ArduinoCore-API`.

## Key Features
* **`arduino::HardwareCAN` & All-Generation ODrive Ready:** Inherits `arduino::HardwareCAN` (`begin(CanBitRate)`, `end()`, `write()`, `available()`, `read()`), working directly with unchanged `ODriveArduino` via `ODriveHardwareCAN.hpp`. Supports Classic CAN 2.0B locking (`setCANFDMode(false)`) and RTR frames (`isRTR` / `CanRtrId()`) for full compatibility from ODrive v3.6 through Pro, S1, and Micro.
* **Simple Polling & Strict-Order TX FIFO:** Send 0–64 byte Classic CAN or CAN-FD frames with `send()` using automatic DLC conversion and strict hardware TX FIFO ordering (`MCAN_TransmitFIFO()`), with `setTxQueueMode(true)` available if you want CAN-ID priority queuing. Poll RX FIFOs cleanly with `available()` and `read()`.
* **TCAN4550 & TCAN4551 Verified Initialization:** `begin()` verifies SPI communication, enters Standby cleanly before modifying MCAN registers (handling MCU soft-resets), zero-fills MRAM via SPI bursts, and verifies configuration registers using masks compatible with both TCAN4550 and TCAN4551 silicon.
* **Hardware Whitelist, Blacklist & Priority Routing:** Filter bus traffic in silicon before it reaches the MCU using `setWhitelistMode(true)` + `MCAN_SetWhitelist()` (2 IDs per Dual-ID slot), `MCAN_AddBlacklistID()`, or route urgent IDs to `RXFIFO1` / `GPIO1` (`MCAN_INT1`) and `GPO2` (`MCAN_INT0`).
* **Interrupt Helpers & Routing:** Targeted flag-clearing extractors (`handleReceiveISR()`, `handleGPOISR()`, `handleGPIO1ISR()`) plus `attachInterruptPin()` for hardware interrupt setups.
* **Bus Diagnostics, Reset & Bus-Off Recovery:** Monitor `getTxErrorCount()`, `getRxErrorCount()`, `isErrorWarning()`, `isErrorPassive()`, `isBusOff()`, recover cleanly with `recoverFromBusOff()`, and trigger hardware (`RST` pin) or software resets via `reset()`.
* **Runtime Configuration Control:** Toggle per-instance MRAM register caching (`setConfigCaching()`), SPI write verification (`setVerifyConfigWrites()`), CAN-FD/BRS mode (`setCANFDMode()`), TX FIFO vs. Queue mode (`setTxQueueMode()`), and per-FIFO overwrite vs. blocking mode (`setRxFIFOOverwrite()`) directly from your sketch.
* **Cross-Platform Multi-SPI Support:** Automatically handles SPI pin remapping across ESP32, RP2040/RP2350, STM32, and Teensy, and supports secondary SPI buses via `setSPI(&SPI1)` or `begin(&SPI1)`.

## Hardware & Wiring

The TCAN4x5x uses a 20-pin VQFN package and communicates over SPI with optional hardware interrupt and reset pins.

### Pin Configuration
Below is the official pinout and description for the TCAN4x5x family:

![Pin Configuration](pin_table.png)

| TCAN Pin | Name | Description | Arduino Connection |
| :--- | :--- | :--- | :--- |
| **4** | SCLK | SPI Clock Input | Standard SCK (or custom pin) |
| **5** | SDI | SPI Data Input | Standard MOSI (or custom pin) |
| **6** | SDO | SPI Data Output | Standard MISO (or custom pin) |
| **7** | nCS | SPI Chip Select | Any Digital Pin (passed to constructor) |
| **8** | nINT | Main Interrupt (Active LOW) | Optional: External Interrupt Pin (e.g., Pin 2) |
| **3** | GPIO1 | Configurable Output (`MCAN_INT1`) | Optional: Priority Interrupt Pin |
| **9** | GPO2 | Configurable Output (`MCAN_INT0`) | Optional: Secondary Interrupt Pin |
| **14** | RST | Hardware Reset (Active HIGH) | Optional: Any Digital Pin (`setResetPin()`) |

### Example Board Layout
For custom PCB designs, ensure traces for the 40 MHz crystal (Pins 1 and 20) are length-matched, and place bypass capacitors close to the supply pins.

![Example Layout](pcb_example.png)

## Installation

> **Important:** Make sure you select **`1.2.2` or newer**—do **not** install `1.2.1`.

### Arduino IDE Library Manager
1. Open the Arduino IDE and open **Library Manager**.
2. Search for **`TCAN4x5x`** and install **`1.2.2`** (or latest).

### Arduino CLI
```bash
arduino-cli lib update-index
arduino-cli lib install TCAN4x5x@1.2.2

```

### Manual `.zip` Install

1. Download the **`v1.2.2`** (or newer) release `.zip` from GitHub.
2. In Arduino IDE, navigate to **Sketch** -> **Include Library** -> **Add .ZIP Library...**
3. Select the downloaded `.zip` file.

## Quick Start 1: Polling & One-Line CAN-FD Send

The easiest way to get started—no interrupt pins or manual DLC conversion required. `begin()` verifies SPI communication, MRAM configuration, and Normal mode automatically.

```cpp
#include <SPI.h>
#include <TCAN4x5x.h>

const uint8_t CS_PIN = 10;
TCAN4x5x myCAN(CS_PIN);

void setup() {
    Serial.begin(115200);
    while (!Serial);

    myCAN.setCANFDMode(true, false); // CAN-FD enabled, BRS disabled

    while (!myCAN.begin(CanBitRate::BR_250k)) {
        Serial.println("TCAN4x5x init failed! Retrying...");
        delay(500);
    }
    Serial.println("TCAN4x5x Ready!");
}

void loop() {
    // 1. Poll and drain all incoming messages from RX FIFO 0
    TCAN_RX_Packet pkt;
    while (myCAN.read(pkt, RXFIFO0)) {
        Serial.print("RX ID: 0x");
        Serial.print(pkt.header.ID, HEX);
        Serial.print(" | Len: ");
        Serial.print(pkt.length);
        Serial.print(" | Data[0]: 0x");
        Serial.println(pkt.data[0], HEX);
    }

    // 2. Send a 20-byte CAN-FD frame every second (uses hardware TX FIFO automatically)
    static unsigned long lastTx = 0;
    if (millis() - lastTx >= 1000) {
        lastTx = millis();
        uint8_t payload[20] = { 0xAA, 0x01, 0x02, 0x03 };
        myCAN.send(0x200, payload, sizeof(payload)); // isFD=true, brs=false by default
    }

    // 3. Automatic Bus-Off recovery
    if (myCAN.isBusOff()) {
        myCAN.recoverFromBusOff();
    }
}

```

## Quick Start 2: ODriveArduino (`HardwareCAN`)

Because `TCAN4x5x` inherits from `arduino::HardwareCAN`, it plugs directly into unchanged `ODriveArduino` sketches—including custom SPI pins and secondary SPI buses (`SPI1`, `SPI2`, etc.). Calling `setCANFDMode(false)` before `begin()` locks the controller into Classic CAN 2.0B for compatibility across all ODrive generations.

```cpp
#include <SPI.h>
#include <TCAN4x5x.h>
#include <ODriveCAN.h>

void onCanMessage(const CanMsg& msg);
#include <ODriveHardwareCAN.hpp>

// Example on RP2040 / RP2350 using SPI1 with custom pins (CS, MISO, MOSI, SCK)
TCAN4x5x CAN(13, 12, 15, 14);
ODriveCAN odrv0(wrap_can_intf(CAN), 0); // Node ID 0

void onCanMessage(const CanMsg& msg) {
    onReceive(msg, odrv0);
}

void setup() {
    Serial.begin(115200);
    CAN.setSPI(&SPI1);         // Optional: omit to use default SPI
    CAN.setCANFDMode(false);   // Classic CAN 2.0B for ODrive

    while (!CAN.begin(CanBitRate::BR_250k)) {
        Serial.println("CAN init failed...");
        delay(500);
    }
}

void loop() {
    if (CAN.isBusOff()) {
        CAN.recoverFromBusOff();
    }
    pumpEvents(CAN);
}

```

## Hardware Whitelist & Priority Routing

On busy CAN buses, put the TCAN4x5x into **hardware whitelist mode** so unwanted IDs are dropped in silicon without consuming RX FIFO space. `MCAN_SetWhitelist()` packs 2 standard 11-bit IDs per 4-byte Dual-ID filter slot.

```cpp
#include <SPI.h>
#include <TCAN4x5x.h>

TCAN4x5x myCAN(17, 16, 19, 18); // CS, MISO, MOSI, SCK

const uint16_t priorityIDs[] = { 0x101 };
const uint16_t whitelistIDs[] = { 0x150, 0x201, 0x202, 0x203 };

void setup() {
    Serial.begin(115200);

    myCAN.setResetPin(22);
    myCAN.reset();
    myCAN.setWhitelistMode(true);              // Drop all non-matching IDs in hardware
    myCAN.setRxFIFOOverwrite(RXFIFO1, true);   // Enable overwrite on RX FIFO 1 too

    // Allocate enough SID filter slots: priority + ceil(whitelist / 2)
    TCAN4x5x_MRAM_Config mram = {0};
    mram.SIDNumElements      = 1 + (4 + 1) / 2;
    mram.Rx0NumElements      = 10;
    mram.Rx0ElementSize      = MRAM_64_Byte_Data;
    mram.Rx1NumElements      = 5;
    mram.Rx1ElementSize      = MRAM_64_Byte_Data;
    mram.TxBufferNumElements = 6;
    mram.TxBufferElementSize = MRAM_64_Byte_Data;
    myCAN.setMRAMConfig(&mram);

    while (!myCAN.begin(CanBitRate::BR_250k)) {
        delay(500);
    }

    // Slot 0: Priority ID -> RX FIFO 1 (triggers GPIO1 / MCAN_INT1)
    myCAN.MCAN_RoutePriorityID(priorityIDs[0], 0);

    // Slots 1..2: Whitelist IDs -> RX FIFO 0 (2 IDs per slot)
    myCAN.MCAN_SetWhitelist(whitelistIDs, 4, 1, RXFIFO0);
}

```

## Hardware Interrupt Pin Multiplexing

Due to the physical silicon design of the TCAN4x5x family, **`GPO2`** is hardwired to internal `MCAN_INT0`, and **`GPIO1`** is hardwired to internal `MCAN_INT1`:

GPIO1 Multiplexer Limits:


GPO2 Multiplexer Limits:


Because of this routing, `setPriorityCANIDList()` takes `INT_0` or `INT_1` to steer High Priority Message interrupts to the matching pin. Allocate enough `SIDNumElements` before `begin()`, keep your ISR minimal (set a flag), and clear the interrupt flag before draining the FIFO in `loop()` or an RTOS task:

```cpp
volatile bool priorityFlag = false;

void IRAM_ATTR priorityISR() {
    priorityFlag = true;
}

void setup() {
    TCAN4x5x_MRAM_Config mram = {0};
    mram.SIDNumElements      = 2;
    mram.Rx0NumElements      = 8;
    mram.Rx0ElementSize      = MRAM_64_Byte_Data;
    mram.TxBufferNumElements = 4;
    mram.TxBufferElementSize = MRAM_64_Byte_Data;
    myCAN.setMRAMConfig(&mram);

    myCAN.setNominalBitRate(1, 32, 8); // 1 Mbps arbitration (40 MHz crystal)
    while (!myCAN.begin(&SPI)) {
        delay(500);
    }

    // Configure physical pin multiplexer and filters AFTER begin()
    myCAN.setGPIO1Interrupt();
    myCAN.attachInterruptPin(3, priorityISR);

    const uint16_t priorityIDs[] = { 0x055, 0x123 };
    myCAN.setPriorityCANIDList(priorityIDs, 2, INT_1);
}

void loop() {
    if (priorityFlag) {
        priorityFlag = false;

        TCAN4x5x_MCAN_Interrupts clearFlags = {0};
        clearFlags.HPM  = 1;
        clearFlags.RF0N = 1;
        myCAN.MCAN_ClearInterrupts(&clearFlags);

        TCAN_RX_Packet pkt;
        while (myCAN.read(pkt, RXFIFO0)) {
            // Process received frame
        }
    }
}

```

> **FreeRTOS / Multi-Tasking Note:** Avoid running SPI transfers inside a hardware ISR. Have your ISR set a flag or call `vTaskNotifyGiveFromISR()`, and handle all SPI reads/writes from a single owning task (or guard shared access with a mutex in your application).

## License

This library is released under the **BSD 3-Clause License**. It is built upon the foundational register maps and ANSI-C hardware abstraction layer originally developed and copyrighted by Texas Instruments Incorporated. The optional fallback compatibility headers under `src/api/` are derived from `ArduinoCore-API` (LGPL-2.1).