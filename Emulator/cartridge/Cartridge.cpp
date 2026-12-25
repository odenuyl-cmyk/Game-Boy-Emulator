#include "Cartridge.h"

#include <fstream>
#include <ios>
#include <utility>

bool Cartridge::loadROM(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);

    if (!file) {
        return false;
    }

    const auto size = file.tellg();
    // currently only supports ROM-only games up to 32 KiB
    if (size < 0x150 || size > 0x8000) {
        return false;
    }

    std::vector<uint8_t> loaded(static_cast<size_t>(size));

    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(loaded.data()), static_cast<std::streamsize>(loaded.size()))) {
        return false;
    }
    if (loaded[0x0147] != 0x00) return false;

    rom = std::move(loaded);
    return true;
}

uint8_t Cartridge::read(uint16_t address) const {
    if (address < 0x8000 && address < rom.size()) {
        return rom[address];
    }

    return 0xFF;
}

void Cartridge::write(uint16_t address, uint8_t value) {
    // placeholder for bank controllers
    (void)address;
    (void)value;
}
