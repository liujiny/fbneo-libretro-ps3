---
name: ps3-epic12-spu-tuning
description: >-
  Use when profiling or optimizing PS3 CV1000 epic12 SPU rendering, p6 wait
  spikes, frame_time_max_ms, or editing epic12_spu_probe.c and
  epic12_spu_batch_ppu.h.
---

# PS3 EPIC12 SPU & Build Tuning Guide

## 1. SPU Build & Host Verification Rules

1. **Recompile both ELF and embedded header**: After editing
   `src/burn/devices/spu/epic12_spu_probe.c`, compile `epic12_spu.elf` via
   `cellsdk-4.75-wine:bookworm` (`spu-lv2-gcc.exe`) and regenerate
   `epic12_spu_image.h` before rebuilding `epic12.o`.
2. **Host unit tests first**: Run
   `python3 tools/test_epic12_spu_pipeline.py && python3 tools/test_epic12_spu_tile_prefetch.py`
   after every `epic12_spu_probe.c` edit.
3. **`mfc_list_element_t` ABI guard**: Host C++ tests define `mfc_list_element_t`
   as 12 bytes (three `unsigned`), whereas Cell SPU uses 8 bytes. Gate packed
   32/64-bit list writes with `#ifdef __SPU__`.
4. **`REUSE_OBJS=1` stale-macro trap**: `build_ps3_mmpork.py` checks file mtimes
   only (not `CFLAGS`), and objects live directly at
   `build-cellsdk-mmpork/<unit>.o` (not `objs/`). Remove the affected `.o`
   manually whenever changing compiler defines.

## 2. Proven `p6` / SPU Optimizations

- **PPU-SPU double buffering** (`e12_jobs_buf[2]` in `epic12_spu_batch_ppu.h`):
  on full-batch flushes (`reason == 3`), wait only for the previous in-flight
  batch, kick the new one asynchronously, and immediately flip buffers so PPU
  `prep` overlaps SPU execution.
- **SPU microcode** (`epic12_spu_probe.c`):
  - Async `mfc_putl` (`put_pending[2]`) in `execute_pipelined_range` when
    `next_ready == 2`.
  - Outer-branch `pixels_plain()` for unblended/untinted sprites (`tr=tg=tb=31`),
    hoisted first/last quadword edge masks, `set_luts()` key cache, hoisted
    `FLIPY` in `prepare_slot()`, and once-per-epoch `cached_rows_valid` check.
- **Driver interleave**: Keep `nInterleave = 60` for `mmpork` (lowering to `20`
  degrades Boss frame pacing).

## 3. Excluded Directions (Do Not Repeat)

- **Inner-loop branches in `pixels()`**: SPU has no branch predictor; keep mode
  dispatch outside `pixels()`.
- **Per-hazard batch splitting (`hazard_splits`)**: Splitting batches on every
  staging RAW hazard explodes batch count (`41k -> 394k`) and regresses FPS.
- **Greedy sub-range `e12_tile_admit` scanning in `execute_batch()`**: Repeated
  scans on non-tileable batches add ~5% SPU overhead.
- **1D Y-only multi-SPU overlap checks**: Texture atlases share `y=0..239` with
  the framebuffer at distinct X; always check 2D X-byte + Y intersection.
- **Branchless conversion of sparse-zero SH3 loops (`block_0c061c70`)**:
  Unconditional reads/writes on zero pixels pollute cache and slow heavy frames.
