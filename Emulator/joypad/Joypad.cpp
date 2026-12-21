#include "Joypad.h"

uint8_t Joypad::readRegister() const {
    uint8_t lines = 0x0F;

    if ((selection & 0x20) == 0) { // A, B, Select, Start
        lines &= static_cast<uint8_t>(~(pressedButtons & 0x0F));
    }
    if ((selection & 0x10) == 0) { // Direction keys
        uint8_t directions = 0;
        directions |= ((pressedButtons >> 7) & 1) << 0; // Right
        directions |= ((pressedButtons >> 6) & 1) << 1; // Left
        directions |= ((pressedButtons >> 4) & 1) << 2; // Up
        directions |= ((pressedButtons >> 5) & 1) << 3; // Down
        lines &= static_cast<uint8_t>(~directions);
    }

    return static_cast<uint8_t>(0xC0 | selection | lines);
}

void Joypad::writeRegister(uint8_t value) {
    selection = value & 0x30;
}

void Joypad::setButtonPressed(Buttons button, bool pressed) {
    const auto mask = static_cast<uint8_t>(1u << static_cast<uint8_t>(button));
    if (pressed) {
        pressedButtons |= mask;
    } else {
        pressedButtons &= static_cast<uint8_t>(~mask);
    }
}
