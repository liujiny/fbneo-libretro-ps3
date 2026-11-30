#!/usr/bin/env python3
"""Stage 110: Peak Frame Time & Disk Stutter Elimination.

- Recompiles libretro.cpp (disables synchronous dev_hdd0 trigger checks).
- Recompiles ps3_benchmark.cpp (records max frame number and phase breakdown, excludes savestate I/O frames).
- Reuses Stage 109 boss superblocks and all driver/device objects.
- Links rel.self and generates validation manifest.
"""
import os, sys, json, hashlib, shutil, subprocess
from pathlib import Path

ROOT = Path('/home/humor/src/fbneo-libretro-ps3')
os.chdir(ROOT)

stage109_dir = ROOT / 'build-cellsdk-stage109-boss-clean-v1-20261117'
out = ROOT / 'build-cellsdk-stage110-peak-clean-v1-20261117'

sha = lambda p: hashlib.sha256(Path(p).read_bytes()).hexdigest()

if out.exists():
    shutil.rmtree(out)
out.mkdir(parents=True, exist_ok=False)

m109 = json.loads((stage109_dir / 'validation_manifest.json').read_text())

reused_names = [
    'epic12.o',
    'cv1k_runtime.o',
    'd_cv1k.o',
    'ps3_video_decouple.o',
    'retro_memory.o',
    'serflash.o',
    'sh4.o',
    'sh3_code_0.o',
    'sh3_dispatch_table.o'
]

for name in reused_names:
    src_obj = stage109_dir / name
    assert sha(src_obj) == m109['object_sha256'][name], f"Object {name} hash mismatch"
    shutil.copy2(src_obj, out / name)

shutil.copy2(stage109_dir / 'epic12_spu.elf', out / 'epic12_spu.elf')
print("Reused Stage 109 objects and SPU assets copied successfully.")

rel_out = out.relative_to(ROOT)
defines = m109['defines']
defines = defines.replace('build-cellsdk-stage109-boss-clean-v1-20261117', str(rel_out))

specs = [
    "src/burner/libretro/libretro.cpp:libretro.o",
    "src/burner/libretro/ps3_benchmark.cpp:ps3_benchmark.o"
]

print(f"Compiling Stage 110 in {out} ...")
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
print(f"Stage 110 build successful! rel.self size={rel_self.stat().st_size} bytes, sha256={sha(rel_self)}")

manifest = {
    'stage': 'stage110',
    'description': 'Stage 110 Peak frame time & disk latency elimination build',
    'rel_self_size': rel_self.stat().st_size,
    'rel_self_sha256': sha(rel_self),
    'defines': defines,
    'object_sha256': {name: sha(out / name) for name in reused_names + ['libretro.o', 'ps3_benchmark.o']}
}
(out / 'validation_manifest.json').write_text(json.dumps(manifest, indent=2))
print("Saved validation manifest.")
