# PS3 FBNeo CV1000 port: release build, deploy, test

## Stage63: duplicated budget runs rejected (2026-11-15)

One-region exact-budget fast copies preserve native differential and console endpoints but regress paired mean18.163→18.321ms (+0.870%), CPU15.392→15.618ms. No adoption; retain Stage59. Code growth is not free even with fewer budget tests. See reports/bench/cv1000_stage63_budget_runs_20261115.md and latest restoration receipt.


## Stage62: localized page dispatch rejected (2026-11-15)

Replacing only the hottest region's512-PC compare tree by19 page cases plus a4864-byte relative-label table passes host instruction differential and both console snapshots, but same-round clean A/B worsens18.116→18.409ms (+1.617%), CPU15.382→15.816ms/frame. First256-frame P95/P99 worsen despite lower isolated maximum. Not accepted; retain Stage59. Fewer cases/stack sites did not predict runtime gain. See [Stage62 evidence](../reports/bench/cv1000_stage62_dispatch_gate_20261115.md). Check rolling handover for restoration status.


## Stage60–61: broad region fusion rejected (2026-11-15)

Stage60 double-dispatch fusion regressed 9.824%. Stage61 single-dispatch offset-table
fusion fixes the absolute-label TOC overflow and reduces generated text from5.56MB
to3.50MB, but matched real PS3 A/B still regresses18.119→19.849ms (9.548%).
Host298560-case differential and both historical snapshots pass; performance does not.
Neither candidate is accepted. Stage59 normal core/config fully restored and remote
SHA verified; receipt reports/bench/cv1000_stage61_restored_deployment_20261115.json.
Do not repeat broad fusion merely on code-size/dispatch-count intuition. Exact runtime
regression cause remains unproven. See reports/bench/cv1000_stage61_single_dispatch_20261115.md.


## Stage59: bounded guest-timer fix accepted (2026-11-15)

Supersedes the historical Stage58 audio gate below. PS3 host wait/draw/scan now
preserve pending guest busy/timer; this does not add full-blit CPU burns, host
sleep, or a new calibrated PCB contention model. Stage58 native/static reference
and Stage59 complete audio-command/PCM regression passed. Clean cold10001 frames
retain endpoint336c...,6540267 draws, zero allocation failures. Mean18.099ms,
max30.027ms, wall55.10FPS: no new clean A/B or stable60 claim.

Normal deployed artifact: `build-cellsdk-stage59-preserve-timer-clean-v1-20261115/rel.self`,
97186240bytes, SHA256 `5a1ef613fef88e69eebfb3d954118cf7fc20d66296015bf1f6b887c5c4f81b48`.
Only epic12.o differs from Stage55 clean; production epic12.cpp matches the tested
archived source. Reproduce with
`rtk proxy python3 reports/bench/stage59_clean_build_20261115.py <fresh-out>`;
retain its object provenance and validation manifest. Root generated sources are
older than this artifact; generic root make is not a reproducible release recipe.
Full remote hash and XMB verified; benchmark disabled, normal configuration
restored, manual long-test enabled. Receipt:
`reports/bench/cv1000_stage59_deployment_20261115.json`.
Rollback: Stage55 clean below. Detailed limits, failed probe revisions and evidence:
[Stage59 audio and clean validation](../reports/bench/cv1000_stage59_audio_timing_20261115.md).


## Stage58: guest timer candidate, not production (2026-11-15)

PS3-only host wait/draw/scan no longer clear guest Blitter busy/timer in this
isolated candidate. Cold10001 frames:9462 starts=9462 expirations, active clears
320→0; endpoint336c... and6540267 draws unchanged. However371 frames have changed
CPU scheduling counters: do not claim full state equality. Static/native snapshot
361-frame endpoints5165745b... and284984 draws match; both340 timer expirations.
This is a correctness research candidate, not a performance acceptance or PCB
calibration. Audio command timing regression remains a required gate before
normal deployment; do not copy Salvia's known problematic full-blit cycle burn.
Production source is unchanged and Stage55 normal core/config has been restored,
with full remote SHA and XMB verified. Receipt:
reports/bench/cv1000_stage58_restored_deployment_20261115.json.
See [Stage58 evidence and remaining gates](../reports/bench/cv1000_stage58_guest_timer_20261115.md).


## Stage56–57: rejected entry filter; guest timing audit (2026-11-15)

Stage56's exact 440-entry canonical bitmap passes correctness but the adjacent
clean A/B improves only17.934→17.836ms (0.55%), below its predeclared adoption
threshold. It is not in production; Stage55 remains the normal core.

Stage57 only instruments timer calls:9462 starts,9142 expirations,320 active
remaining timers cleared by epic12_wait_blitterthread across10001 frames.
77 occur in the last1001 frames. All17 execution fields and336c...endpoint
remain identical to Stage55, so this is an observed existing timing boundary,
not a completed accuracy fix. Host completion must not be assumed equivalent
to guest busy expiry. Salvia's full-blit Sh3BurnCycles model is also unvalidated:
its Nov11 follow-up reproduces a745-frame ddpdfk music-command delay.
Do not transplant it or reintroduce78% guest clock as a performance solution.
True timing changes need an independent reference; unchanged old frame hash
alone cannot validate corrected hardware timing.

See [timer audit and Salvia commit review](../reports/bench/cv1000_stage57_timing_audit_20261115.md).
Normal Stage55 has been restored and fully read-back verified; the latest
receipt is reports/bench/cv1000_stage57_restored_deployment_20261115.json.

## Stage55: enlarged negative AOT-entry cache (2026-11-15)

Candidate: `build-cellsdk-stage55-miss-cache-clean-v1-20261115/rel.self`,
97,186,240 bytes, SHA256 `01e575ddadd0d478233d7743cbadd54f5499431ef9c31c56b9d4199f449b245b`.
Only the negative entry cache in sh3_static_resume_at changes from16 to256 slots
(mask15 to255, +960bytes). It caches immutable table absence, not opcode/device data.
Stage54's full census predicts10,945,783 fewer negative lookups in1001 late frames;
this is not a CPU speed percentage. Stage55's10001 diagnostic frames retain all17
execution/cycle counters exactly. Same-round clean A/B late mean18.464→18.059ms,
CPU phase15.779→15.242ms, wall54.02→55.22FPS. Max28.046→30.434ms worsens;
this is an incremental average gain, not stable60 or elimination of HDD stalls.

Build only in a fresh output with
`rtk proxy python3 reports/bench/stage55_build_20261115.py clean <fresh-out>`.
Root generated code is older than Stage49; a generic root rebuild is not this artifact.
Historical snapshot regression: `stage55_validate_snapshots_20261115.py`.
After atomic deployment while XMB is verified, `stage55_finalize_20261115.py`
checks full remote SHA and restores normal config/benchmarkoff/longteston.
Rollback is Stage52 below. Consult the latest handover and deployment receipt
for actual current console state, rather than inferring it from a built file.
See [Stage55 evidence](../reports/bench/cv1000_stage55_miss_cache_20261115.md).

