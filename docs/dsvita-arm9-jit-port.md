# DSVita ARM9 JIT port plan

This document records the implementation constraints for bringing the useful parts of
[DSVita](https://github.com/Grarak/DSVita) into the Vita build of NooDS.

## Current NooDS execution model

- `Interpreter::runOpcode()` fetches one ARM or Thumb opcode, advances the pipeline,
  and dispatches through the ARM/Thumb member-function tables.
- `runCoreNds()` advances ARM9 and ARM7 independently in single-opcode steps. It
  updates `globalCycles` to the earlier CPU cycle after each step, then runs scheduled
  events when their due cycle is reached.
- The interpreter state is not a flat register array: `registers[]` points into
  user/FIQ/SVC/ABT/IRQ/UND banked register storage. CPSR mode changes can change
  those pointers.
- The pipeline and PC convention are coupled: the visible PC is ahead of the
  currently executing instruction, and branches/exceptions refill the pipeline.
- Memory reads/writes may have side effects (I/O, DMA, VRAM, cartridge, timers).
  Executable code can also be modified by guest writes.

## What to take from DSVita

The high-value feature is its ARM9 ARM32 JIT architecture, not isolated NEON
optimizations. Useful design elements to port are:

1. Hot-block detection and compilation, with interpreter fallback for cold code.
2. ARM32 native code emission for the Vita Cortex-A9.
3. Direct linking between compiled blocks where safe.
4. A fast-memory path for ordinary RAM, with helper fallbacks for special regions.
5. Explicit code-cache invalidation when executable memory changes.

DSVita's implementation is Rust, so port the design and lowering rules rather than
copying its source files verbatim. Its development notes are especially useful for
the invariants around cycle accounting, branch linking, register allocation, and
memory invalidation.

## Critical NooDS-specific constraint: scheduler parity

Do not initially execute an arbitrary multi-instruction JIT block from
`runCoreNds()`. NooDS currently gives ARM7 opportunities between ARM9
instructions according to their cycle counters. A long ARM9 block could run past
an ARM7 due cycle or a scheduled hardware event.

The first JIT integration must therefore preserve the existing observation points.
A compiled block must be able to stop at a safe boundary and return the exact
accumulated guest cycle cost so the existing scheduler can run ARM7 and due events.
Only after deterministic comparisons prove parity should the scheduler be changed
to a larger DSVita-style execution quantum.

## Staged implementation

### Stage 0 — invariants and baseline (complete as source inspection)

- Keep ARM7 interpreted.
- Keep the existing scheduler and interpreter as the correctness reference.
- Preserve pipeline, banked registers, CPSR/SPSR, exceptions, interrupts, and
  memory-mapped side effects.
- Record a repeatable real-device baseline: same ROM, same scene, same Vita clock
  settings, same emulator settings. Compare game progress as well as displayed FPS.

### Stage 1 — isolated ARM32 code emitter

- Add a Vita-only ARM32 emitter and executable code-cache allocation layer.
- Start with a small, testable instruction subset and a strict unsupported-opcode
  fallback; do not emit partially understood instruction semantics.
- Keep generated blocks independent of NooDS state until the emitter's encodings
  and branch targets can be validated.
- Ensure instruction-cache coherency after writing generated code.

### Stage 2 — ARM9 hot-block cache

- Add ARM9-only block hotness tracking keyed by executable guest address and ARM/Thumb
  state.
- Compile only after a threshold; interpret cold blocks.
- End blocks at control-flow changes, state changes, unsupported operations, and
  scheduler observation boundaries.
- On any unsupported instruction, hand back to the interpreter with an exact PC,
  CPSR, pipeline, and cycle state.

### Stage 3 — safe fast-memory lowering

- Use direct host loads/stores only for memory regions proven to be ordinary RAM.
- Route I/O and all side-effectful or uncertain accesses through existing
  `Memory::read/write` helpers.
- Invalidate or protect cached blocks when guest code is written or memory maps
  change. Include overlays and remapped ITCM/DTCM in the invalidation design.

### Stage 4 — linking and broader coverage

- Add direct block linking only after single-block correctness is established.
- Expand ARM and Thumb instruction coverage incrementally.
- Keep ARM7 interpreted until ARM9 is stable and measurable.
- Consider scheduler-quantum changes only after deterministic trace comparisons.

## Acceptance gates

A stage is not considered complete merely because the VPK builds.

1. Vita build succeeds.
2. Existing interpreter-only behavior remains selectable as a fallback.
3. No boot regression on the known test ROM.
4. No divergence in PC, CPSR, general registers, memory writes, or cycle/event
   ordering across a deterministic test window.
5. Real Vita A/B test shows a repeatable improvement in game progress or frame
   pacing, not just a changed FPS counter.

## Explicitly deferred

- ARM7 JIT.
- GXFIFO/NEON assembly changes.
- Broad scheduler redesign.
- Direct memory access to I/O or any region with read/write side effects.
- Claims of performance improvement before a real-device A/B test.
