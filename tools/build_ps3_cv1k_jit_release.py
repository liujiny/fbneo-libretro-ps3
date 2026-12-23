#!/usr/bin/env python3
"""Build Universal CV1000 SH-3 JIT Release PS3 SELF & PKG (Title ID: CAVE00099).

Pure-source build pipeline (no prebuilt a.a or EXP_DIR dependency):
  - All 32 CV1000 drivers registered (-DSUPPORT_SPLIT_DRIVER -DBUILD_CAVE, APP_TITLE intact)
  - Universal SH-3 JIT (3.0 MiB link stubs, 512M Fastmem, 256K stamps, DYN_IC, COLD SPLIT)
  - 4-SPU EPIC12 (s0d5/s1d7/s2d0 extended blend modes) + 5th-SPU YMZ770C async audio
  - Two-tier cache: cold base layer (build-cellsdk-cv1k-base/libcv1k_base.a) + hot CV1K TUs
  - CV1K_FPS_STATS=0 (no runtime telemetry file writes)
  - CV1K_NO_AUTOBOOT=1 (boots directly into RetroArch menu to pick ROMs manually)
  - Matching RetroArch 1.10.3 Cell SDK Salamander EBOOT.BIN & in-game frontend
  - Bundles verified retroarch.cfg, FinalBurn Neo.opt, lite XMB+CHS assets & CRT shaders
"""
import argparse
import ftplib
import hashlib
import json
import os
import re
import shutil
import subprocess
import time
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BASE_DIR = ROOT / "build-cellsdk-cv1k-base"
FRONTEND_DIR = ROOT / "build-cellsdk-cv1k-frontend"
OUT_DIR = ROOT / "build-cellsdk-cv1k-jit-release"
SPU_EPIC12_DIR = ROOT / "build-epic12-spu-bell"
SPU_YMZ_DIR = ROOT / "build-ymz770-spu"
SDK = ROOT / ".cellsdk-4.75-full/4.75/cell"
IMAGE = "cellsdk-4.75-wine:bookworm"
SIGN_TOOLS_IMAGE = "ps3dev-gcc13:rsxfix"
WINE = "/usr/lib/wine/wine"
PPU_BIN = "/usr/local/cell/host-win32/ppu/bin"

CORE_SELF_NAME = "fbneo_libretro_ps3.self"

RETROARCH_ORIG = Path(
    os.environ.get("RETROARCH_ORIG", str(ROOT.parent / "retroarch-psx-ce-upgrade/RetroArch_Orig"))
)
FRONTEND_OBJS_HOST = str(RETROARCH_ORIG / "objs/snc")
SALAMANDER_ELF = RETROARCH_ORIG / "retroarch-salamander_ps3.elf"

CRT_GEOM_DIR = ROOT / "crt_geom_ps3_lite_20260921/deploy/shaders_cg"
CRT_EASY_DIR = ROOT / "crt_easymode_ps3_ggfpIt"
LITE_ASSETS_DIR = ROOT / "build-ps3-xmb-lite-assets"
CV1K_THUMBS_DIR = ROOT / "build-ps3-cv1k-thumbs"
CV1K_ICON_PATH = ROOT / "tools/assets/cv1k_icon0.png"

TITLE_ID = "CAVE00099"
CONTENT_ID = f"UP0001-{TITLE_ID}_00-0000000000000001"
PKG_NAME = "CV1K_Universal_JIT_Release_PS3.pkg"
PS3_HOST = os.environ.get("PS3_HOST", "")

# Cold base layer: FBNeo framework, libretro glue, uGUI, CV1K cold devices, PS3 runtime & 7z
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
    "src/burn/ps3_boot_hook.c:ps3_boot_hook.o",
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
]

# Source/header dependencies used to validate cached hot .o freshness before reuse
HOT_OBJ_DEPS = {
    "burn.o": ["src/burn/burn.cpp", "src/burn/burnint.h", "src/burn/burn.h"],
    "sh4.o": ["src/cpu/sh4/sh4.cpp", "src/cpu/sh4/*.h", "src/cpu/sh4/*.inc"],
    "d_cv1k.o": ["src/burn/drv/cave/d_cv1k.cpp", "src/burn/drv/cave/*.h"],
    "epic12.o": [
        "src/burn/devices/epic12.cpp",
        "src/burn/devices/epic12*.h",
        "src/burn/devices/epic12*.inc",
        "src/burn/devices/e12_*.h",
        "build-epic12-spu-bell/epic12_spu_image.h",
    ],
    "ymz770.o": [
        "src/burn/snd/ymz770.cpp",
        "src/burn/snd/ymz770*.h",
        "build-ymz770-spu/ymz770_spu_image.h",
    ],
    "mpeg_audio.o": ["src/burn/snd/mpeg_audio.cpp", "src/burn/snd/mpeg_audio.h"],
    "ps3_benchmark.o": ["src/burner/libretro/ps3_benchmark.cpp", "src/burner/libretro/ps3_bench*.h"],
    "libretro.o": ["src/burner/libretro/libretro.cpp", "src/burner/libretro/*.h"],
    "ps3_video_decouple.o": ["src/burner/libretro/ps3_video_decouple.c"],
}

BASE_HEADER_DEPS = {
    "serflash.o": [
        "src/burn/devices/serflash.cpp",
        "src/burn/devices/serflash.h",
        "src/burn/devices/cv1k_flash_*.h",
    ],
    "ps3_memory_pool.o": ["src/burn/ps3_memory_pool.c", "src/burn/ps3_memory_pool.h"],
    "retro_common.o": ["src/burner/libretro/retro_common.cpp", "src/burner/libretro/*.h"],
    "retro_input.o": ["src/burner/libretro/retro_input.cpp", "src/burner/libretro/*.h"],
    "retro_memory.o": ["src/burner/libretro/retro_memory.cpp", "src/burner/libretro/*.h"],
}


def latest_dep_mtime(patterns: list[str]) -> float:
    latest = 0.0
    for pat in patterns:
        if any(ch in pat for ch in "*?[]"):
            for p in ROOT.glob(pat):
                if p.is_file():
                    latest = max(latest, p.stat().st_mtime)
        else:
            p = ROOT / pat
            if p.is_file():
                latest = max(latest, p.stat().st_mtime)
    return latest


