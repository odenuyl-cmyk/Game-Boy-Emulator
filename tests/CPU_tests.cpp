#include "../Emulator/cpu/CPU.h"
#include "../Emulator/debug/Debugger.h"
#include "../Emulator/memory/Bus.h"

#include <cstdlib>
#include <iostream>
#include <sstream>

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

    bus.joypad.setButtonPressed(Button::A, true);
    bus.write(0xFF00, 0x10); // Select the button row (P15 low).
    require(bus.read(0xFF00) == 0xDE, "pressed A should clear bit 0 in the selected button row");

    bus.write(0xFF00, 0x20); // Select the direction row (P14 low).
    require(bus.read(0xFF00) == 0xEF, "button presses should not affect the selected direction row");

    bus.joypad.setButtonPressed(Button::UP, true);
    require(bus.read(0xFF00) == 0xEB, "pressed Up should clear bit 2 in the direction row");

    bus.joypad.setButtonPressed(Button::UP, false);
    require(bus.read(0xFF00) == 0xEF, "releasing Up should restore its input line");
}

void testTimerRegistersAndDivider() {
    Bus bus;
    require(bus.read(0xFF07) == 0xF8, "unused TAC bits should read as one");
    bus.tickTimer(63); // 252 T-cycles: DIV is still zero.
    require(bus.read(0xFF04) == 0, "DIV should expose the upper divider byte");
    bus.tickTimer(1); // 256 T-cycles total.
    require(bus.read(0xFF04) == 1, "DIV should increment once per 256 T-cycles");
    bus.write(0xFF04, 0xFF);
    require(bus.read(0xFF04) == 0, "writing DIV should reset the divider");
}

void testTimerIncrementOverflowAndInterrupt() {
    Bus bus;
    bus.write(0xFF06, 0x42); // TMA
    bus.write(0xFF05, 0xFF); // TIMA
    bus.write(0xFF07, 0x05); // enable, select divider bit 3 (falling edge every 16 T-cycles)
    bus.tickTimer(3);
    require(bus.read(0xFF05) == 0xFF, "TIMA should wait for the selected divider edge");
    bus.tickTimer(1);
    require(bus.read(0xFF05) == 0, "TIMA should wrap on overflow");
    require((bus.read(0xFF0F) & 0x04) == 0, "timer interrupt should wait for TIMA reload");
    bus.tickTimer(1);
    require(bus.read(0xFF05) == 0x42, "TIMA should reload from TMA after four T-cycles");
    require((bus.read(0xFF0F) & 0x04) != 0, "TIMA reload should request the timer interrupt");
}

void testDebuggerTraceToggle() {
    Debugger debugger;
    std::ostringstream captured;
    std::streambuf* original = std::cout.rdbuf(captured.rdbuf());

    debugger.logOperation(0x1234, 0xAB);
    const bool silentWhenDisabled = captured.str().empty();

    debugger.setDebugger(true);
    debugger.logOperation(0x1234, 0xAB);
    std::cout.rdbuf(original);

    require(silentWhenDisabled, "debugger should not log instructions while disabled");
    require(captured.str() == "PC: 0x1234 Opcode: 0xab\n", "enabled debugger should log PC and opcode");
}

int main() {
    testIncrementEAndCycles();
    testTakenConditionalBranchAndCycles();
    testJoypadReadWrite();
    testTimerRegistersAndDivider();
    testTimerIncrementOverflowAndInterrupt();
    testDebuggerTraceToggle();
    std::cout << "All CPU tests passed.\n";
    return EXIT_SUCCESS;
}
