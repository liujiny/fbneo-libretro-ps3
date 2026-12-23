---
name: ps3-pgm-kov2-perf
description: >-
  Optimize, benchmark, and deploy FBNeo PGM/KOV2 (and PSL1GHT RetroArch cores)
  on PS3 hardware via Docker ps3dev-gcc13:rsxfix, FTP, and webMAN MOD. Use when
  tuning PS3 PGM Mask/Color RSX VRAM caches, ARM7/68K/ICS2115 hot paths,
  running automated multi-minute frame-window benchmarks, or packaging clean
  PSL1GHT .self/.pkg releases.
---

# PS3 FBNeo PGM / KOV2 Optimization & Deployment Playbook

## 1. Build & Package (PSL1GHT via Docker)
- **Container**: `ps3dev-gcc13:rsxfix` mounting `/home/humor/src/fbneo-libretro-ps3:/fbneo` and `/home/humor/src/retroarch-ps3-unified:/ra`.
- **Incremental core rebuild** (always `rm -f` affected `.o` files, and rebuild all `src/burn/drv/pgm/*.o` whenever `pgm.h` changes):
  ```bash
  cd /fbneo/src/burner/libretro
  OBJS="$(ls ../../burn/drv/pgm/*.cpp | sed 's/\.cpp$/.o/') ../../burn/snd/ics2115.o ../../cpu/arm7_intf.o"
  rm -f $OBJS
  make platform=psl1ght PS3_MEMORY_DIAGNOSTIC=0 PS3_MEMORY_POOL_SIZE_MB=8 PS3_NATIVE_MEMORY=1 -j$(nproc) $OBJS
  /opt/ps3dev-gcc13/ppu/bin/ppu-ar r fbneo_libretro_psl1ght.a $OBJS
  ```
- **Link `.self` & `.pkg`**:
  - Copy `fbneo_libretro_psl1ght.a` to `/ra/libretro_psl1ght.a` and remove stale `/ra/retroarch_psl1ght.elf` / `.self`.
  - **Autotest build** (reads `/dev_hdd0/tmp/fbneo_launch_game.txt`): add `LDFLAGS="-D__PSL1GHT__ -D__PS3__ -mcpu=cell -Wl,--wrap=main -Wl,--wrap=exit -Wl,--wrap=retroarch_fail /ra/build/ps3_wrap_main.o"`.
  - **Clean release + `.pkg`**: `make -f Makefile.psl1ght -j$(nproc) pkg`.

## 2. PS3 Automated Benchmark Loop (`192.168.2.231`)
- **Launch reliably**:
  1. Ensure XMB via `http://192.168.2.231/cpursx.ps3` (`(XMB)`); if in-game, call `/xmb.ps3$exit` and poll until `(XMB)`.
  2. Upload `.self` to `/dev_hdd0/game/SSNE10001/USRDIR/cores/fbneo_libretro_psl1ght.self` and `/dev_hdd0/tmp/fbneo_launch_game.txt` (e.g. `/dev_hdd0/ROMS/kov2.zip\n`).
  3. Call `/mount.ps3/dev_hdd0/game/SSNE10001/` (trailing slash required), `sleep(4)`, then `/play.ps3`. Verify `"SSNE10001" in /cpursx.ps3` after ~15s (retry `/play.ps3` if needed).
- **Avoid HDD I/O spikes in frame timing**:
  - Never `open/write/close` `/dev_hdd0/tmp/*.txt` every 30 frames inside the timed window—PS3 HDD writes take 15–30 ms and trigger false VSync drops. Buffer in RAM (`4 KiB`) and flush every 300 frames, resetting `s_t0 = pgm_tb_us()` *after* the flush.
  - Always include `"memory"` clobber in `mftb` inline asm (`__asm__ __volatile__("mftb %0" : "=r"(tb) :: "memory")`) so GCC `-O3` cannot hoist timers out of loops.

## 3. PGM / KOV2 Optimization Levers
- **Memory budget (~58 MiB peak guard)**:
  - Keep `PGMSPRMaskPageCache` at `4 MiB` and `PGMSPRColPageCache` at `8 MiB` (`16 MiB` Color cache pushes peak tracked allocations to ~58.4 MiB and causes `PGMMainMem` `8.7 MiB` allocation failure).
  - Use **2 KiB 2-way set-associative** pages (`PAGE_SHIFT = 11`: Mask `1024` sets × 2 ways, Color `2048` sets × 2 ways) to eliminate 4 MiB direct-mapped thrashing and halve per-miss copy size.
  - Copy uncached RSX VRAM pages using an 8x `UINT64` unrolled loop in `pgm_ps3_copy_vram_page()`.
- **ARM7 memory**: Use a 2-level page table (`L1_COUNT=2048` static in `.bss`, on-demand `2 KiB` L2 tables) + 1-entry TLB instead of a flat `12 MiB` allocation.
- **PGM draw**: Cache active 2 KiB Mask/Color page pointers across 8-pixel blocks (`PGM_FAST_MASK_BYTE`, `pgm_ps3_color_page_ptr`), fast-path unclipped 8-pixel blocks inside the clipped sprite loop, use 64-bit SWAR in `copy_sprite_priority()`, and 4-pixel `UINT64` stores for RGB565 `pgmDraw()`.
- **ICS2115 & interleave**: Skip idle voices, inline `get_sample_linear`, replace `/ m_chip_volume` with 64-bit reciprocal multiply, render half-rate (`nBurnSoundRate >> 1`) on `__PSL1GHT__`, and keep `nInterleave = 65` (avoids both `131` overhead and `32` 68K spin-wait penalty).

## 4. Clean Release & Shutdown
- Remove all `/dev_hdd0/tmp/kov2-perf.txt` / `fbneo_launch_game.txt` probes and `PS3_MEMORY_DIAGNOSTIC=1`, rebuild `retroarch_psl1ght.self` / `.pkg`, deploy clean `.self`, delete `/dev_hdd0/tmp/` test files, and shut down via `/shutdown.ps3`.
