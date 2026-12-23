#pragma once

#include <cstdint>

class Timer {
public:
    [[nodiscard]] uint8_t readRegister(uint16_t address) const;
    void writeRegister(uint16_t address, uint8_t value);

    // advances by M-cycles (4 T-cycles each)
    [[nodiscard]] bool tick(uint64_t machineCycles);

private:
    [[nodiscard]] bool timerSignal() const;
    void incrementTima();

    uint16_t divider = 0;
    uint8_t tima = 0;
    uint8_t tma = 0;
    uint8_t tac = 0;
    uint8_t reloadDelay = 0;
};
