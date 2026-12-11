/*
 * TCAN4x5x Struct Packing Over CAN-FD
 *
 * Shows how to send and receive a packed C++ struct over CAN-FD using send() and read().
 */

#include <SPI.h>
#include <TCAN4x5x.h>

const uint8_t CS_PIN = 10;
TCAN4x5x can(CS_PIN);

struct __attribute__((packed)) TelemetryFrame {
    uint32_t timestampMs;
    float    busVoltage;
    int16_t  currentMa;
    uint8_t  statusFlags;
    uint8_t  reserved;
}; // 12 bytes -> fits cleanly in MCAN_DLC_12B (no padding waste)

unsigned long lastSendMs = 0;

void setup() {
    Serial.begin(115200);
    while (!Serial) {}

    while (!can.begin(CanBitRate::BR_500k)) {
        Serial.println("TCAN4x5x init failed!");
        delay(500);
    }
    Serial.println("Struct CAN-FD example ready.");
}

void loop() {
    if (millis() - lastSendMs >= 1000) {
        lastSendMs = millis();

        TelemetryFrame txFrame;
        txFrame.timestampMs = millis();
        txFrame.busVoltage  = 24.5f;
        txFrame.currentMa   = -1250;
        txFrame.statusFlags = 0x01;
        txFrame.reserved    = 0;

        can.send(0x310, reinterpret_cast<const uint8_t*>(&txFrame), sizeof(txFrame), true, true);
        Serial.println("Sent 12-byte TelemetryFrame on ID 0x310");
    }

    TCAN_RX_Packet rxPkt;
    while (can.read(rxPkt, RXFIFO0)) {
        if (rxPkt.header.ID == 0x310 && rxPkt.length >= sizeof(TelemetryFrame)) {
            TelemetryFrame rxFrame;
            memcpy(&rxFrame, rxPkt.data, sizeof(TelemetryFrame));

            Serial.print("RX Telemetry | t=");
            Serial.print(rxFrame.timestampMs);
            Serial.print("ms | V=");
            Serial.print(rxFrame.busVoltage, 2);
            Serial.print("V | I=");
            Serial.print(rxFrame.currentMa);
            Serial.println("mA");
        }
    }
}