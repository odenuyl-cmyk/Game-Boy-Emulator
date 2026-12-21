#pragma once

#include <cstdint>

class Timer {
public:
    uint8_t readRegister(uint16_t address);
};