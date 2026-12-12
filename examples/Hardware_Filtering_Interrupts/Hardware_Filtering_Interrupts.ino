#include <SPI.h>
#include <TCAN4x5x.h>

constexpr uint8_t CS_PIN   = 17;
constexpr uint8_t NINT_PIN = 20;
constexpr uint8_t INT1_PIN = 21;
constexpr uint8_t RST_PIN  = 22;

TCAN4x5x can(CS_PIN);

const uint16_t priorityIDs[] = { 0x101 };
const uint16_t whitelistIDs[] = { 0x200, 0x201, 0x202 };

volatile bool canIrqFlag = false;

void IRAM_ATTR onCanInterrupt() {
    canIrqFlag = true; // Keep ISR minimal; do SPI reads in loop()
}

void setup() {
    Serial.begin(115200);
    while (!Serial) { delay(10); }

    can.setResetPin(RST_PIN);
    can.reset();

    // Allocate filter slots and both RX FIFOs before begin()
    TCAN4x5x_MRAM_Config mram = {0};
    mram.SIDNumElements      = 4;
    mram.Rx0NumElements      = 8;
    mram.Rx0ElementSize      = MRAM_64_Byte_Data;
    mram.Rx1NumElements      = 4;
    mram.Rx1ElementSize      = MRAM_64_Byte_Data;
    mram.TxBufferNumElements = 4;
    mram.TxBufferElementSize = MRAM_64_Byte_Data;

    TCAN4x5x_DEV_CONFIG devCfg = {0};
    devCfg.SWE_DIS          = 1;
    devCfg.CLK_REF          = 1; // 40 MHz crystal
    devCfg.GPIO1_GPO_CONFIG = TCAN4x5x_DEV_CONFIG_GPO1_MCAN_INT1;
    devCfg.GPO2_CONFIG      = TCAN4x5x_DEV_CONFIG_GPO2_MCAN_INT0;
    devCfg.WAKE_CONFIG      = TCAN4x5x_DEV_CONFIG_WAKE_BOTH_EDGES;

    can.setMRAMConfig(&mram);
    can.setDeviceConfig(&devCfg);
    can.setWhitelistMode(true); // Reject all IDs not explicitly whitelisted
    can.setNominalBitRate(4, 32, 8); // 250 kbps (40 MHz crystal)

    while (!can.begin(&SPI)) {
        Serial.println("TCAN4x5x init failed, retrying...");
        delay(500);
    }

    // Slot 0: route 0x101 to RXFIFO1 (triggers INT1 / GPIO1)
    can.MCAN_RoutePriorityID(priorityIDs[0], 0);
    // Slots 1..2: pack whitelist IDs into RXFIFO0 (2 IDs per slot)
    can.MCAN_SetWhitelist(whitelistIDs, 3, 1, RXFIFO0);

    can.attachInterruptPin(NINT_PIN, onCanInterrupt);
    can.attachInterruptPin(INT1_PIN, onCanInterrupt);
    Serial.println("Hardware Whitelist + Priority Routing Ready");
}

void loop() {
    if (!canIrqFlag) return;
    canIrqFlag = false;

    TCAN4x5x_MCAN_Interrupts ir = {0};
    can.MCAN_ReadInterrupts(&ir);
    TCAN4x5x_MCAN_Interrupts clearFlags = {0};
    if (ir.RF0N) clearFlags.RF0N = 1;
    if (ir.RF1N) clearFlags.RF1N = 1;
    if (clearFlags.word != 0) {
        can.MCAN_ClearInterrupts(&clearFlags);
    }

    TCAN_RX_Packet pkt;
    while (can.read(pkt, RXFIFO1)) {
        Serial.print("[PRIORITY RX1] ID=0x");
        Serial.println(pkt.header.ID, HEX);
    }
    while (can.read(pkt, RXFIFO0)) {
        Serial.print("[WHITELIST RX0] ID=0x");
        Serial.println(pkt.header.ID, HEX);
    }
}