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
    Engine::init(1000, "GameBoy Emulator");
    Engine::frameRate(60);

    unsigned int gbTextureID = Engine::makeTexture("../Graphics_Engine/assets/textures/gameboy.png");
    constexpr uint64_t cyclesPerFrame = 17556;
    uint64_t nextFrameCycles = cyclesPerFrame;
    debugger.enabled = false;
    uint64_t frames = 0;

    while (!Engine::shouldClose()) {
        Engine::beginFrame();
        for (const auto& [key, button] : control_map) {
            bus.joypad.setButtonPressed(button, Engine::keyHeld(key));
        }
        Engine::background(Engine::Color::WHITE);
        Engine::drawImage(gbTextureID, 0.1f, 0.1f, 0.8, 0.8f);
        Engine::drawText(std::to_string(frames), 0.5, 0.9, 20, Engine::Color::BLACK);

        while (cpu.getCycles() < nextFrameCycles) {
            const auto before = cpu.getCycles();
            cpu.step();
            bus.tickTimer(cpu.getCycles() - before);
        }
        nextFrameCycles += cyclesPerFrame;
        frames += 1;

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
