---
name: ps3-cv1k-rsx-flash-cache
description: >-
  Use when enabling, porting, or debugging the 960 KiB RSX Flash DMA cache
  (cv1k_flash_rsx_cache.h) on PS3 CV1000 builds such as ibara, mmpork, or ddpdfk.
---

# PS3 CV1000 RSX Flash DMA Cache Porting & Verification

Use this checklist when enabling `CV1K_FLASH_RSX_CACHE` on a CV1000 title to avoid
Flash IO spikes and PSGL/RSX init starvation.

## 1. Required Build Flags

Enable the 960 KiB `cellGcmMapMainMemory` DMA window path (do **not** use the
legacy synchronous `glFinish` 256 KiB / `262144` window):

- `-DCV1K_FLASH_RSX_CACHE=1`
- `-DCV1K_FLASH_RSX_WINDOW=1`
- `-DCV1K_FLASH_RSX_WINDOW_BYTES=983040`

**Disable / omit**:
- `-DCV1K_FLASH_ASYNC_AHEAD` (conflicts with the RSX DMA mirror path)

## 2. Memory Budget Check (Prevent XMB Exit / Black Screen)

Before deploying a new build with `CV1K_FLASH_RSX_CACHE=1`:
1. Check ELF size and large static buffers (`sh3_drc_text_arena`,
   `g_rom_blocks`/`g_ram_blocks`, `-DCV1K_CACHE_SETS`).
2. Ensure enough free user RAM remains after `BurnDrvInit` VRAM allocation so
   PSGL/RSX initialization is not starved (e.g. ~2.94 MiB free on `ibara`
   caused black screen / XMB return).

## 3. Runtime Config & Verification

1. **VSync**: Keep `video_vsync = "false"` in RetroArch config. Enabling
   `video_vsync = "true"` causes PSGL `WAIT_FOR_VSYNC` to block the 960 KiB
   Flash DMA in the same RSX FIFO (raising `p5(flash)` from `0.004 ms` to
   `8–13.9 ms`).
2. **Verify**: Check Flash IO metrics (`phase5_us` / `p5(flash)`) and confirm
   no startup XMB exit occurs.