def git_version_info() -> tuple[str, str]:
    try:
        sha = subprocess.check_output(
            ["git", "rev-parse", "--short", "HEAD"], cwd=ROOT, text=True
        ).strip()
        ts = int(subprocess.check_output(
            ["git", "log", "-1", "--format=%at"], cwd=ROOT, text=True
        ).strip())
        date_str = datetime.fromtimestamp(ts, tz=timezone.utc).strftime("%y%m%d")
        return date_str, f"GIT{sha}"
    except Exception:
        return "", ""


def ensure_spu_firmwares(clean_all: bool) -> None:
    epic_elf = SPU_EPIC12_DIR / "epic12_spu.elf"
    epic_hdr = SPU_EPIC12_DIR / "epic12_spu_image.h"
    epic_src_mtime = latest_dep_mtime(["src/burn/devices/spu/*"])
    epic_need = (
        clean_all
        or not epic_elf.exists()
        or not epic_hdr.exists()
        or epic_elf.stat().st_mtime < epic_src_mtime
        or epic_hdr.stat().st_mtime < epic_src_mtime
    )
    if epic_need:
        print("=== [0a/7] Building EPIC12 SPU firmware (bell=1) ===")
        subprocess.run(
            ["python3", "tools/build_epic12_spu.py", "--out", str(SPU_EPIC12_DIR), "--bell", "1"],
            cwd=ROOT,
            check=True,
        )
    else:
        print(f"=== [0a/7] EPIC12 SPU firmware up to date ({epic_elf.relative_to(ROOT)}) ===")

    ymz_elf = SPU_YMZ_DIR / "ymz770_spu.elf"
    ymz_hdr = SPU_YMZ_DIR / "ymz770_spu_image.h"
    ymz_src_mtime = latest_dep_mtime(["src/burn/snd/spu/*"])
    ymz_need = (
        clean_all
        or not ymz_elf.exists()
        or not ymz_hdr.exists()
        or ymz_elf.stat().st_mtime < ymz_src_mtime
        or ymz_hdr.stat().st_mtime < ymz_src_mtime
    )
    if ymz_need:
        print("=== [0b/7] Building YMZ770 SPU firmware ===")
        subprocess.run(
            ["python3", "tools/build_ymz770_spu.py", "--out", str(SPU_YMZ_DIR)],
            cwd=ROOT,
            check=True,
        )
    else:
        print(f"=== [0b/7] YMZ770 SPU firmware up to date ({ymz_elf.relative_to(ROOT)}) ===")


def ensure_base_archive(
    inc: str,
    base_defines: str,
    clean_base: bool,
) -> Path:
    BASE_DIR.mkdir(parents=True, exist_ok=True)
    rel_base = BASE_DIR.relative_to(ROOT)
    base_a = BASE_DIR / "libcv1k_base.a"
    fp_file = BASE_DIR / "base_fingerprint.json"

    flags_fp = {
        "inc": inc,
        "defines": base_defines,
    }
    flags_match = False
    tus_match = False
    if not clean_base and fp_file.exists():
        try:
            saved_fp = json.loads(fp_file.read_text(encoding="utf-8"))
            flags_match = (
                saved_fp.get("inc") == flags_fp["inc"]
                and saved_fp.get("defines") == flags_fp["defines"]
            )
            tus_match = saved_fp.get("tus") == BASE_TUS
        except Exception:
            flags_match = False
            tus_match = False

    if clean_base or not flags_match:
        reason = "--clean-base/--clean-all" if clean_base else "flags changed or first build"
        print(f"=== [1/7] Building cold CV1K base archive ({len(BASE_TUS)} TUs, {reason}) ===")
        for p in BASE_DIR.glob("*.o"):
            p.unlink()
        if base_a.exists():
            base_a.unlink()
        to_compile = list(BASE_TUS)
    else:
        to_compile = []
        for spec in BASE_TUS:
            src_rel, obj_name = spec.split(":")
            src_p = ROOT / src_rel
            obj_p = BASE_DIR / obj_name
            dep_pats = BASE_HEADER_DEPS.get(obj_name, [src_rel])
            dep_mtime = max(src_p.stat().st_mtime, latest_dep_mtime(dep_pats))
            if not obj_p.exists() or obj_p.stat().st_size == 0 or obj_p.stat().st_mtime < dep_mtime:
                if obj_p.exists():
                    obj_p.unlink()
                to_compile.append(spec)

        if not to_compile and tus_match and base_a.exists():
            print(
                f"=== [1/7] Cold CV1K base archive up to date "
                f"({base_a.relative_to(ROOT)}, {base_a.stat().st_size:,} B, {len(BASE_TUS)} TUs) ==="
            )
            return base_a
        print(
            f"=== [1/7] Updating cold CV1K base archive "
            f"({len(to_compile)}/{len(BASE_TUS)} TUs stale) ==="
        )

    if to_compile:
        env = dict(
            os.environ,
            OUT=str(rel_base),
            INC=inc,
            DEF=base_defines,
            JOBS=str(os.cpu_count() or 4),
            SKIP_EXISTING="0",
        )
        subprocess.run(["bash", "tools/ps3_parallel_cc.sh"] + to_compile, cwd=ROOT, env=env, check=True)

    obj_names = [spec.split(":")[1] for spec in BASE_TUS]
    if base_a.exists():
        base_a.unlink()
    ppu_ar = f"{WINE} {PPU_BIN}/ppu-lv2-ar.exe"
    subprocess.run(
        [
            "docker", "run", "--rm",
            "-v", f"{SDK}:/usr/local/cell:ro",
            "-v", f"{BASE_DIR}:/b",
            "-w", "/b",
            IMAGE, "sh", "-c",
            f"{ppu_ar} rcs libcv1k_base.a {' '.join(obj_names)} && chmod 666 libcv1k_base.a",
        ],
        check=True,
    )
    fp_file.write_text(json.dumps({**flags_fp, "tus": BASE_TUS}, indent=2) + "\n", encoding="utf-8")
    print(f"  Built {base_a.relative_to(ROOT)} ({base_a.stat().st_size:,} B, {len(obj_names)} objects)")
    return base_a


