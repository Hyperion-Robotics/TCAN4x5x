/*
 * TCAN4550.h
 * Description: This file contains TCAN4550 functions, and relies on the TCAN4x5x_SPI abstraction functions
 *
 *
 *
 * Copyright (c) 2019 Texas Instruments Incorporated.  All rights reserved.
 * Software License Agreement
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the
 * distribution.
 *
 * Neither the name of Texas Instruments Incorporated nor the names of
 * its contributors may be used to endorse or promote products derived
 * from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef TCAN4550_H_
#define TCAN4550_H_

// Arduino IDE SPI library
#include <Arduino.h>
#include <SPI.h>
#include <stdint.h>

#if defined(__has_include)
    #if __has_include(<api/HardwareCAN.h>)
        #include <api/HardwareCAN.h>
    #elif __has_include(<HardwareCAN.h>)
        #include <HardwareCAN.h>
    #else
        #include "api/HardwareCAN.h"
    #endif
#else
    #include "api/HardwareCAN.h"
#endif

#include "TCAN4x5x_Reg.h"
#include "TCAN4x5x_Data_Structs.h"

#define TCAN4x5x_VERSION "1.2.1"

// Safe cross-platform fallback for ESP32's IRAM_ATTR
#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif

//------------------------------------------------------------------------
// AHB Access Op Codes
//------------------------------------------------------------------------
#define AHB_WRITE_OPCODE                            0x61
#define AHB_READ_OPCODE                             0x41

//------------------------------------------------------------------------
// SPI Default settings
//------------------------------------------------------------------------
#define SPI_DEFAULT_CLOCK_SPEED_HZ                        10000000  // min 8MHz max 18MHz
#define SPI_DEFAULT_BIT_ORDER                             MSBFIRST
#define SPI_DEFAULT_DATA_MODE                             SPI_MODE0
#define SPI_DEFAULT_SETTINGS                              SPISettings(SPI_DEFAULT_CLOCK_SPEED_HZ, SPI_DEFAULT_BIT_ORDER, SPI_DEFAULT_DATA_MODE)

typedef enum { RXFIFO0, RXFIFO1 } TCAN4x5x_MCAN_FIFO_Enum;
typedef enum { TCAN4x5x_WDT_60MS, TCAN4x5x_WDT_600MS, TCAN4x5x_WDT_3S, TCAN4x5x_WDT_6S } TCAN4x5x_WDT_Timer_Enum;
typedef enum { TCAN4x5x_DEVICE_TEST_MODE_NORMAL, TCAN4x5x_DEVICE_TEST_MODE_PHY, TCAN4x5x_DEVICE_TEST_MODE_CONTROLLER } TCAN4x5x_Device_Test_Mode_Enum;
typedef enum { TCAN4x5x_DEVICE_MODE_NORMAL, TCAN4x5x_DEVICE_MODE_STANDBY, TCAN4x5x_DEVICE_MODE_SLEEP } TCAN4x5x_Device_Mode_Enum;


class TCAN4x5x : public arduino::HardwareCAN {
public:
    // ~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*
    //                            Constructors & SPI Setup
    // ~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*
    TCAN4x5x(uint8_t csPin);
    TCAN4x5x(uint8_t csPin, uint8_t MISO_Pin, uint8_t MOSI_Pin, uint8_t SCK_Pin);
    ~TCAN4x5x() override;

    // Pre-begin() & Runtime Configuration Methods
    void setNominalBitRate(uint16_t prescaler, uint16_t tqBefore, uint8_t tqAfter);
    void setDataBitRate(uint16_t prescaler, uint8_t tqBefore, uint8_t tqAfter);
    void setMRAMConfig(TCAN4x5x_MRAM_Config *config);
    void setDeviceConfig(TCAN4x5x_DEV_CONFIG *config);
    void setGlobalFilterConfig(TCAN4x5x_MCAN_Global_Filter_Configuration *config);
    void setConfigCaching(bool enable);
    void setVerifyConfigWrites(bool enable);
    void setSPI(SPIClass *spiPort);
    void setResetPin(uint8_t rstPin);
    bool setWhitelistMode(bool enable);
    bool setRxFIFOOverwrite(TCAN4x5x_MCAN_FIFO_Enum fifo, bool overwrite);
    bool setTxQueueMode(bool enable);
    bool setCANFDMode(bool enableFD, bool enableBRS = false);

    bool begin(SPIClass *spiPort = &SPI, SPISettings spiSettings = SPI_DEFAULT_SETTINGS);
    bool begin(CanBitRate const can_bitrate) override;
    void end() override;
    int  write(arduino::CanMsg const &msg) override;
    size_t available() override;
    size_t available(TCAN4x5x_MCAN_FIFO_Enum fifo);
    arduino::CanMsg read() override;
    bool read(TCAN_RX_Packet &pkt, TCAN4x5x_MCAN_FIFO_Enum fifo = RXFIFO0);
    bool send(uint32_t id, const uint8_t *data, uint8_t len, bool isFD = true, bool brs = false, bool isExtended = false, bool isRTR = false);
    bool reset(void);

    void setSPISettings(SPISettings spiSettings);
    void resetSPISettings(void);
    void setCS(uint8_t csPin);
    void setSPIPins(uint8_t MISO_Pin, uint8_t MOSI_Pin, uint8_t SCK_Pin);

    // ~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*
    //                         Hardware Interrupt Routing
    // ~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*
    void attachInterruptPin(uint8_t mcuPin, void (*isr)(void));

    bool setPriorityCANIDList(const uint16_t *idList, uint8_t listSize, bool intLine);
    
    void setGPO2Interrupt(void);
    void setGPIO1Interrupt(void);
    

    // Direct ISR Data Extractors
    TCAN_RX_Packet handleReceiveISR(void);
    TCAN_RX_Packet handleGPOISR(void);
    TCAN4x5x_Device_Interrupts handleGPIO1ISR(void);

    // ~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*
    //                            MCAN Device Functions
    // ~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*
    bool MCAN_EnableProtectedRegisters(void);
    bool MCAN_DisableProtectedRegisters(void);
    bool MCAN_ConfigureCCCRRegister(TCAN4x5x_MCAN_CCCR_Config *cccr);
    bool MCAN_ConfigureDataTiming_Simple(TCAN4x5x_MCAN_Data_Timing_Simple *dataTiming);
    bool MCAN_ConfigureDataTiming_Raw(TCAN4x5x_MCAN_Data_Timing_Raw *dataTiming);
    bool MCAN_ConfigureNominalTiming_Simple(TCAN4x5x_MCAN_Nominal_Timing_Simple *nomTiming);
    bool MCAN_ConfigureNominalTiming_Raw(TCAN4x5x_MCAN_Nominal_Timing_Raw *nomTiming);
    bool MCAN_ConfigureGlobalFilter(TCAN4x5x_MCAN_Global_Filter_Configuration *gfc);
    bool MCAN_AddBlacklistID(uint16_t id, uint8_t filterIndex);
    bool MCAN_AddWhitelistID(uint16_t id, uint8_t filterIndex, TCAN4x5x_MCAN_FIFO_Enum fifo = RXFIFO0);
    bool MCAN_SetWhitelist(const uint16_t *idList, size_t listSize, uint8_t startSlot = 0, TCAN4x5x_MCAN_FIFO_Enum fifo = RXFIFO0);
    bool MCAN_RoutePriorityID(uint16_t id, uint8_t filterIndex);

    void MCAN_ReadCCCRRegister(TCAN4x5x_MCAN_CCCR_Config *cccrConfig);
    void MCAN_ReadDataTimingFD_Simple(TCAN4x5x_MCAN_Data_Timing_Simple *dataTiming);
    void MCAN_ReadDataTimingFD_Raw(TCAN4x5x_MCAN_Data_Timing_Raw *dataTiming);
    void MCAN_ReadNominalTiming_Simple(TCAN4x5x_MCAN_Nominal_Timing_Simple *nomTiming);
    void MCAN_ReadNominalTiming_Raw(TCAN4x5x_MCAN_Nominal_Timing_Raw *nomTiming);

    void MRAM_Clear(void);
    bool MRAM_Configure(TCAN4x5x_MRAM_Config *MRAMConfig);
    
    void MCAN_ReadInterrupts(TCAN4x5x_MCAN_Interrupts *ir);
    void MCAN_ClearInterrupts(TCAN4x5x_MCAN_Interrupts *ir);
    void MCAN_ClearInterruptsAll(void);
    void MCAN_ReadInterruptEnable(TCAN4x5x_MCAN_Interrupt_Enable *ie);
    void MCAN_ConfigureInterruptEnable(TCAN4x5x_MCAN_Interrupt_Enable *ie);
    
    bool MCAN_TransmitBufferContents(uint8_t bufIndex);
    bool MCAN_TransmitFIFO(TCAN4x5x_MCAN_TX_Header *header, const uint8_t dataPayload[]);
    bool MCAN_WriteSIDFilter(uint8_t filterIndex, TCAN4x5x_MCAN_SID_Filter *filter);
    bool MCAN_ReadSIDFilter(uint8_t filterIndex, TCAN4x5x_MCAN_SID_Filter *filter);
    bool MCAN_WriteXIDFilter(uint8_t filterIndex, TCAN4x5x_MCAN_XID_Filter *filter);
    bool MCAN_ReadXIDFilter(uint8_t filterIndex, TCAN4x5x_MCAN_XID_Filter *filter);

    uint8_t MCAN_ReadNextFIFO(TCAN4x5x_MCAN_FIFO_Enum FIFODefine, TCAN4x5x_MCAN_RX_Header *header, uint8_t dataPayload[]);
    uint8_t MCAN_ReadRXBuffer(uint8_t bufIndex, TCAN4x5x_MCAN_RX_Header *header, uint8_t dataPayload[]);
    uint8_t MCAN_DLCtoBytes(uint8_t inputDLC);
    uint8_t MCAN_BytesToDLC(uint8_t numBytes);
    uint8_t MCAN_TXRXESC_DataByteValue(uint8_t inputESCValue);
    uint32_t MCAN_WriteTXBuffer(uint8_t bufIndex, TCAN4x5x_MCAN_TX_Header *header, const uint8_t dataPayload[]);

    // Bus Diagnostics & Bus-Off Recovery
    uint8_t getTxErrorCount(void);
    uint8_t getRxErrorCount(void);
    bool isBusOff(void);
    bool isErrorPassive(void);
    bool isErrorWarning(void);
    bool recoverFromBusOff(void);

    // ~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*
    //                            Non-MCAN Device Functions
    // ~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*~*
    void Device_ReadConfig(TCAN4x5x_DEV_CONFIG *devCfg);
    void Device_ReadInterrupts(TCAN4x5x_Device_Interrupts *ir);
    void Device_ClearInterrupts(TCAN4x5x_Device_Interrupts *ir);
    void Device_ClearInterruptsAll(void);
    void Device_ClearSPIERR(void);
    void Device_ReadInterruptEnable(TCAN4x5x_Device_Interrupt_Enable *ie);
    void WDT_Reset(void);
    
    bool Device_Configure(TCAN4x5x_DEV_CONFIG *devCfg);
    bool Device_ConfigureInterruptEnable(TCAN4x5x_Device_Interrupt_Enable *ie);
    bool Device_SetMode(TCAN4x5x_Device_Mode_Enum modeDefine);
    bool Device_EnableTestMode(TCAN4x5x_Device_Test_Mode_Enum modeDefine);
    bool Device_DisableTestMode(void);
    bool WDT_Configure(TCAN4x5x_WDT_Timer_Enum WDTtimeout);
    bool WDT_Enable(void);
    bool WDT_Disable(void);

    uint16_t Device_ReadDeviceVersion(void);
    TCAN4x5x_WDT_Timer_Enum WDT_Read(void);
    TCAN4x5x_Device_Mode_Enum Device_ReadMode(void);
    TCAN4x5x_Device_Test_Mode_Enum Device_ReadTestMode(void);


private:
    enum CacheIndex {
        CACHE_SIDFC = 0,
        CACHE_XIDFC = 1,
        CACHE_RXF0C = 2,
        CACHE_RXF1C = 3,
        CACHE_RXBC  = 4,
        CACHE_TXEFC = 5,
        CACHE_TXBC  = 6,
        CACHE_RXESC = 7,
        CACHE_TXESC = 8
    };

    uint8_t nCS = 0xFF;
    uint8_t MOSI = 0xFF;
    uint8_t MISO = 0xFF;
    uint8_t SCK = 0xFF;
    uint8_t _rstPin = 0xFF;

    SPISettings tcan_port_settings = SPI_DEFAULT_SETTINGS;
    SPIClass* tcan_port = &SPI;
    bool _spiInitialized = false;

    // Runtime feature switches & per-instance MRAM register cache
    bool _cacheConfig = true;
    bool _cacheValid = false;
    bool _verifyConfigWrites = true;
    bool _rx0Overwrite = true;
    bool _rx1Overwrite = false;
    bool _txQueueMode = false;
    uint32_t _mcanCache[9] = {0};

    // Internal state variables that store the configuration before begin() is called
    TCAN4x5x_MCAN_Nominal_Timing_Simple _nomTiming = {0};
    TCAN4x5x_MCAN_Data_Timing_Simple _dataTiming = {0};
    TCAN4x5x_MCAN_CCCR_Config _cccrConfig = {0};
    TCAN4x5x_MCAN_Global_Filter_Configuration _gfc = {0};
    TCAN4x5x_MRAM_Config _mramConfig = {0};
    TCAN4x5x_DEV_CONFIG _devConfig = {0};
    TCAN4x5x_MCAN_Interrupt_Enable _mcanIE = {0};
    
    // Internal helper to load default TI settings
    void loadDefaultSettings(void);
    uint32_t readCachedReg(CacheIndex idx, uint16_t regAddr);
    bool isRxFIFOAllocated(TCAN4x5x_MCAN_FIFO_Enum fifo);

    //------------------------------------------------------------------------
    //							Write Functions
    //------------------------------------------------------------------------
    void AHB_WRITE_32(uint16_t address, uint32_t data);
    void AHB_WRITE_BURST_START(uint16_t address, uint8_t words);
    void AHB_WRITE_BURST_WRITE(uint32_t data);
    void AHB_WRITE_BURST_END(void);

    //--------------------------------------------------------------------------
    //							Read Functions
    //--------------------------------------------------------------------------
    uint32_t AHB_READ_32(uint16_t address);
    void AHB_READ_BURST_START(uint16_t address, uint8_t words);
    uint32_t AHB_READ_BURST_READ(void);
    void AHB_READ_BURST_END(void);

}; 

#endif