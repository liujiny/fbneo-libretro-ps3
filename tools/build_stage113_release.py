#!/usr/bin/env python3
"""Stage 113: Peak Frame Focused Recompiler (20 New Superblocks + Fast Hot Fallback Decoder).

- Recompiles sh3_code_0.c (39,357 instructions) and sh3_dispatch_table.c (294 functions).
- Recompiles sh4.cpp with -DSH3_STATIC_NATIVE_HOT=1 and -DSH3_HOT_FALLBACK_TEST=1.
- Reuses epic12.o from Stage 112 (112 slab ceiling + 12MB cutoff + 19.3MB user memory).
- Reuses a.a from Stage 112 (11.33 MB BSS reclaim).
- Reuses libretro.o, ps3_benchmark.o, and runtime objects.
"""
import os, sys, json, hashlib, shutil, subprocess
from pathlib import Path

ROOT = Path('/home/humor/src/fbneo-libretro-ps3')
os.chdir(ROOT)

stage110_dir = ROOT / 'build-cellsdk-stage110-peak-clean-v1-20261117'
stage112_dir = ROOT / 'build-cellsdk-stage112-final-margin-v1-20261117'
source_dir = ROOT / 'reports/bench/stage113_focused_sources_20261117'
out = ROOT / 'build-cellsdk-stage113-peak-focus-v1-20261117'

sha = lambda p: hashlib.sha256(Path(p).read_bytes()).hexdigest()

if out.exists():
    shutil.rmtree(out)
out.mkdir(parents=True, exist_ok=False)

m110 = json.loads((stage110_dir / 'validation_manifest.json').read_text())

reused_names = [
    'cv1k_runtime.o',
    'd_cv1k.o',
    'ps3_video_decouple.o',
    'retro_memory.o',
    'libretro.o',
    'serflash.o',
    'ps3_benchmark.o',
    'epic12.o',
    'a.a'
]

for name in reused_names:
    src_obj = stage112_dir / name
    assert src_obj.exists(), f"Object {name} missing in {stage112_dir}"
    shutil.copy2(src_obj, out / name)

shutil.copy2(stage112_dir / 'epic12_spu.elf', out / 'epic12_spu.elf')
shutil.copy2(stage112_dir / 'epic12_spu_image.h', out / 'epic12_spu_image.h')
print("Reused objects, a.a, and SPU assets copied successfully from Stage 112.")

rel_out = out.relative_to(ROOT)
defines = m110['defines']
defines = defines.replace('build-cellsdk-stage110-peak-clean-v1-20261117', str(rel_out))
defines = defines.replace('reports/bench/stage109_focused_sources_20261117', str(source_dir.relative_to(ROOT)))
defines += " -DSH3_STATIC_NATIVE_HOT=1 -DSH3_HOT_FALLBACK_TEST=1"

specs = [
    f"{source_dir.relative_to(ROOT)}/sh3_code_0.c:sh3_code_0.o",
    f"{source_dir.relative_to(ROOT)}/sh3_dispatch_table.c:sh3_dispatch_table.o",
    "src/cpu/sh4/sh4.cpp:sh4.o"
]

print(f"Compiling Stage 113 (sh3_code_0.o, sh3_dispatch_table.o, sh4.o) in {out} ...")
with (out / 'build.log').open('w') as log:
    subprocess.run(
        ['bash', 'tools/ps3_parallel_cc.sh'] + specs,
        cwd=ROOT,
        env=dict(os.environ, OUT=str(rel_out), DEF=defines, JOBS=str(os.cpu_count())),
        stdout=log,
        stderr=subprocess.STDOUT,
        check=True
    )
    print("Compilation finished. Linking rel.self ...")
    subprocess.run(
        ['bash', 'tools/link_ps3_sh3rec_candidate.sh', str(rel_out)],
        cwd=ROOT,
        stdout=log,
        stderr=subprocess.STDOUT,
        check=True
    )

rel_self = out / 'rel.self'
assert rel_self.exists(), "rel.self build failed!"
print(f"Stage 113 build successful! rel.self size={rel_self.stat().st_size} bytes, sha256={sha(rel_self)}")

objects = {n: sha(out / n) for n in reused_names + ['sh3_code_0.o', 'sh3_dispatch_table.o', 'sh4.o']}

manifest = dict(
    stage="stage113",
    description="Stage 113 Peak Frame Focus: 20 New Superblocks (294 functions, 39,357 instructions) + Hot Fallback Fast Path",
    rel_self_size=rel_self.stat().st_size,
    rel_self_sha256=sha(rel_self),
    defines=defines,
    object_sha256=objects
)
(out / 'validation_manifest.json').write_text(json.dumps(manifest, indent=2))
print("Saved validation manifest for Stage 113.")
