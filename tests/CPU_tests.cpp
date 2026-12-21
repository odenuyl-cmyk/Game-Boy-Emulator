#include "../Emulator/cpu/CPU.h"
#include "../Emulator/debug/Debugger.h"
#include "../Emulator/memory/Bus.h"

#include <cstdlib>
#include <iostream>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testIncrementEAndCycles() {
    Bus bus;
    Debugger debugger;
    CPU cpu(bus, debugger);

    // LD E,$7F; INC E
    bus.write(0x0000, 0x1E);
    bus.write(0x0001, 0x7F);
    bus.write(0x0002, 0x1C);

    cpu.step();
    cpu.step();

    require(cpu.getE() == 0x80, "INC E should increment E without changing another register pair");
    require(cpu.getHL() == 0x0000, "INC E should leave HL unchanged");
    require(cpu.getF() == 0x20, "INC E should set half-carry and clear zero/subtract flags here");
    require(cpu.getCycles() == 3, "LD E,n8 and INC E should total 3 M-cycles");
}

void testTakenConditionalBranchAndCycles() {
    Bus bus;
    Debugger debugger;
    CPU cpu(bus, debugger);

    // XOR A,A sets Z; JR Z,+2 skips LD B,$11 and lands on LD B,$42.
    bus.write(0x0000, 0xAF);
    bus.write(0x0001, 0x28);
    bus.write(0x0002, 0x02);
    bus.write(0x0003, 0x06);
    bus.write(0x0004, 0x11);
    bus.write(0x0005, 0x06);
    bus.write(0x0006, 0x42);

    cpu.step();
    cpu.step();
    cpu.step();

    require(cpu.getB() == 0x42, "taken JR Z should skip the first LD B,n8");
    require(cpu.getPC() == 0x0007, "PC should point just after the executed LD B,n8");
    require(cpu.getCycles() == 6, "XOR A,A, taken JR Z, and LD B,n8 should total 6 M-cycles");
}

void testJoypadReadWrite() {
    Bus bus;
    require(bus.read(0xFF00) == 0xFF, "unselected joypad rows should read as released");

    bus.joypad.setButtonPressed(Buttons::A, true);
    bus.write(0xFF00, 0x10); // Select the button row (P15 low).
    require(bus.read(0xFF00) == 0xDE, "pressed A should clear bit 0 in the selected button row");

    bus.write(0xFF00, 0x20); // Select the direction row (P14 low).
    require(bus.read(0xFF00) == 0xEF, "button presses should not affect the selected direction row");
}
}

int main() {
    testIncrementEAndCycles();
    testTakenConditionalBranchAndCycles();
    testJoypadReadWrite();
    std::cout << "All CPU tests passed.\n";
    return EXIT_SUCCESS;
}
