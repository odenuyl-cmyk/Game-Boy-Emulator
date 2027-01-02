#pragma once

#include <array>
#include <cstdint>
#include "../joypad/Joypad.h"
#include "../timer/Timer.h"
#include "../cartridge/Cartridge.h"
#include "../ppu/PPU.h"

enum class MemoryType : uint8_t {
    ROM0 = 0,
    ROMX = 1,
    VRAM = 2,
    EXT_RAM = 3,
    WRAM0 = 4,
    WRAMX = 5,
    ECHO_RAM = 6,
    OAM = 7,
    UNUSABLE = 8,
    IO_REGISTER = 9,
    HRAM = 10,
    IE = 11
};

class Bus {
public:
    uint8_t read(uint16_t address);
    void write(uint16_t address, uint8_t value);
    void tickTimer(uint64_t machineCycles);
    void tickDevices(uint64_t machineCycles);
    void performOAMDMA(uint8_t sourcePage);
    Joypad joypad;
    Timer timer;
    Cartridge cartridge;
    PPU ppu;

private:
    static MemoryType getMemoryType(uint16_t address);

    std::array<uint8_t, 0x1000> WRAM0{};
    std::array<uint8_t, 0x1000> WRAMX{};

    std::array<uint8_t, 0x80> IO{};

    std::array<uint8_t, 0x7F> HRAM{};

    uint8_t IE{};
};
