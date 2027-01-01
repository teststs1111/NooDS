#include "arm32_jit.h"

#include <limits>

Arm32JitEmitter::Arm32JitEmitter(size_t reserveWords) {
    code.reserve(reserveWords);
}

void Arm32JitEmitter::clear() {
    code.clear();
}

bool Arm32JitEmitter::emit(uint32_t instruction) {
    code.push_back(instruction);
    return true;
}

bool Arm32JitEmitter::movImm(unsigned rd, uint32_t value, Condition cond) {
    if (!validReg(rd) || cond == 0xF) return false;

    const uint32_t low = value & 0xFFFF;
    const uint32_t high = value >> 16;
    // MOVW: cond 0011 0000 imm4 Rd imm12
    emit((uint32_t(cond) << 28) | 0x03000000 |
         ((low & 0xF000) << 4) | (rd << 12) | (low & 0x0FFF));

    if (high) {
        // MOVT: cond 0011 0100 imm4 Rd imm12
        emit((uint32_t(cond) << 28) | 0x03400000 |
             ((high & 0xF000) << 4) | (rd << 12) | (high & 0x0FFF));
    }
    return true;
}

bool Arm32JitEmitter::movReg(unsigned rd, unsigned rm, Condition cond) {
    if (!validReg(rd) || !validReg(rm) || cond == 0xF) return false;
    return emit((uint32_t(cond) << 28) | 0x01A00000 | (rd << 12) | rm);
}

bool Arm32JitEmitter::addReg(unsigned rd, unsigned rn, unsigned rm, Condition cond) {
    if (!validReg(rd) || !validReg(rn) || !validReg(rm) || cond == 0xF) return false;
    return emit((uint32_t(cond) << 28) | 0x00800000 |
                (rn << 16) | (rd << 12) | rm);
}

bool Arm32JitEmitter::subReg(unsigned rd, unsigned rn, unsigned rm, Condition cond) {
    if (!validReg(rd) || !validReg(rn) || !validReg(rm) || cond == 0xF) return false;
    return emit((uint32_t(cond) << 28) | 0x00400000 |
                (rn << 16) | (rd << 12) | rm);
}

bool Arm32JitEmitter::cmpReg(unsigned rn, unsigned rm, Condition cond) {
    if (!validReg(rn) || !validReg(rm) || cond == 0xF) return false;
    return emit((uint32_t(cond) << 28) | 0x01500000 | (rn << 16) | rm);
}

bool Arm32JitEmitter::ldrImm(unsigned rd, unsigned rn, int offset, Condition cond) {
    if (!validReg(rd) || !validReg(rn) || cond == 0xF || offset < -4095 || offset > 4095) return false;
    const uint32_t up = offset >= 0 ? 0x00800000 : 0;
    const uint32_t imm = uint32_t(offset >= 0 ? offset : -offset);
    return emit((uint32_t(cond) << 28) | 0x05100000 | up | (rn << 16) | (rd << 12) | imm);
}

bool Arm32JitEmitter::strImm(unsigned rd, unsigned rn, int offset, Condition cond) {
    if (!validReg(rd) || !validReg(rn) || cond == 0xF || offset < -4095 || offset > 4095) return false;
    const uint32_t up = offset >= 0 ? 0x00800000 : 0;
    const uint32_t imm = uint32_t(offset >= 0 ? offset : -offset);
    return emit((uint32_t(cond) << 28) | 0x05000000 | up | (rn << 16) | (rd << 12) | imm);
}

bool Arm32JitEmitter::bx(unsigned rm, Condition cond) {
    if (!validReg(rm) || cond == 0xF) return false;
    return emit((uint32_t(cond) << 28) | 0x012FFF10 | rm);
}

bool Arm32JitEmitter::patchBranch(uint32_t at, uint32_t target, Condition cond, bool link) {
    if (at >= code.size() || cond == 0xF) return false;

    // A32 branch displacement is relative to the address of the current
    // instruction plus 8 bytes and is encoded as a signed word offset.
    const int64_t delta = int64_t(target) - (int64_t(at) + 2);
    if ((delta < -0x800000 || delta > 0x7FFFFF)) return false;

    code[at] = (uint32_t(cond) << 28) | (link ? 0x0B000000 : 0x0A000000) |
               (uint32_t(delta) & 0x00FFFFFF);
    return true;
}

bool Arm32JitEmitter::branch(Label &label, Condition cond, bool link) {
    if (cond == 0xF) return false;
    const uint32_t at = uint32_t(code.size());
    emit((uint32_t(cond) << 28) | (link ? 0x0B000000 : 0x0A000000));
    if (label.bound) {
        if (patchBranch(at, label.word, cond, link)) return true;
        code.pop_back();
        return false;
    }
    label.fixups.push_back(Fixup(at, cond, link));
    return true;
}

bool Arm32JitEmitter::bind(Label &label) {
    if (label.bound) return false;
    label.word = uint32_t(code.size());
    label.bound = true;
    for (size_t i = 0; i < label.fixups.size(); i++) {
        if (!patchBranch(label.fixups[i].word, label.word, label.fixups[i].condition, label.fixups[i].link)) return false;
    }
    label.fixups.clear();
    return true;
}
