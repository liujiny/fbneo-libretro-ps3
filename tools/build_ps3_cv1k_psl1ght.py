#!/usr/bin/env python3
"""Build 32-driver Cave CV1000 Universal SH-3 JIT core & SELF on PSL1GHT + GCC 13.

Scheme B Phase 1 builder:
  - Isolated output directory: build-psl1ght-cv1k/ (does not touch Cell SDK or full FBNeo objs)
  - Compiles all 32 CV1000 drivers + Universal SH-3 JIT (512M Fastmem, 256K stamps, DYN_IC, COLD SPLIT)
    + 4-SPU EPIC12 + 5th-SPU YMZ770C + 960 KiB RSX Flash DMA + bundled zlib/lib7z
  - Links directly against /home/humor/src/retroarch-ps3-unified (RA 1.22.2 + RetroRSX P0/P1)
  - Signs CEX 0x0001 SELF (fbneo_cv1k_libretro_psl1ght.self)
"""

from __future__ import annotations

import argparse
import hashlib
import os
import re
import shutil
import subprocess
import time
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT_DIR = ROOT / "build-psl1ght-cv1k"
SPU_EPIC12_DIR = ROOT / "build-epic12-spu-bell"
SPU_YMZ_DIR = ROOT / "build-ymz770-spu"
RA_DIR = Path(os.environ.get("RETROARCH_PSL1GHT_DIR", str(ROOT.parent / "retroarch-ps3-unified")))
IMAGE = "ps3dev-official:psl1ght-2a8bcd3"

CORE_ARCHIVE = "libcv1k_core_psl1ght.a"
ELF_NAME = "fbneo_cv1k_libretro_psl1ght.elf"
SELF_NAME = "fbneo_cv1k_libretro_psl1ght.self"

BASE_TUS = [
    # CV1000 cold devices & common input helpers
    "src/burn/devices/serflash.cpp:serflash.o",
    "src/burn/devices/rtc9701.cpp:rtc9701.o",
    "src/burn/devices/joyprocess.cpp:joyprocess.o",
    # FBNeo core framework (C++)
    "src/burn/burn_bitmap.cpp:burn_bitmap.o",
    "src/burn/burn_gun.cpp:burn_gun.o",
    "src/burn/burn_memory.cpp:burn_memory.o",
    "src/burn/burn_sound.cpp:burn_sound.o",
    "src/burn/cheat.cpp:cheat.o",
    "src/burn/debug_track.cpp:debug_track.o",
    "src/burn/hiscore.cpp:hiscore.o",
    "src/burn/load.cpp:load.o",
    "src/burn/tilemap_generic.cpp:tilemap_generic.o",
    "src/burn/tiles_generic.cpp:tiles_generic.o",
    "src/burn/timer.cpp:timer.o",
    "src/burner/conc.cpp:conc.o",
    "src/burner/dat.cpp:dat.o",
    "src/burner/nvram.cpp:nvram.o",
    "src/burner/statec.cpp:statec.o",
    "src/burner/zipfn.cpp:zipfn.o",
    "src/intf/audio/aud_dsp.cpp:aud_dsp.o",
    "src/intf/audio/lowpass2.cpp:lowpass2.o",
    # FBNeo core framework (C)
    "src/burner/ioapi.c:ioapi.o",
    "src/burner/unzip.c:unzip.o",
    # Libretro glue (C++)
    "src/burner/libretro/retro_common.cpp:retro_common.o",
    "src/burner/libretro/retro_input.cpp:retro_input.o",
    "src/burner/libretro/retro_memory.cpp:retro_memory.o",
    "src/burner/libretro/retro_string.cpp:retro_string.o",
    "src/burner/libretro/ips_manager.cpp:ips_manager.o",
    "src/burner/libretro/romdata.cpp:romdata.o",
    # uGUI (C)
    "src/burner/libretro/ugui_tools.c:ugui_tools.o",
    "src/burner/libretro/deps/ugui/ugui.c:ugui.o",
    "src/burner/libretro/deps/ugui/ugui_textbox.c:ugui_textbox.o",
    "src/burner/libretro/deps/ugui/font_8x8.c:font_8x8.o",
    "src/burner/libretro/deps/ugui/SourceHanSansCN_Medium_13X17.c:SourceHanSansCN_Medium_13X17.o",
    # PS3 runtime support (C)
    "src/burn/ps3_memory_pool.c:ps3_memory_pool.o",
    # 7-Zip ROM support (C++ & C)
    "src/burner/un7z.cpp:un7z.o",
    "src/dep/libs/lib7z/7zArcIn.c:7zArcIn.o",
    "src/dep/libs/lib7z/7zBuf.c:7zBuf.o",
    "src/dep/libs/lib7z/7zCrc.c:7zCrc.o",
    "src/dep/libs/lib7z/7zCrcOpt.c:7zCrcOpt.o",
    "src/dep/libs/lib7z/7zDec.c:7zDec.o",
    "src/dep/libs/lib7z/7zStream.c:7zStream.o",
    "src/dep/libs/lib7z/Bcj2.c:Bcj2.o",
    "src/dep/libs/lib7z/Bra.c:Bra.o",
    "src/dep/libs/lib7z/Bra86.c:Bra86.o",
    "src/dep/libs/lib7z/BraIA64.c:BraIA64.o",
    "src/dep/libs/lib7z/CpuArch.c:CpuArch.o",
    "src/dep/libs/lib7z/Delta.c:Delta.o",
    "src/dep/libs/lib7z/Lzma2Dec.c:Lzma2Dec.o",
    "src/dep/libs/lib7z/LzmaDec.c:LzmaDec.o",
    "src/dep/libs/lib7z/Ppmd7.c:Ppmd7.o",
    "src/dep/libs/lib7z/Ppmd7Dec.c:Ppmd7Dec.o",
    # Bundled zlib (RetroArch PSL1GHT does not vendor zlib)
    "src/dep/libs/zlib/adler32.c:zlib_adler32.o",
    "src/dep/libs/zlib/compress.c:zlib_compress.o",
    "src/dep/libs/zlib/crc32.c:zlib_crc32.o",
    "src/dep/libs/zlib/deflate.c:zlib_deflate.o",
    "src/dep/libs/zlib/gzclose.c:zlib_gzclose.o",
    "src/dep/libs/zlib/gzlib.c:zlib_gzlib.o",
    "src/dep/libs/zlib/gzread.c:zlib_gzread.o",
    "src/dep/libs/zlib/gzwrite.c:zlib_gzwrite.o",
    "src/dep/libs/zlib/infback.c:zlib_infback.o",
    "src/dep/libs/zlib/inffast.c:zlib_inffast.o",
    "src/dep/libs/zlib/inflate.c:zlib_inflate.o",
    "src/dep/libs/zlib/inftrees.c:zlib_inftrees.o",
    "src/dep/libs/zlib/trees.c:zlib_trees.o",
    "src/dep/libs/zlib/uncompr.c:zlib_uncompr.o",
    "src/dep/libs/zlib/zutil.c:zlib_zutil.o",
]

