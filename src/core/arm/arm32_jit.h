/*
    ARMv7-A (A32) instruction emitter for the NooDS Vita JIT.

    This is deliberately only an encoding layer. It does not allocate executable
    memory or execute generated code; those steps remain disabled until cache
    coherency and Vita memory permissions are validated.
*/
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

class Arm32JitEmitter {
public:
    enum Condition : uint32_t {
        EQ = 0x0, NE = 0x1, CS = 0x2, CC = 0x3,
        MI = 0x4, PL = 0x5, VS = 0x6, VC = 0x7,
        HI = 0x8, LS = 0x9, GE = 0xA, LT = 0xB,
        GT = 0xC, LE = 0xD, AL = 0xE
    };

    struct Fixup {
        uint32_t word;
        Condition condition;
        bool link;
        Fixup(uint32_t w, Condition c, bool l): word(w), condition(c), link(l) {}
    };
    struct Label {
        uint32_t word;
        bool bound;
        std::vector<Fixup> fixups;
        Label(): word(0), bound(false), fixups() {}
    };

    explicit Arm32JitEmitter(size_t reserveWords = 64);

    void clear();
    const uint32_t *data() const { return code.data(); }
    size_t sizeWords() const { return code.size(); }
    size_t sizeBytes() const { return code.size() * sizeof(uint32_t); }

    // ARMv7 MOVW/MOVT immediate construction.
    bool movImm(unsigned rd, uint32_t value, Condition cond = AL);
    bool movReg(unsigned rd, unsigned rm, Condition cond = AL);
    bool addReg(unsigned rd, unsigned rn, unsigned rm, Condition cond = AL);
    bool subReg(unsigned rd, unsigned rn, unsigned rm, Condition cond = AL);
    bool cmpReg(unsigned rn, unsigned rm, Condition cond = AL);
    // A32 word transfers with an immediate offset and no writeback.
    bool ldrImm(unsigned rd, unsigned rn, int offset, Condition cond = AL);
    bool strImm(unsigned rd, unsigned rn, int offset, Condition cond = AL);
    bool bx(unsigned rm, Condition cond = AL);

    // Branches use the A32 PC+8 convention. Bind labels once before final use.
    bool branch(Label &label, Condition cond = AL, bool link = false);
    bool bind(Label &label);

private:
    std::vector<uint32_t> code;

    bool validReg(unsigned reg) const { return reg < 16; }
    bool emit(uint32_t instruction);
    bool patchBranch(uint32_t at, uint32_t target, Condition cond, bool link);
};
