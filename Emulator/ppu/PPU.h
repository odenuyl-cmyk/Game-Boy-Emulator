#pragma once

#include <cstdint>
#include <array>

struct Sprite {
    uint8_t y;
    uint8_t x;
    uint8_t tile;
    uint8_t attributes;
};

class PPU {
public:
    static constexpr int WIDTH = 160;
    static constexpr int HEIGHT = 144;
    using Framebuffer = std::array<std::array<uint8_t, WIDTH>, HEIGHT>;

    [[nodiscard]] uint8_t tick(uint64_t machineCycles);
    [[nodiscard]] uint8_t readRegister(uint16_t address) const;
    [[nodiscard]] uint8_t writeRegister(uint16_t address, uint8_t value);
    [[nodiscard]] uint8_t getLY() const;

    void renderScanline();

    [[nodiscard]] uint16_t getTileAddress(uint8_t tileNumber) const;

    [[nodiscard]] uint8_t getTilePixel(uint16_t tileAddress, int x, int y) const;

    [[nodiscard]] uint8_t getBackgroundPixel(int x, int y) const;
    [[nodiscard]] uint8_t getWindowPixel(int x, int y) const;

    [[nodiscard]] uint8_t getPaletteShade(uint8_t colorId, uint8_t palette) const;

    void selectScanlineSprites();
    [[nodiscard]] uint8_t getSpritePixel(const Sprite& sprite, int x, int y) const;
    void renderSprites();

    [[nodiscard]] uint8_t readOAM(uint16_t address) const;
    void writeOAM(uint16_t address, uint8_t value);

    [[nodiscard]] uint8_t readVRAM(uint16_t address) const;
    void writeVRAM(uint16_t address, uint8_t value);
    [[nodiscard]] const Framebuffer& getFramebuffer() const {
        return framebuffer;
    }

private:
    std::array<uint8_t, 0x2000> vram{};
    std::array<uint8_t, 0xA0> oam{};
    std::array<Sprite, 10> scanlineSprites{};
    int spriteCount = 0;
    std::array<uint8_t, WIDTH> backgroundIds{};
    Framebuffer framebuffer{};
    uint16_t dot = 0;
    uint8_t ly = 0;
    uint8_t lyc = 0;
    uint8_t lcdc = 0x91; // state after boot ROM
    uint8_t statSelect = 0;
    uint8_t scy = 0;
    uint8_t scx = 0;
    uint8_t bgp = 0xFC;
    uint8_t obp0 = 0xFF;
    uint8_t obp1 = 0xFF;
    uint8_t wy = 0;
    uint8_t wx = 0;
    uint8_t windowLine = 0;
    bool windowYTriggered = false;
    bool statLine = false;

    [[nodiscard]] bool lcdEnabled() const;
    [[nodiscard]] uint8_t mode() const;
    [[nodiscard]] uint8_t updateStatLine();
    [[nodiscard]] int spriteHeight() const;
    [[nodiscard]] uint8_t getBackgroundColorId(int x, int y) const;
    [[nodiscard]] uint8_t getWindowColorId(int x, int y) const;
};