HOT_TUS = [
    "src/burn/burn.cpp:burn.o",
    "src/cpu/sh4/sh4.cpp:sh4.o",
    "src/burn/drv/cave/d_cv1k.cpp:d_cv1k.o",
    "src/burn/devices/epic12.cpp:epic12.o",
    "src/burn/snd/ymz770.cpp:ymz770.o",
    "src/burn/snd/mpeg_audio.cpp:mpeg_audio.o",
    "src/burner/libretro/ps3_benchmark.cpp:ps3_benchmark.o",
    "src/burner/libretro/libretro.cpp:libretro.o",
]


def hash_file(p: Path, algo: str) -> str:
    h = hashlib.new(algo)
    with open(p, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def generate_cv1k_driverlist(dst_path: Path) -> int:
    txt = (ROOT / "src/burn/drv/cave/d_cv1k.cpp").read_text(encoding="utf-8", errors="replace")
    drivers = re.findall(r'^struct\s+BurnDriver\s+(\w+)\s*=\s*\{\s*"([^"]+)"', txt, re.M)
    assert len(drivers) >= 30, f"Unexpectedly few CV1000 drivers parsed: {len(drivers)}"

    lines = [
        "// Auto-generated full CV1000 driver list for PSL1GHT Universal SH-3 JIT",
        "#define DRV extern struct BurnDriver",
    ]
    for sym, _ in drivers:
        lines.append(f"DRV\t\t{sym};")
    lines.append("")
    lines.append("static struct BurnDriver* pDriver[] = {")
    for sym, _ in drivers:
        lines.append(f"\t&{sym},")
    lines.append("};")
    lines.append("")
    lines.append("struct game_sourcefile_entry {")
    lines.append("\tchar *game_name;")
    lines.append("\tchar *sourcefile;")
    lines.append("};")
    lines.append("")
    lines.append("static game_sourcefile_entry sourcefile_table[] = {")
    for _, name in drivers:
        lines.append(f'\t{{ "{name}", "cave/d_cv1k.cpp" }},')
    lines.append('\t{ "\\0", "\\0" }')
    lines.append("};")
    lines.append("")
    new_content = "\n".join(lines)
    if not dst_path.exists() or dst_path.read_text(encoding="utf-8") != new_content:
        dst_path.write_text(new_content, encoding="utf-8")
    return len(drivers)


def write_git_version_header(dst_path: Path) -> None:
    try:
        sha = subprocess.check_output(
            ["git", "-C", str(ROOT), "rev-parse", "--short", "HEAD"],
            text=True,
        ).strip()
    except Exception:
        sha = "psl1ght"
    date_str = datetime.now(timezone.utc).strftime("%y%m%d")
    content = f'#define GIT_VERSION "GIT{sha}"\n#define GIT_DATE "{date_str}"\n'
    if not dst_path.exists() or dst_path.read_text(encoding="utf-8") != content:
        dst_path.write_text(content, encoding="utf-8")


def main() -> None:
    ap = argparse.ArgumentParser(description="Build 32-driver CV1000 Universal SH-3 JIT on PSL1GHT + GCC 13.")
    ap.add_argument("--clean", action="store_true", help="Remove all cached objects in build-psl1ght-cv1k/")
    ap.add_argument("--jobs", type=int, default=12, help="Parallel compile jobs (default: 12)")
    ap.add_argument("--opt", default="-O3", choices=("-O2", "-O3"), help="Optimization level (default: -O3)")
    args = ap.parse_args()

    if args.clean and OUT_DIR.exists():
        shutil.rmtree(OUT_DIR)
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    obj_dir = OUT_DIR / "objs"
    obj_dir.mkdir(parents=True, exist_ok=True)

    # Ensure SPU embedded headers exist
    e12_hdr = SPU_EPIC12_DIR / "epic12_spu_image.h"
    ymz_hdr = SPU_YMZ_DIR / "ymz770_spu_image.h"
    assert e12_hdr.exists(), f"Missing {e12_hdr}"
    assert ymz_hdr.exists(), f"Missing {ymz_hdr}"
    shutil.copy2(e12_hdr, OUT_DIR / "epic12_spu_image.h")
    shutil.copy2(ymz_hdr, OUT_DIR / "ymz770_spu_image.h")

    n_drv = generate_cv1k_driverlist(OUT_DIR / "driverlist.h")
    write_git_version_header(OUT_DIR / "cv1k_git_version.h")
    print(f"=== [1/3] Compiling {len(BASE_TUS) + len(HOT_TUS)} TUs for {n_drv} CV1000 drivers (PSL1GHT GCC 13, {args.opt}) ===")

    common_flags = [
        args.opt,
        "-mcpu=cell",
        "-mtune=cell",
        "-maltivec",
        "-mabi=altivec",
        "-fstrict-aliasing",
        "-fomit-frame-pointer",
        "-ffast-math",
        "-mminimal-toc",
        "-fno-asynchronous-unwind-tables",
        "-fno-unwind-tables",
        "-D__PS3__",
        "-D__PSL1GHT__",
        "-D__LIBRETRO__",
        "-DWORDS_BIGENDIAN",
        "-DNDEBUG",
        "-DSUPPORT_SPLIT_DRIVER",
        "-DBUILD_CAVE",
        "-DINCLUDE_7Z_SUPPORT",
        "-DZ7_PPMD_SUPPORT",
        "-DZ7_ST",
        "-DUSE_SPEEDHACKS",
        "-DFRONTEND_SUPPORTS_RGB565=1",
        "-DFBNEO_DEFAULT_AUDIO_RATE=44100",
        "-DPS3_MEMORY_DIAGNOSTIC=0",
        "-DPS3_MEMORY_POOL_SIZE_MB=8",
        "-DPS3_NATIVE_MEMORY=1",
        "-DCV1K_FLASH_NATIVE_READ=1",
        "-DCV1K_FLASH_RSX_CACHE=1",
        "-DCV1K_FLASH_RSX_WINDOW=1",
        "-DCV1K_FLASH_RSX_WINDOW_BYTES=983040",
        "-DCV1K_CACHE_SETS=64",
        "-DPS3_QUIET_FRAME_LOGS=1",
        "-DPS3_BENCH_FRAME_CENSUS=0",
        "-DPS3_FLASH_IO_PROFILE=0",
        "-DSH3_PPC_DRC_TEST=1",
        "-DSH3_PPC_CACHE_BYTES=8388608",
        "-DSH3_PPC_TABLE_SIZE=32768",
        "-DEPIC12_FIXED_FAST=1",
        "-DEPIC12_FIXED_VMX=1",
        "-DEPIC12_FIXED_VMX_LUT=1",
        "-DEPIC12_FIXED_VMX_HOIST=1",
        "-DEPIC12_FIXED_ROW_PREFETCH=1",
        "-DEPIC12_FIXED_VMX_DIRECT_LOOKUP=1",
        "-DEPIC12_PPU_WORKER=1",
        "-DEPIC12_PRESENT_VMX=1",
        "-DEPIC12_FIXED_VMX_ROLLING_LOAD=1",
        "-DEPIC12_SPU_SLAB_ADMISSION=1",
        "-DEPIC12_SPU_BATCH_RENDER=1",
        "-DEPIC12_SPU_BATCH_REPLACE=1",
        "-DEPIC12_SPU_SOURCE_WEIGHT=1",
        "-DEPIC12_SPU_MODE6=1",
        "-DEPIC12_CACHE_SPU_ROWS=1",
        "-DEPIC12_FULL_SLAB_FAST_PATH=1",
        "-DEPIC12_SPU_WIDE_BATCH=1",
        "-DEPIC12_SPU_STRIP_DRAW=1",
        "-DE12_SPU_BATCH_CAP=304",
        "-DEPIC12_SPU_MULTI_WORKERS=4",
        "-DEPIC12_SPU_BELL=1",
        "-DEPIC12_FIXED_REVERSE_ALPHA=1",
        "-DEPIC12_FIXED_ADDITIVE=1",
        "-DYMZ770_SPU_OFFLOAD=1",
        "-DYMZ770_SPU_ASYNC_FRAME=1",
        "-DCV1K_FPS_STATS=0",
        "-DSH3_DRC_FASTMEM_PS3=1",
        "-DSALVIA_CV1K_STAMP_PROBE=2",
        "-DSH3_DRC_BLOCK_LINK=1",
        "-DCV1K_NO_AUTOBOOT=1",
        "-include", "build-psl1ght-cv1k/cv1k_git_version.h",
        "-I/opt/ps3dev-official/ppu/include",
        "-Ibuild-psl1ght-cv1k",
        "-Isrc/burner/win32",
        "-Isrc/burner/libretro/libretro-common/include",
        "-Isrc/burner/libretro",
        "-Isrc/burner/libretro/deps/ugui",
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
        "-Isrc/dep/libs/lib7z",
        "-Isrc/dep/libs",
        "-Isrc/dep/generated",
    ]
    flags_str = " ".join(common_flags)

    all_tus = BASE_TUS + HOT_TUS
    mk_lines = [
        "PPU_CC := /opt/ps3dev-official/ppu/bin/ppu-gcc",
        "PPU_CXX := /opt/ps3dev-official/ppu/bin/ppu-g++",
        "PPU_AR := /opt/ps3dev-official/ppu/bin/ppu-ar",
        f"COMMON_FLAGS := {flags_str}",
        "CFLAGS := $(COMMON_FLAGS) -std=gnu99 -Wno-char-subscripts",
        "CXXFLAGS := $(COMMON_FLAGS) -std=gnu++98 -Wno-write-strings -Wno-narrowing -Wno-unused-value",
        "",
    ]
    obj_list = []
    for spec in all_tus:
        src, obj = spec.split(":", 1)
        out_o = f"build-psl1ght-cv1k/objs/{obj}"
        obj_list.append(out_o)
        if src.endswith(".c"):
            mk_lines.append(f"{out_o}: {src}")
            mk_lines.append(f"\t@echo CC {src}")
            mk_lines.append(f"\t@$(PPU_CC) $(CFLAGS) -c -o $@ $<")
        else:
            mk_lines.append(f"{out_o}: {src}")
            mk_lines.append(f"\t@echo CXX {src}")
            mk_lines.append(f"\t@$(PPU_CXX) $(CXXFLAGS) -c -o $@ $<")
    mk_lines.append("")
    mk_lines.append(f"build-psl1ght-cv1k/{CORE_ARCHIVE}: {' '.join(obj_list)}")
    mk_lines.append("\t@rm -f $@")
    mk_lines.append("\t$(PPU_AR) rcs $@ $^")
    mk_lines.append("")
    mk_lines.append(f"all: build-psl1ght-cv1k/{CORE_ARCHIVE}")
    mk_path = OUT_DIR / "Makefile.cv1k"
    mk_path.write_text("\n".join(mk_lines) + "\n", encoding="utf-8")

    t0 = time.time()
    subprocess.run(
        [
            "docker", "run", "--rm",
            "-v", f"{ROOT}:/fbneo",
            "-w", "/fbneo",
            IMAGE,
            "sh", "-c",
            f"make -f build-psl1ght-cv1k/Makefile.cv1k -j{args.jobs} all && chmod 666 build-psl1ght-cv1k/{CORE_ARCHIVE}",
        ],
        check=True,
    )
    print(f"=== [1/3] Core archive built in {time.time() - t0:.1f}s ({(OUT_DIR / CORE_ARCHIVE).stat().st_size:,} B) ===")

    # Link with retroarch-ps3-unified (without touching retroarch-ps3-unified/libretro_psl1ght.a)
    print(f"=== [2/3] Linking {ELF_NAME} against {RA_DIR} (RetroRSX P0/P1 frontend) & signing {SELF_NAME} ===")
    ra_objs = [
        "/ra/gfx/drivers/rsx_shaders/modern_opaque.vpo.o",
        "/ra/gfx/drivers/rsx_shaders/modern_opaque.fpo.o",
        "/ra/gfx/drivers/rsx_shaders/modern_alpha_blend.vpo.o",
        "/ra/gfx/drivers/rsx_shaders/modern_alpha_blend.fpo.o",
        "/ra/gfx/drivers/rsx_shaders/crt_easymode.vpo.o",
        "/ra/gfx/drivers/rsx_shaders/crt_easymode.fpo.o",
        "/ra/libretro-common/libco/ps3.o",
        "/ra/libretro-common/audio/resampler/drivers/sinc_resampler.o",
        "/ra/griffin/griffin.o",
    ]
    for p in ra_objs:
        host_p = RA_DIR / p[len("/ra/"):]
        assert host_p.exists(), f"Missing RetroArch frontend object: {host_p}"

    psl1ght_libs = (
        "-lrt -laudio -lrsx -lgcm_sys -lnet -lio -lsysutil -lsysmodule "
        "-lm -llv2 -lnet -lnetctl -lsysfs -lcamera -lgem -lspurs"
    )
    link_cmd = (
        "set -e\n"
        f"/opt/ps3dev-official/ppu/bin/ppu-g++ -o /fbneo/build-psl1ght-cv1k/{ELF_NAME} "
        "-D__PSL1GHT__ -D__PS3__ -mcpu=cell -mno-sum-in-toc -fno-data-sections -fno-merge-constants "
        "-Wl,--no-toc-sort "
        "-L/ra -L/opt/ps3dev-official/portlibs/ppu/lib "
        f"{' '.join(ra_objs)} "
        f"/fbneo/build-psl1ght-cv1k/{CORE_ARCHIVE} "
        f"{psl1ght_libs}\n"
        f"/opt/ps3dev-official/ppu/bin/ppu-strip /fbneo/build-psl1ght-cv1k/{ELF_NAME} "
        f"-o /fbneo/build-psl1ght-cv1k/{ELF_NAME}.stripped\n"
        f"/opt/ps3dev-official/bin/sprxlinker /fbneo/build-psl1ght-cv1k/{ELF_NAME}.stripped\n"
        f"/opt/ps3dev-official/bin/make_self /fbneo/build-psl1ght-cv1k/{ELF_NAME}.stripped "
        f"/fbneo/build-psl1ght-cv1k/{SELF_NAME}\n"
        f"rm -f /fbneo/build-psl1ght-cv1k/{ELF_NAME}.stripped\n"
        f"chmod 666 /fbneo/build-psl1ght-cv1k/{ELF_NAME} /fbneo/build-psl1ght-cv1k/{SELF_NAME}\n"
    )
    t1 = time.time()
    subprocess.run(
        [
            "docker", "run", "--rm",
            "-v", f"{ROOT}:/fbneo",
            "-v", f"{RA_DIR}:/ra:ro",
            IMAGE,
            "sh", "-c", link_cmd,
        ],
        check=True,
    )
    print(f"=== [2/3] Link + SELF sign OK in {time.time() - t1:.1f}s ===")

    print("=== [3/3] Artifact Summary ===")
    for fn in (CORE_ARCHIVE, ELF_NAME, SELF_NAME):
        p = OUT_DIR / fn
        print(f"  {p}: {p.stat().st_size:,} B | md5={hash_file(p, 'md5')} | sha256={hash_file(p, 'sha256')}")


if __name__ == "__main__":
    main()
