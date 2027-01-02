#include "../Emulator/cpu/CPU.h"
#include "../Emulator/debug/Debugger.h"
#include "../Emulator/memory/Bus.h"

#include <algorithm>
#include <cstdlib>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <sstream>
#include <vector>

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void loadTestROM(Bus& bus, std::initializer_list<uint8_t> program) {
    std::vector<uint8_t> rom(0x8000, 0);
    std::copy(program.begin(), program.end(), rom.begin());
    rom[0x3FFF] = 0x12;
    rom[0x4000] = 0x34;
    rom[0x7FFF] = 0x56;

    namespace fs = std::filesystem;
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    fs::path directory = fs::temp_directory_path() / ("gb-test-" + std::to_string(stamp));
    require(fs::create_directory(directory), "create temporary ROM directory");
    const auto path = directory / "test.gb";
    {
        std::ofstream file(path, std::ios::binary);
        file.write(reinterpret_cast<const char*>(rom.data()), static_cast<std::streamsize>(rom.size()));
        require(static_cast<bool>(file), "write temporary ROM");
    }
    const bool loaded = bus.cartridge.loadROM(path.string());
    fs::remove(path);
    fs::remove(directory);
    require(loaded, "load temporary ROM");
}

void testCartridgeBusMapping() {
    Bus bus;
    loadTestROM(bus, {0x1E, 0x7F, 0x1C});
    require(bus.read(0x0000) == 0x1E, "ROM0 should read from the cartridge");
    require(bus.read(0x3FFF) == 0x12, "ROM0 end should map correctly");
    require(bus.read(0x4000) == 0x34, "ROMX should read from the cartridge");
    require(bus.read(0x7FFF) == 0x56, "ROMX end should map correctly");
    bus.write(0x0000, 0xFF);
    bus.write(0x4000, 0xFF);
    require(bus.read(0x0000) == 0x1E && bus.read(0x4000) == 0x34, "ROM-only writes should be ignored");
    require(bus.read(0xA000) == 0xFF, "ROM-only cartridges have no external RAM");
}

