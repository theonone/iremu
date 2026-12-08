#pragma once

#include "structs.hpp"

// CS, SS, ES, and DS all do nothing
constexpr uint8_t SEG_OVER_NONE = 0;
constexpr uint8_t SEG_OVER_FS = 1;
constexpr uint8_t SEG_OVER_GS = 2;

constexpr uint8_t INST_MODE_LEGACY = 0;
constexpr uint8_t INST_MODE_VEX2 = 1;
constexpr uint8_t INST_MODE_VEX3 = 2;
constexpr uint8_t INST_MODE_EVEX = 3;

struct CPUInstruction {
    bool regSzOverride = false;          // ? 16 : 32
    bool addrSzOverride = false;         // ? 32 : 64
    uint8_t g1Pref = 0;                  // none = 0, lock = 1, repnz = 2, repz = 3
    uint8_t rex = 0;                     // none = 0, 0100WRXB otherwise
    uint8_t segmentReg = SEG_OVER_NONE;  // base address

    uint8_t mode = INST_MODE_LEGACY;  // whether it has a legacy, a vex, or an evex prefix
    uint32_t vexEvex = 0;             // vex/evex bytes

    uint32_t opcode = 0;
};

uint8_t processPrefixes(std::array<uint8_t, 15>& bytes, CPUInstruction& instr);

CPUInstruction fetchAndDecode(ExecutionContext& ctx);