def ensure_cv1k_frontend(clean_frontend: bool) -> Path:
    """Compile dedicated CV1K RetroArch 1.10.3 griffin_cv1k.ppu.o from RetroArch_Orig.

    Enables:
      - ps3_audio.c 256 ms software FIFO + prime_bytes + write_avail/buffer_size fixes
      - PS3_CV1K_STREAM_STATES (direct ps3_direct_stream_save/load + core_info savestate guard)
    Explicitly disables:
      - PS3_AUDIO_RECOVERY_PACING, PS3_AUDIO_OVERLAP, and all audio/port trace probes
    """
    FRONTEND_DIR.mkdir(parents=True, exist_ok=True)
    griffin_o = FRONTEND_DIR / "griffin_cv1k.ppu.o"
    log_path = FRONTEND_DIR / "griffin_cv1k.ppu.o.log"
    defs_h = FRONTEND_DIR / "cv1k_frontend_defs.h"
    fp_file = FRONTEND_DIR / "frontend_fingerprint.json"

    defs_h_text = (
        "#ifndef PS3_CV1K_FRONTEND_DEFS_H\n"
        "#define PS3_CV1K_FRONTEND_DEFS_H\n"
        '#define PC_DEVELOPMENT_IP_ADDRESS "192.168.1.7"\n'
        "#define PC_DEVELOPMENT_UDP_PORT 3490\n"
        "#define PS3_CELL_TEST_BUILD 110301\n"
        "#define PS3_CV1K_STREAM_STATES 1\n"
        "#endif\n"
    )
    if not defs_h.exists() or defs_h.read_text(encoding="utf-8") != defs_h_text:
        defs_h.write_text(defs_h_text, encoding="utf-8")

    fe_inc = [
        "-I.",
        "-Idefines",
        "-Ideps",
        "-Ideps/stb",
        "-Ideps/rcheevos/include",
        "-Ilibretro-common/include",
        "-Ilibretro-common/include/compat/zlib",
    ]
    fe_defs = [
        "-DHAVE_VIDEO_LAYOUT",
        "-DHAVE_MENU", "-DHAVE_CONFIGFILE", "-DHAVE_PATCH", "-DHAVE_CHEATS",
        "-DHAVE_GFX_WIDGETS", "-DHAVE_RGUI", "-DHAVE_XMB", "-DHAVE_OZONE",
        "-DHAVE_LIBRETRODB", "-DHAVE_MATERIALUI", "-DHAVE_SHADERPIPELINE",
        "-DRARCH_INTERNAL", "-DHAVE_SCREENSHOTS", "-DHAVE_REWIND",
        "-DHAVE_OVERLAY", "-DHAVE_CC_RESAMPLER", "-DHAVE_STB_VORBIS",
        "-DHAVE_STB_FONT", "-DHAVE_RUNAHEAD", "-DHAVE_DR_MP3", "-DHAVE_DR_FLAC",
        "-DHAVE_ONLINE_UPDATER", "-DHAVE_UPDATE_ASSETS", "-DHAVE_UPDATE_CORES",
        "-DHAVE_THREADS", "-DRARCH_CONSOLE", "-DHAVE_OPENGL", "-DHAVE_HEADSET",
        "-DHAVE_LANGEXTRA", "-DHAVE_OPENGLES", "-DHAVE_OPENGLES1", "-DHAVE_PSGL",
        "-DHAVE_CG", "-DHAVE_CG_RUNTIME_COMPILER", "-DHAVE_SYSMODULES",
        "-DHAVE_SYSUTILS", "-DHAVE_RARCH_EXEC", "-DHAVE_RSOUND", "-DHAVE_ZLIB",
        "-DHAVE_RPNG", "-DHAVE_RJPEG", "-DHAVE_RBMP", "-DHAVE_RTGA", "-DHAVE_7Z",
        "-D__CELLOS_LV2__", "-D__PS3__", "-DHAVE_NETWORKING=1",
        "-DHAVE_SOCKET_LEGACY=1", "-DHAVE_MOUSE", "-DHAVE_GRIFFIN=1",
        "-DHAVE_MULTIMAN=1", "-DHAVE_FILTERS_BUILTIN", "-DHAVE_CHEEVOS",
        "-DRC_DISABLE_LUA", "-DHAVE_DSP_FILTER", "-DHAVE_VIDEO_FILTER",
    ]
    fe_flags = [
        "-O2",
        "-fno-jump-tables",
        "-mall-base-toc",
        "-Wa,--fatal-warnings",
        "-include", "/fe_out/cv1k_frontend_defs.h",
    ]

    fingerprint = {
        "retroarch_orig": str(RETROARCH_ORIG),
        "defs_h": defs_h_text,
        "inc": fe_inc,
        "defs": fe_defs,
        "flags": fe_flags,
    }

    watched = [
        RETROARCH_ORIG / "griffin/griffin.c",
        RETROARCH_ORIG / "audio/drivers/ps3_audio.c",
        RETROARCH_ORIG / "audio/audio_driver.h",
        RETROARCH_ORIG / "command.c",
        RETROARCH_ORIG / "core_info.c",
        RETROARCH_ORIG / "runloop.c",
        RETROARCH_ORIG / "Makefile.ps3",
    ]
    latest_fe_mtime = max((p.stat().st_mtime for p in watched if p.is_file()), default=0.0)

    fp_match = False
    if not clean_frontend and fp_file.exists():
        try:
            fp_match = json.loads(fp_file.read_text(encoding="utf-8")) == fingerprint
        except Exception:
            fp_match = False

    if (
        not clean_frontend
        and fp_match
        and griffin_o.exists()
        and griffin_o.stat().st_size > 0
        and griffin_o.stat().st_mtime >= latest_fe_mtime
    ):
        print(
            f"=== [0c/7] CV1K frontend griffin_cv1k.ppu.o up to date "
            f"({griffin_o.relative_to(ROOT)}, {griffin_o.stat().st_size:,} B) ==="
        )
        return griffin_o

    reason = "--clean-frontend/--clean-all" if clean_frontend else "source/flags updated or first build"
    print(f"=== [0c/7] Building CV1K frontend griffin_cv1k.ppu.o from RetroArch_Orig ({reason}) ===")
    if griffin_o.exists():
        griffin_o.unlink()

    compile_cmd = (
        f"{WINE} {PPU_BIN}/ppu-lv2-gcc.exe -c "
        + " ".join(fe_flags + fe_inc + fe_defs)
        + " -o /fe_out/griffin_cv1k.ppu.o griffin/griffin.c"
        + " && chmod 666 /fe_out/griffin_cv1k.ppu.o"
    )
    t0 = time.monotonic()
    with log_path.open("w", encoding="utf-8") as log:
        subprocess.run(
            [
                "docker", "run", "--rm",
                "-v", f"{SDK}:/usr/local/cell:ro",
                "-v", f"{RETROARCH_ORIG}:/ra_src:ro",
                "-v", f"{FRONTEND_DIR}:/fe_out",
                "-w", "/ra_src",
                IMAGE, "sh", "-c", compile_cmd,
            ],
            stdout=log,
            stderr=subprocess.STDOUT,
            check=True,
        )
    dt = time.monotonic() - t0
    fp_file.write_text(json.dumps(fingerprint, indent=2) + "\n", encoding="utf-8")
    print(
        f"  Built {griffin_o.relative_to(ROOT)} "
        f"({griffin_o.stat().st_size:,} B in {dt:.1f}s)"
    )
    return griffin_o


