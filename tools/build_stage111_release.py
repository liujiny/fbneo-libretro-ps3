#!/usr/bin/env python3
"""Stage 111: Build Reclaimed Memory & Top 15 Boss Superblocks Release.

- Recompiles epic12.cpp (eliminates 2.16 MB BSS scratch buffers).
- Recompiles sh3_code_0.c and sh3_dispatch_table.c from stage111_focused_sources.
- Incorporates 10.56 MB total BSS memory reclaim from a.a (e132xs.o 8.0MB, tlcs900.o 0.5MB, epic12.o 2.06MB).
- Reuses verified libretro.o and ps3_benchmark.o from Stage 110.
- Reuses other core objects from Stage 110.
"""
import os, sys, json, hashlib, shutil, subprocess
from pathlib import Path

ROOT = Path('/home/humor/src/fbneo-libretro-ps3')
os.chdir(ROOT)

stage110_dir = ROOT / 'build-cellsdk-stage110-peak-clean-v1-20261117'
source_dir = ROOT / 'reports/bench/stage111_focused_sources_20261117'
out = ROOT / 'build-cellsdk-stage111-reclaim-v1-20261117'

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
    'sh4.o'
]

for name in reused_names:
    src_obj = stage110_dir / name
    assert sha(src_obj) == m110['object_sha256'][name], f"Object {name} hash mismatch"
    shutil.copy2(src_obj, out / name)

shutil.copy2(stage110_dir / 'epic12_spu.elf', out / 'epic12_spu.elf')
shutil.copy2(ROOT / 'build-cellsdk-stage91-decouple-v1-20261116/epic12_spu_image.h', out / 'epic12_spu_image.h')
print("Reused objects and SPU assets copied successfully from Stage 110.")

rel_out = out.relative_to(ROOT)
defines = m110['defines']
defines = defines.replace('build-cellsdk-stage110-peak-clean-v1-20261117', str(rel_out))
defines = defines.replace('reports/bench/stage109_focused_sources_20261117', str(source_dir.relative_to(ROOT)))

specs = [
    "src/burn/devices/epic12.cpp:epic12.o",
    f"{source_dir.relative_to(ROOT)}/sh3_code_0.c:sh3_code_0.o",
    f"{source_dir.relative_to(ROOT)}/sh3_dispatch_table.c:sh3_dispatch_table.o"
]

print(f"Compiling Stage 111 in {out} ...")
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
print(f"Stage 111 build successful! rel.self size={rel_self.stat().st_size} bytes, sha256={sha(rel_self)}")

objects = {n: sha(out / n) for n in reused_names + ['epic12.o', 'sh3_code_0.o', 'sh3_dispatch_table.o']}

manifest = dict(
    stage="stage111",
    description="Stage 111 10.56MB Memory Reclaim & Top 15 Boss Superblocks Coverage (274 functions, 32,631 total instructions)",
    rel_self_size=rel_self.stat().st_size,
    rel_self_sha256=sha(rel_self),
    defines=defines,
    object_sha256=objects
)
(out / 'validation_manifest.json').write_text(json.dumps(manifest, indent=2))
print("Saved validation manifest.")
