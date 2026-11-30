#!/usr/bin/env python3
"""Stage 100: Full VRAM STA3 streaming savestates.

Recompiles retro_memory.cpp and libretro.cpp.
Reuses all other objects from Stage 99.
"""
import os, sys, json, hashlib, shutil, subprocess
from pathlib import Path

ROOT = Path('/home/humor/src/fbneo-libretro-ps3')
base_dir = ROOT / 'build-cellsdk-stage99-flash-clean-v1-20261116'
out = ROOT / 'build-cellsdk-stage100-savestate-clean-v1-20261116'

sha = lambda p: hashlib.sha256(Path(p).read_bytes()).hexdigest()

if out.exists():
    backup = out.with_name(out.name + '-before-sta3')
    assert not backup.exists(), f"Backup already exists: {backup}"
    out.rename(backup)
out.mkdir(parents=True, exist_ok=False)

m_base = json.loads((base_dir / 'validation_manifest.json').read_text())
assert sha(base_dir / 'rel.self') == m_base['self_sha256']

reused_names = [
    'epic12.o',
    'cv1k_runtime.o',
    'd_cv1k.o',
    'sh4.o',
    'ps3_video_decouple.o',
    'sh3_dispatch_table.o',
    'sh3_code_0.o',
    'serflash.o'
]

for name in reused_names:
    src_obj = base_dir / name
    assert sha(src_obj) == m_base['object_sha256'][name], f"Object {name} hash mismatch"
    shutil.copy2(src_obj, out / name)

shutil.copy2(base_dir / 'epic12_spu.elf', out / 'epic12_spu.elf')
print("Reused objects and SPU assets copied successfully from Stage 99.")

rel_out = out.relative_to(ROOT)
defines = m_base['defines']
defines = defines.replace('build-cellsdk-stage99-flash-clean-v1-20261116', str(rel_out))

specs = [
    "src/burner/libretro/retro_memory.cpp:retro_memory.o",
    "src/burner/libretro/libretro.cpp:libretro.o",
    "src/burner/libretro/ps3_benchmark.cpp:ps3_benchmark.o"
]

print(f"Compiling Stage 100 in {out} ...")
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

objects = {n: sha(out / n) for n in reused_names + ['retro_memory.o', 'libretro.o', 'ps3_benchmark.o']}
print("Stage 100 objects generated successfully.")

manifest = dict(
    state_stream_sha256=sha(ROOT / 'src/burner/libretro/ps3_bench_state_stream.h'),
    base=str(base_dir),
    experiment="Stage 100: Full VRAM STA3 streaming savestates",
    compile_specs=specs,
    defines=defines,
    compiler_flags=m_base['compiler_flags'],
    object_sha256=objects,
    spu_elf_sha256=sha(out / 'epic12_spu.elf'),
    self_sha256=sha(out / 'rel.self'),
    self_bytes=(out / 'rel.self').stat().st_size,
    status='BUILT_NOT_DEPLOYED'
)

(out / 'validation_manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
print(f"Stage 100 build complete: {out / 'rel.self'}")
print(f"  SHA256: {manifest['self_sha256']}")
print(f"  Bytes:  {manifest['self_bytes']}")
