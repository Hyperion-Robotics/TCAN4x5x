/*
 * TCAN4x5x Basic CAN-FD Polling, Send & Bus-Off Recovery
 *
 * Demonstrates v1.2.0 high-level send(), read(), available(), and Bus-Off recovery
 * without needing external interrupt pins or manual DLC calculations.
 */

#include <SPI.h>
#include <TCAN4x5x.h>

const uint8_t CS_PIN = 10;
TCAN4x5x can(CS_PIN);

unsigned long lastTxMs = 0;
uint8_t counter = 0;

void setup() {
    Serial.begin(115200);
    while (!Serial) {}

    // Optional for custom SPI pins on RP2040/RP2350, ESP32, STM32, or Teensy:
    // TCAN4x5x can(17, 16, 19, 18); // CS, MISO, MOSI, SCK
    // can.setSPI(&SPI1);

    while (!can.begin(CanBitRate::BR_250k)) {
        Serial.println("TCAN4x5x init failed! Retrying...");
        delay(500);
    }

    Serial.print("TCAN4x5x ready. Silicon revision: 0x");
    Serial.println(can.Device_ReadDeviceVersion(), HEX);
}

void loop() {
    // 1. Drain all pending frames from RX FIFO 0
    TCAN_RX_Packet rxPkt;
    while (can.read(rxPkt, RXFIFO0)) {
        Serial.print("RX ID: 0x");
        Serial.print(rxPkt.header.ID, HEX);
        Serial.print(rxPkt.header.FDF ? " [FD]" : " [Classic]");
        Serial.print(" | Bytes: ");
        Serial.print(rxPkt.length);
        Serial.print(" | Data:");
        for (uint8_t i = 0; i < rxPkt.length; i++) {
            Serial.print(" ");
            Serial.print(rxPkt.data[i], HEX);
        }
        Serial.println();
    }

    // 2. Send a 16-byte CAN-FD frame every 500 ms (auto DLC + TX FIFO)
    if (millis() - lastTxMs >= 500) {
        lastTxMs = millis();

        uint8_t payload[16] = { counter++, 0x11, 0x22, 0x33, 0x44 };
        bool queued = can.send(0x200, payload, sizeof(payload), true /* isFD */, true /* brs */);
        if (!queued) {
            Serial.println("TX FIFO full or send failed");
        }
    }

    // 3. Recover automatically if the controller enters Bus-Off
    if (can.isBusOff()) {
        Serial.println("Bus-Off detected! Starting recovery...");
        can.recoverFromBusOff();
    }
}