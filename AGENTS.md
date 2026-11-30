# Working notes for this checkout

## 上下文控制（高优先级，覆盖内置并行预读策略）

- 窄搜精读，禁止地毯式预读：定位代码必须先用 rg -l / rg -n 锁定具体文件与行号，再只读直接调用链或待改文件；禁止猜测性批量并行 read_file（单轮并行读不确定文件 ≤ 3 个）。
- 大文件分段读：超过 200 行的文件禁止不传 StartLine/EndLine 整文件读取，先 rg -n 定位行号再按需读目标区间（≤ 200 行/次）。
- 命令输出限流：用 run_command 跑 rg / find / git diff / ls 默认带 | head -n 60 或 -l，避免撞 10KB 截断或触发后台日志二次读取。

## Check the upstream optimisation log first

`liujiny/Salvia` documents every CV1000 optimisation it tried in
`docs/optimization/` (162 files, one per experiment, each with measurements and
rejected alternatives). Before designing a fix for a CV1000 performance or
correctness problem here, search that directory:

```
https://api.github.com/repos/liujiny/Salvia/contents/docs/optimization
```

Its conclusions that already apply to this port:

* the dispatcher costs ~1,080 host cycles per block, ~250 of which are generated
  code - block linking is the lever that matters;
* `nInterleave` 240 -> 60 removes 75% of slice transitions and short-budget
  fallbacks (Cave hardware has no per-scanline interrupt);
* the interpreter fallback family is `0x60xx`, addressed upstream by a direct
  decode fast path rather than by widening the recompiler.

## Console conventions

* `retroarch-salamander.cfg` is in `USRDIR` and is rewritten by the frontend on
  exit: pin it after the quit, before the mount.
* webMAN launch needs `/mount.ps3/dev_hdd0/game/SSNE10001/` with a trailing
  slash, and may need several attempts.
* JIT tables (`Sh3DrcPreallocate()`) and VRAM must be allocated before the driver
  takes its big buffers, or the recompiler silently degrades to the interpreter.
* Keep enough free user RAM after `BurnDrvInit` for PSGL/RSX init: oversized
  static arenas/caches (e.g. `sh3_drc_text_arena`, `g_rom_blocks`/`g_ram_blocks`,
  `-DCV1K_CACHE_SETS=1024`) leaving only ~3 MiB free will starve PSGL/RSX and
  exit to XMB.
* When using the 960 KiB `CV1K_FLASH_RSX_CACHE` DMA path, disable
  `CV1K_FLASH_ASYNC_AHEAD` and keep `video_vsync = "false"` (`WAIT_FOR_VSYNC`
  shares and blocks the RSX FIFO).

## Release build and deploy

`docs/ps3_release_and_deploy.md` is the authoritative recipe: release
configuration, exact compile/link commands, atomic FTP deploy, benchmark command,
the pitfalls that cost real time (allocation order, launcher config path, webMAN
trailing slash, stale app instances, unusable fine-grained mftb spans) and the list
of optimisation directions already excluded with their evidence. Read it before
changing the build flags or re-running an experiment.

## Rolling handover and weekly quota checkpoints

User authorized automatic handover before the weekly limit is exhausted.
Maintain `reports/cv1000_latest_handover.md` as the single rolling context:
update after important results, deployment changes, abnormal/external waits,
before ending work, and about every 10 minutes during long-running work.
This does not reinstate per-edit reports, which the user canceled.
Record verified artifacts/hashes, current console/process state, failed attempts,
remaining work and exact restart commands. Do not turn partial results into success.

`codex-cv1000-weekly-checkpoint.timer` checks cached local quota events every
minute and freezes the existing handover at 85%, 90% and 95% weekly usage.
Inspect `reports/handover/weekly_limit_status.json` for event time and health.
Quota events can lag; keep the rolling context current regardless of thresholds.
The timer cannot synthesize new reasoning or infer unrecorded progress.
When continuing in a new thread, update `session_file` in
`reports/handover/weekly_limit_monitor_config.json` to that thread's session.
The checkpoint script must stay read-only toward the console and external services.
