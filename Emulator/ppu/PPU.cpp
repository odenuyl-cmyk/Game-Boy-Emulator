#include "PPU.h"

#include <stdexcept>

uint8_t PPU::readVRAM(uint16_t address) const {
    return vram.at(address - 0x8000);
}

void PPU::writeVRAM(uint16_t address, uint8_t value) {
    vram.at(address - 0x8000) = value;
}

uint16_t PPU::getTileAddress(uint8_t tileNumber) const {
    if (lcdc & 0x10) {
        return static_cast<uint16_t>(0x8000 + tileNumber * 16);
    }
    return static_cast<uint16_t>(0x9000 + static_cast<int8_t>(tileNumber) * 16);
}

uint8_t PPU::getTilePixel(uint16_t tileAddress, int x, int y) const {
    const uint16_t row = static_cast<uint16_t>(tileAddress + y * 2);
    const uint8_t low = readVRAM(row);
    const uint8_t high = readVRAM(row + 1);
    const int bit = 7 - x;
    return static_cast<uint8_t>(((high >> bit) & 1) << 1 | ((low >> bit) & 1));
}

uint8_t PPU::getPaletteShade(uint8_t colorId, uint8_t palette) const {
    return static_cast<uint8_t>((palette >> (colorId * 2)) & 0x03);
}

uint8_t PPU::getBackgroundPixel(int x, int y) const {
    if (!(lcdc & 0x01)) { // background disabled
        return 0;
    }
    const uint8_t bgX = static_cast<uint8_t>(x + scx);
    const uint8_t bgY = static_cast<uint8_t>(y + scy);
    const uint16_t mapBase = (lcdc & 0x08) ? 0x9C00 : 0x9800;
    const uint16_t mapAddress = static_cast<uint16_t>(mapBase + (bgY / 8) * 32 + bgX / 8);
    const uint8_t tileNumber = readVRAM(mapAddress);
    const uint8_t colorId = getTilePixel(getTileAddress(tileNumber), bgX % 8, bgY % 8);
    return getPaletteShade(colorId, bgp);
}

void PPU::renderScanline() {
    if (ly >= HEIGHT) return;
    for (int x = 0; x < WIDTH; ++x) {
        framebuffer[ly][x] = getBackgroundPixel(x, ly);
    }
}

bool PPU::lcdEnabled() const {
    return (lcdc & 0x80) != 0;
}

uint8_t PPU::getLY() const {
    if (!lcdEnabled()) {
        return 0;
    }
    if (ly == 153 && dot >= 4) {
        return 0;
    }
    return ly;
}

uint8_t PPU::mode() const {
    if (!lcdEnabled()) {
        return 0;
    }
    if (ly >= 144) {
        return 1;
    }
    if (dot < 80) {
        return 2;
    }
    if (dot < 252) {
        return 3;
    }
    return 0;
}

uint8_t PPU::updateStatLine() {
    const uint8_t currentMode = mode();
    const bool signal = lcdEnabled() && (
        (currentMode == 0 && (statSelect & 0x08)) ||
        (currentMode == 1 && (statSelect & 0x10)) ||
        (currentMode == 2 && (statSelect & 0x20)) ||
        (getLY() == lyc && (statSelect & 0x40)));
    const bool risingEdge = signal && !statLine;
    statLine = signal;
    return risingEdge ? 0x02 : 0;
}

uint8_t PPU::readRegister(uint16_t address) const {
    switch (address) {
        case 0xFF40: return lcdc;
        case 0xFF41: return static_cast<uint8_t>(0x80 | statSelect | ((getLY() == lyc) ? 0x04 : 0) | mode());
        case 0xFF42: return scy;
        case 0xFF43: return scx;
        case 0xFF44: return getLY();
        case 0xFF45: return lyc;
        case 0xFF47: return bgp;
        default: throw std::out_of_range("invalid PPU register read");
    }
}

uint8_t PPU::writeRegister(uint16_t address, uint8_t value) {
    switch (address) {
        case 0xFF40: {
            const bool wasEnabled = lcdEnabled();
            lcdc = value;
            if (wasEnabled != lcdEnabled()) {
                dot = 0;
                ly = 0;
                if (!lcdEnabled()) {
                    statLine = false;
                    framebuffer = {};
                }
            }
            break;
        }
        case 0xFF41:
            statSelect = value & 0x78;
            break;
        case 0xFF42:
            scy = value;
            break;
        case 0xFF43:
            scx = value;
            break;
        case 0xFF44: // LY is read-only, returns 0
            return 0;
        case 0xFF45:
            lyc = value;
            break;
        case 0xFF47:
            bgp = value;
            break;
        default: throw std::out_of_range("invalid PPU register write");
    }
    return updateStatLine();
}

uint8_t PPU::tick(uint64_t machineCycles) {
    if (!lcdEnabled()) {
        return 0;
    }
    uint8_t requests = 0;
    for (uint64_t cycle = 0; cycle < machineCycles; ++cycle) {
        for (int t = 0; t < 4; ++t) {
            ++dot;
            if (ly < HEIGHT && dot == 252) {
                renderScanline();
            }
            if (dot == 456) {
                dot = 0;
                ly = static_cast<uint8_t>((ly + 1) % 154);
                if (ly == 144) {
                    requests |= 0x01;
                }
            }
            requests |= updateStatLine();
        }
    }
    return requests;
}
