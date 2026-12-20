#!/usr/bin/env python3
"""Build experimental Muchi Muchi Pork! (CAVE00002) PS3 SELF & PKG combining:
- 4-SPU Split-on-Hazard (RAW+WAR) + 128B lock-line doorbell (EPIC12_SPU_BELL=1)
- 5th-SPU YMZ770C + MPEG AMM audio offload (YMZ770_SPU_OFFLOAD=1, YMZ770_SPU_ASYNC_FRAME=1)
- Preserves all 11,840 hot blocks & Release flags from build-cellsdk-mmpork-release/a.a
- Outputs isolated artifacts without overwriting production packages/MuchiMuchiPork_PS3.pkg:
    build-cellsdk-mmpork-spu5-exp/mmpork_libretro_psl1ght.self
    packages/MuchiMuchiPork_PS3_spu5_bell_exp.pkg
    /mnt/d/MuchiMuchiPork_PS3_spu5_bell_exp.pkg
"""
import hashlib
import os
import shutil
import subprocess
from pathlib import Path

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
REL_DIR = ROOT / "build-cellsdk-mmpork-release"
BASE_DIR = ROOT / "build-cellsdk-mmpork"
SPU_EPIC12_DIR = ROOT / "build-epic12-spu-bell"
SPU_YMZ_DIR = ROOT / "build-ymz770-spu"
OUT_DIR = ROOT / "build-cellsdk-mmpork-spu5-exp"
SDK = ROOT / ".cellsdk-4.75-full/4.75/cell"
IMAGE = "cellsdk-4.75-wine:bookworm"
PSL1GHT_IMAGE = "ps3dev-gcc13:rsxfix"
WINE = "/usr/lib/wine/wine"
PPU_BIN = "/usr/local/cell/host-win32/ppu/bin"
FRONTEND_OBJS_HOST = "/home/humor/src/retroarch-psx-ce-upgrade/RetroArch_Orig/objs/snc"


