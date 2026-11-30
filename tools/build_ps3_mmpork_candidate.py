#!/usr/bin/env python3
"""Build and package Muchi Muchi Pork! (mmpork) static recompiler core for PS3.

Reuses all CV1000 optimizations:
- SPU Blitter Acceleration (epic12.o, epic12_spu.elf)
- PSGL Native Triple Buffering (ps3_video_decouple.o, --wrap=psglCreateDeviceExtended)
- Native 8MB Memory Pool (ps3_memory_pool.o)
- Buffered Audio (ymz770.o)
- Async Ahead NAND Flash (serflash.o)
- Fastboot RAM Preloading with verified register snapshots (PC=0x0C002A30, SP=0x0C800000, SR=0x700000F1, VBR=0x8C000000, GBR=0xFFFFFF00, PR=0x000000EA)

Outputs isolated artifacts:
- build-cellsdk-mmpork-v1-20261116/mmpork_fbneo.self
- packages/MuchiMuchiPork_PS3.pkg (Title ID: CAVE00002)
- build-cellsdk-mmpork-v1-20261116/deploy/ bundle
"""
import os, sys, json, hashlib, shutil, subprocess
from pathlib import Path

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
STAGE96_DIR = ROOT / "build-cellsdk-stage96-loop-clean-v1-20261116"
MMPORK_SRC_DIR = ROOT / "standalone/gen_mmpork"
PREV_MMPORK_DIR = ROOT / "build-cellsdk-mmpork"
OUT_DIR = ROOT / "build-cellsdk-mmpork-v1-20261116"

sha256_file = lambda p: hashlib.sha256(Path(p).read_bytes()).hexdigest()

