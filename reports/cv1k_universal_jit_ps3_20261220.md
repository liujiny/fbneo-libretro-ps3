# PS3 CV1000 Universal SH-3 JIT Real-Hardware Benchmark & Verification Report (2026-12-20)

## 1. Summary

Implemented a **zero-AOT, universal CV1000 SH-3 dynamic recompiler (JIT)** for PS3 (`Title ID: CAVE00099`, 32 CV1000 drivers in a single **9.2 MB** PKG) combining:

1. **512 MiB Sparse Fastmem + `ACT_PATCH`** (`src/cpu/sh4/sh3_drc_fastmem_ps3.h`): `1M + SPU_ALLOW` LV2 virtual window (`0x40000000`) with hardware-mirrored 8 MiB RAM (`0x4C000000` / `0x4C800000`) and 4 MiB ROM (`0x40000000`), background page-fault monitor patching unmapped MMIO sites in-place (`b cold_pc` + I-cache sync) on first touch, 131,072-entry site table with 75% load soft-cap and compile-time overflow pre-patch fail-safe (**0 MISS** across all runs).
2. **256 KiB 64B Write Stamps** (`SALVIA_CV1K_STAMP_PROBE=2`): fits inside PPE 512 KiB L2 cache, achieving **98.5%–99.5%** clean-line skip rate.
3. **Static Block Linking + Sector-Epoch Unlinking** (`src/cpu/sh4/sh3_drc_block_link.h`): 1.5 MiB `.text` stub arena (~20,000 stubs), 32,768-entry site table, `last_block_entry` chain-exit tracking, and per-sector surgical unlinking on 8 MiB arena wrap.
4. **Shared Indirect-Jump Inline Dispatch Cache (`DYN_IC`)**: 8,192 × 16 B (`128 KiB`) direct-mapped table + single 128 B (1 I-cache line) `.text` trampoline handling `RTS`, `JSR @Rn`, `JMP @Rn`, `BSRF`, `BRAF` without returning to the C++ dispatcher (cutting average dispatcher exits from 7,491/frame to 2,148/frame).
5. **5th-SPU YMZ770 Audio + 4-SPU 128 B Doorbell Blitter**: reduces combined PPU audio + blit overhead to **~0.71 ms/frame** (`p1_snd = 0.004 ms`).
6. **Cell PPU 64-bit (`MSR.SF=1`) Correctness Fix** (`src/cpu/sh4/sh3_drc_ppc.h`): replaced 64-bit `and.` (`Rc=1`) with `and` + strictly 32-bit `cmpwi` in `TST Rm, Rn` (`0x2008`) and `CMP/STR Rm, Rn` (`0x200c`), plus added `"r0", "xer"` clobbers to `sh3_ppc_call`/`sh3_ppc_enter`. Verified with `tools/test_sh3_drc_ppc64_audit.py` (**74 ALU/shift/mul/div/cmp opcodes, 19 Fastmem cases, 13 control-flow cases: 0 failures**), resolving the Stage 3 Boss / large enemy AI early-retreat anomaly in *Muchi Muchi Pork!*.

---

## 2. Real-Hardware Benchmark Results (`mmpork.zip` on PS3 `192.168.2.185`)

All runs use identical 5th-SPU audio (`spu5_ready=1`) and 4-SPU 128 B doorbell blitter, logged via `src/burn/drv/cave/cv1k_fps_stats.h` (120-frame rolling windows, 79.80 MHz Cell Timebase).

| Metric | AOT Reference (`CAVE00002`, `aot=1`) | JIT v1 (FM+Stamp+Link) | JIT v2 (+`DYN_IC`, 1 MiB stub) | **JIT v2-fix (`TST/CMPSTR` + 1.5 MiB stub)** |
| :--- | :---: | :---: | :---: | :---: |
| **Log File** | `cv1k_fps_mmpork_aot_spu5_bell.log` | `cv1k_fps_mmpork_cv1k_jit_fm_stp_lnk.log` | `cv1k_fps_mmpork_cv1k_jit_fm_stp_lnk_dic.log` | `cv1k_fps_mmpork_cv1k_jit_fm_stp_lnk_dic_tstfix.log` |
| **Total / Steady Frames** | `22,789` / `22,729` (~6.3 min) | `30,615` / `30,555` (~8.5 min) | `41,569` / `41,509` (~11.5 min) | **`50,242` / `50,182` (~14.0 min)** |
| **Overall `wall_fps`** | `58.93 FPS` | `58.32 FPS` | `59.79 FPS` | **`59.87 FPS`** |
| **Overall `emu_fps`** | `102.16 FPS` | `86.75 FPS` | `124.73 FPS` | **`124.66 FPS` (+22.0% vs AOT)** |
| **Steady `emu_fps` Mean (`f >= 480`)** | `107.67 FPS` | `95.88 FPS` | `136.57 FPS` | **`135.21 FPS`** |
| **Steady Lock Rate (`>=59` / `>=55` / `<50`)** | `97.3%` / `100.0%` / `0` | `80.1%` / `90.0%` / `14` | `95.9%` / `99.7%` / `1` | **`97.3%` (404/415) / `100.0%` / `0`** |
| **Frame Time (ms): avg / P50 / P95 / P99** | `9.79` / `9.6` / `15.1` / `20.7` | `11.53` / `11.1` / `18.8` / `31.2` | `8.02` / `7.4` / `14.4` / `20.7` | **`8.02` / `7.5` / `15.0` / `19.2`** |
| **`p0_cpu` / `p1_snd` / `p2_blit` (ms)** | `9.31` / `0.004` / `0.47` | `11.21` / `0.003` / `0.31` | `7.22` / `0.004` / `0.79` | **`7.31` / `0.004` / `0.71`** |
| **Heaviest Window (`wall` / `emu` / `p0`)** | `57.14` / `61.64` / `15.86 ms` | `38.84` / `40.31` / `24.54 ms` | `49.47` / `54.81` / `8.06 ms` | **`59.44` / `63.43` / `15.48 ms`** |
| **Fastmem Faults / Patches / MISS** | N/A | `154` / `154` / `0` | `152` / `152` / `0` | **`154` / `154` / `0`** |
| **Links (`created/unlinked`) & `DYN_IC`** | N/A | `12,067 / 0` (no `DYN_IC`) | `18,849 / 12,871`, `dic=1,062,715` | **`15,072 / 198`, `dic=1,257,746`** |
| **Dispatcher Exits / Frame (avg / max)** | N/A | `7,491` / `19,501` | `2,190` / `16,546` | **`2,148` / `17,511`** |
| **PKG Size & Game Coverage** | `31.9 MB` (1 game) | `9.2 MB` (32 games) | `9.2 MB` (32 games) | **`9.2 MB` (all 32 CV1000 drivers)** |

### Notes
- In the 50,242-frame `JIT v2-fix` run, the 1.5 MiB stub arena had **zero full resets**; the sole `unlinked` event (`0 -> 198` at `f=47190`, ~13.1 min) was a clean per-sector surgical unlink when the 8 MiB `.text` arena wrapped for the first time.
- Enemy and Stage 3 Boss behavior in *Muchi Muchi Pork!* matched the AOT reference across the entire 14-minute playthrough.
