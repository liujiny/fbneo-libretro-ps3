#!/usr/bin/env python3
"""Build and package Muchi Muchi Pork! (mmpork) Static Recompiler with full Stage 117+ Pipeline Optimizations:
1. 11.33 MB BSS Reclaim (Pruned a.a from Stage 117) -> User memory expands to ~16 MB.
2. 112 SPU Slab Ceiling + 12MB Cutoff (epic12.o + epic12_spu.elf).
3. PSGL Native Triple Buffering (ps3_video_decouple.o + wraps).
4. Inline Direct Decoder / Hot Fallback (-DSH3_STATIC_NATIVE_HOT=1 -DSH3_HOT_FALLBACK_TEST=1).
5. Fastboot RAM Preloading with verified register snapshots.
6. Seamless Salamander Boot Flow:
   - EBOOT.BIN = 452,472 byte standard Salamander launcher
   - retroarch-salamander.cfg pointing to fbneo_libretro_psl1ght.self
   - ps3_wrap_main auto-injecting /dev_hdd0/ROMS/mmpork.zip on empty args (argc <= 1).
"""
import os, sys, json, hashlib, shutil, subprocess
from pathlib import Path

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
os.chdir(ROOT)

STAGE117_DIR = ROOT / "build-cellsdk-stage117-universal-v1-20261117"
MMPORK_SRC_DIR = ROOT / "standalone/gen_mmpork"
PREV_MMPORK_DIR = ROOT / "build-cellsdk-mmpork"
OUT_DIR = ROOT / "build-cellsdk-mmpork-optimized-v1-20261117"

sha256_file = lambda p: hashlib.sha256(Path(p).read_bytes()).hexdigest()

