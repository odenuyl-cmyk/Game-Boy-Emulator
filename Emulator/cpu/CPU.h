#pragma once
#include <cstdint>
#include "../memory/Bus.h"

class Debugger;

class CPU {
public:
    explicit CPU(Bus& memoryBus, Debugger& debugger);
    void resetPostBoot();

    void step();
    void exec_CB(uint8_t operation);

    // total elapsed GameBoy machine cycles (M-cycles; one M-cycle is 4 T-cycles).
    [[nodiscard]] uint64_t getCycles() const {
        return cycles;
    }

    // default register functions
    [[nodiscard]] uint8_t getA() const {
        return A;
    }
    [[nodiscard]] uint8_t getB() const {
        return B;
    }
    [[nodiscard]] uint8_t getC() const {
        return C;
    }
    [[nodiscard]] uint8_t getD() const {
        return D;
    }
    [[nodiscard]] uint8_t getE() const {
        return E;
    }
    [[nodiscard]] uint8_t getF() const {
        return F;
    }
    [[nodiscard]] uint8_t getH() const {
        return H;
    }
    [[nodiscard]] uint8_t getL() const {
        return L;
    }
    [[nodiscard]] uint16_t getPC() const {
        return PC;
    }
    [[nodiscard]] uint16_t getSP() const {
        return SP;
    }

    // dual-register functions
    [[nodiscard]] uint16_t getBC() const {
        return (B << 8) | C;
    }
    void setBC(uint16_t value) {
        B = value >> 8;
        C = value & 0xFF;
    }

    [[nodiscard]] uint16_t getDE() const {
        return (D << 8) | E;
    }
    void setDE(uint16_t value) {
        D = value >> 8;
        E = value & 0xFF;
    }

    [[nodiscard]] uint16_t getHL() const {
        return (H << 8) | L;
    }
    void setHL(uint16_t value) {
        H = value >> 8;
        L = value & 0xFF;
    }

    [[nodiscard]] uint16_t getAF() const {
        return (A << 8) | F;
    }
    void setAF(uint16_t value) {
        A = value >> 8;
        F = value & 0xF0;
    }

    // flag-related functions
    void setflag_Z(bool value) {
        F = value ? (F | (1 << 7)) : (F & ~(1 << 7));
    }
    void setflag_N(bool value) {
        F = value ? (F | (1 << 6)) : (F & ~(1 << 6));
    }
    void setflag_H(bool value) {
        F = value ? (F | (1 << 5)) : (F & ~(1 << 5));
    }
    void setflag_C(bool value) {
        F = value ? (F | (1 << 4)) : (F & ~(1 << 4));
    }

    [[nodiscard]] bool getflag_Z() const {
        return F & (1 << 7);
    }
    [[nodiscard]] bool getflag_N() const {
        return F & (1 << 6);
    }
    [[nodiscard]] bool getflag_H() const {
        return F & (1 << 5);
    }
    [[nodiscard]] bool getflag_C() const {
        return F & (1 << 4);
    }

    // instruction functions
    void inc(uint8_t& reg);

    void dec(uint8_t& reg);

    void add8(uint8_t& reg1, uint8_t& reg2);

    uint16_t add16(uint16_t reg1, uint16_t reg2);

    void sub(uint8_t& reg1, uint8_t& reg2);

    void adc(uint8_t& reg1, uint8_t& reg2);

    void sbc(uint8_t& reg1, uint8_t& reg2);

    void AND(uint8_t& reg1, uint8_t& reg2);

    void XOR(uint8_t& reg1, uint8_t& reg2);

    void OR(uint8_t& reg1, uint8_t& reg2);

    void CP(uint8_t& reg1, uint8_t& reg2);

    void CB_BIT(uint8_t bitNum, uint8_t& reg);

    void CB_RL(uint8_t &reg);

    void CB_RLC(uint8_t &reg);

    void CB_RR(uint8_t &reg);

    void CB_RRC(uint8_t &reg);

    void CB_SLA(uint8_t &reg);

    void CB_SRA(uint8_t &reg);

    void CB_SWAP(uint8_t &reg);

    void CB_SRL(uint8_t &reg);

private:
    Bus& memoryBus;
    Debugger& debugger;

    uint8_t A = 0;
    uint8_t B = 0;
    uint8_t C = 0;
    uint8_t D = 0;
    uint8_t E = 0;
    uint8_t F = 0;
    uint8_t H = 0;
    uint8_t L = 0;

    uint16_t PC = 0;
    uint16_t SP = 0;

    uint64_t cycles = 0;
    bool ime = false;
    uint8_t imeEnableDelay = 0;
    bool halted = false;
    bool stopped = false;
    bool haltBug = false;
};
