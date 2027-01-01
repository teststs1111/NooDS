#include "arm32_jit_memory.h"

#ifdef __VITA__

#include <cstring>
#include <limits>

unsigned Arm32JitMemory::domainUsers = 0;
bool Arm32JitMemory::domainOpen = false;

Arm32JitMemory::Arm32JitMemory(): block(-1), base(nullptr), allocatedBytes(0) {}

Arm32JitMemory::~Arm32JitMemory() {
    release();
}

bool Arm32JitMemory::allocate(size_t requestedBytes) {
    if (isReady() || requestedBytes == 0) return false;

    // Vita VM-domain allocations are limited to 16 MiB per block.
    const size_t maxBlockBytes = 16 * 1024 * 1024;
    if (requestedBytes > maxBlockBytes) return false;

    const size_t pageSize = 4096;
    if (requestedBytes > std::numeric_limits<size_t>::max() - (pageSize - 1)) return false;
    const size_t alignedBytes = (requestedBytes + pageSize - 1) & ~(pageSize - 1);
    if (alignedBytes > std::numeric_limits<SceSize>::max()) return false;

    const SceUID newBlock = sceKernelAllocMemBlockForVM("NooDS-ARM9-JIT", static_cast<SceSize>(alignedBytes));
    if (newBlock < 0) return false;

    void *newBase = nullptr;
    if (sceKernelGetMemBlockBase(newBlock, &newBase) < 0 || newBase == nullptr) {
        sceKernelFreeMemBlock(newBlock);
        return false;
    }

    if (!domainOpen) {
        if (sceKernelOpenVMDomain() < 0) {
            sceKernelFreeMemBlock(newBlock);
            return false;
        }
        domainOpen = true;
    }

    block = newBlock;
    base = newBase;
    allocatedBytes = alignedBytes;
    domainUsers++;
    std::memset(base, 0, allocatedBytes);

    if (!publish(0, allocatedBytes)) {
        release();
        return false;
    }
    return true;
}

void Arm32JitMemory::release() {
    if (block < 0) return;

    sceKernelFreeMemBlock(block);
    block = -1;
    base = nullptr;
    allocatedBytes = 0;

    if (domainUsers > 0) domainUsers--;
    if (domainUsers == 0 && domainOpen) {
        sceKernelCloseVMDomain();
        domainOpen = false;
    }
}

bool Arm32JitMemory::writeBlock(const Arm32JitEmitter &emitter, size_t offsetBytes) {
    if (!isReady() || emitter.sizeBytes() == 0 || (offsetBytes & 3) != 0) return false;
    if (offsetBytes > allocatedBytes || emitter.sizeBytes() > allocatedBytes - offsetBytes) return false;
    std::memcpy(static_cast<unsigned char *>(base) + offsetBytes, emitter.data(), emitter.sizeBytes());
    return publish(offsetBytes, emitter.sizeBytes());
}

bool Arm32JitMemory::selfTest() {
    // Use a nontrivial value so both MOVW and MOVT are exercised.
    const uint32_t expected = 0x13579BDF;
    Arm32JitEmitter emitter(2);
    if (!emitter.movImm(0, expected) || !emitter.bx(14)) return false;
    if (!allocate(4096)) return false;
    if (!writeBlock(emitter, 0)) {
        release();
        return false;
    }

    typedef uint32_t (*TestFunction)();
    TestFunction test = reinterpret_cast<TestFunction>(entry(0));
    if (!test) {
        release();
        return false;
    }

    const uint32_t actual = test();
    release();
    return actual == expected;
}

void *Arm32JitMemory::entry(size_t offsetBytes) const {
    if (!isReady() || (offsetBytes & 3) != 0 || offsetBytes >= allocatedBytes) return nullptr;
    return static_cast<unsigned char *>(base) + offsetBytes;
}

bool Arm32JitMemory::publish(size_t offsetBytes, size_t lengthBytes) {
    if (!isReady() || lengthBytes == 0) return false;
    if (offsetBytes > allocatedBytes || lengthBytes > allocatedBytes - offsetBytes) return false;
    return sceKernelSyncVMDomain(block, static_cast<unsigned char *>(base) + offsetBytes,
                                 static_cast<SceSize>(lengthBytes)) >= 0;
}

#endif