def main():
    print("=========================================================================")
    print("  Building Muchi Muchi Pork! (mmpork) Fully Optimized PS3 Core & PKG   ")
    print("=========================================================================")

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    rel_out = OUT_DIR.relative_to(ROOT)

    # 1. Reuse optimized generic CV1000 objects from Stage 117 (BSS reclaimed + SPU ceiling)
    reused_stage117 = [
        "epic12.o",
        "serflash.o",
        "ps3_video_decouple.o",
    ]
    for name in reused_stage117:
        src = STAGE117_DIR / name
        dst = OUT_DIR / name
        assert src.exists(), f"Missing Stage 117 object: {src}"
        shutil.copy2(src, dst)
        print(f"Reused Stage 117 object: {name} (sha: {sha256_file(dst)[:16]}...)")

    reused_mmpork = [
        "ymz770.o",
    ]
    for name in reused_mmpork:
        src = PREV_MMPORK_DIR / name
        dst = OUT_DIR / name
        assert src.exists(), f"Missing object: {src}"
        shutil.copy2(src, dst)
        print(f"Reused object: {name} (sha: {sha256_file(dst)[:16]}...)")

    spu_elf = STAGE117_DIR / "epic12_spu.elf"
    assert spu_elf.exists(), "Missing SPU blitter ELF"
    shutil.copy2(spu_elf, OUT_DIR / "epic12_spu.elf")
    shutil.copy2(STAGE117_DIR / "epic12_spu_image.h", OUT_DIR / "epic12_spu_image.h")
    print(f"Copied SPU Blitter ELF (sha: {sha256_file(spu_elf)[:16]}...)")

    # 2. Prepare compilation units: all 16 mmpork static code blocks + engine TUs
    fresh_tus = [
        "src/burn/burn.cpp:burn.o",
        "src/burn/drv/cave/d_cv1k.cpp:d_cv1k.o",
        "src/cpu/sh4/sh4.cpp:sh4.o",
        "src/burner/libretro/ps3_wrap_main.c:ps3_wrap_main.o",
        "src/burner/libretro/libretro.cpp:libretro.o",
        "src/burner/libretro/ps3_benchmark.cpp:ps3_benchmark.o",
        "src/burn/ps3_memory_pool.c:ps3_memory_pool.o",
        "standalone/runtime/cv1k_runtime.c:cv1k_runtime.o",
        "standalone/runtime/sh3_interpret.c:sh3_interpret.o",
        "standalone/gen_mmpork/sh3_dispatch_table.c:sh3_dispatch_table.o",
    ] + [f"standalone/gen_mmpork/sh3_code_{i}.c:sh3_code_{i}.o" for i in range(16)]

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
        "-Isrc/dep/libs/zlib "
        "-Isrc/dep/generated"
    )

    defines = (
        "-D__PS3__ -D__LIBRETRO__ -DWORDS_BIGENDIAN -DSH3_STATIC_REC=1 "
        "-DSH3_PPC_DRC_TEST=1 -DSH3_STATIC_PRECISE_COPY=0 -DSH3_STATIC_BUDGET_YIELD=1 "
        "-DSH3_STATIC_TIMER_SYNC=0 -DSH3_STATIC_FALLBACK_BATCH=1 -DSH3_STATIC_NATIVE_SPAN=1 "
        "-DSH3_STATIC_MISS_CACHE=1 -DCV1K_GAME_MMPORK=1 "
        "-DFRONTEND_SUPPORTS_RGB565=1 -DFBNEO_DEFAULT_AUDIO_RATE=44100 "
        "-DPS3_MEMORY_DIAGNOSTIC=1 -DPS3_MEMORY_POOL_SIZE_MB=8 -DPS3_NATIVE_MEMORY=1 "
        "-DEPIC12_FIXED_FAST=1 -DEPIC12_FIXED_VMX=1 -DEPIC12_FIXED_VMX_LUT=1 "
        "-DEPIC12_FIXED_VMX_HOIST=1 -DEPIC12_FIXED_ROW_PREFETCH=1 "
        "-DEPIC12_FIXED_VMX_DIRECT_LOOKUP=1 -DEPIC12_PPU_WORKER=1 -DEPIC12_PRESENT_VMX=1 "
        "-DEPIC12_FIXED_VMX_ROLLING_LOAD=1 -DEPIC12_SPU_SLAB_ADMISSION=1 "
        "-DEPIC12_SPU_BATCH_RENDER=1 -DEPIC12_SPU_BATCH_REPLACE=1 "
        "-DCV1K_FLASH_NATIVE_READ=1 -DCV1K_FLASH_ASYNC_AHEAD=1 -DCV1K_FLASH_AHEAD_PROFILE=1 "
        "-DPS3_QUIET_FRAME_LOGS=1 -DPS3_BENCH_FRAME_CENSUS=1 -DPS3_FLASH_IO_PROFILE=1 "
        "-DSH3_STATIC_NATIVE_HOT=1 -DSH3_HOT_FALLBACK_TEST=1"
    )

    print("\nCompiling fresh translation units in parallel...")
    with (OUT_DIR / "compile.log").open("w") as log:
        subprocess.run(
            ["bash", "tools/ps3_parallel_cc.sh"] + fresh_tus,
            cwd=ROOT,
            env=dict(os.environ, OUT=str(rel_out), INC=inc, DEF=defines, JOBS=str(os.cpu_count()), SKIP_EXISTING="1"),
            stdout=log,
            stderr=subprocess.STDOUT,
            check=True
        )
    print("Compilation completed successfully.")

    # 4. Use pruned a.a from Stage 117 (BSS reclaim) and update with mmpork objects
    print("\nConstructing static library archive a.a from pruned Stage 117 base...")
    target_a = OUT_DIR / "a.a"
    if target_a.exists():
        try:
            target_a.unlink()
        except:
            pass
    shutil.copy2(STAGE117_DIR / "a.a", target_a)

    all_objs = (
        reused_stage117
        + reused_mmpork
        + [
            "burn.o", "d_cv1k.o", "sh4.o", "ps3_wrap_main.o", "libretro.o", "ps3_benchmark.o",
            "ps3_memory_pool.o", "cv1k_runtime.o", "sh3_interpret.o", "sh3_dispatch_table.o"
        ]
        + [f"sh3_code_{i}.o" for i in range(16)]
    )

    sdk = str(ROOT / ".cellsdk-4.75-full/4.75/cell")
    image = "cellsdk-4.75-wine:bookworm"
    ppu_ar = "/usr/lib/wine/wine /usr/local/cell/host-win32/ppu/bin/ppu-lv2-ar.exe"

    cmd_ar = f"{ppu_ar} r a.a " + " ".join(all_objs) + " && chmod 666 a.a"
    subprocess.run(
        ["docker", "run", "--rm", "-v", f"{sdk}:/usr/local/cell:ro",
         "-v", f"{OUT_DIR}:/b", "-w", "/b", image, "sh", "-c", cmd_ar],
        check=True
    )
    print("Archive a.a updated successfully.")

    # 5. Link mmpork_fbneo.elf with PSGL Native Triple Buffering
    print("\nLinking mmpork_fbneo.elf with PSGL Native Triple Buffering...")
    wrap_flags = (
        "-Wl,--wrap=cellGameBootCheck "
        "-Wl,--wrap=cellGameContentPermit "
        "-Wl,--wrap=main "
        "-Wl,--wrap=content_save_state "
        "-Wl,--wrap=content_load_state "
        "-Wl,--wrap=psglCreateDeviceExtended "
        "-Wl,--wrap=glMapBuffer "
        "-Wl,--wrap=glUnmapBuffer "
        "-Wl,--wrap=glBufferData "
        "-Wl,--wrap=retroarch_fail "
        "-Wl,--wrap=exit"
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
        f"-o {rel_out}/mmpork_fbneo.elf && chmod 666 {rel_out}/mmpork_fbneo.elf"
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

    # Patch savestate wrap
    subprocess.run(["python3", "tools/patch_savestate_wrap.py", str(OUT_DIR / "mmpork_fbneo.elf")], check=True)
    shutil.copy2(OUT_DIR / "mmpork_fbneo.elf", OUT_DIR / "rel.elf")
    elf_path = OUT_DIR / "mmpork_fbneo.elf"
    print(f"ELF linked: {elf_path} ({elf_path.stat().st_size} bytes)")

    # 6. Sign into NPDRM SELF
    print("\nSigning mmpork_fbneo.self...")
    sign_cmd = (
        f"/usr/lib/wine/wine /usr/local/cell/host-win32/bin/make_fself_npdrm.exe "
        f"mmpork_fbneo.elf mmpork_fbneo.self && chmod 666 mmpork_fbneo.self"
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
    self_path = OUT_DIR / "mmpork_fbneo.self"
    shutil.copy2(self_path, OUT_DIR / "rel.self")
    print(f"SELF signed: {self_path} ({self_path.stat().st_size} bytes, sha256={sha256_file(self_path)})")

    # 7. Package Standalone MuchiMuchiPork_PS3.pkg with 452,472 byte Salamander Launcher
    print("\nPackaging Standalone MuchiMuchiPork_PS3.pkg with standard Salamander...")
    pkg_dir = ROOT / "packages/mmpork"
    pkg_cores_dir = pkg_dir / "USRDIR/cores"
    pkg_cores_dir.mkdir(parents=True, exist_ok=True)

    # Core SELF
    shutil.copy2(OUT_DIR / "mmpork_fbneo.self", pkg_cores_dir / "fbneo_libretro_psl1ght.self")
    # Standard Salamander EBOOT launcher (452,472 bytes)
    salamander_bin = ROOT / "reports/orig_salamander.bin"
    assert salamander_bin.stat().st_size == 452472
    shutil.copy2(salamander_bin, pkg_dir / "USRDIR/EBOOT.BIN")
    # Verified Salamander config
    (pkg_dir / "USRDIR/retroarch-salamander.cfg").write_bytes(
        b'libretro_path = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
    )
    # Fastboot RAM image for instantaneous boot to attract / game loop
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
    print(f"PKG built: {pkg_out} ({pkg_out.stat().st_size} bytes, sha256={sha256_file(pkg_out)})")

    # 8. Create staging deployment bundle
    deploy_dir = OUT_DIR / "deploy"
    deploy_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(OUT_DIR / "mmpork_fbneo.self", deploy_dir / "mmpork_fbneo.self")
    shutil.copy2(OUT_DIR / "epic12_spu.elf", deploy_dir / "epic12_spu.elf")
    shutil.copy2(ROOT / "roms/mmpork/mmpork_ram_init.bin", deploy_dir / "mmpork_ram_init.bin")
    shutil.copy2(pkg_out, deploy_dir / "MuchiMuchiPork_PS3.pkg")
    print(f"Deployment bundle created in {deploy_dir}")

if __name__ == "__main__":
    main()