Stage54's first diagnostic PC table filled8192 slots and then performed long
full-table scans. It made the probe itself pathological; the console exited
normally via `/xmb.ps3$exit`. Bound probes and record dropped counts explicitly.
The valid v3 uses65536 PC slots, at most64 probes, and reports zero drops.
Do not use diagnostic frame time as production performance or slow-PC samples
as full dynamic coverage. [Stage54 distribution](../reports/bench/cv1000_stage54_distribution_20261115.md).

## Stage52 incremental candidate: native Blitter polling (2026-11-15)

Latest accepted incremental candidate: `build-cellsdk-stage52-native-poll-clean-v1-20261115/rel.self`,
97,186,240 bytes, SHA256 `c269e8d7f5a965e3cddc1a8a6858c259cc168fa2452dcbe23e7e6fccca98edcf`.
Read the rolling handover for actual console state during further experiments.
Only sh4.o changes from the Stage49-based control; the generated unpack region,
SPU code, caches, clocks and all device timing remain intact.

For ddpdfk, `sh3_static_resume_at()` declines four poll-loop PCs at
0c1d171e..0c1d1724. Native execution still performs every opcode, device read,
cycle charge and timer/IRQ check; there is no busy-loop fast-forward.
10001 diagnostic frames have identical per-frame charged cycles and the final
336c0b00... endpoint. One adjacent clean B/A pair lowers late-frame mean
18.795→18.666ms and CPU phase16.251→16.080ms. Max29.603→29.908ms and the
256-frame subwindow P95 do not improve. This is a small average gain, **not stable60**.

Correct historical snapshot inputs are **start999999/coin999999/action0/load1/log0**,
with90/30 and360/120 frame/warmup pairs. Do not use the harness's default inputs:
those produce a different valid trajectory. `reports/bench/stage52_validate_snapshots_20261115.py`
pins the exact historical inputs; both a1c88... and5165745b... endpoints pass.
The source patch is now in root sh4.cpp, but root generated code is older than
Stage49: do not assume a generic root rebuild reproduces this complete artifact.
Reproduce the isolated candidate in a fresh directory with
`rtk proxy python3 reports/bench/stage52_build_20261115.py clean <fresh-out>`.
Its baseline manifests verify the unchanged objects. Final restoration uses
`reports/bench/stage52_finalize_20261115.py` after an atomic upload with XMB verified;
it checks the entire remote SHA, restores manual config and disables benchmark.
Immediate rollback is Stage49. See
[Stage52 evidence, exact protocols and limits](../reports/bench/cv1000_stage52_native_poll_20261115.md).

Stage53 tested four exact-opcode native decode shortcuts on top ofStage52.
All10001 per-frame cycle totals and endpoints match, but the adjacent clean
post-reboot A/B mean is18.476→18.555ms (CPU15.828→15.916ms): rejected.
Actual Sh3Run_normal code grows501→616 instructions; this is not itself a
proof of cache/spill cost. Keep Stage52. Do not equate retained slow-frame
PC sample coverage with full dynamic opcode coverage. See
[Stage53 rejected decoder and restore evidence](../reports/bench/cv1000_stage53_poll_decode_20261115.md).

## Stage49 manual longtest candidate: unpack stalls (2026-11-15)

Latest user longtest successor: `build-cellsdk-stage49-unpack-clean-v1-20261115/rel.self`,
97,185,944 bytes, SHA256
`81fd6ec4844ae654b71dc231afa26374fdd331a079423c3635f7d49ceb5c9014`.
This is a manual longtest candidate, not a stable60 release. See
[Stage47–49 attribution and verification](../reports/bench/cv1000_stage47_49_stalls_20261115.md)
and the rolling handover for the actual console status.

Stage47 located million-instruction native fallback frames in the RAM unpack
routine at0c1f65f0..6676. Stage49 adds65 guarded PCs in one region, preserving
all60 old regions and29791 dispatch entries; generated sources and integration
checks are in `reports/bench/stage49_unpack_sources_20261115`.
The same-input native2100-frame endpoint and803333draw commands match.
With SH3 fine probes off, one adjacent B/A pair measures target frame1873/1877/1882
at214.522/233.797/252.870 ->31.492/16.951/10.961ms.251-frame mean22.1417->19.8930ms.
P95 remains~30ms and HDD read spikes remain; do not claim stable60 or a completed
manual Boss retest. CPU scheduling/deadlines and video/audio sync are unchanged.

Stage48 separately removes the unconditional frame600 debug screenshot from
`d_cv1k.cpp`; its2400-frame counts and endpoint match, frame600175.420->16.740ms.
Keep explicit benchmark endpoint capture. Do not restore the automatic dump.

Reproduce the isolated generated candidate in a **fresh** output directory:
`rtk proxy python3 reports/bench/stage49_build_20261115.py <new-diagnostic-out>`.
After verification, link the same generated objects with the Stage46 non-SH3-probe
objects using `rtk proxy python3 reports/bench/stage49_clean_build_20261115.py <diagnostic-out> <new-clean-out>`.
These reuse hashes/provenance from their recorded baseline manifests; do not run
an older generic build and assume it contains these extra hotspots. For the final
console restoration, `reports/bench/stage49_finalize_20261115.py` checks the pinned
candidate bytes, restores original config/widgetsfalse, enables the existing
manual long recorder and disables all automatic test controls. It does not upload
the core; atomic deploy must happen first while XMB is verified.
Rollback for the user's manual testing is Stage46, not the historical Stage16 below.
Manual savestate memory allocation remains unvalidated/unfixed.

## Stage45 clock audit on the user's overclocked console (2026-11-15)

See [Stage45 clock evidence](../reports/bench/cv1000_stage45_clock_calibration_20261115.md).
User reports CPU3.857GHz, GPU not overclocked. System timebase API still reports
79.8MHz; the system-time API uses a matching conversion, so agreement is not an
independent physical clock check. Two Windows-native QPC runs (206 round-trip
bounded samples, no reboot) constrain effective TB to80.358478..80.359171MHz.
Do not hardcode this machine-specific value or rewrite historical raw reports.
With the full measurement boundaries accounted for, the two241-frame windows
run at59.9405..59.9418FPS externally, matching the reported59.94Hz video mode.
240 consecutive intervals each advance VBlank byone; raw core FPS remains59.52.
This is a timing attribution, not a code speedup or stable60 completion. Cold
first reads still take tens of milliseconds and per-frame peaks remain. There is
no stock-frequency control, so sole causation by overclocking is not established.
Keep CPU/RSX conditions and external-clock provenance with future measurements.
Do not use WSL two-packet timing as calibration: this round's WSL clock bounds
were inconsistent; successful measurements use Windows QPC with all delay bounds.
Production source and sync unchanged; normalStage16 restored with complete
remoteSHA/XMB/benchmarkoff receipt. Next prioritize real cold-read stalls.

## Stage44 late-combat static loop (2026-11-15, research candidate)

