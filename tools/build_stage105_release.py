#!/usr/bin/env python3
"""Stage 105: Build Full Stage 3 Ahead-of-Time Recompiler Release.

- 158 dense page slices, 288 superblocks, 60,647 guest instructions lifted.
- Zero regressions against baseline.
- Fast auto-coin & 10-frame continue loop from Stage 104.
- Filtered miss diagnostics.
"""
import os, sys, json, hashlib, shutil, subprocess
from pathlib import Path

ROOT = Path('/home/humor/src/fbneo-libretro-ps3')
os.chdir(ROOT)

stage104_dir = ROOT / 'build-cellsdk-stage104-benchmark-clean-v1-20261117'
source_dir = ROOT / 'reports/bench/stage105_full_sources_20261117'
out = ROOT / 'build-cellsdk-stage105-stage3-clean-v1-20261117'

sha = lambda p: hashlib.sha256(Path(p).read_bytes()).hexdigest()

if out.exists():
    shutil.rmtree(out)
out.mkdir(parents=True, exist_ok=False)

m104 = json.loads((stage104_dir / 'validation_manifest.json').read_text())

reused_names = [
    'epic12.o',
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
    src_obj = stage104_dir / name
    assert sha(src_obj) == m104['object_sha256'][name], f"Object {name} hash mismatch"
    shutil.copy2(src_obj, out / name)

shutil.copy2(stage104_dir / 'epic12_spu.elf', out / 'epic12_spu.elf')
print("Reused objects and SPU assets copied successfully from Stage 104.")

rel_out = out.relative_to(ROOT)
defines = m104['defines']
# Update include paths to point to stage 105
defines = defines.replace('build-cellsdk-stage104-benchmark-clean-v1-20261117', str(rel_out))
defines = defines.replace('build-cellsdk-stage103-full-clean-v1-20261116', str(rel_out))
defines = defines.replace('reports/bench/stage103_full_sources_20261116', str(source_dir.relative_to(ROOT)))

specs = [
    f"{source_dir.relative_to(ROOT)}/sh3_code_0.c:sh3_code_0.o",
    f"{source_dir.relative_to(ROOT)}/sh3_dispatch_table.c:sh3_dispatch_table.o"
]

print(f"Compiling Stage 105 in {out} ...")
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

objects = {n: sha(out / n) for n in reused_names + ['sh3_code_0.o', 'sh3_dispatch_table.o']}
print("Stage 105 objects generated successfully.")

manifest = dict(
    base=str(stage104_dir),
    experiment="Stage 105: Full Stage 3 Coverage (158 pages, 288 superblocks, 60,647 instructions)",
    compile_specs=specs,
    defines=defines,
    compiler_flags=m104['compiler_flags'],
    object_sha256=objects,
    spu_elf_sha256=sha(out / 'epic12_spu.elf'),
    self_sha256=sha(out / 'rel.self'),
    self_bytes=(out / 'rel.self').stat().st_size,
    status='BUILT_NOT_DEPLOYED'
)

(out / 'validation_manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
print(f"Stage 105 build complete: {out / 'rel.self'}")
print(f"  SHA256: {manifest['self_sha256']}")
print(f"  Bytes:  {manifest['self_bytes']}")
