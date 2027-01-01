#include "../src/core/arm/arm32_jit.h"
#include "../src/core/arm/arm32_jit_decode.h"

#include <cassert>
#include <cstdint>

int main() {
    Arm32JitEmitter emitter;
    Arm32JitEmitter::Label target;

    assert(emitter.movImm(2, 0x12345678));
    assert(emitter.data()[0] == 0xE3052678);
    assert(emitter.data()[1] == 0xE3412234);

    assert(emitter.addReg(0, 1, 2));
    assert(emitter.data()[2] == 0xE0810002);
    assert(emitter.ldrImm(4, 5, 12));
    assert(emitter.data()[3] == 0xE595400C);
    assert(emitter.strImm(6, 7, -16));
    assert(emitter.data()[4] == 0xE5076010);

    assert(emitter.branch(target, Arm32JitEmitter::NE));
    assert(emitter.subReg(3, 3, 4));
    assert(emitter.bind(target));
    assert(emitter.data()[5] == 0x1A000000);
    assert(emitter.data()[6] == 0xE0433004);

    assert(!emitter.bind(target));
    assert(!emitter.movReg(16, 0));
    assert(!emitter.ldrImm(0, 1, 4096));
    assert(!emitter.strImm(0, 1, -4096));
    assert(!emitter.bx(0, static_cast<Arm32JitEmitter::Condition>(0xF)));

    Arm32JitDecode::Instruction decoded;
    assert(Arm32JitDecode::decode(0xE1A00001, decoded));
    assert(decoded.kind == Arm32JitDecode::MovReg && decoded.rd == 0 && decoded.rm == 1);
    assert(Arm32JitDecode::decode(0xE0810002, decoded));
    assert(decoded.kind == Arm32JitDecode::AddReg && decoded.rd == 0 && decoded.rn == 1 && decoded.rm == 2);
    assert(Arm32JitDecode::decode(0xE0433004, decoded));
    assert(decoded.kind == Arm32JitDecode::SubReg && decoded.rd == 3 && decoded.rn == 3 && decoded.rm == 4);
    assert(Arm32JitDecode::decode(0xE1510002, decoded));
    assert(decoded.kind == Arm32JitDecode::CmpReg && decoded.rn == 1 && decoded.rm == 2);
    assert(Arm32JitDecode::decode(0xE595400C, decoded));
    assert(decoded.kind == Arm32JitDecode::LdrImm && decoded.offset == 12);
    assert(Arm32JitDecode::decode(0xE5076010, decoded));
    assert(decoded.kind == Arm32JitDecode::StrImm && decoded.offset == -16);
    assert(!Arm32JitDecode::decode(0xE1B00001, decoded)); // MOVS changes flags.
    assert(!Arm32JitDecode::decode(0xEA000000, decoded)); // Branch ends a block.
    assert(!Arm32JitDecode::decode(0xE595F00C, decoded)); // PC destination is unsafe.

    emitter.clear();
    assert(emitter.sizeWords() == 0);
    return 0;
}