See [Stage44 measurements](../reports/bench/cv1000_stage44_late_loop_20261115.md).
Adds one guarded31-PC region at0c1e40b4..0c1e40f0; preserves all59 old regions
and29760 old dispatch entries. Host/native endpoints pass. Clean census frame357
CPU16.341->14.245ms; formal ABBA maxima17.550/17.782->16.905/16.911ms,
CPU mean10.5391->10.3369ms. Whole-frame mean16.7505->16.7500ms: no stable60 claim.
Old90 endpoint passes but max35.644ms; cold-read limitation persists.
Research SELF build-cellsdk-stage44-loop-formal-clean-v1-20261115/rel.self,
SHA f57fa9a204c49506c53620fc5cfc35dd916cd80b472e3bf2d311a20a07616e51.
Stage41 other seven objects unchanged. Keep as research CPU improvement, not normal
release. Normal Stage16 restored with full remote SHA, benchmarkoff and XMB.
Next measure system timebase/independent clock and synchronized pacing before
attributing the remaining~16.75ms average to computation. Do not change timing
constants or disable synchronization just to report60.

## Stage41 asynchronous flash lookahead (2026-11-15, experimental only)

See [Stage41 evidence and limits](../reports/bench/cv1000_stage41_async_flash_20261115.md).
Default-off `CV1K_FLASH_ASYNC_AHEAD` uses two streams/four128-page windows,
1,081,344 bytes plus a64KiB worker stack, a separate native fd and one immutable
request. Pending buffers cannot be evicted; writes/exit join before release.
Host ownership/byte tests pass; extended and old snapshot endpoints match.
Formal ABBA Stage40/41: means16.779->16.7385ms; maxima24.457/49.539->17.148/17.606ms.
Diagnostic497/500 requests hit lookahead;7 backend jobs,0 failures. Free user
memory drops8,359,936->7,245,824bytes. Cold-start frame31 demand path grows
16.952->54.681ms in the diagnostic pair: audit speculative submission order
before normal enable. No stable60 claim or normal-release acceptance.

The harness now accepts `--log-window-frames 0` to avoid periodic disk logs during
measurement. Default120 preserves old experiments. Periodic `fflush` occurred
after frame timing but inside wall timing; do not silently compare these protocols.
Explicit-zero pair17.377/max119.615->16.751/max17.377ms; endpoint/counts match.
Use explicit zero for future formal pairs and preserve the field in saved reports.
Normal Stage16 restored, full remote SHA verified, benchmark off, XMB.
Candidate `build-cellsdk-stage41-async-flash-formal-v1-20261115/rel.self`, SHA
`5695be4fb9bfb3b82cebdd61cae41df87dbcd27358bf94b01a9a39d5b7ed0671`.
Exact sources/tests/harness: `reports/bench/stage41_async_flash_sources_20261115`.

## Stage40 tile-source prefetch (2026-11-15, experimental only)

See [the final measurements and proposal review](../reports/bench/cv1000_stage40_spu_tile_prefetch_20261115.md).
Default-off `EPIC12_SPU_TILE_PREFETCH` overlaps next-source GET with current tile
shading, retaining whole-batch feedback rejection and exact destination order.
No new XDR allocation; host DMA tests and 149,413,048 native words pass.
Formal Stage39/40 ABBA gfx **6.9944 -> 5.7863 ms (-17.27%)**, but whole-frame
**16.7475 -> 16.912 ms**: no accepted whole-frame gain or stable 60 FPS.
Both snapshot endpoints match. Candidate full remote SHA verified, then normal
Stage16/config restored, benchmark off and XMB confirmed. Source archive:
`reports/bench/stage40_tile_prefetch_sources_20261115`.
Candidate SELF `build-cellsdk-stage40-spu-tile-prefetch-formal-v1-20261115/rel.self`,
SHA `81eaa45700472f907caa0effd01f1398cb25e799eb8bf72bc7b2963a10744743`.
Next investigate generic asynchronous first-touch flash read-ahead, not merely
cache capacity: diagnostic 500 reads touch 500 unique pages; 496/499 transitions
are adjacent-forward. No implementation or performance claim yet.

## Stage39 destination-strip reuse (2026-11-15, experimental only)

See [the consolidated measurement](../reports/bench/cv1000_stage39_spu_tile_20261115.md).
Default-off SPU `EPIC12_SPU_TILE_CACHE` uses ordered 32-row destination residency,
with conservative whole-batch source/bbox feedback rejection and Stage38 fallback.
Native shadow: 149,413,048 words, zero mismatches; both snapshot endpoints match.
Formal ABBA gfx **7.3784 -> 6.9757 ms**, but whole-frame **16.7265 -> 16.7335 ms**:
not a normal-release gain or stable 60 FPS. Retain all 34/48/132 ms long frames.
Normal Stage16 has been restored, full remote SHA verified, benchmark disabled.
Research SELF: `build-cellsdk-stage39-spu-tile-formal-v1-20261115/rel.self`, SHA
`7aa16dd45b7b06ecccc6878e76a99c0ff21d4303fecdb805bbd0d4d4e6d25f15`.
Source prefetch inside each tile was subsequently implemented and measured in Stage40 above.
Exact experiment sources/tests: `reports/bench/stage39_tile_v1_sources_20261115`.


## Current ddpdfk candidate: rolling vector source loads (2026-11-15, stage 16)

Current SELF: `build-cellsdk-sh3rec-stage16-rolling-load-20261115/rel.self`,
97,178,336 bytes, SHA256
`8936a1b57b8361e1a2cc56e7d3a59c0ab26b5a6f33beab61b73f6ec95be810c2`.
Four paired formal controls/candidates reduce EPIC12 **13.665 -> 13.366 ms**
(2.19%); total frame mean is **17.549 -> 17.468 ms**, only 0.0815 ms lower.
This is a small render optimization, not a robust whole-frame gain or stable
60 FPS. A separate diagnostic pair has neutral render timing; all results,
including the candidate's 143 ms formal long frame, are retained.

Only epic12.o differs from stage 14. Aligned rows load a single source vector;
unaligned rows retain the previous high vector. Overlapping rows keep the scalar
path. No new allocation; user RAM remains 8,687,616 bytes. All ten hardware runs
match the final-frame reference hash; PPC guarded-boundary and pixel tests pass.

For a fresh build, add **`--native-flash-read --vmx-rolling-load`** to the stage-12
command below. Formal timing omits all fine probes. Stage 14 is the immediate
rollback. See [stage 16 full A/B, attribution and validation](../reports/bench/cv1000_stage16_20261115.md).

Stage 17 tested a full 132 MiB flash mirror allocated through PSGL in RSX local
memory. Allocation and full-byte readback passed, but direct PPU reads regressed
formal frame means **16.958 -> 17.6765 ms** (two reverse-order pairs). The same
56 page misses cost **29.548 -> 72.090 ms** in the diagnostic pair; EPIC12 also
slowed. A small repeated-page synthetic benchmark was not representative.
The experiment was removed from active source and the exact Stage 16 SELF
restored. Do not enable this mirror or infer that RSX rendering/DMA is disproven:
only this direct-PPU-read storage path was tested.
See [stage 17 rejected mirror and rollback evidence](../reports/bench/cv1000_stage17_20261115.md).

