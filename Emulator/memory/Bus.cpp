#include "Bus.h"

#include <iostream>
#include <ostream>

void Bus::performOAMDMA(uint8_t sourcePage) {
    uint16_t startAddress = sourcePage << 8;

    for (int i = 0; i < 0xA0; ++i) {
        ppu.writeOAM(static_cast<uint16_t>(0xFE00 + i), read(static_cast<uint16_t>(startAddress + i)));
    }
}

MemoryType Bus::getMemoryType(uint16_t address) {
    if (address <= 0x3FFF) {
        return MemoryType::ROM0;
    }
    if (address <= 0x7FFF) {
        return MemoryType::ROMX;
    }
    if (address <= 0x9FFF) {
        return MemoryType::VRAM;
    }
    if (address <= 0xBFFF) {
        return MemoryType::EXT_RAM;
    }
    if (address <= 0xCFFF) {
        return MemoryType::WRAM0;
    }
    if (address <= 0xDFFF) {
        return MemoryType::WRAMX;
    }
    if (address <= 0xFDFF) {
        return MemoryType::ECHO_RAM;
    }
    if (address <= 0xFE9F) {
        return MemoryType::OAM;
    }
    if (address <= 0xFEFF) {
        return MemoryType::UNUSABLE;
    }
    if (address <= 0xFF7F) {
        return MemoryType::IO_REGISTER;
    }
    if (address <= 0xFFFE) {
        return MemoryType::HRAM;
    }

    return MemoryType::IE;
}

uint8_t Bus::read(uint16_t address) {
    if (address == 0xFF00) {
        return joypad.readRegister();
    }

    if (0xFF04 <= address && address <= 0xFF07) {
        return timer.readRegister(address);
    }

    if ((address >= 0xFF40 && address <= 0xFF45) || (address >= 0xFF47 && address <= 0xFF4B)) {
        return ppu.readRegister(address);
    }

    switch (getMemoryType(address)) {
        case MemoryType::ROM0:
        case MemoryType::ROMX:
            return cartridge.read(address);
        case MemoryType::VRAM:
            return ppu.readVRAM(address);
        case MemoryType::EXT_RAM:
            return cartridge.read(address);
        case MemoryType::WRAM0:
            return WRAM0[address - 0xC000];
        case MemoryType::WRAMX:
            return WRAMX[address - 0xD000];
        case MemoryType::ECHO_RAM:
            return read(address - 0x2000);
        case MemoryType::OAM:
            return ppu.readOAM(address);
        case MemoryType::UNUSABLE:
            return 0xFF;
        case MemoryType::IO_REGISTER:
            return IO[address - 0xFF00];
        case MemoryType::HRAM:
            return HRAM[address - 0xFF80];
        case MemoryType::IE:
            return IE;
        default:
            std::cerr << "Unknown memory type" << std::endl;
            std::exit(1);
    }
}

void Bus::write(uint16_t address, uint8_t value) {
    if (address == 0xFF00) {
        joypad.writeRegister(value);
        return;
    }

    if (0xFF04 <= address && address <= 0xFF07) {
        timer.writeRegister(address, value);
        return;
    }

    if ((address >= 0xFF40 && address <= 0xFF45) || (address >= 0xFF47 && address <= 0xFF4B)) {
        IO[0x0F] |= ppu.writeRegister(address, value);
        return;
    }

    if (address == 0xFF46) {
        IO[0x46] = value;
        performOAMDMA(value);
        return;
    }

    switch (getMemoryType(address)) {
        case MemoryType::ROM0:
        case MemoryType::ROMX:
        case MemoryType::EXT_RAM:
            cartridge.write(address, value);
            break;
        case MemoryType::VRAM:
            ppu.writeVRAM(address, value);
            break;
        case MemoryType::WRAM0:
            WRAM0[address - 0xC000] = value;
            break;
        case MemoryType::WRAMX:
            WRAMX[address - 0xD000] = value;
            break;
        case MemoryType::ECHO_RAM:
            write(address - 0x2000, value);
            break;
        case MemoryType::OAM:
            ppu.writeOAM(address, value);
            break;
        case MemoryType::UNUSABLE:
            break;
        case MemoryType::IO_REGISTER:
            IO[address - 0xFF00] = value;
            break;
        case MemoryType::HRAM:
            HRAM[address - 0xFF80] = value;
            break;
        case MemoryType::IE:
            IE = value;
            break;
        default:
            std::cerr << "Unknown memory type" << std::endl;
            std::exit(1);
    }
}

void Bus::tickTimer(uint64_t machineCycles) {
    if (timer.tick(machineCycles)) {
        IO[0x0F] |= 0x04; // request the timer interrupt (IF bit 2)
    }
}

void Bus::tickDevices(uint64_t machineCycles) {
    tickTimer(machineCycles);
    IO[0x0F] |= ppu.tick(machineCycles);
}
