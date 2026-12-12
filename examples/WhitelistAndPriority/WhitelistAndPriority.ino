/*
 * TCAN4x5x Hardware Whitelist, Dual-FIFO Priority Routing & Reset
 *
 * Demonstrates:
 * - Optional hardware reset pin + reset()
 * - Rejecting non-whitelisted IDs in hardware via setWhitelistMode(true) + MCAN_SetWhitelist()
 * - Routing high-priority IDs to RX FIFO 1 / GPIO1 (MCAN_INT1) via MCAN_RoutePriorityID()
 */

#include <SPI.h>
#include <TCAN4x5x.h>

const uint8_t CS_PIN   = 10;
const uint8_t NINT_PIN = 2; // Standard / whitelisted traffic (RX FIFO 0)
const uint8_t GPIO1_PIN = 3; // High-priority traffic (RX FIFO 1 / MCAN_INT1)

TCAN4x5x can(CS_PIN);

const uint16_t priorityIDs[]  = { 0x101, 0x102 };
const uint16_t whitelistIDs[] = { 0x201, 0x202, 0x203, 0x204, 0x205 };

volatile bool fifo0Flag = false;
volatile bool fifo1Flag = false;

void fifo0ISR() {
    fifo0Flag = true;
}

void fifo1ISR() {
    fifo1Flag = true;
}

void setup() {
    Serial.begin(115200);
    while (!Serial) {}

    const uint8_t numPriority  = sizeof(priorityIDs) / sizeof(priorityIDs[0]);
    const uint8_t numWhitelist = sizeof(whitelistIDs) / sizeof(whitelistIDs[0]);
    const uint8_t whitelistSlots = (numWhitelist + 1) / 2; // 2 IDs per Dual-ID slot

    // Optional: configure an active-HIGH RST pin and reset before configuring
    // can.setResetPin(6);
    // can.reset();

    // Drop any standard/extended ID not explicitly matched by a filter
    can.setWhitelistMode(true);
    can.setRxFIFOOverwrite(RXFIFO0, true);
    can.setRxFIFOOverwrite(RXFIFO1, true);

    TCAN4x5x_MRAM_Config mram = {0};
    mram.SIDNumElements      = numPriority + whitelistSlots;
    mram.Rx0NumElements      = 8;
    mram.Rx0ElementSize      = MRAM_64_Byte_Data;
    mram.Rx1NumElements      = 8;
    mram.Rx1ElementSize      = MRAM_64_Byte_Data;
    mram.TxBufferNumElements = 4;
    mram.TxBufferElementSize = MRAM_64_Byte_Data;
    can.setMRAMConfig(&mram);

    while (!can.begin(CanBitRate::BR_500k)) {
        Serial.println("TCAN4x5x begin() failed!");
        delay(500);
    }

    // Route priority IDs to RX FIFO 1 and assert GPIO1 (MCAN_INT1)
    for (uint8_t i = 0; i < numPriority; i++) {
        can.MCAN_RoutePriorityID(priorityIDs[i], i);
    }

    // Pack whitelisted IDs into RX FIFO 0 starting after priority filter slots
    can.MCAN_SetWhitelist(whitelistIDs, numWhitelist, numPriority, RXFIFO0);

    can.attachInterruptPin(NINT_PIN, fifo0ISR);
    can.attachInterruptPin(GPIO1_PIN, fifo1ISR);

    Serial.println("Whitelist & priority routing active.");
}

void loop() {
    if (fifo1Flag) {
        fifo1Flag = false;

        TCAN4x5x_MCAN_Interrupts clearFlags = {0};
        clearFlags.RF1N = 1;
        can.MCAN_ClearInterrupts(&clearFlags);

        TCAN_RX_Packet pkt;
        while (can.read(pkt, RXFIFO1)) {
            Serial.print("[PRIORITY FIFO1] ID: 0x");
            Serial.print(pkt.header.ID, HEX);
            Serial.print(" | Len: ");
            Serial.println(pkt.length);
        }
    }

    if (fifo0Flag) {
        fifo0Flag = false;

        TCAN4x5x_MCAN_Interrupts clearFlags = {0};
        clearFlags.RF0N = 1;
        can.MCAN_ClearInterrupts(&clearFlags);

        TCAN_RX_Packet pkt;
        while (can.read(pkt, RXFIFO0)) {
            Serial.print("[WHITELIST FIFO0] ID: 0x");
            Serial.print(pkt.header.ID, HEX);
            Serial.print(" | Len: ");
            Serial.println(pkt.length);
        }
    }
}