def invalidate_stale_hot_objs(clean: bool, driverlist_mtime: float, hot_defines: str) -> None:
    hot_fp_file = OUT_DIR / "hot_fingerprint.json"
    hot_fp = {"defines": hot_defines}
    fp_match = False
    if not clean and hot_fp_file.exists():
        try:
            fp_match = json.loads(hot_fp_file.read_text(encoding="utf-8")) == hot_fp
        except Exception:
            fp_match = False

    if clean or not fp_match:
        for obj in list(HOT_OBJ_DEPS.keys()) + ["ps3_wrap_main.o"]:
            p = OUT_DIR / obj
            if p.exists():
                p.unlink()
        hot_fp_file.write_text(json.dumps(hot_fp, indent=2) + "\n", encoding="utf-8")
        return

    for obj, pats in HOT_OBJ_DEPS.items():
        dst_o = OUT_DIR / obj
        dep_mtime = latest_dep_mtime(pats)
        if obj == "burn.o":
            dep_mtime = max(dep_mtime, driverlist_mtime)
        if dst_o.exists() and dst_o.stat().st_mtime < dep_mtime:
            dst_o.unlink()
            print(f"  [STALE] Removed outdated {obj} -> will recompile")


def apply_release_retroarch_cfg(
    ra_cfg: str,
    title_id: str,
    menu_driver: str = "rgui",
    user_language: str | None = None,
    rom_dir: str = "/dev_hdd0/ROMS",
) -> str:
    """Normalize retroarch.cfg paths and enforce PS3 low-memory XMB + CHS + thumbnail settings."""
    ra_cfg = ra_cfg.replace("/dev_hdd0/game/CAVE00002/", f"/dev_hdd0/game/{title_id}/")
    ra_cfg = ra_cfg.replace("/dev_hdd0/game/ARCD00001/USRDIR/thumbnail", f"/dev_hdd0/game/{title_id}/USRDIR/thumbnails")

    usr = f"/dev_hdd0/game/{title_id}/USRDIR"
    overrides = {
        "assets_directory": f'"{usr}/assets"',
        "libretro_directory": f'"{usr}/cores"',
        "libretro_info_path": f'"{usr}/info"',
        "playlist_directory": f'"{usr}/playlists"',
        "thumbnails_directory": f'"{usr}/thumbnails"',
        "savestate_directory": f'"{usr}/savestates"',
        "savefile_directory": f'"{usr}/savefiles"',
        "system_directory": f'"{usr}/system"',
        "rgui_config_directory": f'"{usr}/config"',
        "video_shader_dir": f'"{usr}/shaders_cg"',
        "rgui_browser_directory": f'"{rom_dir}"',
        "menu_driver": f'"{menu_driver}"',
        "menu_thumbnails": '"1"',
        "menu_left_thumbnails": '"2"',
        "rgui_inline_thumbnails": '"true"',
        "network_on_demand_thumbnails": '"false"',
        "playlist_show_inline_core_name": '"0"',
        # Low-memory XMB + Simplified Chinese safeguards (prevent RSX VRAM / XDR OOM)
        "menu_shader_pipeline": '"0"',
        "menu_scale_factor": '"0.950000"',
        "menu_enable_widgets": '"false"',
        "video_font_size": '"24.000000"',
        "xmb_shadows_enable": '"false"',
        "menu_dynamic_wallpaper_enable": '"false"',
        "xmb_font": '""',
        "video_font_path": f'"{usr}/assets/pkg/chinese-fallback-font.ttf"',
        # Audio optimization (matches CellAudio 48kHz + dedicated griffin_cv1k 256ms-capable FIFO):
        # - "cc" fixes legacy invalid "linear" value (which silently fell back to heavy 8-tap sinc)
        # - 96 ms (18 hardware blocks) cuts lag from 256 ms while keeping ~5.4 frames of JIT burst cushion
        # - audio_sync=true + video_vsync=false + audio_rate_control=false avoids PSGL VSync blocking
        #   RSX 960 KiB Flash DMA while locking speed to exact 100% real time without pitch skew
        "audio_driver": '"ps3"',
        "audio_out_rate": '"48000"',
        "audio_resampler": '"cc"',
        "audio_resampler_quality": '"1"',
        "audio_latency": '"96"',
        "audio_sync": '"true"',
        "audio_rate_control": '"false"',
        "audio_enable_menu": '"false"',
        "audio_enable_menu_bgm": '"false"',
        # Video / CRT shader & aspect defaults
        "video_driver": '"gl"',
        "video_vsync": '"false"',
        "aspect_ratio_index": '"22"',  # ASPECT_RATIO_CORE (Core Provided)
        "video_shader_enable": '"true"',
        "video_smooth": '"false"',
        # Savestate, memory safety & clean single-core PS3 menu defaults
        "rewind_enable": '"false"',
        "run_ahead_enabled": '"false"',
        "menu_savestate_resume": '"true"',
        "savestate_file_compression": '"false"',
        "savestate_thumbnail_enable": '"false"',
        "cheevos_enable": '"false"',
        "cheevos_hardcore_mode_enable": '"false"',
        "menu_show_core_updater": '"false"',
        "menu_show_online_updater": '"false"',
        "content_show_netplay": '"false"',
        "content_runtime_log": '"false"',
    }
    if user_language is not None:
        overrides["user_language"] = f'"{user_language}"'

    seen = set()
    out_lines = []
    for line in ra_cfg.splitlines():
        replaced = False
        for key, val in overrides.items():
            if re.match(rf"^\s*{re.escape(key)}\s*=", line):
                out_lines.append(f"{key} = {val}")
                seen.add(key)
                replaced = True
                break
        if not replaced:
            out_lines.append(line)

    for key, val in overrides.items():
        if key not in seen:
            out_lines.append(f"{key} = {val}")

    return "\n".join(out_lines) + "\n"