Stage 18 tested up to three profiled target comparisons before each unchanged
local PC switch (155 total comparisons, no new resident lookup table). Native
helper differential tests and eight hardware final-frame checks passed. Formal
pairs were mixed (18.737->17.404, 17.064->17.065, 17.752->18.210 ms), and the
census pair was neutral (17.056->17.055 ms). CPU phase excluding file reads fell
only 0.117 ms while worker wait rose. The candidate was removed and Stage 16
restored; do not infer repeatable gain from the long-frame-skewed average.
See [stage 18 rejected prediction and raw evidence](../reports/bench/cv1000_stage18_20261115.md).

Stage 19 tested `-funroll-loops` only on epic12.cpp, with all runtime sources
unchanged. Three formal pairs gave neutral render means (13.300551->13.313258 ms),
while free user memory fell 64 KiB and SELF grew 68,628 bytes. A diagnostic render
improvement did not become a whole-frame gain. The option was rejected, and the
exact Stage 16 SELF restored. Do not infer rendering improvement from the lower
whole-frame mean in that round.
See [stage 19 compiler experiment and rollback](../reports/bench/cv1000_stage19_20261115.md).

Stage 20 is a diagnostic admission gate, not an accepted optimization. It counted
5,756 adjacent horizontal/vertical rectangle opportunities among 55,336 raw draw
commands in frames 31–90 (10.402%). Pairs can overlap, and their pixel area is not
saved work. Actual merging remains unimplemented and requires pixel/cycle/feedback
proof plus formal A/B. Probe hooks were archived and Stage 16 restored.
See [stage 20 exact counts, first invalid probe and implementation constraints](../reports/bench/cv1000_stage20_20261115.md).

Stage 21 implemented bounded immutable adjacent rectangle merging from the
stage-20 gate. A diagnostic run removed 7,734 draw calls (including warmup), with
original command count and final hash preserved. Two formal pairs per variant
showed no net gain: v1 render 13.313->13.534 ms; early-rejection v2 total
17.0685->17.205 ms and render 13.3715->13.4173 ms. Both versions were removed
from active source and Stage 16 restored. Opportunity counts do not establish
speedup. See [stage 21 implementation, tests and rejection](../reports/bench/cv1000_stage21_20261115.md).

Stage 22 used private-context synthetic RSX probes; game rendering stayed on the
Stage 16 PPU path. Old feedback shaders failed 105,957/1,048,576 neutral-color
cases. A decode epsilon candidate passed that gate but failed 44,986,206 of
67,108,864 colored/tint cases. Raw texture copies passed; paired transfer
conversions can mask internal channel reinterpretation. No GPU correctness or
performance change was accepted. Scratch/driver residency reduced free user RAM;
diagnostic SELF timing is not formal A/B. Source and hardware were restored.
See [stage 22 RSX gates and limitations](../reports/bench/cv1000_stage22_20261115.md).

Stage 23 separated transfer layout from long-probe lifecycle failure. With the
same PBO/copy workload, a linear FBO reduced 4-pass read/await time from 732.931
to 2.710 ms (1,048,576 pixels, zero mismatch). Fixed VBO alone only delayed
failure; normal swap/FBO restoration every 16 passes made the full 67,108,864
ordinary-blend pixels match both ARGB and native 1:5:5:5. Stage 22's late failures
must not be attributed directly to shader arithmetic. A temporary 4 MiB PSGL
host arena was required; diagnostics leave less free RAM and are not formal
FPS candidates. Guest rendering remains Stage 16; no production GPU enable.
See [stage 23 exact gates, timing scope, lifecycle and restore](../reports/bench/cv1000_stage23_20261115.md).

Stage 24 actual RSX shadow rendering now passes the 90-frame battle window:
10,549,968 native pixels, zero mismatch/failure, matching endpoint SHA. A freeze
at batch 69 was caused by tightly packed PBO readback: width 367 produced a
1468-byte destination pitch, violating cellGcmSetTransferImage's 64-byte pitch
requirement. Round read width to 16 pixels and use that stride when cropping
back to the original rectangle. Do not remove this padding. Shadow FPS includes
CPU reference replay and is not production performance. A first adjacent replacement/control pair regressed to 34.177 ms versus
17.065 ms on Stage16, despite identical endpoint pixels. The current synchronous
RSX path is not accepted; Stage16 was restored and remains the baseline.
See [stage24 investigation and evidence](../reports/bench/cv1000_stage24_20261115.md).

Stage 26 tests a default-off RSX DMA flash mirror, distinct from GPU rendering.
A general readback window reduces requests to 5 DMA transfers (64 KiB) or 2
(256 KiB), with byte-exact full-image and endpoint checks. Formal window runs
average about 16.77 ms versus adjacent ordinary Stage16 runs about 17.06 ms,
but retain roughly 29 ms long frames. The window costs 3 MiB additional user
RAM, 132 MiB local VRAM and about 2.8 seconds startup. It is not the accepted
normal baseline. Removing audio/video synchronization measures 15.087 ms in a
diagnostic run only; do not report this as normal-play FPS. Explicitly unmap
PSGL command-buffer IO mapping before freeing; retain ownership on failure.
See [Stage26 implementation, formal pairs and sync attribution](../reports/bench/cv1000_stage26_20261115.md).

Stage 27 rejected a native CellFS 64-page forward window at the diagnostic
gate. The predicted backend calls fell from 119 to 2, but the first measured
refill still took 48.637 ms and the frame reached 62.107 ms (control 34.596 ms).
Endpoint correctness passed. The active hooks were removed; do not repeat
synchronous window-size expansion as a proven latency fix. This is a single
diagnostic admission failure, not a formal general performance comparison.
See [Stage27 native window evidence and rollback](../reports/bench/cv1000_stage27_20261115.md).

Stage 28 verified full byte-exact RSX-local reads through PSGL's existing SPU
copy implementation. GPU-source DMA is split into 16-byte commands by this SDK;
do not issue large direct MFC GETs. Single-page and 8-page diagnostic variants
still reached 25.224/26.310 ms frames; 8-page flash time was 0.5798 ms/frame
versus adjacent Stage16 0.50475. Neither passed admission. No release A/B was
claimed; the experimental helper changes were archived and removed. This does
not reject SPU rendering from XDR, which was not implemented or measured.
See [Stage28 SPU copy correctness, timing and rejection](../reports/bench/cv1000_stage28_20261115.md).

Stage29 measured XDR software-rendering geometry without changing rendering:
54,327 draws, 58.66M clipped pixels, 1.61M rows across60 frames, with no
single-command source/destination intersection. Maximum packed source+destination
is67,584 bytes; fixed+plain cover96.09% of pixels. DMA lists are the next
admissible prototype (estimated2716 list submissions/frame versus80655 individual
row DMAs), not an implemented or measured acceleration. Cross-command dependencies
still require ordering. See [Stage29 gate and restored state](../reports/bench/cv1000_stage29_20261115.md).

Stage30's isolated managed SPU XDR list-DMA/native1555 prototype passes118
hardware cases, including bounded capacity rejection and repeated SIMD draws.
49,676,288 pixels/padding words compare exactly; subsequent battle endpoints match.
This is startup-only: game rendering remains Stage16 PPU. Repeat100 microbenchmarks
amortize notifications and reuse DMA lists; they are not game FPS evidence.
Next admission requires an ordered whole-batch shadow path and actual A/B.
See [Stage30 prototype, failed event parser and timing limits](../reports/bench/cv1000_stage30_20261115.md).

