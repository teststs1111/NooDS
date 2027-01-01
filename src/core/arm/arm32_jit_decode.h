#pragma once

#include <cstdint>

// Conservative decoder for the first ARM9 JIT instruction subset.
// Anything not explicitly recognized must stay on the interpreter path.
class Arm32JitDecode {
public:
    enum Kind {
        Unsupported,
        MovReg,
        AddReg,
        SubReg,
        CmpReg,
        LdrImm,
        StrImm
    };

    struct Instruction {
        Kind kind;
        uint8_t condition;
        uint8_t rd;
        uint8_t rn;
        uint8_t rm;
        int16_t offset;

        Instruction(): kind(Unsupported), condition(0xE), rd(0), rn(0), rm(0), offset(0) {}
    };

    static bool decode(uint32_t opcode, Instruction &out) {
        Instruction decoded;
        decoded.condition = uint8_t(opcode >> 28);
        if (decoded.condition == 0xF) return false;

        // A32 immediate-offset, pre-indexed word transfer, no writeback.
        if ((opcode & 0x0E400000) == 0x04000000 &&
            (opcode & 0x00400000) == 0 && // word, not byte
            (opcode & 0x00200000) == 0 && // no writeback
            (opcode & 0x01000000) != 0) { // pre-indexed
            decoded.rn = uint8_t((opcode >> 16) & 0xF);
            decoded.rd = uint8_t((opcode >> 12) & 0xF);
            if (decoded.rn == 15 || decoded.rd == 15) return false;
            const int offset = int(opcode & 0xFFF);
            decoded.offset = int16_t((opcode & 0x00800000) ? offset : -offset);
            decoded.kind = (opcode & 0x00100000) ? LdrImm : StrImm;
            out = decoded;
            return true;
        }

        // Register operand data-processing instructions with no shift.
        if ((opcode & 0x0E000010) != 0) return false;
        const unsigned operation = (opcode >> 21) & 0xF;
        const bool setFlags = (opcode & 0x00100000) != 0;
        decoded.rn = uint8_t((opcode >> 16) & 0xF);
        decoded.rd = uint8_t((opcode >> 12) & 0xF);
        decoded.rm = uint8_t(opcode & 0xF);
        if (decoded.rd == 15 || decoded.rn == 15 || decoded.rm == 15) return false;

        switch (operation) {
        case 13: // MOV, flags must not be changed by this first subset.
            if (setFlags) return false;
            decoded.kind = MovReg;
            break;
        case 4: // ADD
            if (setFlags) return false;
            decoded.kind = AddReg;
            break;
        case 2: // SUB
            if (setFlags) return false;
            decoded.kind = SubReg;
            break;
        case 10: // CMP always updates flags.
            if (!setFlags) return false;
            decoded.kind = CmpReg;
            break;
        default:
            return false;
        }
        out = decoded;
        return true;
    }
};
