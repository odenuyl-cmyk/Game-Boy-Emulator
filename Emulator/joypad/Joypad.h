#pragma once

#include <cstdint>

enum class Buttons : uint8_t {
    A = 0,
    B = 1,
    SELECT = 2,
    START = 3,
    RIGHT = 4,
    LEFT = 5,
    UP = 6,
    DOWN = 7
};

class Joypad {
public:
    [[nodiscard]] uint8_t readRegister() const;
    void writeRegister(uint8_t value);
    void setButtonPressed(Buttons button, bool pressed);

private:
    uint8_t selection = 0x30;
    uint8_t pressedButtons = 0;
};