Stage31–34 implement an experimental managed-SPU XDR rendering path. Ordered
native1555 shadow batches pass 43,903,440 words including padding per variant;
initial arithmetic and scalar-edge variants regress to22.217/20.288ms and are
not production candidates. Native16 LUT reduces isolated batch service, but
Stage33 formal ABBA is only17.059→16.895ms with32–35ms long frames. Stage34
slab-granularity PPU admission passes300,000 host oracle cases and real shadow
checks, cutting measured gfx spans from about13.4 to11.55ms. The final normal-control pair is17.062→17.312ms despite gfx13.318→11.549ms;
video/synchronization waits and long frames erase the rendering gain. It is not
accepted as the normal release; Stage16 remains the baseline. Never infer stable60 from SPU service time or double-render
shadow FPS. See [Stage31–34 implementation and formal results](../reports/bench/cv1000_stage31_34_20261115.md).

Stage36 measured 82,358 busy-sleep polls in the extended 241-frame battle
window and tested event-bounded idle fast-forwarding. Production-timer oracle
checks and both endpoint windows passed, but formal ABBA means were
17.1025 ms control versus 17.237 ms candidate, with large long-frame variation.
The change is not accepted: experimental source hooks were archived/removed and
Stage16 restored. Do not transfer Salvia Ibara's combined spin/SIMD percentage to
this PS3 workload. See [Stage36 busy evidence and rollback](../reports/bench/cv1000_stage36_busy_event_20261115.md).

Stage37–38 profiled actual SPU service: GET44.5%, pixels31.4%, PUT14.0%.
A default-off ordered one-job lookahead now prefetches source independently of
hazardous destination reads. Native shadow compares149,413,048 words with zero
mismatch; host scheduler tests cover16,000 jobs and delayed DMA. Against the
original SPU path, formal graphics means improve7.591→7.358ms (3.07%), while
whole-frame means16.8545→16.7465ms remain affected by long-frame variation.
Heavy graphics frames remain about20.9ms, and the old90-frame window still has
a53.498ms long frame. Stage38 is an experimental SPU research baseline, not a
stable60 release; normal Stage16 remains unchanged. Future tile caching must
prove full-batch source/write independence, not infer it from adjacent pairs.
See [Stage37–38 attribution, pipeline and exact results](../reports/bench/cv1000_stage37_spu_attribution_20261115.md).

## Console-control correction (stage 24 investigation)

