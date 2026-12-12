#include <SPI.h>
#include <TCAN4x5x.h>

constexpr uint8_t CS_PIN  = 17;
constexpr uint8_t RST_PIN = 22;

// Use TCAN4x5x can(CS_PIN) for default board SPI pins,
// or TCAN4x5x can(CS_PIN, MISO, MOSI, SCK) for custom pin multiplexing.
TCAN4x5x can(CS_PIN);

uint32_t lastTxMs = 0;

void setup() {
    Serial.begin(115200);
    while (!Serial) { delay(10); }

    can.setResetPin(RST_PIN);
    can.reset();

    // 500 kbps nominal (40 MHz crystal), CAN-FD enabled without BRS
    can.setNominalBitRate(2, 32, 8);
    can.setCANFDMode(true, false);

    while (!can.begin(&SPI)) {
        Serial.println("TCAN4x5x init failed, retrying...");
        delay(500);
    }
    Serial.println("TCAN4x5x Ready (CAN-FD 500 kbps)");
}

void loop() {
    if (can.isBusOff()) {
        Serial.println("Bus-Off detected, recovering...");
        can.recoverFromBusOff();
    }

    // Drain all received frames
    TCAN_RX_Packet pkt;
    while (can.read(pkt, RXFIFO0)) {
        Serial.print("RX ID=0x");
        Serial.print(pkt.header.ID, HEX);
        Serial.print(" len=");
        Serial.print(pkt.length);
        Serial.print(" data=");
        for (uint8_t i = 0; i < pkt.length; i++) {
            if (pkt.data[i] < 0x10) Serial.print('0');
            Serial.print(pkt.data[i], HEX);
            Serial.print(' ');
        }
        Serial.println();
    }

    // Send a 12-byte CAN-FD frame every 500 ms
    if (millis() - lastTxMs >= 500) {
        lastTxMs = millis();
        const uint8_t payload[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        if (!can.send(0x123, payload, sizeof(payload), true, false)) {
            Serial.println("TX FIFO full");
        }
    }
}