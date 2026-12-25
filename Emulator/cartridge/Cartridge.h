#pragma once

#include <cstdint>
#include <string>
#include <vector>

class Cartridge {
private:
    std::vector<uint8_t> rom;

public:
    bool loadROM(const std::string& path);
    [[nodiscard]] uint8_t read(uint16_t address) const;
    void write(uint16_t address, uint8_t value);
};
