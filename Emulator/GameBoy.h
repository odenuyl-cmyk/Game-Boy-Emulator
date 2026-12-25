#pragma once

#include <unordered_map>
#include <string>

#include "cpu/CPU.h"
#include "memory/Bus.h"
#include "../Graphics_Engine/include/engine.h"
#include "../Graphics_Engine/include/color.h"
#include "../Graphics_Engine/include/keyboard_mouse_inputs.h"
#include "debug/Debugger.h"

class GameBoy {
private:
    Bus bus;
    Debugger debugger;
    CPU cpu;

    std::unordered_map<Key, Button> control_map = {
        {Key::W, Button::UP},
        {Key::A, Button::LEFT},
        {Key::S, Button::DOWN},
        {Key::D, Button::RIGHT},
        {Key::J, Button::A},
        {Key::K, Button::B},
        {Key::RightShift, Button::SELECT},
        {Key::Enter, Button::START}
    };

public:
    GameBoy();
    bool loadROM(const std::string& path);
    bool start();

    void setControls(const std::unordered_map<Key, Button>& controls);
};
