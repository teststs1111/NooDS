/*
    Vita executable memory for the NooDS ARM32 JIT.

    Uses the documented Vita VM-domain API rather than kubridge/kernel-only
    memory allocation. Generated code is not executed by the emulator yet.
*/
#pragma once

#ifdef __VITA__

#include <cstddef>
#include <psp2/kernel/sysmem.h>
#include "arm32_jit.h"

class Arm32JitMemory {
public:
    Arm32JitMemory();
    ~Arm32JitMemory();

    Arm32JitMemory(const Arm32JitMemory &) = delete;
    Arm32JitMemory &operator=(const Arm32JitMemory &) = delete;

    bool allocate(size_t requestedBytes);
    void release();

    uint32_t *data() { return static_cast<uint32_t *>(base); }
    const uint32_t *data() const { return static_cast<const uint32_t *>(base); }
    size_t capacity() const { return allocatedBytes; }
    bool isReady() const { return block >= 0 && base != nullptr; }

    // Publish freshly written instructions to the Vita instruction side.
    bool publish(size_t offsetBytes, size_t lengthBytes);
    bool writeBlock(const Arm32JitEmitter &emitter, size_t offsetBytes);
    // Execute a tiny generated A32 function to validate executable memory and cache sync.
    bool selfTest();
    void *entry(size_t offsetBytes) const;

private:
    SceUID block;
    void *base;
    size_t allocatedBytes;

    static unsigned domainUsers;
    static bool domainOpen;
};

#endif
