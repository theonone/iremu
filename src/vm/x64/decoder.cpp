#include "decoder.hpp"

#include <cstring>

#include "../../common/errors.hpp"

uint8_t processPrefixes(std::array<uint8_t, 15>& bytes, CPUInstruction& instr) {
    uint8_t i = 0;
    bool hadRex = false;
    bool rexValid = true;
    for (; i < 15; ++i) {
        uint8_t byte = bytes[i];

        if (!rexValid)
            instr.rex = 0;

        if (byte >= 0x40 && byte <= 0x4F) {
            // REX prefix byte
            instr.rex = byte;
            hadRex = true;
            rexValid = true;
            continue;
        }
        rexValid = false;
        switch (byte) {
            case 0xF0:
                instr.g1Pref = 1;
                continue;
            case 0xF2:
                instr.g1Pref = 2;
                continue;
            case 0xF3:
                instr.g1Pref = 3;
                continue;
            case 0x66:
                instr.regSzOverride = true;
                continue;
            case 0x67:
                instr.addrSzOverride = true;
                continue;
            case 0x26:
                instr.segmentReg = SEG_OVER_NONE;
                continue;
            case 0x2E:
                instr.segmentReg = SEG_OVER_NONE;
                continue;
            case 0x36:
                instr.segmentReg = SEG_OVER_NONE;
                continue;
            case 0x3E:
                instr.segmentReg = SEG_OVER_NONE;
                continue;
            case 0x64:
                instr.segmentReg = SEG_OVER_FS;
                continue;
            case 0x65:
                instr.segmentReg = SEG_OVER_GS;
                continue;
        }
        rexValid = true;
        uint8_t vexEvexSize = 0;

        if (byte == 0xC5) {
            vexEvexSize = 2;
            instr.mode = INST_MODE_VEX2;
        } else if (byte == 0xC4) {
            vexEvexSize = 3;
            instr.mode = INST_MODE_VEX3;
        } else if (byte == 0x62) {
            vexEvexSize = 4;
            instr.mode = INST_MODE_EVEX;
        }

        if (vexEvexSize) {
            auto invInst = RuntimeError("Invalid instruction");
            if (i + vexEvexSize >= 15) {
                throw invInst;
            }
            memcpy(&(instr.vexEvex), bytes.data() + i, vexEvexSize);
            if (instr.regSzOverride || instr.g1Pref || hadRex) {
                throw invInst;
            }
            i += vexEvexSize;
        }

        return i;
    }
    return 255;
}

CPUInstruction fetchAndDecode(ExecutionContext& ctx) {
    std::array<uint8_t, 15> bytes = ctx.vmem.fetch15B(ctx.regs.rip);
    auto invInst = RuntimeError("Invalid instruction");
    CPUInstruction instr;
    uint8_t prefixSize = processPrefixes(bytes, instr);  // = opcode start index
    if (prefixSize > 14) {
        throw invInst;
    }

    if (instr.mode != INST_MODE_LEGACY)
        throw RuntimeError("VEX/EVEX prefixes are not supported yet");

    if (bytes[prefixSize] == 0x0F) {
        if (prefixSize == 14) {
            throw invInst;
        }
        if (bytes[prefixSize + 1] == 0x38 || bytes[prefixSize + 1] == 0x3A) {
            if (prefixSize > 12) {
                throw invInst;
            }
            memcpy(&(instr.opcode), bytes.data() + prefixSize, 3);
        } else {
            memcpy(&(instr.opcode), bytes.data() + prefixSize, 2);
        }
    } else {
        instr.opcode = bytes[prefixSize];
    }

    return instr;
}