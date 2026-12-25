#include "GameBoy.h"
#include <iostream>

int main() {
    GameBoy gameboy;

    if (!gameboy.loadROM("../Emulator/roms/hello-world.gb")) {
        std::cerr << "Failed to load ROM\n";
        return 1;
    }

    std::cout << "ROM loaded successfully\n";

    return gameboy.start() ? 0 : 1;
}