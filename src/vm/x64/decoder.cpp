#include "decoder.hpp"

#include "../../common/errors.hpp"

uint8_t processPrefixes(std::array<uint8_t, 15>& bytes, CPUInstruction& instr) {
    uint8_t i = 0;
    bool hadRex = false;
    for (; i < 15; ++i) {
        uint8_t byte = bytes[i];

        if (byte >= 0x40 && byte <= 0x4F) {
            // REX prefix byte
            instr.rex = byte;
            hadRex = true;
            continue;
        }
        instr.rex = 0;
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
                continue;
            case 0x2E:
                continue;
            case 0x36:
                continue;
            case 0x3E:
                continue;
            case 0x64:
                instr.segmentReg = SEG_OVER_FS;
                continue;
            case 0x65:
                instr.segmentReg = SEG_OVER_GS;
                continue;
        }
        bool vexEvex = false;

        // process the actual data later
        if (byte == 0xC5) {
            vexEvex = true;
            i += 2;
        } else if (byte == 0xC4) {
            vexEvex = true;
            i += 3;
        } else if (byte == 0x62) {
            i += 4;
            vexEvex = true;
        }

        if (vexEvex) {
            if (instr.regSzOverride || instr.g1Pref || hadRex) {
                throw RuntimeError("Invalid instruction");
            }
        }

        return i;
    }
    return 255;
}

CPUInstruction fetchAndDecode(ExecutionContext& ctx) {
    std::array<uint8_t, 15> bytes = ctx.vmem.fetch15B(ctx.regs.rip);
    CPUInstruction instr;
    uint8_t prefixSize = processPrefixes(bytes, instr);  // opcode index
    if (prefixSize > 14) {
        throw RuntimeError("Invalid instruction");
    }

    return instr;
}