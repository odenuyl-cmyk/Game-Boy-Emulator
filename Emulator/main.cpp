#include "GameBoy.h"
#include "cartridge/Cartridge.h"
#include "memory/Bus.h"
#include "cpu/CPU.h"
#include "debug/Debugger.h"

int main()
{
    GameBoy gameboy;
    gameboy.start();

    return 0;
}