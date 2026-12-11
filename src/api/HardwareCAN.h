/*
 * Minimal ArduinoCore-API compatible HardwareCAN.h fallback
 * Original Copyright (c) 2023 Arduino (LGPL-2.1)
 */

#ifndef ARDUINOCORE_API_HARDWARECAN_H
#define ARDUINOCORE_API_HARDWARECAN_H

#include "CanMsg.h"

enum class CanBitRate : int {
    BR_125k  = 125000,
    BR_250k  = 250000,
    BR_500k  = 500000,
    BR_1000k = 1000000,
};

namespace arduino {

class HardwareCAN {
public:
    virtual ~HardwareCAN() {}

    virtual bool   begin(CanBitRate const can_bitrate) = 0;
    virtual void   end() = 0;
    virtual int    write(CanMsg const &msg) = 0;
    virtual size_t available() = 0;
    virtual CanMsg read() = 0;
};

} // namespace arduino

using arduino::HardwareCAN;

#endif /* ARDUINOCORE_API_HARDWARECAN_H */