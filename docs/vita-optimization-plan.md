# Vita optimization plan

## Current baseline

- Target: PS Vita (ARM Cortex-A9)
- Vita build uses the upstream interpreter for ARM9 and ARM7.
- The Vita compiler is tuned for Cortex-A9 in `Makefile.vita`.
- A Vita-only GitHub Actions workflow builds `noods.vpk` on pushes to `vita-arm9-jit`.

## Optimization sequence

1. Establish a reproducible Vita build and preserve a known-good VPK.
2. Profile the ARM9 interpreter hot path before changing CPU semantics.
3. Prototype a conservative ARM9 block/JIT dispatcher with interpreter fallback.
4. Keep ARM7 interpreted initially.
5. Invalidate translated blocks when writable memory/code mappings change.
6. Compare correctness and frame pacing using the same ROM, save, and settings.

## Correctness constraints

- Preserve event scheduler boundaries and cycle accounting.
- Preserve ARM/Thumb state transitions, exceptions, interrupts, and pipeline behavior.
- Never execute stale translated code after memory remapping or writes.
- Save states must continue to serialize architectural CPU state, not host pointers.

## Validation

A successful CI build only proves compilation and packaging. Runtime correctness and speed must still be checked on a physical Vita with a legally obtained test ROM.
