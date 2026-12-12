#include <SPI.h>
#include <TCAN4x5x.h>
#include <ODriveCAN.h>

void onCanMessage(const CanMsg& msg);
#include <ODriveHardwareCAN.hpp>

constexpr uint8_t CS_PIN      = 13;
constexpr uint8_t RST_PIN     = 11;
constexpr uint8_t ODRV_NODE_0 = 1;

TCAN4x5x can(CS_PIN);
ODriveCAN odrv0(wrap_can_intf(can), ODRV_NODE_0);

Heartbeat_msg_t lastHeartbeat;
bool gotHeartbeat = false;

void onHeartbeat(Heartbeat_msg_t& msg, void*) {
    lastHeartbeat = msg;
    gotHeartbeat = true;
}

void onCanMessage(const CanMsg& msg) {
    onReceive(msg, odrv0);
}

void setup() {
    Serial.begin(115200);
    while (!Serial) { delay(10); }

    can.setSPI(&SPI);
    can.setResetPin(RST_PIN);
    can.reset();

    TCAN4x5x_MRAM_Config mram = {0};
    mram.SIDNumElements      = 1;
    mram.XIDNumElements      = 1;
    mram.Rx0NumElements      = 32;
    mram.Rx0ElementSize      = MRAM_8_Byte_Data;
    mram.TxBufferNumElements = 8;
    mram.TxBufferElementSize = MRAM_8_Byte_Data;
    can.setMRAMConfig(&mram);

    can.setCANFDMode(false); // Classic CAN 2.0B for ODrive
    while (!can.begin(CanBitRate::BR_250k)) {
        Serial.println("TCAN4x5x init failed, retrying...");
        delay(500);
    }

    odrv0.onStatus(onHeartbeat, nullptr);
    Serial.println("Waiting for ODrive heartbeat...");
}

void loop() {
    if (can.isBusOff()) {
        can.recoverFromBusOff();
    }

    pumpEvents(can);

    if (gotHeartbeat) {
        gotHeartbeat = false;
        Serial.print("ODrive State=");
        Serial.print(lastHeartbeat.Axis_State);
        Serial.print(" Err=0x");
        Serial.println(lastHeartbeat.Axis_Error, HEX);
    }
}