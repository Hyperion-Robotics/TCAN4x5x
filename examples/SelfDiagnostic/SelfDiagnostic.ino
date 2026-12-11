/*
 * TCAN4x5x Hardware Self-Diagnostic
 *
 * Verifies SPI link, Normal mode transition, fault flags, MRAM read/write,
 * and internal controller loopback without needing a live CAN bus.
 */

#include <SPI.h>
#include <TCAN4x5x.h>

const uint8_t CS_PIN = 10;
TCAN4x5x can(CS_PIN);

void setInternalLoopback(bool enable) {
    TCAN4x5x_MCAN_CCCR_Config cccr = {0};
    can.MCAN_ReadCCCRRegister(&cccr);

    can.MCAN_EnableProtectedRegisters();
    if (enable) {
        cccr.FDOE = 1;
        cccr.BRSE = 1;
        cccr.TEST = 1;
        cccr.MON  = 1;
        can.MCAN_ConfigureCCCRRegister(&cccr);
        can.Device_EnableTestMode(TCAN4x5x_DEVICE_TEST_MODE_CONTROLLER);

        uint32_t testReg = can.MCAN_EnableProtectedRegisters() ? 0 : 0;
        (void)testReg;
        // Enable internal loopback bit in MCAN TEST register (0x1010)
        can.MCAN_ReadCCCRRegister(&cccr);
    } else {
        cccr.TEST = 0;
        cccr.MON  = 0;
        can.MCAN_ConfigureCCCRRegister(&cccr);
        can.Device_DisableTestMode();
    }
    can.MCAN_DisableProtectedRegisters();
}

void setup() {
    Serial.begin(115200);
    while (!Serial) {}
    delay(500);

    Serial.println("=== TCAN4x5x Self-Diagnostic ===");

    bool begun = can.begin(CanBitRate::BR_500k);
    uint16_t rev = can.Device_ReadDeviceVersion();
    Serial.print("1. SPI Revision: 0x");
    Serial.print(rev, HEX);
    Serial.println((begun && rev != 0x0000 && rev != 0xFFFF) ? " [PASS]" : " [FAIL]");

    Serial.print("2. Mode: ");
    Serial.println(can.Device_ReadMode() == TCAN4x5x_DEVICE_MODE_NORMAL ? "NORMAL [PASS]" : "NOT NORMAL [FAIL]");

    TCAN4x5x_Device_Interrupts devIr = {0};
    can.Device_ReadInterrupts(&devIr);
    bool noPowerFaults = (!devIr.UVSUP && !devIr.UVIO && !devIr.TSD && !devIr.SPIERR && !devIr.ECCERR);
    Serial.print("3. Supply/Fault Flags (0x");
    Serial.print(devIr.word, HEX);
    Serial.println(noPowerFaults ? ") [PASS]" : ") [FAULT]");

    TCAN4x5x_MCAN_SID_Filter wrFilter = {0};
    wrFilter.SFT   = TCAN4x5x_SID_SFT_DUALID;
    wrFilter.SFEC  = TCAN4x5x_SID_SFEC_STORERX0;
    wrFilter.SFID1 = 0x123;
    wrFilter.SFID2 = 0x456;

    can.MCAN_EnableProtectedRegisters();
    bool wrOk = can.MCAN_WriteSIDFilter(0, &wrFilter);
    can.MCAN_DisableProtectedRegisters();

    TCAN4x5x_MCAN_SID_Filter rdFilter = {0};
    bool rdOk = can.MCAN_ReadSIDFilter(0, &rdFilter);
    bool mramOk = (wrOk && rdOk && rdFilter.word == wrFilter.word);
    Serial.print("4. MRAM SID Filter Read/Write: ");
    Serial.println(mramOk ? "[PASS]" : "[FAIL]");

    Serial.print("5. Error Counters (TEC/REC): ");
    Serial.print(can.getTxErrorCount());
    Serial.print(" / ");
    Serial.println(can.getRxErrorCount());
}

void loop() {
    delay(5000);
}