/*
 * Minimal ArduinoCore-API compatible CanMsg.h fallback
 * Original Copyright (c) 2023 Arduino (LGPL-2.1)
 */

#ifndef ARDUINOCORE_API_CAN_MSG_H_
#define ARDUINOCORE_API_CAN_MSG_H_

#include <Arduino.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace arduino {

class CanMsg : public Printable {
public:
    static uint8_t  constexpr MAX_DATA_LENGTH = 8;
    static uint32_t constexpr CAN_EFF_FLAG    = 0x80000000U;
    static uint32_t constexpr CAN_RTR_FLAG    = 0x40000000U;
    static uint32_t constexpr CAN_SFF_MASK    = 0x000007FFU;
    static uint32_t constexpr CAN_EFF_MASK    = 0x1FFFFFFFU;

    CanMsg(uint32_t const can_id, uint8_t const can_data_len, uint8_t const *can_data_ptr)
        : id{can_id},
          data_length{(can_data_len < MAX_DATA_LENGTH) ? can_data_len : MAX_DATA_LENGTH},
          data{0} {
        if (data_length && can_data_ptr) {
            memcpy(data, can_data_ptr, data_length);
        }
    }

    CanMsg() : CanMsg(0, 0, nullptr) {}

    CanMsg(CanMsg const &other)
        : id{other.id}, data_length{other.data_length}, data{0} {
        if (data_length > 0) {
            memcpy(data, other.data, data_length);
        }
    }

    virtual ~CanMsg() {}

    CanMsg &operator=(CanMsg const &other) {
        if (this != &other) {
            id = other.id;
            data_length = other.data_length;
            if (data_length > 0) {
                memcpy(data, other.data, data_length);
            }
        }
        return *this;
    }

    virtual size_t printTo(Print &p) const override {
        char buf[20] = {0};
        size_t len = 0;

        if (isStandardId()) {
            len = snprintf(buf, sizeof(buf), "[%03" PRIX32 "] (%d) : ", getStandardId(), data_length);
        } else {
            len = snprintf(buf, sizeof(buf), "[%08" PRIX32 "] (%d) : ", getExtendedId(), data_length);
        }

        size_t n = p.write(buf, len);
        for (size_t d = 0; d < data_length; d++) {
            len = snprintf(buf, sizeof(buf), "%02X", data[d]);
            n += p.write(buf, len);
        }
        return n;
    }

    uint32_t getStandardId() const { return (id & CAN_SFF_MASK); }
    uint32_t getExtendedId() const { return (id & CAN_EFF_MASK); }
    bool isStandardId() const      { return ((id & CAN_EFF_FLAG) == 0); }
    bool isExtendedId() const      { return ((id & CAN_EFF_FLAG) == CAN_EFF_FLAG); }
    bool isRtr() const             { return ((id & CAN_RTR_FLAG) == CAN_RTR_FLAG); }

    uint32_t id;
    uint8_t  data_length;
    uint8_t  data[MAX_DATA_LENGTH];
};

inline uint32_t CanStandardId(uint32_t const id) {
    return (id & CanMsg::CAN_SFF_MASK);
}

inline uint32_t CanExtendedId(uint32_t const id) {
    return (CanMsg::CAN_EFF_FLAG | (id & CanMsg::CAN_EFF_MASK));
}

inline uint32_t CanRtrId(uint32_t const id) {
    return (CanMsg::CAN_RTR_FLAG | id);
}

} // namespace arduino

using arduino::CanMsg;
using arduino::CanStandardId;
using arduino::CanExtendedId;
using arduino::CanRtrId;

#endif /* ARDUINOCORE_API_CAN_MSG_H_ */