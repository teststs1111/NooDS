#include "../src/core/arm/arm32_jit.h"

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

    emitter.clear();
    assert(emitter.sizeWords() == 0);
    return 0;
}
