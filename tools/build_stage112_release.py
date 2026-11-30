#!/usr/bin/env python3
"""Stage 112: Final VRAM Slab Ceiling (112 slabs / 12MB threshold) + Reclaimed BSS + 274 Boss Superblocks Release.

- Recompiles epic12.cpp with 112 slab ceiling and 12MB user free cutoff, plus RSX safety guard in on-demand get_write_row.
- Recompiles sh4.cpp to ensure battle functions and miss recording are tightly integrated.
- Reuses verified sh3_code_0.o (32,631 instructions, top 15 Boss superblocks) and sh3_dispatch_table.o (274 functions) from Stage 111.
- Retains 11.33 MB BSS reclaim in a.a (e132xs.o 8.0MB, tlcs900.o 0.5MB, epic12.o 2.06MB).
- Reuses verified libretro.o, ps3_benchmark.o, and runtime objects.
"""
import os, sys, json, hashlib, shutil, subprocess
from pathlib import Path

ROOT = Path('/home/humor/src/fbneo-libretro-ps3')
os.chdir(ROOT)

stage110_dir = ROOT / 'build-cellsdk-stage110-peak-clean-v1-20261117'
stage111_dir = ROOT / 'build-cellsdk-stage111-reclaim-v1-20261117'
source_dir = ROOT / 'reports/bench/stage111_focused_sources_20261117'
out = ROOT / 'build-cellsdk-stage112-final-margin-v1-20261117'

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
    'sh3_code_0.o',
    'sh3_dispatch_table.o',
    'a.a'
]

for name in reused_names:
    src_obj = stage111_dir / name
    assert src_obj.exists(), f"Object {name} missing in {stage111_dir}"
    shutil.copy2(src_obj, out / name)

shutil.copy2(stage111_dir / 'epic12_spu.elf', out / 'epic12_spu.elf')
shutil.copy2(stage111_dir / 'epic12_spu_image.h', out / 'epic12_spu_image.h')
print("Reused objects, a.a, and SPU assets copied successfully from Stage 111.")

rel_out = out.relative_to(ROOT)
defines = m110['defines']
defines = defines.replace('build-cellsdk-stage110-peak-clean-v1-20261117', str(rel_out))
defines = defines.replace('reports/bench/stage109_focused_sources_20261117', str(source_dir.relative_to(ROOT)))

specs = [
    "src/burn/devices/epic12.cpp:epic12.o",
    "src/cpu/sh4/sh4.cpp:sh4.o"
]

print(f"Compiling Stage 112 (epic12.o and sh4.o) in {out} ...")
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
print(f"Stage 112 build successful! rel.self size={rel_self.stat().st_size} bytes, sha256={sha(rel_self)}")

objects = {n: sha(out / n) for n in reused_names + ['epic12.o', 'sh4.o']}

manifest = dict(
    stage="stage112",
    description="Stage 112 VRAM Slab Ceiling (112 slabs) & BSS Reclaim & 274 Boss Superblocks Coverage",
    rel_self_size=rel_self.stat().st_size,
    rel_self_sha256=sha(rel_self),
    defines=defines,
    object_sha256=objects
)
(out / 'validation_manifest.json').write_text(json.dumps(manifest, indent=2))
print("Saved validation manifest for Stage 112.")