void testIncrementEAndCycles() {
    Bus bus;
    Debugger debugger;
    CPU cpu(bus, debugger);

    // LD E,$7F; INC E
    loadTestROM(bus, {0x1E, 0x7F, 0x1C});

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
    loadTestROM(bus, {0xAF, 0x28, 0x02, 0x06, 0x11, 0x06, 0x42});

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

void testLcdTimingAndInterrupts() {
    Bus bus;
    require((bus.read(0xFF41) & 3) == 2, "visible line starts in OAM mode");
    bus.tickDevices(20);
    require((bus.read(0xFF41) & 3) == 3, "pixel transfer starts after 80 dots");
    bus.tickDevices(43);
    require((bus.read(0xFF41) & 3) == 0, "HBlank starts at dot 252");
    bus.tickDevices(51);
    require(bus.read(0xFF44) == 1, "LY advances every 114 machine cycles");

    bus.write(0xFF0F, 0);
    bus.write(0xFF45, 2);
    bus.write(0xFF41, 0x40); // Enable LY=LYC interrupt.
    bus.tickDevices(114);
    require(bus.read(0xFF44) == 2 && (bus.read(0xFF41) & 4), "LYC should match line 2");
    require((bus.read(0xFF0F) & 2) != 0, "LYC rising edge should request STAT interrupt");
    bus.write(0xFF0F, 0);
    bus.tickDevices(1);
    require((bus.read(0xFF0F) & 2) == 0, "STAT should not repeat while signal stays high");

    bus.tickDevices(142 * 114 - 1);
    require(bus.read(0xFF44) == 144 && (bus.read(0xFF41) & 3) == 1, "line 144 enters VBlank");
    require((bus.read(0xFF0F) & 1) != 0, "VBlank should request interrupt bit 0");
    bus.tickDevices(10 * 114);
    require(bus.read(0xFF44) == 0, "LY should wrap after VBlank");
    bus.write(0xFF40, 0);
    bus.tickDevices(114);
    require(bus.read(0xFF44) == 0 && (bus.read(0xFF41) & 3) == 0, "disabled LCD should stop timing");
    bus.write(0xFF44, 99);
    require(bus.read(0xFF44) == 0, "LY writes should be ignored");
    bus.write(0xFF40, 0x91);
    require((bus.read(0xFF41) & 3) == 2, "enabling LCD should restart timing");
}

void testBackgroundRendering() {
    Bus bus;
    bus.write(0xFF40, 0); // Stop LCD while setting up VRAM.
    bus.write(0xFF47, 0xE4); // Identity palette.
    bus.write(0x8000, 0x80);
    bus.write(0x8001, 0x40);
    bus.write(0x9800, 0);
    bus.write(0xFF40, 0x91);
    bus.tickDevices(63); // Finish pixel transfer on line 0.
    const auto& pixels = bus.ppu.getFramebuffer();
    require(pixels[0][0] == 1 && pixels[0][1] == 2 && pixels[0][2] == 0,
            "background pixels should combine both tile bitplanes");

    bus.write(0xFF40, 0); // Signed tile addressing and alternate map.
    bus.write(0x9C00, 0xFF);
    bus.write(0x8FF0, 0x80);
    bus.write(0xFF40, 0x89);
    require(bus.ppu.getTileAddress(0xFF) == 0x8FF0, "signed tile address should use 0x9000 base");
    require(bus.ppu.getBackgroundPixel(0, 0) == 1, "alternate map should use signed tile data");
    bus.write(0xFF43, 255);
    require(bus.ppu.getBackgroundPixel(1, 0) == 1, "background scroll should wrap at 256 pixels");
    bus.write(0xFF47, 0xFF);
    require(bus.ppu.getBackgroundPixel(1, 0) == 3, "background should apply BGP palette");
}

void testWindowRendering() {
    Bus bus;
    bus.write(0xFF40, 0);
    bus.write(0xFF47, 0xE4);
    bus.write(0x8000, 0xFF); // Background tile, first row is color 1.
    bus.write(0x8011, 0x80); // Window tile, first pixel is color 2.
    bus.write(0x8012, 0x80); // Second row's first pixel is color 3.
    bus.write(0x8013, 0x80);
    bus.write(0x9C00, 1);
    bus.write(0xFF4A, 1);
    bus.write(0xFF4B, 15);
    require(bus.read(0xFF4A) == 1 && bus.read(0xFF4B) == 15, "window position registers should read back");
    bus.write(0xFF40, 0xF1);
    bus.tickDevices(114 + 63);
    const auto& pixels = bus.ppu.getFramebuffer();
    require(pixels[0][0] == 1 && pixels[1][0] == 0 && pixels[1][8] == 2,
            "window should start at WX minus 7 on the WY line");
    bus.write(0xFF40, 0xD1); // Hide window for one line.
    bus.tickDevices(114);
    bus.write(0xFF40, 0xF1);
    bus.tickDevices(114);
    require(pixels[3][8] == 3, "window row counter should pause while hidden");
}

void testSpriteRendering() {
    Bus bus;
    bus.write(0xFF40, 0);
    bus.write(0xFF47, 0xFF); // All background shades are black.
    bus.write(0xFF48, 0xE4);
    bus.write(0x8000, 0x80); // Background color ID 1 at x=0 only.
    bus.write(0x8011, 0xFF); // Sprite tile color ID 2 across the row.
    bus.write(0xFE00, 16);
    bus.write(0xFE01, 8);
    bus.write(0xFE02, 1);
    bus.write(0xFE03, 0x80); // Behind nonzero background IDs.
    bus.write(0xFF40, 0x93);
    bus.tickDevices(63);
    const auto& pixels = bus.ppu.getFramebuffer();
    require(pixels[0][0] == 3 && pixels[0][1] == 2, "sprite priority should use background color IDs");

    bus.write(0xFF40, 0);
    bus.write(0x803F, 0x80); // Bottom row of tile 3.
    bus.write(0xFE02, 3); // 8x16 mode ignores the low tile bit.
    bus.write(0xFE03, 0x60); // Flip both axes.
    bus.write(0xFF40, 0x97);
    bus.tickDevices(63);
    require(pixels[0][7] == 2, "8x16 sprites should honor tile pairing and flips");
}

void testSpriteSelectionAndDMA() {
    Bus bus;
    bus.write(0xFF40, 0);
    bus.write(0xFF47, 0xE4);
    bus.write(0xFF48, 0xE4);
    bus.write(0x8010, 0xFF);
    // The first ten sprites overlap line 0 but are off the left edge.
    for (int i = 0; i < 11; ++i) {
        bus.write(0xC000 + i * 4, 16);
        bus.write(0xC001 + i * 4, i == 10 ? 8 : 0);
        bus.write(0xC002 + i * 4, 1);
    }
    bus.write(0xFF46, 0xC0);
    require(bus.read(0xFE29) == 8 && bus.read(0xFF46) == 0xC0, "DMA should populate OAM and retain its page");
    bus.write(0xFF40, 0x93);
    bus.tickDevices(63);
    require(bus.ppu.getFramebuffer()[0][0] == 0, "only the first ten overlapping sprites should be selected");
}

void testSpritePriorityAndPalettes() {
    Bus bus;
    bus.write(0xFF40, 0);
    bus.write(0xFF48, 0xFC); // Sprite color 1 maps to shade 3.
    bus.write(0xFF49, 0xE4); // Identity palette.
    bus.write(0x8010, 0xFF);
    bus.write(0x8021, 0xFF);
    bus.write(0xFE00, 16);
    bus.write(0xFE01, 9);
    bus.write(0xFE02, 1);
    bus.write(0xFE04, 16);
    bus.write(0xFE05, 8);
    bus.write(0xFE06, 2);
    bus.write(0xFE07, 0x10); // Palette 1.
    bus.write(0xFF40, 0x93);
    bus.tickDevices(63);
    require(bus.ppu.getFramebuffer()[0][1] == 2, "smaller sprite X should win and use its palette");
    bus.write(0xFF40, 0);
    bus.write(0xFE01, 8); // Equal X: the first OAM entry wins.
    bus.write(0xFF40, 0x93);
    bus.tickDevices(63);
    require(bus.ppu.getFramebuffer()[0][1] == 3, "equal X should use OAM order");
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
    testCartridgeBusMapping();
    testIncrementEAndCycles();
    testTakenConditionalBranchAndCycles();
    testJoypadReadWrite();
    testTimerRegistersAndDivider();
    testTimerIncrementOverflowAndInterrupt();
    testLcdTimingAndInterrupts();
    testBackgroundRendering();
    testWindowRendering();
    testSpriteRendering();
    testSpriteSelectionAndDMA();
    testSpritePriorityAndPalettes();
    testDebuggerTraceToggle();
    std::cout << "All CPU tests passed.\n";
    return EXIT_SUCCESS;
}
