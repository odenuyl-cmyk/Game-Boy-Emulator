#include "Timer.h"

#include <stdexcept>

uint8_t Timer::readRegister(uint16_t address) const {
    switch (address) {
        case 0xFF04:
            return static_cast<uint8_t>(divider >> 8);
        case 0xFF05:
            return tima;
        case 0xFF06:
            return tma;
        case 0xFF07:
            return static_cast<uint8_t>(0xF8 | tac);
        default:
            throw std::out_of_range("timer read from invalid address");
    }
}

bool Timer::timerSignal() const {
    if ((tac & 0x04) == 0) {
        return false;
    }
    constexpr uint8_t dividerBits[] = {9, 3, 5, 7};
    return ((divider >> dividerBits[tac & 0x03]) & 1) != 0;
}

void Timer::incrementTima() {
    if (reloadDelay != 0) {
        return;
    }
    if (tima == 0xFF) {
        tima = 0;
        reloadDelay = 4;
    } else {
        ++tima;
    }
}

void Timer::writeRegister(uint16_t address, uint8_t value) {
    switch (address) {
        case 0xFF04: {
            const bool oldSignal = timerSignal();
            divider = 0;
            if (oldSignal && !timerSignal()) {
                incrementTima();
            }
            break;
        }
        case 0xFF05:
            tima = value;
            reloadDelay = 0;
            break;
        case 0xFF06:
            tma = value;
            break;
        case 0xFF07: {
            const bool oldSignal = timerSignal();
            tac = value & 0x07;
            if (oldSignal && !timerSignal()) {
                incrementTima();
            }
            break;
        }
        default: throw std::out_of_range("timer write to invalid address");
    }
}

bool Timer::tick(uint64_t machineCycles) {
    bool interruptRequested = false;
    for (uint64_t cycle = 0; cycle < machineCycles * 4; ++cycle) {
        if (reloadDelay > 0 && --reloadDelay == 0) {
            tima = tma;
            interruptRequested = true;
        }

        const bool oldSignal = timerSignal();
        ++divider;
        if (oldSignal && !timerSignal()) {
            incrementTima();
        }
    }
    return interruptRequested;
}