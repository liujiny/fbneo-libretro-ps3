#!/usr/bin/env python3
"""Build and package Muchi Muchi Pork! (mmpork / CAVE00002) with:
- Full AOT SH-3 Recompiler (standalone/gen_mmpork/)
- RSX VRAM flash cache + warmup (CV1K_FLASH_RSX_CACHE=1, WINDOW_BYTES=983040)
- YMZ770 conditional update, EPIC12 256 KiB snapshot, SPU wide batch flush
- Stages packages/mmpork/ and builds packages/MuchiMuchiPork_PS3.pkg
"""
import hashlib
import os
import shutil
import subprocess
from pathlib import Path

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
os.chdir(ROOT)

BASE_DIR = ROOT / "build-cellsdk-stage117-universal-v1-20261117"
OUT_DIR = ROOT / "build-cellsdk-mmpork"
SDK = ROOT / ".cellsdk-4.75-full/4.75/cell"
IMAGE = "cellsdk-4.75-wine:bookworm"
FRONTEND_OBJS_HOST = "/home/humor/src/retroarch-psx-ce-upgrade/RetroArch_Orig/objs/snc"


def sha256_file(p: Path) -> str:
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def main() -> None:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    rel_out = OUT_DIR.relative_to(ROOT)

    assert (BASE_DIR / "a.a").exists(), "Missing base a.a"
    assert (BASE_DIR / "epic12_spu.elf").exists(), "Missing epic12_spu.elf"
    assert (BASE_DIR / "epic12_spu_image.h").exists(), "Missing epic12_spu_image.h"
    assert (BASE_DIR / "ps3_video_decouple.o").exists(), "Missing ps3_video_decouple.o"
    if not (OUT_DIR / "epic12_spu.elf").exists():
        shutil.copy2(BASE_DIR / "epic12_spu.elf", OUT_DIR / "epic12_spu.elf")
    if not (OUT_DIR / "epic12_spu_image.h").exists():
        shutil.copy2(BASE_DIR / "epic12_spu_image.h", OUT_DIR / "epic12_spu_image.h")
    shutil.copy2(BASE_DIR / "ps3_video_decouple.o", OUT_DIR / "ps3_video_decouple.o")

    (OUT_DIR / "driverlist.h").write_text(
        """// Minimal single-driver list for standalone Muchi Muchi Pork PS3 release
#define DRV extern struct BurnDriver
DRV\t\tBurnDrvMmpork;

static struct BurnDriver* pDriver[] = {
\t&BurnDrvMmpork,
};

struct game_sourcefile_entry {
\tchar *game_name;
\tchar *sourcefile;
};

static game_sourcefile_entry sourcefile_table[] = {
\t{ "mmpork", "cave/d_cv1k.cpp"},
\t{ "\\0", "\\0"}
};
""",
        encoding="utf-8",
    )

    fresh_tus = [
        "src/burn/burn.cpp:burn.o",
        "src/cpu/sh4/sh4.cpp:sh4.o",
        "src/burn/drv/cave/d_cv1k.cpp:d_cv1k.o",
        "src/burn/devices/epic12.cpp:epic12.o",
        "src/burn/snd/ymz770.cpp:ymz770.o",
        "src/burn/snd/mpeg_audio.cpp:mpeg_audio.o",
        "src/burn/devices/serflash.cpp:serflash.o",
        "src/burn/ps3_memory_pool.c:ps3_memory_pool.o",
        "src/burner/libretro/ps3_benchmark.cpp:ps3_benchmark.o",
        "src/burner/libretro/ps3_wrap_main.c:ps3_wrap_main.o",
        "src/burner/libretro/libretro.cpp:libretro.o",
        "standalone/runtime/cv1k_runtime.c:cv1k_runtime.o",
        "standalone/runtime/sh3_interpret.c:sh3_interpret.o",
        "standalone/gen_mmpork/sh3_dispatch_table.c:sh3_dispatch_table.o",
        "standalone/gen_mmpork/mmpork_hot_blocks.c:mmpork_hot_blocks.o",
        "standalone/gen_mmpork/mmpork_hot_blocks_ext.c:mmpork_hot_blocks_ext.o",
    ] + [f"standalone/gen_mmpork/sh3_code_{i}.c:sh3_code_{i}.o" for i in range(16)]

    inc = " ".join([
        "-I/usr/local/cell/target/ppu/include",
        "-I/usr/local/cell/target/ppu/include/PSGL",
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

    bench_profile = os.environ.get("BENCH_PROFILE") == "1"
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
        f"-DPS3_MEMORY_DIAGNOSTIC={1 if bench_profile else 0}",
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
        "-DEPIC12_FIXED_REVERSE_ALPHA=1", "-DEPIC12_FIXED_ADDITIVE=1",
        "-DCV1K_FLASH_NATIVE_READ=1",
        "-DCV1K_FLASH_RSX_CACHE=1", "-DCV1K_FLASH_RSX_WINDOW=1",
        "-DCV1K_FLASH_RSX_WINDOW_BYTES=983040", "-DCV1K_CACHE_SETS=64",
        "-DPS3_QUIET_FRAME_LOGS=1",
        f"-DPS3_BENCH_FRAME_CENSUS={1 if bench_profile else 0}",
        f"-DPS3_FLASH_IO_PROFILE={1 if bench_profile else 0}",
        "-DSH3_STATIC_NATIVE_HOT=1", "-DSH3_HOT_FALLBACK_TEST=1",
        "-fno-asynchronous-unwind-tables", "-fno-unwind-tables",
    ])

    print("=== [1/5] Compiling mmpork objects via Cell SDK parallel cc ===")
    env = dict(os.environ, OUT=str(rel_out), INC=inc, DEF=defines, JOBS=str(os.cpu_count()))
    if os.environ.get("REUSE_OBJS") == "1":
        env["SKIP_EXISTING"] = "1"
    else:
        env["SKIP_EXISTING"] = "0"
    subprocess.run(["bash", "tools/ps3_parallel_cc.sh"] + fresh_tus, cwd=ROOT, env=env, check=True)

    print("=== [2/5] Updating archive a.a ===")
    target_a = OUT_DIR / "a.a"
    if target_a.exists():
        target_a.unlink()
    shutil.copy2(BASE_DIR / "a.a", target_a)
    new_objs = " ".join(spec.split(":")[1] for spec in fresh_tus)
    ppu_ar = "/usr/lib/wine/wine /usr/local/cell/host-win32/ppu/bin/ppu-lv2-ar.exe"
    subprocess.run(
        ["docker", "run", "--rm", "-v", f"{SDK}:/usr/local/cell:ro",
         "-v", f"{OUT_DIR}:/b", "-w", "/b", IMAGE, "sh", "-c", f"{ppu_ar} r a.a {new_objs} && chmod 666 a.a"],
        check=True,
    )

    print("=== [3/5] Linking mmpork_fbneo.elf and patching savestate wrap ===")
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
        f"/usr/lib/wine/wine /usr/local/cell/host-win32/ppu/bin/ppu-lv2-g++.exe -oformat=elf "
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

    print("=== [4/5] Signing NPDRM SELF ===")
    sign_cmd = (
        "/usr/lib/wine/wine /usr/local/cell/host-win32/bin/make_fself_npdrm.exe "
        "mmpork_fbneo.elf mmpork_fbneo.self && chmod 666 mmpork_fbneo.self"
    )
    subprocess.run(
        ["docker", "run", "--rm", "-v", f"{SDK}:/usr/local/cell:ro",
         "-v", f"{OUT_DIR}:/b", "-w", "/b", IMAGE, "sh", "-c", sign_cmd],
        check=True,
    )

    print("=== [5/5] Staging packages/mmpork and building MuchiMuchiPork_PS3.pkg ===")
    pkg_dir = ROOT / "packages/mmpork"
    shutil.copy2(OUT_DIR / "mmpork_fbneo.self", pkg_dir / "USRDIR/cores/fbneo_libretro_psl1ght.self")
    shutil.copy2(OUT_DIR / "epic12_spu.elf", pkg_dir / "USRDIR/cores/epic12_spu.elf")
    pkg_out = ROOT / "packages/MuchiMuchiPork_PS3.pkg"
    if pkg_out.exists():
        pkg_out.unlink()
    subprocess.run(
        [str(ROOT / "psl1ght-current-src/tools/sfo_pkg/pkg"),
         "--contentid=UP0001-CAVE00002_00-0000000000000001", str(pkg_dir), str(pkg_out)],
        check=True,
    )
    print("\n=== MMPORK PS3 Build Complete ===")
    for p in [OUT_DIR / "mmpork_fbneo.elf", OUT_DIR / "mmpork_fbneo.self", pkg_out]:
        print(f"  {p.relative_to(ROOT)}: {p.stat().st_size} bytes, sha256={sha256_file(p)}")


if __name__ == "__main__":
    main()