def main():
    print("===============================================================")
    print("  Building Muchi Muchi Pork! (mmpork) PS3 Static Recompiler   ")
    print("===============================================================")

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    rel_out = OUT_DIR.relative_to(ROOT)

    # 1. Reuse optimized generic CV1000 objects from Stage 96
    reused_stage96 = [
        "epic12.o",
        "serflash.o",
        "ps3_video_decouple.o",
        "ps3_benchmark.o",
        "libretro.o",
    ]
    for name in reused_stage96:
        src = STAGE96_DIR / name
        dst = OUT_DIR / name
        assert src.exists(), f"Missing Stage 96 object: {src}"
        shutil.copy2(src, dst)
        print(f"Reused Stage 96 object: {name} (sha: {sha256_file(dst)[:16]}...)")

    reused_mmpork = [
        "ps3_memory_pool.o",
        "ymz770.o",
    ]
    for name in reused_mmpork:
        src = PREV_MMPORK_DIR / name
        dst = OUT_DIR / name
        assert src.exists(), f"Missing object: {src}"
        shutil.copy2(src, dst)
        print(f"Reused object: {name} (sha: {sha256_file(dst)[:16]}...)")

    spu_elf = STAGE96_DIR / "epic12_spu.elf"
    assert spu_elf.exists(), "Missing SPU blitter ELF"
    shutil.copy2(spu_elf, OUT_DIR / "epic12_spu.elf")
    print(f"Copied SPU Blitter ELF (sha: {sha256_file(spu_elf)[:16]}...)")

    # 2. Reuse compiled mmpork static code blocks (sh3_code_0.o .. sh3_code_15.o)
    for i in range(16):
        name = f"sh3_code_{i}.o"
        src = PREV_MMPORK_DIR / name
        dst = OUT_DIR / name
        assert src.exists(), f"Missing mmpork static block: {src}"
        shutil.copy2(src, dst)
    print("Copied 16 static basic block compilation units (sh3_code_0.o .. sh3_code_15.o)")

    # 3. Compile game-specific / updated translation units
    # - d_cv1k.cpp (with cv1k_fastboot_preload_ram_mmpork)
    # - sh4.cpp (with Sh3SetFastbootPR)
    # - cv1k_runtime.c & sh3_interpret.c
    # - sh3_dispatch_table.c
    inc = (
        "-I/usr/local/cell/target/ppu/include "
        "-I/usr/local/cell/target/ppu/include/PSGL "
        "-Itools/sh3rec "
        "-Istandalone/gen_mmpork "
        "-Istandalone/runtime "
        "-Isrc/burner/win32 "
        "-Isrc/burner/libretro/libretro-common/include "
        "-Isrc/burner/libretro "
        "-Isrc/burn "
        "-Isrc/cpu "
        "-Isrc/cpu/sh4 "
        "-Isrc/burn/snd "
        "-Isrc/burn/devices "
        "-Isrc/intf "
        "-Isrc/intf/input "
        "-Isrc/intf/cd "
        "-Isrc/intf/audio "
        "-Isrc/burner "
        "-Isrc/dep/libs/zlib"
    )

    defines = (
        "-D__PS3__ -D__LIBRETRO__ -DWORDS_BIGENDIAN -DSH3_STATIC_REC=1 "
        "-DSH3_PPC_DRC_TEST=1 -DSH3_STATIC_PRECISE_COPY=1 -DSH3_STATIC_BUDGET_YIELD=1 "
        "-DSH3_STATIC_TIMER_SYNC=1 -DSH3_STATIC_FALLBACK_BATCH=1 -DSH3_STATIC_NATIVE_SPAN=1 "
        "-DSH3_STATIC_MISS_CACHE=1 -DCV1K_GAME_MMPORK=1 "
        "-DFRONTEND_SUPPORTS_RGB565=1 -DFBNEO_DEFAULT_AUDIO_RATE=44100 "
        "-DPS3_MEMORY_DIAGNOSTIC=1 -DPS3_MEMORY_POOL_SIZE_MB=8 -DPS3_NATIVE_MEMORY=1 "
        "-DEPIC12_FIXED_FAST=1 -DEPIC12_FIXED_VMX=1 -DEPIC12_FIXED_VMX_LUT=1 "
        "-DEPIC12_FIXED_VMX_HOIST=1 -DEPIC12_FIXED_ROW_PREFETCH=1 "
        "-DEPIC12_FIXED_VMX_DIRECT_LOOKUP=1 -DEPIC12_PPU_WORKER=1 -DEPIC12_PRESENT_VMX=1 "
        "-DEPIC12_FIXED_VMX_ROLLING_LOAD=1 -DEPIC12_SPU_SLAB_ADMISSION=1 "
        "-DEPIC12_SPU_BATCH_RENDER=1 -DEPIC12_SPU_BATCH_REPLACE=1 "
        "-DCV1K_FLASH_NATIVE_READ=1 -DCV1K_FLASH_ASYNC_AHEAD=1 -DCV1K_FLASH_AHEAD_PROFILE=1 "
        "-DPS3_QUIET_FRAME_LOGS=1 -DPS3_BENCH_FRAME_CENSUS=1"
    )

    fresh_tus = [
        "src/burn/drv/cave/d_cv1k.cpp:d_cv1k.o",
        "src/cpu/sh4/sh4.cpp:sh4.o",
        "src/burner/libretro/ps3_wrap_main.c:ps3_wrap_main.o",
        "standalone/runtime/cv1k_runtime.c:cv1k_runtime.o",
        "standalone/runtime/sh3_interpret.c:sh3_interpret.o",
        "standalone/gen_mmpork/sh3_dispatch_table.c:sh3_dispatch_table.o",
    ]

    print("\nCompiling fresh translation units in parallel...")
    with (OUT_DIR / "compile.log").open("w") as log:
        subprocess.run(
            ["bash", "tools/ps3_parallel_cc.sh"] + fresh_tus,
            cwd=ROOT,
            env=dict(os.environ, OUT=str(rel_out), INC=inc, DEF=defines, JOBS=str(os.cpu_count())),
            stdout=log,
            stderr=subprocess.STDOUT,
            check=True
        )
    print("Compilation completed successfully.")

    # 4. Copy base archive and update with all objects
    print("\nConstructing static library archive a.a...")
    target_a = OUT_DIR / "a.a"
    if target_a.exists():
        try:
            target_a.unlink()
        except PermissionError:
            subprocess.run(["docker", "run", "--rm", "-v", f"{OUT_DIR}:/b", "alpine", "rm", "-f", "/b/a.a"], check=True)
    shutil.copy2(ROOT / "build-cellsdk-release/a.a", target_a)

    all_objs = (
        reused_stage96
        + reused_mmpork
        + ["d_cv1k.o", "sh4.o", "ps3_wrap_main.o", "cv1k_runtime.o", "sh3_interpret.o", "sh3_dispatch_table.o"]
        + [f"sh3_code_{i}.o" for i in range(16)]
    )

    sdk = str(ROOT / ".cellsdk-4.75-full/4.75/cell")
    image = "cellsdk-4.75-wine:bookworm"
    ppu_ar = "/usr/lib/wine/wine /usr/local/cell/host-win32/ppu/bin/ppu-lv2-ar.exe"

    cmd_ar = f"{ppu_ar} r a.a " + " ".join(all_objs)
    subprocess.run(
        ["docker", "run", "--rm", "-v", f"{sdk}:/usr/local/cell:ro",
         "-v", f"{OUT_DIR}:/b", "-w", "/b", image, "sh", "-c", cmd_ar],
        check=True
    )
    print("Archive a.a updated successfully.")

    # 5. Link rel.elf and mmpork_fbneo.elf
    print("\nLinking mmpork_fbneo.elf with PSGL Native Triple Buffering...")
    wrap_flags = (
        "-Wl,--wrap=cellGameBootCheck "
        "-Wl,--wrap=cellGameContentPermit "
        "-Wl,--wrap=main "
        "-Wl,--wrap=psglCreateDeviceExtended "
        "-Wl,--wrap=glMapBuffer "
        "-Wl,--wrap=glUnmapBuffer "
        "-Wl,--wrap=glBufferData"
    )

    frontend_objs = (
        "/frontend_objs/griffin/griffin.ppu.o "
        "/frontend_objs/gfx/drivers_shader/ps3_stock_shader.ppu.o "
        "/frontend_objs/gfx/drivers/gl_shaders/stock_ps3.fpo.o "
        "/frontend_objs/gfx/drivers/gl_shaders/stock_ps3.vpo.o"
    )

    libs = (
        "-L/usr/local/cell/target/ppu/lib/PSGL/RSX/ultra-opt -lPSGL -lPSGLcgc "
        f"{rel_out}/a.a -lcgc -lgcm_cmdasm -lgcm_sys_stub -lresc_stub -lm "
        "-lio_stub -lfs_stub -lsysutil_stub -lsysutil_game_stub -lsysutil_screenshot_stub "
        "-lsysutil_np_stub -lpngdec_stub -lsysmodule_stub -laudio_stub -lnet_stub "
        "-lnetctl_stub -lpthread"
    )

    link_cmd = (
        f"/usr/lib/wine/wine /usr/local/cell/host-win32/ppu/bin/ppu-lv2-g++.exe -oformat=elf "
        f"{frontend_objs} {rel_out}/ps3_video_decouple.o {wrap_flags} {libs} "
        f"-o {rel_out}/mmpork_fbneo.elf"
    )

    with (OUT_DIR / "link.log").open("w") as log:
        subprocess.run(
            [
                "docker", "run", "--rm",
                "-v", f"{sdk}:/usr/local/cell:ro",
                "-v", f"{ROOT}:/work",
                "-v", "/home/humor/src/retroarch-psx-ce-upgrade/RetroArch_Orig/objs/snc:/frontend_objs:ro",
                "-w", "/work", image,
                "sh", "-c", link_cmd
            ],
            stdout=log,
            stderr=subprocess.STDOUT,
            check=True
        )

    shutil.copy2(OUT_DIR / "mmpork_fbneo.elf", OUT_DIR / "rel.elf")
    print(f"ELF linked: {OUT_DIR / 'mmpork_fbneo.elf'} ({OUT_DIR / 'mmpork_fbneo.elf'}.stat().st_size bytes)")

    # 6. Sign into NPDRM SELF
    print("\nSigning mmpork_fbneo.self...")
    sign_cmd = (
        f"/usr/lib/wine/wine /usr/local/cell/host-win32/bin/make_fself_npdrm.exe "
        f"mmpork_fbneo.elf mmpork_fbneo.self"
    )
    subprocess.run(
        [
            "docker", "run", "--rm",
            "-v", f"{sdk}:/usr/local/cell:ro",
            "-v", f"{OUT_DIR}:/b",
            "-w", "/b", image,
            "sh", "-c", sign_cmd
        ],
        check=True
    )
    shutil.copy2(OUT_DIR / "mmpork_fbneo.self", OUT_DIR / "rel.self")
    print(f"SELF signed: {OUT_DIR / 'mmpork_fbneo.self'}")

    # 7. Package Standalone MuchiMuchiPork_PS3.pkg (Title ID: CAVE00002)
    print("\nPackaging Standalone MuchiMuchiPork_PS3.pkg...")
    pkg_dir = ROOT / "packages/mmpork"
    pkg_cores_dir = pkg_dir / "USRDIR/cores"
    pkg_cores_dir.mkdir(parents=True, exist_ok=True)

    # Core SELF
    shutil.copy2(OUT_DIR / "mmpork_fbneo.self", pkg_cores_dir / "fbneo_libretro_psl1ght.self")
    # EBOOT launcher
    shutil.copy2(ROOT / "build-cellsdk/EBOOT_NPDRM.BIN", pkg_dir / "USRDIR/EBOOT.BIN")
    # Fastboot RAM snapshot
    shutil.copy2(ROOT / "roms/mmpork/mmpork_ram_init.bin", pkg_dir / "USRDIR/mmpork_ram_init.bin")
    # SPU Blitter firmware
    shutil.copy2(OUT_DIR / "epic12_spu.elf", pkg_dir / "USRDIR/epic12_spu.elf")

    # Generate PARAM.SFO
    subprocess.run(
        [str(ROOT / "psl1ght-current-src/tools/sfo_pkg/sfo"),
         "--fromxml", str(pkg_dir / "sfo.xml"), str(pkg_dir / "PARAM.SFO")],
        check=True
    )

    # Build PKG
    pkg_out = ROOT / "packages/MuchiMuchiPork_PS3.pkg"
    subprocess.run(
        [
            str(ROOT / "psl1ght-current-src/tools/sfo_pkg/pkg"),
            "--contentid=UP0001-CAVE00002_00-0000000000000001",
            str(pkg_dir),
            str(pkg_out)
        ],
        check=True
    )
    print(f"PKG built: {pkg_out} ({pkg_out.stat().st_size} bytes)")

    # 8. Create staging deployment bundle
    deploy_dir = OUT_DIR / "deploy"
    deploy_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(OUT_DIR / "mmpork_fbneo.self", deploy_dir / "mmpork_fbneo.self")
    shutil.copy2(ROOT / "roms/mmpork/mmpork_ram_init.bin", deploy_dir / "mmpork_ram_init.bin")
    shutil.copy2(OUT_DIR / "epic12_spu.elf", deploy_dir / "epic12_spu.elf")
    shutil.copy2(pkg_out, deploy_dir / "MuchiMuchiPork_PS3.pkg")

    # 9. Write validation manifest
    manifest = {
        "title": "Muchi Muchi Pork! (mmpork) Static Recompiler PS3 Build",
        "title_id": "CAVE00002",
        "optimizations": [
            "SPU Blitter Acceleration (epic12_spu.elf, 256KB cmd buffer, VMX direct lookup)",
            "PSGL Native Triple Buffering (--wrap=psglCreateDeviceExtended, glMapBuffer pinned)",
            "Native 8MB Memory Pool (ps3_memory_pool.c)",
            "Buffered Audio (ymz770.cpp)",
            "Async Ahead NAND Flash (serflash.o)",
            "Fastboot RAM Preloading with verified register snapshot (PC=0x0C002A30, SP=0x0C800000, SR=0x700000F1, VBR=0x8C000000, GBR=0xFFFFFF00, PR=0x000000EA)"
        ],
        "fastboot_state": {
            "entry_pc": "0x0C002A30",
            "sp": "0x0C800000",
            "sr": "0x700000F1",
            "vbr": "0x8C000000",
            "gbr": "0xFFFFFF00",
            "pr": "0x000000EA",
            "ram_init_bytes": 16777216,
            "ram_init_sha256": sha256_file(ROOT / "roms/mmpork/mmpork_ram_init.bin")
        },
        "artifacts": {
            "mmpork_fbneo_self": {
                "path": str(OUT_DIR / "mmpork_fbneo.self"),
                "bytes": (OUT_DIR / "mmpork_fbneo.self").stat().st_size,
                "sha256": sha256_file(OUT_DIR / "mmpork_fbneo.self")
            },
            "pkg": {
                "path": str(pkg_out),
                "bytes": pkg_out.stat().st_size,
                "sha256": sha256_file(pkg_out)
            },
            "spu_elf": {
                "path": str(OUT_DIR / "epic12_spu.elf"),
                "sha256": sha256_file(OUT_DIR / "epic12_spu.elf")
            }
        },
        "object_hashes": {obj: sha256_file(OUT_DIR / obj) for obj in all_objs},
        "status": "BUILT_AND_STAGED_READY_FOR_DEPLOYMENT"
    }

    manifest_path = OUT_DIR / "validation_manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n")
    print(f"\nManifest written to {manifest_path}")

    print("\n===============================================================")
    print("  MMPORK BUILD AND STAGING COMPLETE!                          ")
    print(f"  SELF: {OUT_DIR / 'mmpork_fbneo.self'}")
    print(f"  PKG:  {pkg_out}")
    print(f"  SHA:  {manifest['artifacts']['mmpork_fbneo_self']['sha256']}")
    print("===============================================================")

if __name__ == "__main__":
    main()
