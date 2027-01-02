#include "GameBoy.h"

#include <set>
#include <stdexcept>

GameBoy::GameBoy() : bus(), debugger(), cpu(bus, debugger) {}

bool GameBoy::loadROM(const std::string& path) {
    if (!bus.cartridge.loadROM(path)) {
        return false;
    }
    cpu.resetPostBoot();
    return true;
}

bool GameBoy::start() {
    Engine::init(1200, "GameBoy Emulator");
    Engine::frameRate(60);
    //auto gbTexture = Engine::makeTexture("../Graphics_Engine/assets/textures/gameboy.png");

    constexpr uint64_t cyclesPerFrame = 17556;
    uint64_t nextFrameCycles = cyclesPerFrame;
    debugger.enabled = false;
    constexpr rgb_t shades[] = {
        {175/255.0, 203/255.0, 70/255.0, 1}, {121/255.0, 170/255.0, 109/255.0, 1},
        {34/255.0, 111/255.0, 95/255.0, 1}, {8/255.0, 41/255.0, 85/255.0, 1}
    };
    constexpr float pixelWidth = 0.8f / PPU::WIDTH;
    constexpr float pixelHeight = 0.72f / PPU::HEIGHT;

    while (!Engine::shouldClose()) {
        Engine::beginFrame();
        for (const auto& [key, button] : control_map) {
            bus.joypad.setButtonPressed(button, Engine::keyHeld(key));
        }
        Engine::background(Engine::Color::INDIGO);

        while (cpu.getCycles() < nextFrameCycles) {
            const auto before = cpu.getCycles();
            cpu.step();
            bus.tickDevices(cpu.getCycles() - before);
        }
        nextFrameCycles += cyclesPerFrame;

        //Engine::drawImage(gbTexture, -0.2f, -0.1f, 1.4f, 1.3f);

        const auto& pixels = bus.ppu.getFramebuffer();
        for (int y = 0; y < PPU::HEIGHT; ++y) {
            for (int x = 0; x < PPU::WIDTH; ++x) {
                Engine::drawRect(0.1f + x * pixelWidth, 0.14f + y * pixelHeight, pixelWidth, pixelHeight, shades[pixels[y][x]]);
            }
        }

        Engine::endFrame();
    }

    Engine::closeWindow();
    return true;
}

void GameBoy::setControls(const std::unordered_map<Key, Button>& controls) {
    std::set<Button> buttons;

    if (controls.size() != 8) {
        throw std::runtime_error("All eight Game Boy buttons must be mapped");
    }

    for (const auto& [key, button] : controls) {
        if (!buttons.insert(button).second) {
            throw std::runtime_error("Button already exists");
        }
    }

    const std::set<Button> expectedButtons = {
        Button::A, Button::B, Button::SELECT, Button::START,
        Button::RIGHT, Button::LEFT, Button::UP, Button::DOWN
    };
    if (buttons != expectedButtons) {
        throw std::runtime_error("Mapping must contain each Game Boy button exactly once");
    }

    control_map = controls;
}
