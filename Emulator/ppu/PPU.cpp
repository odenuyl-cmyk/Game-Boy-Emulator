#include "PPU.h"

#include <stdexcept>

uint8_t PPU::readVRAM(uint16_t address) const {
    return vram.at(address - 0x8000);
}

void PPU::writeVRAM(uint16_t address, uint8_t value) {
    vram.at(address - 0x8000) = value;
}

uint8_t PPU::readOAM(uint16_t address) const {
    return oam.at(address - 0xFE00);
}

void PPU::writeOAM(uint16_t address, uint8_t value) {
    oam.at(address - 0xFE00) = value;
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
    if (!(lcdc & 0x01)) return 0;
    return getPaletteShade(getBackgroundColorId(x, y), bgp);
}

uint8_t PPU::getBackgroundColorId(int x, int y) const {
    const uint8_t bgX = static_cast<uint8_t>(x + scx);
    const uint8_t bgY = static_cast<uint8_t>(y + scy);
    const uint16_t mapBase = (lcdc & 0x08) ? 0x9C00 : 0x9800;
    const uint16_t mapAddress = static_cast<uint16_t>(mapBase + (bgY / 8) * 32 + bgX / 8);
    const uint8_t tileNumber = readVRAM(mapAddress);
    return getTilePixel(getTileAddress(tileNumber), bgX % 8, bgY % 8);
}

uint8_t PPU::getWindowPixel(int x, int y) const {
    return getPaletteShade(getWindowColorId(x, y), bgp);
}

uint8_t PPU::getWindowColorId(int x, int y) const {
    const uint16_t mapBase = (lcdc & 0x40) ? 0x9C00 : 0x9800;
    const uint16_t mapAddress = static_cast<uint16_t>(mapBase + (y / 8) * 32 + x / 8);
    const uint8_t tileNumber = readVRAM(mapAddress);
    return getTilePixel(getTileAddress(tileNumber), x % 8, y % 8);
}

int PPU::spriteHeight() const {
    return (lcdc & 0x04) ? 16 : 8;
}

void PPU::selectScanlineSprites() {
    spriteCount = 0;
    const int height = spriteHeight();
    for (int i = 0; i < 40 && spriteCount < 10; ++i) {
        const int offset = i * 4;
        const int top = static_cast<int>(oam[offset]) - 16;
        if (ly >= top && ly < top + height) {
            scanlineSprites[spriteCount++] = {oam[offset], oam[offset + 1], oam[offset + 2], oam[offset + 3]};
        }
    }
}

uint8_t PPU::getSpritePixel(const Sprite& sprite, int x, int y) const {
    const int height = spriteHeight();
    if (sprite.attributes & 0x20) {
        x = 7 - x;
    }
    if (sprite.attributes & 0x40) {
        y = height - 1 - y;
    }
    const uint8_t tile = height == 16 ? (sprite.tile & 0xFE) : sprite.tile;
    return getTilePixel(static_cast<uint16_t>(0x8000 + tile * 16), x, y);
}

void PPU::renderSprites() {
    if (!(lcdc & 0x02) || ly >= HEIGHT) {
        return;
    }
    for (int x = 0; x < WIDTH; ++x) {
        const Sprite* winner = nullptr;
        uint8_t winningColor = 0;
        for (int i = 0; i < spriteCount; ++i) {
            const Sprite& sprite = scanlineSprites[i];
            const int localX = x - (static_cast<int>(sprite.x) - 8);
            const int localY = ly - (static_cast<int>(sprite.y) - 16);
            if (localX < 0 || localX >= 8 || localY < 0 || localY >= spriteHeight()) {
                continue;
            }
            const uint8_t color = getSpritePixel(sprite, localX, localY);
            if (color == 0) {
                continue;
            }
            // priority is smaller x, then earlier OAM entry for equal x
            if (!winner || sprite.x < winner->x) {
                winner = &sprite;
                winningColor = color;
            }
        }
        if (!winner || ((winner->attributes & 0x80) && backgroundIds[x] != 0)) {
            continue;
        }
        const uint8_t palette = (winner->attributes & 0x10) ? obp1 : obp0;
        framebuffer[ly][x] = getPaletteShade(winningColor, palette);
    }
}

void PPU::renderScanline() {
    if (ly >= HEIGHT) {
        return;
    }
    const int windowStart = static_cast<int>(wx) - 7;
    const bool drawWindow = (lcdc & 0x21) == 0x21 && windowYTriggered && windowStart < WIDTH;
    for (int x = 0; x < WIDTH; ++x) {
        const uint8_t colorId = !(lcdc & 0x01) ? 0 : drawWindow && x >= windowStart
            ? getWindowColorId(x - windowStart, windowLine) : getBackgroundColorId(x, ly);
        backgroundIds[x] = colorId;
        framebuffer[ly][x] = (lcdc & 0x01) ? getPaletteShade(colorId, bgp) : 0;
    }
    if (drawWindow) ++windowLine;
    renderSprites();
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
        case 0xFF48: return obp0;
        case 0xFF49: return obp1;
        case 0xFF4A: return wy;
        case 0xFF4B: return wx;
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
                windowLine = 0;
                windowYTriggered = false;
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
        case 0xFF44: // LY is read-only, returns garbage value
            return 0;
        case 0xFF45:
            lyc = value;
            break;
        case 0xFF47:
            bgp = value;
            break;
        case 0xFF48:
            obp0 = value;
            break;
        case 0xFF49:
            obp1 = value;
            break;
        case 0xFF4A:
            wy = value;
            break;
        case 0xFF4B:
            wx = value;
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
            if (dot == 1 && ly < HEIGHT && ly == wy) {
                windowYTriggered = true;
            }
            if (dot == 80 && ly < HEIGHT) {
                selectScanlineSprites();
            }
            if (ly < HEIGHT && dot == 252) {
                renderScanline();
            }
            if (dot == 456) {
                dot = 0;
                ly = static_cast<uint8_t>((ly + 1) % 154);
                if (ly == 0) {
                    windowLine = 0;
                    windowYTriggered = false;
                }
                if (ly == 144) {
                    requests |= 0x01;
                }
            }
            requests |= updateStatLine();
        }
    }
    return requests;
}