To exit a running application use `/xmb.ps3$exit`, then verify XMB before any
replacement. **Never use `/quit.ps3` for this purpose:** it stops webMAN itself,
including HTTP/FTP control, and changes fan-control mode. The main autotest
already used the correct route; thirteen copied recovery scripts used the wrong
one and have now been corrected. The common HTTP helper also rejects the plugin
unload route before sending a request. Unknown HTTP state does not authorize
deployment, and report observation timeout does not prove process termination.
Primary command reference: [webMAN MOD Web Commands](https://github.com/aldostools/webMAN-MOD/wiki/Web-Commands).

## Stage 14: native positioned flash reads (2026-11-15)

Current SELF: `build-cellsdk-sh3rec-stage14-native-read-20261115/rel.self`,
97,178,260 bytes, SHA256
`2712229566a17b9df0b1187f71c813df2005f07f6e1ce25fbe2d984f3a945e09`.
Three paired controls/candidates (including reverse order) average
**17.806 -> 17.3427 ms/frame**, equivalent to **56.16 -> 57.66 FPS**.
All final frame hashes match the established reference. Only serflash.o changes
from stage 12; free user memory remains 8,687,616 bytes.

Use the stage-12 fresh-build command below with **`--native-flash-read`** added.
The already-extracted flash image is read through `cellFsReadWithOffset`; the
existing RetroArch VFS write/flush path and 1024-set page cache remain intact.
Native-open failure retains the VFS read path. Real-hardware scratch-file tests
passed mixed-backend write visibility, independent cursor, EOF short-read and
cleanup checks. Do not use libc `setvbuf`: FILE/fseek/fread here are RFILE/VFS
macros, not libc streams.

**Stable 60 FPS remains unachieved.** The diagnostic native-reader run still
has 22–29 ms individual reads; positioned I/O does not remove storage stalls.
`--flash-io-profile --frame-census` is diagnostic only; omit both for formal
timing. Native positioning plus reading is one span recorded as read_us, not
separately timed seek. Stage 12 below is the immediate rollback.
See [stage 14 formal pairs, coherence verification and limitations](../reports/bench/cv1000_stage14_20261115.md).

Stage 15 tested dense local label dispatch with identical 512-node grouping.
It passed correctness and reduced CPU phase excluding file reads by 0.634 ms
in the census pair, but worker wait rose 0.425 ms. Later formal pairs were
neutral/slower (17.055 vs 17.079; 17.057 vs 17.225 ms), with 256 KiB less free
memory. The generator change was removed and stage 14 restored. Do not repeat
this as an untested optimization or claim CPU-local gain as whole-frame gain.
See [stage 15 rejected candidate and raw pairs](../reports/bench/cv1000_stage15_20261115.md).

## Stage 12: vector RGB565 presentation (2026-11-15)

Current SELF: `build-cellsdk-sh3rec-stage12-present-vmx-20261115/rel.self`,
97,177,464 bytes, SHA256
`5d4f19a6094c5c9ba7e4c1921d69962d669102f30ce8ecc86722a4f7869e6b3f`.
Same-round two A/B pairs reduce framebuffer conversion **1.064 -> 0.283 ms**
and total frame time **18.1905 -> 17.7540 ms** (54.97 -> 56.33 FPS).
Both controls and candidates have long-frame variation; do not compare raw FPS
with earlier rounds. Both final frame hashes match the established reference.
There are no new allocations; free user RAM remains 8,687,616 bytes.
Only epic12.o changes from stage 11. **Stable 60 FPS remains unachieved.**

Fresh build:

```bash
rtk proxy python3 tools/build_ps3_battle_stage3.py build-cellsdk-stage12-fresh \
  --cycle-cap 1024 --direct-ram --vmx-lut --vmx-hoist \
  --opcode-cache --compact-code-guard --quiet-frame-logs --folded-ram-guard \
  --row-prefetch --vmx-direct-lookup --ppu-worker --present-vmx
```

See [stage 12 gate, exact conversion tests and A/B evidence](../reports/bench/cv1000_stage12_20261115.md).
`--present-profile` is diagnostic only. Preserve stage-11 worker synchronization,
snapshot format and phase-accounting rules below. Stage 11 is the immediate
rollback; stage 9 is the older fully serial rollback.

Stage 13 was diagnostic only and retained stage 12. The slowest frame's
backing-file path takes 26–66 ms, while the worker barrier takes only 2–4 us on
that frame. Average worker wait is about 0.2 ms/frame. Vsync-off shifts pacing
into audio output (up to 7.66 ms/callback); it is not a 60 FPS fix. Census phase 4
now measures audio output when libretro.cpp is rebuilt with FRAME_CENSUS; phases
5/7 are nested in phase 0, and phase 7 is also a subset of phase 6. Never sum
overlapping spans. See [stage 13 attribution](../reports/bench/cv1000_stage13_20261115.md).

## Stage 11 native PPU blitter worker (2026-11-15)

Current measured SELF:
`build-cellsdk-sh3rec-stage11-ppu-worker-v3-20261115/rel.self` (97,177,348 bytes),
SHA256 `c9748855e59f100fe4da41b11b75898ca6702e96117d54de0333676644c8d9da`.
Two formal 90-frame snapshot A/B pairs (30 warmup, 60 measured) reduce mean
frame time **23.6815 -> 17.2105 ms**, equivalent to **42.23 -> 58.10 FPS**.
Final frame SHA remains `a1c88c2712e35ff5bb2f81312196519ce5dbff297f23c9e6ee893abe2b6a6f3a`.
Long frames remain: this is not stable 60 FPS or a final release.

Stage 11 adds a bounded 64 KiB immutable command buffer and native Cell PPU
worker (128 KiB stack); oversize lists or initialization failure run synchronously.
User memory is 8,687,616 bytes free, 196,608 below stage 9. Snapshot format,
SH3 code and 1024-set flash cache are unchanged. Rendering overlaps main-thread
work: CPU phase minus render time is no longer a valid exclusive CPU metric.
Fine-grained probes are off. The underlying Thread Blitter DIP defaults On,
but PS3 dynamic DIP menus are disabled; do not promise a working menu toggle.

Fresh build:

```bash
rtk proxy python3 tools/build_ps3_battle_stage3.py build-cellsdk-stage11-fresh \
  --cycle-cap 1024 --direct-ram --vmx-lut --vmx-hoist \
  --opcode-cache --compact-code-guard --quiet-frame-logs --folded-ram-guard \
  --row-prefetch --vmx-direct-lookup --ppu-worker
```

See [stage 11 measurements, ownership, validation and limits](../reports/bench/cv1000_stage11_20261115.md).
The stage-9 SELF below is the preserved serial rollback baseline.

## Stage 9 serial baseline (2026-11-15)

The current measured candidate is
`build-cellsdk-sh3rec-stage9-direct-lookup-20261115/rel.self`.
Its SELF SHA256 is
`6f61a1aab08fc8ebf57cddde323807236c0305ee7f4e614a341ae4189e69b170`.
It uses 512-block groups, event-bounded 1024-cycle chaining, guarded direct RAM
access and exact AltiVec channel lookup reused across blit rows. This candidate
explicitly enables cached region-entry opcode validation with compact aligned
code-write guards. Code stores still exit before writing and invalidate the
cache through the native path. Periodic synchronous frame logs are disabled;
startup and error diagnostics remain. Fine-grained probes, per-frame census and
flash-I/O timing probes are off. When rebuilding serflash, explicitly retain the
inherited archive's 1024 two-way cache sets (4.125 MiB), not the source default.
RAM range, alias and alignment guards are folded for widths 1/2/4, accepting
only the existing 0x0C/0x8C/0xAC windows. MMIO, unaligned and code-write exits
remain protected. Narrow non-flipped fixed blits prefetch only the next clipped
source row, with cache-line deduplication; no early destination allocation.
Zero-preserving 5-bit channel lookup uses vperm directly on 16-bit lanes,
without pack/unpack. Stage 9 only changes epic12.o; its eight other objects
match stage 8. All LUT zero entries and lane outputs are independently tested.

On PS3 `192.168.2.231`, the fixed battle snapshot (90 frames, 30 warmup, 60 measured)
produced 23.615 / 23.223 ms per frame, about 42.70 FPS on average. Its paired
stage-8 control averaged 23.621 ms. EPIC12 averaged 10.049 -> 9.961 ms
(paired reductions 0.089 / 0.087 ms, about 0.87%). Total frame time includes
variable flash I/O; do not substitute prior-round FPS for this paired baseline.
Flash-file reads still cause long frames (candidate maxima 69.177 / 46.129 ms).
Free user memory remains 8,884,224 bytes; no new resident tables or cache changes.
This is a tested candidate,
not a final release or a claim of 60 FPS. The final frame matches
`a1c88c2712e35ff5bb2f81312196519ce5dbff297f23c9e6ee893abe2b6a6f3a`.
Stage 10 traced 56 consecutive unique backing-file misses in this window,
with 50.671 ms total file-read time, 47.834 ms in the first measured frame.
An 8-page read-ahead experiment passed correctness but had inconsistent paired
gains (-0.293 / +0.619 / +1.105 ms); its active path was removed and stage 9
restored. Do not increase the demand cache based on these compulsory misses.
See [stage 10 evidence and rejected candidate](../reports/bench/cv1000_stage10_20261115.md).
`--flash-trace --frame-census` is diagnostic only and must be omitted for formal timing.
See [stage 9 direct LUT validation](../reports/bench/cv1000_stage9_20261115.md),
[stage 8 source prefetch and census](../reports/bench/cv1000_stage8_20261115.md),
[stage 7 guards and validation](../reports/bench/cv1000_stage7_20261115.md),
[stage 6 attribution and reproduction](../reports/bench/cv1000_stage6_20261115.md),
[stage 5 measurements](../reports/bench/cv1000_stage5_20261115.md),
[stage 4 measurements](../reports/bench/cv1000_stage4_20261115.md)
and [stage 3 attribution](../reports/bench/cv1000_stage3_20261115.md).

For this candidate, use the fresh-output reproduction command:

```bash
rtk proxy python3 tools/build_ps3_battle_stage3.py build-cellsdk-stage9-fresh \
  --cycle-cap 1024 --direct-ram --vmx-lut --vmx-hoist \
  --opcode-cache --compact-code-guard --quiet-frame-logs --folded-ram-guard \
  --row-prefetch --vmx-direct-lookup
```

The numbered sections below describe the historical 2026-11-02 dynamic-recompiler
configuration and console `192.168.2.230`. Its build flags, long benchmark windows
and timing results must not be substituted for the current static snapshot test.

## 1. What the release configuration is

| item | value |
| --- | --- |
| engine | SH3 PPC dynamic recompiler (`SH3_PPC_DRC_TEST=1`) |
| JIT arena | 16 MiB `.text` (`SH3_PPC_CACHE_BYTES=(16*1024*1024)`) |
| VRAM | 16-bit 1:5:5:5 words, 128 slices of 32 lines = 64 MiB, reserved in `epic12_init` |
| slices per frame | 60 (`nInterleave = 60`) |
| validation | write-stamp level 1 (`SALVIA_CV1K_STAMP_PROBE=1`) |
| register slots | 12 (`r5..r10` + `r14..r19`, saved by the caller's clobber list) |
| address translation | arithmetic guards (the page-table variant was measured slower and removed) |
| profiling | off (`SH3_PROFILE_SAMPLE=0` by default) |

Measured on `ddpdfk`: heavy scene (frames 2600-2700) **22.6 fps / 44.2 ms**
(three runs: 22.61 / 22.46 / 22.84), light scenes up to **59.7 fps** (`ibara`),
128/128 VRAM slices, 0 allocation failures.

## 2. Rebuild

```bash
cd ~/src/fbneo-libretro-ps3
OUT=build-cellsdk-release
SDK=.cellsdk-4.75-full/4.75/cell
IMAGE=cellsdk-4.75-wine:bookworm
WINE=/usr/lib/wine/wine
PPU="$WINE /usr/local/cell/host-win32/ppu/bin"
rm -rf "$OUT"; mkdir -p "$OUT"
export OUT
export DEF="-D__PS3__ -D__LIBRETRO__ -DWORDS_BIGENDIAN -DSH3_PPC_DRC_TEST=1 \
-DSH3_PPC_CACHE_BYTES=(16*1024*1024) -DSALVIA_CV1K_STAMP_PROBE=1 \
-DFRONTEND_SUPPORTS_RGB565=1 -DFBNEO_DEFAULT_AUDIO_RATE=44100 \
-DPS3_MEMORY_DIAGNOSTIC=1 -DPS3_MEMORY_POOL_SIZE_MB=8 -DPS3_NATIVE_MEMORY=1 \
-DPS3_PGM_MASK_FILE_CACHE=1 -DPS3_PGM_COLOR_FILE_CACHE=1"
./tools/ps3_parallel_cc.sh src/cpu/sh4/sh4.cpp:sh4.o \
    src/burn/devices/epic12.cpp:epic12.o src/burn/drv/cave/d_cv1k.cpp:d_cv1k.o \
    src/burner/libretro/ps3_benchmark.cpp:ps3_benchmark.o \
    src/burner/libretro/libretro.cpp:libretro.o
cp build-cellsdk-drcgate/fbneo_libretro_cellsdk475.a "$OUT/a.a"
```

`tools/ps3_parallel_cc.sh` runs one container per translation unit, so the five
files compile in ~30 s on 12 cores. `DEF` is read from the environment by the
script; the archive only needs to be copied once per build directory.

Link and sign (paths must match the checkout layout):

```bash
docker run --rm -v "$SDK:/usr/local/cell:ro" -v "$PWD/$OUT:/b" -w /b "$IMAGE" \
  $PPU/ppu-lv2-ar.exe r a.a epic12.o sh4.o d_cv1k.o ps3_benchmark.o libretro.o
docker run --rm -v "$SDK:/usr/local/cell:ro" -v "$PWD:/work" \
  -v "$HOME/src/retroarch-psx-ce-upgrade/RetroArch_Orig/objs/snc:/frontend_objs:ro" \
  -v "/tmp/ra-branch/objs/griffin:/fe:ro" -w /work "$IMAGE" \
  $PPU/ppu-lv2-g++.exe -oformat=elf /fe/griffin.ppu.o \
  /frontend_objs/gfx/drivers_shader/ps3_stock_shader.ppu.o \
  /frontend_objs/gfx/drivers/gl_shaders/stock_ps3.fpo.o \
  /frontend_objs/gfx/drivers/gl_shaders/stock_ps3.vpo.o \
  -Wl,--wrap=cellGameBootCheck -Wl,--wrap=cellGameContentPermit \
  -L/usr/local/cell/target/ppu/lib/PSGL/RSX/ultra-opt -lPSGL -lPSGLcgc \
  "$OUT/a.a" -lcgc -lgcm_cmdasm -lgcm_sys_stub -lresc_stub -lm -lio_stub -lfs_stub \
  -lsysutil_stub -lsysutil_game_stub -lsysutil_screenshot_stub -lsysutil_np_stub \
  -lpngdec_stub -lsysmodule_stub -laudio_stub -lnet_stub -lnetctl_stub -lpthread \
  -o "$OUT/rel.elf"
docker run --rm -v "$SDK:/usr/local/cell:ro" -v "$PWD/$OUT:/b" -w /b "$IMAGE" \
  $WINE /usr/local/cell/host-win32/bin/make_fself_npdrm.exe rel.elf rel.self
```

Use a fresh `OUT` directory for every build: files created inside the container are
root-owned and the next `cp`/`ar` into the same directory fails with
"Permission denied".

## 3. Deploy

Atomic replace over FTP; never overwrite the target directly:

```bash
H=192.168.2.230
curl -T build-cellsdk-release/rel.self "ftp://$H/dev_hdd0/tmp/cu.self"
# verify the byte count survived the transfer
curl -I "ftp://$H/dev_hdd0/tmp/cu.self" | grep -i content-length
curl "ftp://$H/dev_hdd0/tmp/" -Q "DELE /dev_hdd0/game/SSNE10001/USRDIR/cores/fbneo_libretro_psl1ght.self"
curl "ftp://$H/dev_hdd0/tmp/" -Q "RNFR /dev_hdd0/tmp/cu.self" \
     -Q "RNTO /dev_hdd0/game/SSNE10001/USRDIR/cores/fbneo_libretro_psl1ght.self"
```

`tools/ps3_autotest.py --deploy <file>` does all of this.

## 4. Run a benchmark

```bash
python3 tools/ps3_autotest.py --game ddpdfk --frames 2700 --wait 300 \
    --warmup 2600 --start-frame 300
```

The tool quits any running app, pins the launcher core, writes
`/dev_hdd0/tmp/fbneo_launch_game.txt` and `fbneo_benchmark.cfg`, launches through
webMAN, polls `/dev_hdd0/tmp/fbneo_benchmark_report.txt` and stores the report in
`reports/bench/`. Frame dumps are requested through `/dev_hdd0/tmp/fbneo_dump_frames.txt`
(comma separated frame numbers); the core writes `/dev_hdd0/tmp/fbneo_frame_<n>.bmp`.

## 5. Pitfalls that cost real time

1. **Allocation order.** `Sh3DrcPreallocate()` and the VRAM reservation must run
   before the driver takes its big buffers. If `calloc` of the block tables fails,
   `Sh3Ppc::failed` becomes true and the recompiler silently degrades to the
   interpreter for the whole session - with no error anywhere. This single bug hid
   the DRC for days.
2. **Launcher config path.** `retroarch-salamander.cfg` lives in `USRDIR`, not the
   app root, and the frontend rewrites it on exit. Pin `libretro_path` after the
   quit and before the mount.
3. **webMAN launch.** `/mount.ps3/dev_hdd0/game/SSNE10001/` needs the trailing
   slash and often needs a second attempt; it answers 200 even when nothing starts.
   Verify a process is actually running before waiting for a report.
4. **Stale app instance.** If an old instance keeps running, the new config never
   applies and no report appears. Delete the memory log, the DRC log and the report
   before each run; a power cycle fixes the console when it gets stuck.
5. **Fine-grained mftb spans are unusable.** Back-to-back timebase reads can return
   the same value, so sub-millisecond instrumentation reads as zero. Only the
   sampling profiler (one read per 64 blocks) is trustworthy.
6. **`/dev_hdd0/tmp` fills up.** Core backups are ~92 MB each and flash images
   ~132 MB; a full HDD makes the core fail to start with no message.

## 6. Directions already excluded, with the evidence

| direction | result |
| --- | --- |
| give the JIT more arena (16 -> 24 MiB) | 46.3 -> 48.2 ms, no gain; only 5.5 recompiles/frame |
| stamp-only validation (`SALVIA_CV1K_STAMP_PROBE=2`) | 47.5 ms, validation is not the cost |
| disable the blitter busy-cycle burn | 20.75 vs 20.79 fps |
| disable blitter execution | 26 ms, but the game takes a different path; not a valid cost measurement |
| shrink VRAM 64 -> 8 MiB | 42.7 ms (-8 %), so VRAM misses are not dominant |
| static recompilation (AOT) | size fits (8.8 MB of 24 MB), but 28 % of emitted code is state traffic and only ~7 instructions per block are guest memory; estimated gain 1.2-1.4x |
| longer blocks (`MAX_INSNS` is already 32) | half of all blocks end on an indirect jump, not on the length limit |

Register allocation was expanded to 12 host slots (r5..r10, r14..r19). r14..r19
are declared as clobbers of the inline asm in `sh3_ppc_enter`, so GCC automatically
emits non-volatile save (`std`) in the prologue and restore (`ld`) in the epilogue of
`sh3_ppc_call`. Verified by disassembly and multi-game stress tests.

Page table translation (6.1) maps guest pages to host page bases in `drc_tables`,
with pinned `r4` holding `drc_read_table`. Direct reads emit `lwzx r12, r4, r0`
without table loading, and writes use single-cycle immediate `addis r12, r4, 4`.
Delta translation (`delta = host - (page << 16)`) was tested and excluded due to
64-bit carry out into bit 32 on the PS3 PPU (causing DSI crashes). Table base + offset
eliminates this risk with zero performance penalty. Average emitted instructions per
block dropped from 132 to 126 (`memaddr` 39 -> 37, `memguard` 10 -> 6).

## 7. Where the time goes (best current understanding)

```
frame                 46.6 ms
retro_run             39.0 ms
DrvFrame              36.0 ms
  dispatch + blocks   ~45 ms sampled (the sampling profiler attributes 97 %
                      of the frame to the dispatch loop)
blitter                0.6 ms
BurnDrvRedraw          1.1 ms
sound                 0.13 ms
```

47,190 blocks per frame, ~132 emitted instructions per block, ~23 cycles per
emitted instruction on the in-order PPE. The workload is spread evenly across the
game's code (no hot loop), so per-block cost is the only lever, and the measured
headroom there is small (merging the two address guards saves ~7 % of a block).

## 8. Instrumentation available

| switch | effect |
| --- | --- |
| `-DSH3_PROFILE_SAMPLE=1` | sampling profiler: `prof`, `hot16`, `genwords`, `endreason` lines in `/dev_hdd0/tmp/fbneo-drc.log` |
| `/dev_hdd0/tmp/fbneo-dump-blocks` | dumps the first 60 RAM blocks' generated code to `/dev_hdd0/tmp/fbneo-blocks.bin` |
| `/dev_hdd0/tmp/fbneo-skip-blit` | skips blitter execution (breaks the picture) |
| `/dev_hdd0/tmp/fbneo-no-busyburn` | disables the blitter busy-cycle charge |
| `/dev_hdd0/tmp/fbneo-vram-small` | caps VRAM at 8 slices (breaks the picture) |
| `tools/analyze_ppc_blocks.py` | classifies the instruction mix of dumped blocks |

`sh3_drc_log` writes `/dev_hdd0/tmp/fbneo-drc.log`; the memory diagnostics write
`/dev_hdd0/tmp/fbneo-ps3-memory.log`.

## 9. Frame regression method that actually works

Comparing colour counts across runs is meaningless: the auto-coin retries, so two
runs can be one effect-frame apart at the same frame index. Compare **static
screens** instead - the title screen holds for hundreds of frames, so a one-frame
offset changes nothing:

```bash
printf '1200,1400,1600\n' > /tmp/df.txt
curl -T /tmp/df.txt "ftp://192.168.2.230/dev_hdd0/tmp/fbneo_dump_frames.txt"
# run, then compare sha256 of the three BMPs against the reference hashes
```

Reference hashes (any correct build must match these byte for byte):

```
frame 1200  32250acbe1de9003a096e5cc294afa6884e230abac56f6c47c093108337f65e0
frame 1400  d1480937133e53a6e29f9c3bfab0204cbd8372b962d3ba01aba1a9e74af51bfb
frame 1600  57a09025144be6e50e5425eaa82ad6a535710079704443e1b058321685c23ef2
```

## 10. A/B results that set the current configuration (2026-11-02 evening)

All runs used the heavy window (`--frames 2700 --wait 300 --warmup 2600 --start-frame 300`):

| build | fps (runs) | mean | verdict |
| --- | --- | --- | --- |
| arithmetic translation + 12 slots (current) | 22.61 / 22.46 / 22.84 | **22.64** | kept |
| baseline before both changes | 21.96 / 21.77 | 21.87 | reference |
| 12 slots + older page table | 22.39 / 22.21 / 21.35 | 21.98 | no gain |
| 12 slots + page table + pinned r4 | 21.09 / 20.63 | 20.86 | **regression** |
| page table "fix" iteration | 20.52 | 20.52 | **regression** |

Conclusion: keep the 12 register slots, drop the page-table address translation.
On an in-order PPE a dependent `lwzx` costs more than the four integer ops it
replaces, so the table lookup lost about 4 % where it was pinned and broke even
where it was not.

## 11. Verified gameplay frame rates (2026-11-02 evening)

Every number below was measured in a window whose frame dump was inspected and
confirmed to show real gameplay - not the boot self-test, title screen or name
entry. That distinction matters: several earlier "fast" numbers turned out to be
menus, including one at 59.7 fps that was a black screen.

| game | window | fps | ms | speed vs 60 |
| --- | --- | --- | --- | --- |
| `mushisam` (8 MiB, mid-stage) | 4400-4600 | **43.0** | 23.3 | 72 % |
| `ddpdfk` (16 MiB, stage start) | 2600-2700 | **22.6** | 44.2 | 38 % |
| `mmpork` (stage start) | 2400-2500 | **15.8** | 63.2 | 26 % |

Two sets do not render correctly and were therefore excluded:

* `ibara` draws nothing at all (1 colour at frames 2000 / 3500 / 4800) while the
  benchmark reports 59.7 fps - the black screen is simply cheap. **This is a bug,
  not a performance figure.**
* `espgal2` stays on the "PUSH START" title: the harness stops retrying START after
  8 attempts (~frame 2160), so a later title screen never gets started.

Phase breakdown for the two working games shows the SH3 CPU, not the blitter:

```
mushisam  cpu 26.1 ms/frame   blit 1.05 ms   sound 0.14 ms
ddpdfk    cpu 35.2 ms/frame   blit 1.04 ms   sound 0.13 ms
```

So the blitter is 3-4 % of the frame in both; the remaining performance work is all
in SH3 translation and the memory stalls it hits.
