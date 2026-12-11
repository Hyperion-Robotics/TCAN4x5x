/*
 * TCAN4x5x with ODriveArduino (arduino::HardwareCAN)
 *
 * Shows how TCAN4x5x implements arduino::HardwareCAN so unchanged ODriveArduino
 * code can run over Classic CAN with custom SPI pins or secondary SPI buses.
 */

#include <SPI.h>
#include <TCAN4x5x.h>
#include <ODriveCAN.h>
#include <ODriveHardwareCAN.hpp>

// Example pins (adjust to match your board and SPI bus)
const uint8_t CS_PIN   = 17;
const uint8_t MISO_PIN = 16;
const uint8_t MOSI_PIN = 19;
const uint8_t SCK_PIN  = 18;
const uint8_t ODRV_NODE_ID = 0;

TCAN4x5x can(CS_PIN, MISO_PIN, MOSI_PIN, SCK_PIN);
HardwareCAN& can_intf = can;
ODriveCAN odrv0(wrap_can_intf(can_intf), ODRV_NODE_ID);

void onCanMessage(const CanMsg& msg) {
    onReceive(msg, odrv0);
}

void setup() {
    Serial.begin(115200);
    while (!Serial) {}

    // If using a secondary SPI bus (e.g., SPI1 on RP2040/RP2350 or Teensy):
    // can.setSPI(&SPI1);

    while (!can_intf.begin(CanBitRate::BR_250k)) {
        Serial.println("CAN initialization failed. Retrying...");
        delay(500);
    }

    Serial.println("ODrive HardwareCAN interface ready.");
}

void loop() {
    pumpEvents(can_intf);
}