def hash_file(p: Path, algo: str) -> str:
    h = hashlib.new(algo)
    with open(p, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def generate_cv1k_driverlist(dst_path: Path) -> int:
    txt = (ROOT / "src/burn/drv/cave/d_cv1k.cpp").read_text(encoding="utf-8", errors="replace")
    drivers = re.findall(r'^struct\s+BurnDriver\s+(\w+)\s*=\s*\{\s*"([^"]+)"', txt, re.M)
    assert len(drivers) >= 20, f"Unexpectedly few CV1000 drivers parsed: {len(drivers)}"

    lines = [
        "// Auto-generated full CV1000 driver list for Universal SH-3 JIT PS3 Release",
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


def upload_ftp(pkg_path: Path, host: str) -> None:
    ftp = ftplib.FTP()
    last_err = None
    for _ in range(3):
        try:
            ftp.connect(host, 21, timeout=15)
            break
        except Exception as e:
            last_err = e
            time.sleep(0.5)
    else:
        print(f"FTP skipped ({host} unreachable/busy): {last_err}")
        return
    ftp.login("anonymous", "anonymous")
    ftp.set_pasv(True)
    ftp.voidcmd("TYPE I")
    try:
        ftp.cwd("/dev_hdd0/packages")
    except ftplib.error_perm:
        ftp.mkd("/dev_hdd0/packages")
        ftp.cwd("/dev_hdd0/packages")

    tmp_name = pkg_path.name + ".tmp"
    try:
        ftp.delete(tmp_name)
    except Exception:
        pass
    t0 = time.monotonic()
    with pkg_path.open("rb") as f:
        ftp.storbinary(f"STOR {tmp_name}", f, blocksize=262144)
    dt = time.monotonic() - t0
    try:
        ftp.delete(pkg_path.name)
    except Exception:
        pass
    ftp.rename(tmp_name, pkg_path.name)
    rsize = ftp.size(pkg_path.name)
    ftp.quit()
    lsize = pkg_path.stat().st_size
    assert rsize == lsize, f"FTP size mismatch: {rsize} != {lsize}"
    mbps = (lsize / (1024 * 1024)) / max(dt, 1e-6)
    print(f"FTP UPLOAD OK {host}:/dev_hdd0/packages/{pkg_path.name} ({rsize:,} B in {dt:.2f}s, {mbps:.2f} MB/s)")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--no-upload", action="store_true")
    parser.add_argument("--host", default=PS3_HOST, help="Optional PS3 FTP host/IP (or set PS3_HOST env var)")
    parser.add_argument("--clean", action="store_true", help="Recompile all hot CV1K TUs")
    parser.add_argument("--clean-base", action="store_true", help="Recompile cold CV1K base archive")
    parser.add_argument("--clean-frontend", action="store_true", help="Recompile CV1K RetroArch griffin_cv1k.ppu.o")
    parser.add_argument("--clean-all", action="store_true", help="Recompile SPU firmwares, frontend, cold base archive, and hot TUs")
    parser.add_argument("--menu-driver", choices=("rgui", "xmb"), default="xmb",
                        help="Default menu driver in bundled retroarch.cfg (default: xmb)")
    parser.add_argument("--lang", choices=("en", "chs"), default="chs",
                        help="Default user_language in bundled retroarch.cfg (en=0, chs=12, default: chs)")
    parser.add_argument("--rom-dir", default="/dev_hdd0/ROMS",
                        help="PS3 ROM directory used in bundled playlist & browser (default: /dev_hdd0/ROMS)")
    args = parser.parse_args()

    clean_hot = args.clean or args.clean_all
    clean_base = args.clean_base or args.clean_all
    clean_frontend = args.clean_frontend or args.clean_all

    os.chdir(ROOT)
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    rel_out = OUT_DIR.relative_to(ROOT)

    assert SALAMANDER_ELF.exists(), f"Missing RetroArch 1.10.3 Salamander ELF: {SALAMANDER_ELF}"
    assert CRT_GEOM_DIR.exists(), f"Missing CRT Geom shader tree: {CRT_GEOM_DIR}"
    assert (CRT_EASY_DIR / "crt-easymode-ps3.cgp").exists(), f"Missing CRT EasyMode: {CRT_EASY_DIR}"

    # [0/7] Ensure EPIC12/YMZ770 SPU firmwares and CV1K frontend griffin_cv1k.ppu.o are fresh
    ensure_spu_firmwares(clean_all=args.clean_all)
    griffin_o = ensure_cv1k_frontend(clean_frontend=clean_frontend)
    rel_griffin_o = griffin_o.relative_to(ROOT)

    driverlist_path = OUT_DIR / "driverlist.h"
    n_drv = generate_cv1k_driverlist(driverlist_path)
    print(f"Generated {rel_out}/driverlist.h with {n_drv} CV1000 drivers (Release)")

    shutil.copy2(SPU_EPIC12_DIR / "epic12_spu.elf", OUT_DIR / "epic12_spu.elf")
    shutil.copy2(SPU_EPIC12_DIR / "epic12_spu_image.h", OUT_DIR / "epic12_spu_image.h")
    shutil.copy2(SPU_YMZ_DIR / "ymz770_spu.elf", OUT_DIR / "ymz770_spu.elf")
    shutil.copy2(SPU_YMZ_DIR / "ymz770_spu_image.h", OUT_DIR / "ymz770_spu_image.h")

    inc = " ".join([
        "-I/usr/local/cell/target/ppu/include",
        "-I/usr/local/cell/target/ppu/include/PSGL",
        f"-I{rel_out}",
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
    ])

    # Keep APP_TITLE = "FinalBurn Neo" (do NOT define SUBSET) so FinalBurn Neo.opt & .info stay intact.
    # Define SUPPORT_SPLIT_DRIVER + BUILD_CAVE to strip NeoGeo/PGM2/CHD/other boards cleanly.
    base_defs = [
        "-D__PS3__", "-D__LIBRETRO__", "-DWORDS_BIGENDIAN", "-DNDEBUG",
        "-DSUPPORT_SPLIT_DRIVER", "-DBUILD_CAVE",
        "-DEXTERNAL_ZLIB",
        "-DINCLUDE_7Z_SUPPORT", "-DZ7_PPMD_SUPPORT", "-DZ7_ST",
        "-DUSE_SPEEDHACKS",
        "-DFRONTEND_SUPPORTS_RGB565=1", "-DFBNEO_DEFAULT_AUDIO_RATE=44100",
        "-DPS3_MEMORY_DIAGNOSTIC=0",
        "-DPS3_MEMORY_POOL_SIZE_MB=8", "-DPS3_NATIVE_MEMORY=1",
        f"-DPS3_TITLE_ID_TOKEN={TITLE_ID}",
        "-DCV1K_FLASH_NATIVE_READ=1",
        "-DCV1K_FLASH_RSX_CACHE=1", "-DCV1K_FLASH_RSX_WINDOW=1",
        "-DCV1K_FLASH_RSX_WINDOW_BYTES=983040", "-DCV1K_CACHE_SETS=64",
        "-DPS3_QUIET_FRAME_LOGS=1",
        "-DPS3_BENCH_FRAME_CENSUS=0",
        "-DPS3_FLASH_IO_PROFILE=0",
        "-fno-asynchronous-unwind-tables", "-fno-unwind-tables",
    ]
    base_defines = " ".join(base_defs)

    # [1/7] Build or reuse cold CV1K base archive (libcv1k_base.a)
    base_a = ensure_base_archive(inc=inc, base_defines=base_defines, clean_base=clean_base)

    git_date, git_ver = git_version_info()
    git_hdr = OUT_DIR / "cv1k_git_version.h"
    git_hdr_text = (
        f'#ifndef GIT_DATE\n#define GIT_DATE "{git_date}"\n#endif\n'
        f'#ifndef GIT_VERSION\n#define GIT_VERSION "{git_ver}"\n#endif\n'
    )
    if not git_hdr.exists() or git_hdr.read_text(encoding="utf-8") != git_hdr_text:
        git_hdr.write_text(git_hdr_text, encoding="utf-8")

    hot_defs = list(base_defs) + [
        "-DSH3_PPC_DRC_TEST=1",
        "-DSH3_PPC_CACHE_BYTES=8388608",
        "-DSH3_PPC_TABLE_SIZE=32768",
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
        "-DEPIC12_FIXED_REVERSE_ALPHA=1", "-DEPIC12_FIXED_ADDITIVE=1",
        "-DYMZ770_SPU_OFFLOAD=1",
        "-DYMZ770_SPU_ASYNC_FRAME=1",
        "-DCV1K_FPS_STATS=0",
        "-DSH3_DRC_FASTMEM_PS3=1",
        "-DSALVIA_CV1K_STAMP_PROBE=2",
        "-DSH3_DRC_BLOCK_LINK=1",
        f"-include {rel_out}/cv1k_git_version.h",
    ]
    hot_defines = " ".join(hot_defs)

    invalidate_stale_hot_objs(
        clean=clean_hot,
        driverlist_mtime=driverlist_path.stat().st_mtime,
        hot_defines=hot_defines,
    )
    for force_o in ("d_cv1k.o", "ps3_wrap_main.o"):
        p = OUT_DIR / force_o
        if p.exists():
            p.unlink()

    hot_tus = [
        "src/burn/burn.cpp:burn.o",
        "src/cpu/sh4/sh4.cpp:sh4.o",
        "src/burn/drv/cave/d_cv1k.cpp:d_cv1k.o",
        "src/burn/devices/epic12.cpp:epic12.o",
        "src/burn/snd/ymz770.cpp:ymz770.o",
        "src/burn/snd/mpeg_audio.cpp:mpeg_audio.o",
        "src/burner/libretro/ps3_benchmark.cpp:ps3_benchmark.o",
        "src/burner/libretro/libretro.cpp:libretro.o",
        "src/burner/libretro/ps3_video_decouple.c:ps3_video_decouple.o",
    ]

    print("=== [2/7] Compiling hot CV1K Release TUs (pure source, CV1K_FPS_STATS=0, CV1K_NO_AUTOBOOT=1) ===")
    skip_ex = "0" if clean_hot else "1"
    env = dict(
        os.environ,
        OUT=str(rel_out),
        INC=inc,
        DEF=hot_defines,
        JOBS=str(os.cpu_count() or 4),
        SKIP_EXISTING=skip_ex,
    )
    subprocess.run(["bash", "tools/ps3_parallel_cc.sh"] + hot_tus, cwd=ROOT, env=env, check=True)

    wrap_env = dict(
        os.environ,
        OUT=str(rel_out),
        INC=inc,
        DEF=hot_defines + " -DCV1K_NO_AUTOBOOT=1",
        JOBS="1",
        SKIP_EXISTING="0",
    )
    subprocess.run(
        ["bash", "tools/ps3_parallel_cc.sh", "src/burner/libretro/ps3_wrap_main.c:ps3_wrap_main.o"],
        cwd=ROOT,
        env=wrap_env,
        check=True,
    )

    print("=== [2b/7] Assembling pure-source libcv1k_core.a (base + hot objects) ===")
    core_a = OUT_DIR / "libcv1k_core.a"
    if core_a.exists():
        core_a.unlink()
    shutil.copy2(base_a, core_a)

    hot_core_objs = (
        "burn.o sh4.o d_cv1k.o epic12.o ymz770.o mpeg_audio.o "
        "ps3_benchmark.o libretro.o ps3_wrap_main.o"
    )
    ppu_ar = f"{WINE} {PPU_BIN}/ppu-lv2-ar.exe"
    subprocess.run(
        [
            "docker", "run", "--rm",
            "-v", f"{SDK}:/usr/local/cell:ro",
            "-v", f"{OUT_DIR}:/b",
            "-w", "/b",
            IMAGE, "sh", "-c",
            f"{ppu_ar} rcs libcv1k_core.a {hot_core_objs} && chmod 666 libcv1k_core.a",
        ],
        check=True,
    )
    print(f"  Built {core_a.relative_to(ROOT)} ({core_a.stat().st_size:,} B)")

    print("=== [3/7] Linking cv1k_jit_release.elf & patching savestate wrap ===")
    wrap_flags = " ".join([
        "-Wl,--wrap=cellGameBootCheck", "-Wl,--wrap=cellGameContentPermit",
        "-Wl,--wrap=main", "-Wl,--wrap=content_save_state", "-Wl,--wrap=content_load_state",
        "-Wl,--wrap=psglCreateDeviceExtended", "-Wl,--wrap=glMapBuffer",
        "-Wl,--wrap=glUnmapBuffer", "-Wl,--wrap=glBufferData",
        "-Wl,--wrap=retroarch_fail", "-Wl,--wrap=exit",
    ])
    frontend_objs = " ".join([
        str(rel_griffin_o),
        "/frontend_objs/gfx/drivers_shader/ps3_stock_shader.ppu.o",
        "/frontend_objs/gfx/drivers/gl_shaders/stock_ps3.fpo.o",
        "/frontend_objs/gfx/drivers/gl_shaders/stock_ps3.vpo.o",
    ])
    libs = (
        f"-L/usr/local/cell/target/ppu/lib/PSGL/RSX/ultra-opt -lPSGL -lPSGLcgc "
        f"{rel_out}/libcv1k_core.a -lcgc -lgcm_cmdasm -lgcm_sys_stub -lresc_stub -lm "
        "-lio_stub -lfs_stub -lsysutil_stub -lsysutil_game_stub -lsysutil_screenshot_stub "
        "-lsysutil_np_stub -lpngdec_stub -lsysmodule_stub -laudio_stub -lnet_stub "
        "-lnetctl_stub -lpthread"
    )
    link_cmd = (
        f"{WINE} {PPU_BIN}/ppu-lv2-g++.exe -oformat=elf "
        f"{frontend_objs} {rel_out}/ps3_video_decouple.o {wrap_flags} {libs} "
        f"-o {rel_out}/cv1k_jit_release.elf && chmod 666 {rel_out}/cv1k_jit_release.elf"
    )
    with (OUT_DIR / "link.log").open("w") as log:
        subprocess.run(
            [
                "docker", "run", "--rm",
                "-v", f"{SDK}:/usr/local/cell:ro",
                "-v", f"{ROOT}:/work",
                "-v", f"{FRONTEND_OBJS_HOST}:/frontend_objs:ro",
                "-w", "/work",
                IMAGE, "sh", "-c", link_cmd,
            ],
            stdout=log,
            stderr=subprocess.STDOUT,
            check=True,
        )
    subprocess.run(["python3", "tools/patch_savestate_wrap.py", str(OUT_DIR / "cv1k_jit_release.elf")], check=True)

    print("=== [4/7] Signing compressed CEX 0x0001 core SELF (PS3HEN + CFW) ===")
    legacy_self = OUT_DIR / "fbneo_libretro_psl1ght.self"
    if legacy_self.exists():
        legacy_self.unlink()
    subprocess.run(
        [
            "docker", "run", "--rm",
            "-v", f"{OUT_DIR}:/b",
            "-w", "/b",
            SIGN_TOOLS_IMAGE, "sh", "-c",
            f"/opt/ps3dev-gcc13/bin/make_self cv1k_jit_release.elf {CORE_SELF_NAME} && chmod 666 {CORE_SELF_NAME}",
        ],
        check=True,
    )
    self_path = OUT_DIR / CORE_SELF_NAME
    hdr = self_path.read_bytes()[:16].hex()
    assert hdr == "534345000000000200010001000003f0", f"Unexpected CEX SELF header: {hdr}"

    print(f"=== [5/7] Patching matching RetroArch 1.10.3 Salamander (SSNE10001 -> {TITLE_ID}) & signing EBOOT.BIN ===")
    sal_bytes = SALAMANDER_ELF.read_bytes()
    assert len(TITLE_ID) == 9
    occ = sal_bytes.count(b"SSNE10001")
    assert occ == 2, f"Expected 2 occurrences of SSNE10001 in {SALAMANDER_ELF}, found {occ}"
    (OUT_DIR / "retroarch-salamander_ps3.elf").write_bytes(
        sal_bytes.replace(b"SSNE10001", TITLE_ID.encode("ascii"))
    )
    subprocess.run(
        [
            "docker", "run", "--rm",
            "-v", f"{OUT_DIR}:/b",
            "-w", "/b",
            SIGN_TOOLS_IMAGE, "sh", "-c",
            f"/opt/ps3dev-gcc13/bin/make_self_npdrm retroarch-salamander_ps3.elf EBOOT.BIN {CONTENT_ID} && chmod 666 EBOOT.BIN",
        ],
        check=True,
    )
    eboot_path = OUT_DIR / "EBOOT.BIN"
    ehdr = eboot_path.read_bytes()[:16].hex()
    assert ehdr.startswith("534345000000000200010001"), f"Unexpected NPDRM EBOOT header: {ehdr}"

    print(f"=== [6/7] Staging {TITLE_ID} Release PKG (icon + configs + playlist + 96 thumbnails + lite XMB/CHS assets + CRT shaders) ===")
    stage = OUT_DIR / "pkg_stage"
    if stage.exists():
        shutil.rmtree(stage)
    usrdir = stage / "USRDIR"
    cores_dir = usrdir / "cores"
    info_dir = usrdir / "info"
    cfg_core_dir = usrdir / "config" / "FinalBurn Neo"
    shaders_dir = usrdir / "shaders_cg"
    assets_dir = usrdir / "assets"
    playlists_dir = usrdir / "playlists"
    thumbs_dir = usrdir / "thumbnails"
    for d in (cores_dir, info_dir, cfg_core_dir, shaders_dir, assets_dir, playlists_dir, thumbs_dir):
        d.mkdir(parents=True, exist_ok=True)
    for runtime_sub in ("savestates", "savefiles", "system", "remaps", "logs"):
        rdir = usrdir / runtime_sub
        rdir.mkdir(parents=True, exist_ok=True)
        (rdir / ".keep").write_text("", encoding="utf-8")

    sfo_xml = OUT_DIR / "sfo.xml"
    sfo_xml.write_text(
        f"""<?xml version="1.0" ?>
<sfo>
\t<value name="APP_VER" type="string">01.00</value>
\t<value name="ATTRIBUTE" type="integer">0</value>
\t<value name="BOOTABLE" type="integer">1</value>
\t<value name="CATEGORY" type="string">HG</value>
\t<value name="LICENSE" type="string">Cave CV1000 Universal SH-3 JIT Release (RetroArch 1.10.3 + 5-SPU)</value>
\t<value name="PARENTAL_LEVEL" type="integer">0</value>
\t<value name="PS3_SYSTEM_VER" type="string">01.8000</value>
\t<value name="RESOLUTION" type="integer">63</value>
\t<value name="SOUND_FORMAT" type="integer">279</value>
\t<value name="TITLE" type="string">CV1K Universal JIT</value>
\t<value name="TITLE_ID" type="string">{TITLE_ID}</value>
\t<value name="VERSION" type="string">01.00</value>
</sfo>
""",
        encoding="utf-8",
    )
    subprocess.run(
        [str(ROOT / "psl1ght-current-src/tools/sfo_pkg/sfo"), "-f", str(sfo_xml), str(stage / "PARAM.SFO")],
        check=True,
    )
    if not CV1K_ICON_PATH.exists():
        subprocess.run(["python3", str(ROOT / "tools/gen_cv1k_icon.py")], check=True)
    shutil.copy2(CV1K_ICON_PATH, stage / "ICON0.PNG")
    shutil.copy2(eboot_path, usrdir / "EBOOT.BIN")
    shutil.copy2(self_path, cores_dir / CORE_SELF_NAME)
    shutil.copy2(OUT_DIR / "epic12_spu.elf", cores_dir / "epic12_spu.elf")
    shutil.copy2(OUT_DIR / "epic12_spu.elf", usrdir / "epic12_spu.elf")

    info_src = ROOT / "packages/mmpork/USRDIR/info/fbneo_libretro.info"
    if info_src.exists():
        shutil.copy2(info_src, info_dir / "fbneo_libretro.info")

    (usrdir / "retroarch-salamander.cfg").write_text(
        f'libretro_path = "/dev_hdd0/game/{TITLE_ID}/USRDIR/cores/{CORE_SELF_NAME}"\n',
        encoding="utf-8",
    )

    # Bundle verified PS3 retroarch.cfg & FinalBurn Neo.opt with low-memory XMB/CHS & thumbnail fixes
    ps3_cfg = OUT_DIR / "ps3_retroarch.cfg"
    if ps3_cfg.exists():
        ra_cfg = ps3_cfg.read_text(encoding="utf-8", errors="replace")
    else:
        ra_cfg = (ROOT / "packages/mmpork/USRDIR/retroarch.cfg").read_text(encoding="utf-8", errors="replace")
    lang_map = {"en": "0", "chs": "12"}
    ra_cfg = apply_release_retroarch_cfg(
        ra_cfg,
        TITLE_ID,
        menu_driver=args.menu_driver,
        user_language=lang_map.get(args.lang),
        rom_dir=args.rom_dir,
    )
    (usrdir / "retroarch.cfg").write_text(ra_cfg, encoding="utf-8")

    ps3_opt = OUT_DIR / "ps3_fbneo.opt"
    if ps3_opt.exists():
        shutil.copy2(ps3_opt, cfg_core_dir / "FinalBurn Neo.opt")

    # Bundle ultra-low-memory XMB + Simplified Chinese assets (auto-generate if missing)
    if not (LITE_ASSETS_DIR / "pkg/chinese-fallback-font.ttf").exists():
        subprocess.run(
            ["python3", str(ROOT / "tools/build_ps3_lite_xmb_assets.py"),
             "--out", str(LITE_ASSETS_DIR), "--icon-size", "64"],
            check=True,
        )
    shutil.copytree(LITE_ASSETS_DIR, assets_dir, dirs_exist_ok=True)

    # Bundle CV1000 playlist (32 drivers) & PS3 low-memory thumbnails (Snaps/Titles/Boxarts, <=320px)
    subprocess.run(
        [
            "python3", str(ROOT / "tools/build_cv1k_playlist_and_thumbs.py"),
            "--out", str(CV1K_THUMBS_DIR),
            "--title-id", TITLE_ID,
            "--core-self", CORE_SELF_NAME,
            "--rom-dir", args.rom_dir,
        ],
        check=True,
    )
    shutil.copytree(CV1K_THUMBS_DIR / "playlists", playlists_dir, dirs_exist_ok=True)
    shutil.copytree(CV1K_THUMBS_DIR / "thumbnails", thumbs_dir, dirs_exist_ok=True)

    # Bundle both CRT shader packs (crt-geom-ps3-lite + recursive includes, and crt-easymode-ps3)
    shutil.copytree(CRT_GEOM_DIR, shaders_dir, dirs_exist_ok=True)
    for fn in ("crt-easymode-ps3.cgp", "crt-easymode-ps3.cg"):
        shutil.copy2(CRT_EASY_DIR / fn, shaders_dir / "crt" / fn)

    pkg_out = ROOT / "packages" / PKG_NAME
    if pkg_out.exists():
        pkg_out.unlink()
    subprocess.run(
        [str(ROOT / "psl1ght-current-src/tools/sfo_pkg/pkg"),
         f"--contentid={CONTENT_ID}", str(stage), str(pkg_out)],
        check=True,
    )

    d_dst = Path("/mnt/d") / PKG_NAME
    if Path("/mnt/d").exists():
        shutil.copy2(pkg_out, d_dst)

    print(f"\n=== CV1K Universal JIT Release Build Complete ({n_drv} drivers, {TITLE_ID}) ===")
    for p in (core_a, OUT_DIR / "cv1k_jit_release.elf", self_path, eboot_path, pkg_out, d_dst):
        if p.exists():
            print(f"  {p}: {p.stat().st_size:,} bytes | md5={hash_file(p, 'md5')} | sha256={hash_file(p, 'sha256')}")

    if not args.no_upload and args.host:
        print(f"=== [7/7] Uploading {PKG_NAME} to {args.host}:/dev_hdd0/packages/ ===")
        upload_ftp(pkg_out, args.host)


if __name__ == "__main__":
    main()
