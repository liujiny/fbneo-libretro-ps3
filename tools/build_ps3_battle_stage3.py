#!/usr/bin/env python3
"""Reproduce the ddpdfk combat candidate with complete runtime provenance.

Requires the local Cell SDK, canonical translations and the accepted frontend
archive. No ROM, SDK or firmware is bundled by this script. Fresh OUT required.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument('out', type=Path)
ap.add_argument('--profile', action='store_true')
ap.add_argument('--quiet-frame-logs', action='store_true',
                help='Omit synchronous periodic frame logs, retain startup/error diagnostics')
ap.add_argument('--frame-census', action='store_true',
                help='Buffer up to 256 measured frames and backing-file read time; dump after the window')
ap.add_argument('--flash-trace', action='store_true',
                help='Diagnostic only: buffer up to 16384 flash page accesses, then dump after the window')
ap.add_argument('--native-flash-read', action='store_true',
                help='Use CellFS positioned reads for flash cache misses; retain VFS writes')
ap.add_argument('--flash-io-profile', action='store_true',
                help='Diagnostic only: separate flash seek/read timing (requires --frame-census)')
ap.add_argument('--overlap-profile', action='store_true',
                help='Serial diagnostic: measure job duration, command bytes and work before next barrier')
ap.add_argument('--ppu-worker', action='store_true',
                help='Experimental Cell PPU blitter worker with 64 KiB immutable commands')
ap.add_argument('--present-profile', action='store_true',
                help='Diagnostic: count RGB565 output alignment, wrapping and pixels')
ap.add_argument('--present-vmx', action='store_true',
                help='Convert native EPIC12 VRAM to RGB565 eight pixels per vector')
ap.add_argument('--opcode-cache', action='store_true')
ap.add_argument('--compact-code-guard', action='store_true',
                help='Single-byte code bitmap guard for aligned direct RAM stores (requires --opcode-cache --direct-ram)')
ap.add_argument('--cycle-cap', type=int, default=256)
ap.add_argument('--group-size', type=int, default=512)
ap.add_argument('--direct-ram', action='store_true')
ap.add_argument('--folded-ram-guard', action='store_true',
                help='Combine range, P1/P2 alias and alignment checks for 1/2/4-byte RAM accesses')
ap.add_argument('--vmx-lut', action='store_true',
                help='Use exact fixed-blend channel tables in AltiVec registers')
ap.add_argument('--vmx-hoist', action='store_true',
                help='Reuse VMX lookup tables across rows of the same blit (requires --vmx-lut)')
ap.add_argument('--vmx-direct-lookup', action='store_true',
                help='Use zero-preserving LUTs directly on 16-bit channel lanes (requires --vmx-lut)')
ap.add_argument('--vmx-rolling-load', action='store_true',
                help='Reuse adjacent source vectors and load aligned source rows directly')
ap.add_argument('--row-prefetch', action='store_true',
                help='Prefetch only the next clipped source row of narrow non-flipped fixed blits')
ap.add_argument('--vmx-alpha-profile', action='store_true',
                help='Count eight-pixel alpha categories in the measured window; diagnostic timings only')
ap.add_argument('--generated-no-schedule-insns', action='store_true',
                help='Disable pre-register-allocation scheduling only for generated code')
args = ap.parse_args()
if args.flash_io_profile and not args.frame_census:
    ap.error('--flash-io-profile requires --frame-census')
if args.ppu_worker and (args.overlap_profile or args.profile or args.vmx_alpha_profile):
    ap.error('--ppu-worker cannot use serial-only fine-grained probes')
if args.cycle_cap < 1:
    ap.error('--cycle-cap must be positive')
if args.group_size < 1:
    ap.error('--group-size must be positive')
if args.vmx_hoist and not args.vmx_lut:
    ap.error('--vmx-hoist requires --vmx-lut')
if args.vmx_direct_lookup and not args.vmx_lut:
    ap.error('--vmx-direct-lookup requires --vmx-lut')
if args.compact_code_guard and not (args.opcode_cache and args.direct_ram):
    ap.error('--compact-code-guard requires --opcode-cache --direct-ram')
os.chdir(ROOT)
out = args.out.resolve()
if out.exists():
    ap.error('OUT must be a fresh directory')
out.mkdir(parents=True)
out = out.relative_to(ROOT)
base = Path('build-cellsdk-sh3rec-fixedblend-vmx-release-20261114')
baseline = json.loads((base/'validation_manifest.json').read_text())
defines = baseline['defines'] + ' -DSH3_BATTLE_QUIET_HANDOFF=1'
defines += ' -DSH3_BATTLE_CYCLE_CAP='+str(args.cycle_cap)
if args.profile:
    defines += ' -DSH3_BATTLE_EXIT_PROFILE=1'
if args.quiet_frame_logs:
    defines += ' -DPS3_QUIET_FRAME_LOGS=1'
if args.frame_census:
    defines += ' -DPS3_BENCH_FRAME_CENSUS=1'
if args.flash_trace:
    defines += ' -DPS3_FLASH_TRACE=1'
if args.native_flash_read:
    defines += ' -DCV1K_FLASH_NATIVE_READ=1'
if args.flash_io_profile:
    defines += ' -DPS3_FLASH_IO_PROFILE=1'
if args.overlap_profile:
    defines += ' -DEPIC12_OVERLAP_PROFILE=1'
if args.ppu_worker:
    defines += ' -DEPIC12_PPU_WORKER=1'
if args.present_profile:
    defines += ' -DEPIC12_PRESENT_PROFILE=1'
if args.present_vmx:
    defines += ' -DEPIC12_PRESENT_VMX=1'
if args.quiet_frame_logs or args.frame_census or args.flash_trace or args.native_flash_read:
    # The inherited archive uses 1024 two-way sets (ELF tags=8192, LRU=1024).
    # Recompiling serflash must not silently substitute the source default.
    defines += ' -DCV1K_CACHE_SETS=1024'
if args.vmx_lut:
    defines += ' -DEPIC12_FIXED_VMX_LUT=1'
if args.vmx_hoist:
    defines += ' -DEPIC12_FIXED_VMX_HOIST=1'
if args.vmx_direct_lookup:
    defines += ' -DEPIC12_FIXED_VMX_DIRECT_LOOKUP=1'
if args.vmx_rolling_load:
    defines += ' -DEPIC12_FIXED_VMX_ROLLING_LOAD=1'
if args.row_prefetch:
    defines += ' -DEPIC12_FIXED_ROW_PREFETCH=1'
if args.vmx_alpha_profile:
    defines += ' -DEPIC12_VMX_ALPHA_PROFILE=1'
if args.opcode_cache:
    defines += ' -DSH3_BATTLE_CODE_TRACK=1 -DSH3_BATTLE_PAGE_CACHE=1 -DSH3_BATTLE_WORD_TRACK=1'
if args.compact_code_guard:
    defines += ' -DSH3_BATTLE_COMPACT_CODE_GUARD=1'
if args.folded_ram_guard:
    defines += ' -DSH3_BATTLE_FOLDED_RAM_GUARD=1'
generation = ['python3', 'tools/sh3rec/build_battle_chains.py', str(out),
    'reports/bench/ddpdfk_stage3_complete_hot_20261115.txt', '--limit', '0',
    '--group-size', str(args.group_size), '--exit-profile',
    'reports/bench/ddpdfk_stage3_weighted_edges_20261114.txt',
    '--indirect-chain', '--ram-alias', '--div1']
if args.direct_ram:
    generation.append('--direct-ram')
subprocess.run(generation, check=True)
# The frontend callback and snapshot contract is identical to the baseline.
shutil.copy2(base/'libretro.o', out/'libretro.o')
specs = ['src/cpu/sh4/sh4.cpp:sh4.o',
    'standalone/runtime/cv1k_runtime.c:cv1k_runtime.o',
    'src/burner/libretro/ps3_benchmark.cpp:ps3_benchmark.o',
    'src/burn/devices/epic12.cpp:epic12.o',
    str(out/'sh3_code_0.c')+':sh3_code_0.o',
    str(out/'sh3_dispatch_table.c')+':sh3_dispatch_table.o']
if args.quiet_frame_logs:
    specs += ['src/burner/libretro/libretro.cpp:libretro.o',
              'src/burn/drv/cave/d_cv1k.cpp:d_cv1k.o']
elif args.ppu_worker:
    specs += ['src/burn/drv/cave/d_cv1k.cpp:d_cv1k.o']
if args.quiet_frame_logs or args.frame_census or args.flash_trace or args.native_flash_read:
    specs += ['src/burn/devices/serflash.cpp:serflash.o']
sources = [s.split(':')[0] for s in specs] + [
    'tools/sh3rec/battle_superblocks.py', 'tools/sh3rec/sh3_opcodes.py',
    'tools/sh3rec/sh3_context.h', 'tools/sh3rec/sh3_battle_code_cache.h',
    'tools/sh3rec/sh3_battle_ram.h',
    'src/cpu/sh4/sh4dmac.inc', 'src/cpu/sh4/sh3_battle_exit_profile.h',
    'src/cpu/sh4/sh3_static_deadline.h',
    'src/burn/devices/epic12_fixed_ps3.h', 'src/burn/devices/epic12_fixed_vmx.h',
    'src/burn/devices/epic12.h', 'src/burn/devices/epic12_ppu_worker.h',
    'src/burn/devices/epic12_command_snapshot.h',
    'src/burn/devices/epic12_present_vmx.h',
    'src/burn/devices/epic12_overlap_profile.h',
    'src/burn/ps3_memory_pool.h', 'src/burn/drv/cave/cv1k_fastboot.h',
    'src/burn/devices/epic12in.inc', 'src/burn/devices/epic12pixel.inc']
def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()
manifest = dict(base=str(base), defines=defines,
    compiler_flags=baseline['compiler_flags'], generation_command=generation,
    compile_specs=specs, source_sha256={s:digest(s) for s in sources},
    reused_objects={} if args.quiet_frame_logs else {str(base/'libretro.o'):digest(base/'libretro.o')},
    archive_base_sha256=digest('build-cellsdk-sh3rec/a.a'))
manifest['generated_extra_flags'] = '-fno-schedule-insns' if args.generated_no_schedule_insns else ''
mp = out/'validation_manifest.json'
mp.write_text(json.dumps(manifest, indent=2)+'\n')
if args.generated_no_schedule_insns:
    generated_specs=[s for s in specs if s.startswith(str(out)+'/')]
    runtime_specs=[s for s in specs if s not in generated_specs]
    subprocess.run(['bash', 'tools/ps3_parallel_cc.sh']+runtime_specs,
        env=dict(os.environ, OUT=str(out), DEF=defines), check=True)
    subprocess.run(['bash', 'tools/ps3_parallel_cc.sh']+generated_specs,
        env=dict(os.environ, OUT=str(out), DEF=defines+' -fno-schedule-insns'), check=True)
else:
    subprocess.run(['bash', 'tools/ps3_parallel_cc.sh']+specs,
        env=dict(os.environ, OUT=str(out), DEF=defines), check=True)
# Do not silently inherit an older runtime from a.a: this changes fastboot state.
for obj in [s.split(':')[1] for s in specs]+['libretro.o']:
    assert (out/obj).stat().st_size > 0, obj
subprocess.run(['bash', 'tools/link_ps3_sh3rec_candidate.sh', str(out)], check=True)
manifest['object_sha256']={p.name:digest(p) for p in sorted(out.glob('*.o'))}
manifest.update(self_sha256=digest(out/'rel.self'), self_bytes=(out/'rel.self').stat().st_size)
mp.write_text(json.dumps(manifest, indent=2)+'\n')
print('Built:', out/'rel.self', manifest['self_sha256'])