def hash_file(p: Path, algo: str) -> str:
    h = hashlib.new(algo)
    with open(p, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def main() -> None:
    os.chdir(ROOT)
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    rel_out = OUT_DIR.relative_to(ROOT)

    assert (REL_DIR / "a.a").exists(), "Missing build-cellsdk-mmpork-release/a.a"
    assert (REL_DIR / "ps3_video_decouple.o").exists(), "Missing ps3_video_decouple.o"

    if not (SPU_EPIC12_DIR / "epic12_spu_image.h").exists():
        subprocess.run(
            ["python3", "tools/build_epic12_spu.py", "--out", str(SPU_EPIC12_DIR), "--bell", "1", "--opt=-O2"],
            check=True,
        )
    if not (SPU_YMZ_DIR / "ymz770_spu_image.h").exists():
        subprocess.run(
            ["python3", "tools/build_ymz770_spu.py", "--out", str(SPU_YMZ_DIR), "--opt=-O2"],
            check=True,
        )

    shutil.copy2(REL_DIR / "ps3_video_decouple.o", OUT_DIR / "ps3_video_decouple.o")
    shutil.copy2(REL_DIR / "driverlist.h", OUT_DIR / "driverlist.h")
    shutil.copy2(SPU_EPIC12_DIR / "epic12_spu.elf", OUT_DIR / "epic12_spu.elf")
    shutil.copy2(SPU_EPIC12_DIR / "epic12_spu_image.h", OUT_DIR / "epic12_spu_image.h")
    shutil.copy2(SPU_YMZ_DIR / "ymz770_spu.elf", OUT_DIR / "ymz770_spu.elf")
    shutil.copy2(SPU_YMZ_DIR / "ymz770_spu_image.h", OUT_DIR / "ymz770_spu_image.h")

    fresh_tus = [
        "src/burn/drv/cave/d_cv1k.cpp:d_cv1k.o",
        "src/burn/devices/epic12.cpp:epic12.o",
        "src/burn/snd/ymz770.cpp:ymz770.o",
        "src/burn/snd/mpeg_audio.cpp:mpeg_audio.o",
    ]

    # Put rel_out first so epic12_spu_image.h (BELL=1) and ymz770_spu_image.h are resolved from OUT_DIR
    inc = " ".join([
        "-I/usr/local/cell/target/ppu/include",
        "-I/usr/local/cell/target/ppu/include/PSGL",
        f"-I{rel_out}",
        "-Ibuild-cellsdk-mmpork",
        "-Itools/sh3rec",
        "-Istandalone/gen_mmpork",
        "-Istandalone/runtime",
        "-Isrc/burner/win32",
        "-Isrc/burner/libretro/libretro-common/include",
        "-Isrc/burner/libretro",
        "-Isrc/burn",
        "-Isrc/cpu",
        "-Isrc/cpu/sh4",
        "-Isrc/burn/snd",
        "-Isrc/burn/devices",
        "-Isrc/intf",
        "-Isrc/intf/input",
        "-Isrc/intf/cd",
        "-Isrc/intf/audio",
        "-Isrc/burner",
        "-Isrc/dep/libs/zlib",
        "-Isrc/dep/generated",
    ])

    defines = " ".join([
        "-D__PS3__", "-D__LIBRETRO__", "-DWORDS_BIGENDIAN",
        "-DSH3_STATIC_REC=1", "-DSH3_PPC_DRC_TEST=1",
        "-DMMPORK_COMPACT_DISPATCH=1",
        "-DSH3_PPC_CACHE_BYTES=65536", "-DSH3_PPC_TABLE_SIZE=2048",
        "-DSH3_STATIC_PRECISE_COPY=0", "-DSH3_STATIC_BUDGET_YIELD=1",
        "-DSH3_STATIC_TIMER_SYNC=0", "-DSH3_STATIC_FALLBACK_BATCH=1",
        "-DSH3_STATIC_NATIVE_SPAN=1", "-DSH3_STATIC_MISS_CACHE=1",
        "-DCV1K_GAME_MMPORK=1",
        "-DMMPORK_FUSE_WORD_THRESHOLD=1", "-DMMPORK_FUSE_WORD_COMPARE=1", "-DMMPORK_BULK_BYTE_COPY=1",
        "-DFRONTEND_SUPPORTS_RGB565=1", "-DFBNEO_DEFAULT_AUDIO_RATE=44100",
        "-DPS3_MEMORY_DIAGNOSTIC=0",
        "-DPS3_MEMORY_POOL_SIZE_MB=8", "-DPS3_NATIVE_MEMORY=1",
        "-DEPIC12_FIXED_FAST=1", "-DEPIC12_FIXED_VMX=1", "-DEPIC12_FIXED_VMX_LUT=1",
        "-DEPIC12_FIXED_VMX_HOIST=1", "-DEPIC12_FIXED_ROW_PREFETCH=1",
        "-DEPIC12_FIXED_VMX_DIRECT_LOOKUP=1", "-DEPIC12_PPU_WORKER=1", "-DEPIC12_PRESENT_VMX=1",
        "-DEPIC12_FIXED_VMX_ROLLING_LOAD=1", "-DEPIC12_SPU_SLAB_ADMISSION=1",
        "-DEPIC12_SPU_BATCH_RENDER=1", "-DEPIC12_SPU_BATCH_REPLACE=1",
        "-DEPIC12_SPU_SOURCE_WEIGHT=1", "-DEPIC12_SPU_MODE6=1",
        "-DEPIC12_CACHE_SPU_ROWS=1", "-DEPIC12_FULL_SLAB_FAST_PATH=1",
        "-DEPIC12_SPU_WIDE_BATCH=1", "-DEPIC12_SPU_STRIP_DRAW=1", "-DE12_SPU_BATCH_CAP=304",
        "-DEPIC12_SPU_MULTI_WORKERS=4",
        "-DEPIC12_SPU_BELL=1",
        "-DYMZ770_SPU_OFFLOAD=1",
        "-DYMZ770_SPU_ASYNC_FRAME=1",
        "-DCV1K_FPS_STATS=1",
        "-DCV1K_FPS_TAG=mmpork_aot_spu5_bell",
        "-DEPIC12_FIXED_REVERSE_ALPHA=1", "-DEPIC12_FIXED_ADDITIVE=1",
        "-DCV1K_FLASH_NATIVE_READ=1",
        "-DCV1K_FLASH_RSX_CACHE=1", "-DCV1K_FLASH_RSX_WINDOW=1",
        "-DCV1K_FLASH_RSX_WINDOW_BYTES=983040", "-DCV1K_CACHE_SETS=64",
        "-DPS3_QUIET_FRAME_LOGS=1",
        "-DPS3_BENCH_FRAME_CENSUS=0",
        "-DPS3_FLASH_IO_PROFILE=0",
        "-DSH3_STATIC_NATIVE_HOT=1", "-DSH3_HOT_FALLBACK_TEST=1",
        "-fno-asynchronous-unwind-tables", "-fno-unwind-tables",
    ])

    print("=== [1/6] Compiling d_cv1k.o (FPS stats) + epic12.o (BELL=1) + ymz770.o (5th SPU) + mpeg_audio.o ===")
    env = dict(os.environ, OUT=str(rel_out), INC=inc, DEF=defines, JOBS=str(os.cpu_count()), SKIP_EXISTING="0")
    subprocess.run(["bash", "tools/ps3_parallel_cc.sh"] + fresh_tus, cwd=ROOT, env=env, check=True)

    print("=== [2/6] Updating archive a.a from release baseline ===")
    target_a = OUT_DIR / "a.a"
    if target_a.exists():
        target_a.unlink()
    shutil.copy2(REL_DIR / "a.a", target_a)
    ppu_ar = f"{WINE} {PPU_BIN}/ppu-lv2-ar.exe"
    subprocess.run(
        ["docker", "run", "--rm", "-v", f"{SDK}:/usr/local/cell:ro",
         "-v", f"{OUT_DIR}:/b", "-w", "/b", IMAGE, "sh", "-c",
         f"{ppu_ar} r a.a d_cv1k.o epic12.o ymz770.o mpeg_audio.o && chmod 666 a.a"],
        check=True,
    )

    print("=== [3/6] Linking mmpork_fbneo.elf & patching savestate wrap ===")
    wrap_flags = " ".join([
        "-Wl,--wrap=cellGameBootCheck", "-Wl,--wrap=cellGameContentPermit",
        "-Wl,--wrap=main", "-Wl,--wrap=content_save_state", "-Wl,--wrap=content_load_state",
        "-Wl,--wrap=psglCreateDeviceExtended", "-Wl,--wrap=glMapBuffer",
        "-Wl,--wrap=glUnmapBuffer", "-Wl,--wrap=glBufferData",
        "-Wl,--wrap=retroarch_fail", "-Wl,--wrap=exit",
    ])
    frontend_objs = " ".join([
        "/frontend_objs/griffin/griffin.ppu.o",
        "/frontend_objs/gfx/drivers_shader/ps3_stock_shader.ppu.o",
        "/frontend_objs/gfx/drivers/gl_shaders/stock_ps3.fpo.o",
        "/frontend_objs/gfx/drivers/gl_shaders/stock_ps3.vpo.o",
    ])
    libs = (
        f"-L/usr/local/cell/target/ppu/lib/PSGL/RSX/ultra-opt -lPSGL -lPSGLcgc "
        f"{rel_out}/a.a -lcgc -lgcm_cmdasm -lgcm_sys_stub -lresc_stub -lm "
        "-lio_stub -lfs_stub -lsysutil_stub -lsysutil_game_stub -lsysutil_screenshot_stub "
        "-lsysutil_np_stub -lpngdec_stub -lsysmodule_stub -laudio_stub -lnet_stub "
        "-lnetctl_stub -lpthread"
    )
    link_cmd = (
        f"{WINE} {PPU_BIN}/ppu-lv2-g++.exe -oformat=elf "
        f"{frontend_objs} {rel_out}/ps3_video_decouple.o {wrap_flags} {libs} "
        f"-o {rel_out}/mmpork_fbneo.elf && chmod 666 {rel_out}/mmpork_fbneo.elf"
    )
    with (OUT_DIR / "link.log").open("w") as log:
        subprocess.run(
            ["docker", "run", "--rm", "-v", f"{SDK}:/usr/local/cell:ro",
             "-v", f"{ROOT}:/work", "-v", f"{FRONTEND_OBJS_HOST}:/frontend_objs:ro",
             "-w", "/work", IMAGE, "sh", "-c", link_cmd],
            stdout=log, stderr=subprocess.STDOUT, check=True,
        )
    subprocess.run(["python3", "tools/patch_savestate_wrap.py", str(OUT_DIR / "mmpork_fbneo.elf")], check=True)

    print("=== [4/6] Signing mmpork_fbneo.self (FSELF) ===")
    sign_cmd = (
        f"{WINE} /usr/local/cell/host-win32/bin/make_fself_npdrm.exe "
        "mmpork_fbneo.elf mmpork_fbneo.self && chmod 666 mmpork_fbneo.self"
    )
    subprocess.run(
        ["docker", "run", "--rm", "-v", f"{SDK}:/usr/local/cell:ro",
         "-v", f"{OUT_DIR}:/b", "-w", "/b", IMAGE, "sh", "-c", sign_cmd],
        check=True,
    )

    print("=== [5/6] Packing compressed CEX 0x0001 SELF (PS3HEN + CFW) ===")
    subprocess.run(
        ["docker", "run", "--rm", "-v", f"{OUT_DIR}:/b", "-w", "/b", PSL1GHT_IMAGE, "sh", "-c",
         "/opt/ps3dev-gcc13/bin/make_self mmpork_fbneo.elf mmpork_libretro_psl1ght.self && chmod 666 mmpork_libretro_psl1ght.self"],
        check=True,
    )
    self_path = OUT_DIR / "mmpork_libretro_psl1ght.self"
    hdr = self_path.read_bytes()[:16].hex()
    assert hdr == "534345000000000200010001000003f0", f"Unexpected CEX SELF header: {hdr}"

    print("=== [6/6] Packaging isolated experimental PKG ===")
    stage_dir = Path("/tmp/mmpork_spu5_bell_pkg_stage")
    if stage_dir.exists():
        shutil.rmtree(stage_dir)
    shutil.copytree(ROOT / "packages/mmpork", stage_dir)
    shutil.copy2(self_path, stage_dir / "USRDIR/cores/fbneo_libretro_psl1ght.self")
    shutil.copy2(OUT_DIR / "epic12_spu.elf", stage_dir / "USRDIR/cores/epic12_spu.elf")
    shutil.copy2(OUT_DIR / "epic12_spu.elf", stage_dir / "USRDIR/epic12_spu.elf")

    # Enable on-screen FPS counter in experimental PKG only (production retroarch.cfg untouched)
    cfg_path = stage_dir / "USRDIR/retroarch.cfg"
    if cfg_path.exists():
        cfg_txt = cfg_path.read_text(encoding="utf-8", errors="replace")
        cfg_txt = cfg_txt.replace('fps_show = "false"', 'fps_show = "true"')
        cfg_path.write_text(cfg_txt, encoding="utf-8")

    pkg_out = ROOT / "packages/MuchiMuchiPork_PS3_spu5_bell_exp.pkg"
    if pkg_out.exists():
        pkg_out.unlink()
    subprocess.run(
        [str(ROOT / "psl1ght-current-src/tools/sfo_pkg/pkg"),
         "--contentid=UP0001-CAVE00002_00-0000000000000001",
         str(stage_dir), str(pkg_out)],
        check=True,
    )
    shutil.rmtree(stage_dir)

    d_dst = Path("/mnt/d/MuchiMuchiPork_PS3_spu5_bell_exp.pkg")
    if Path("/mnt/d").exists():
        shutil.copy2(pkg_out, d_dst)

    print("\n=== mmpork Experimental Build Complete (4-SPU BELL + 5th-SPU YMZ770) ===")
    for p in (self_path, OUT_DIR / "mmpork_fbneo.self", pkg_out, d_dst):
        if p.exists():
            print(f"  {p}: {p.stat().st_size:,} bytes | md5={hash_file(p, 'md5')} | sha256={hash_file(p, 'sha256')}")


if __name__ == "__main__":
    main()
