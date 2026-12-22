#!/usr/bin/env python3
"""Build Universal CV1000 SH-3 JIT Release PS3 SELF & PKG (Title ID: CAVE00099).

Release configuration:
  - All 32 CV1000 drivers registered (Universal SH-3 JIT, 3.0 MiB link stubs, 512M Fastmem)
  - 4-SPU EPIC12 (s0d5/s1d7/s2d0 extended blend modes) + 5th-SPU YMZ770C async audio
  - CV1K_FPS_STATS=0 (no runtime telemetry file writes)
  - CV1K_NO_AUTOBOOT=1 (boots directly into RetroArch menu to pick ROMs manually)
  - Matching RetroArch 1.10.3 Cell SDK Salamander EBOOT.BIN & in-game frontend
  - Bundles verified retroarch.cfg, FinalBurn Neo.opt, crt-easymode-ps3 & crt-geom-ps3-lite
"""
import argparse
import ftplib
import hashlib
import os
import re
import shutil
import socket
import subprocess
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REL_DIR = ROOT / "build-cellsdk-mmpork-release"
EXP_DIR = ROOT / "build-cellsdk-cv1k-jit-exp"
OUT_DIR = ROOT / "build-cellsdk-cv1k-jit-release"
SPU_EPIC12_DIR = ROOT / "build-epic12-spu-bell"
SPU_YMZ_DIR = ROOT / "build-ymz770-spu"
SDK = ROOT / ".cellsdk-4.75-full/4.75/cell"
IMAGE = "cellsdk-4.75-wine:bookworm"
PSL1GHT_IMAGE = "ps3dev-gcc13:rsxfix"
WINE = "/usr/lib/wine/wine"
PPU_BIN = "/usr/local/cell/host-win32/ppu/bin"

RETROARCH_ORIG = Path(
    os.environ.get("RETROARCH_ORIG", str(ROOT.parent / "retroarch-psx-ce-upgrade/RetroArch_Orig"))
)
FRONTEND_OBJS_HOST = str(RETROARCH_ORIG / "objs/snc")
SALAMANDER_ELF = RETROARCH_ORIG / "retroarch-salamander_ps3.elf"

CRT_GEOM_DIR = ROOT / "crt_geom_ps3_lite_20260921/deploy/shaders_cg"
CRT_EASY_DIR = ROOT / "crt_easymode_ps3_ggfpIt"
LITE_ASSETS_DIR = ROOT / "build-ps3-xmb-lite-assets"

TITLE_ID = "CAVE00099"
CONTENT_ID = f"UP0001-{TITLE_ID}_00-0000000000000001"
PKG_NAME = "CV1K_Universal_JIT_Release_PS3.pkg"
PS3_HOST = os.environ.get("PS3_HOST", "")

# Source/header dependencies used to validate cached .o freshness before reuse
OBJ_DEPS = {
    "burn.o": ["src/burn/burn.cpp", "src/burn/burnint.h"],
    "sh4.o": ["src/cpu/sh4/sh4.cpp", "src/cpu/sh4/*.h"],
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


def sync_reusable_objs(clean: bool) -> None:
    """Sync up-to-date .o files from EXP_DIR into OUT_DIR and invalidate any stale .o."""
    reusable_objs = list(OBJ_DEPS.keys())
    if clean:
        for obj in reusable_objs:
            p = OUT_DIR / obj
            if p.exists():
                p.unlink()
        return

    for obj in reusable_objs:
        src_o = EXP_DIR / obj
        dst_o = OUT_DIR / obj
        dep_mtime = latest_dep_mtime(OBJ_DEPS[obj])

        src_valid = src_o.exists() and src_o.stat().st_mtime >= dep_mtime
        dst_valid = dst_o.exists() and dst_o.stat().st_mtime >= dep_mtime

        if src_valid:
            need_copy = (
                not dst_valid
                or src_o.stat().st_mtime > dst_o.stat().st_mtime
                or src_o.stat().st_size != dst_o.stat().st_size
            )
            if need_copy:
                shutil.copy2(src_o, dst_o)
                print(f"  [SYNC] {obj} <- EXP_DIR ({dst_o.stat().st_size:,} B)")
        elif dst_o.exists() and not dst_valid:
            dst_o.unlink()
            print(f"  [STALE] Removed outdated {obj} (older than source/headers) -> will recompile")


def apply_release_retroarch_cfg(
    ra_cfg: str,
    title_id: str,
    menu_driver: str = "rgui",
    user_language: str | None = None,
) -> str:
    """Normalize retroarch.cfg paths and enforce PS3 low-memory XMB + CHS + thumbnail settings."""
    ra_cfg = ra_cfg.replace("/dev_hdd0/game/CAVE00002/", f"/dev_hdd0/game/{title_id}/")
    ra_cfg = ra_cfg.replace("/dev_hdd0/game/ARCD00001/USRDIR/thumbnail", f"/dev_hdd0/game/{title_id}/USRDIR/thumbnails")

    overrides = {
        "assets_directory": f'"/dev_hdd0/game/{title_id}/USRDIR/assets"',
        "thumbnails_directory": f'"/dev_hdd0/game/{title_id}/USRDIR/thumbnails"',
        "menu_driver": f'"{menu_driver}"',
        "menu_thumbnails": '"1"',
        "menu_left_thumbnails": '"2"',
        "rgui_inline_thumbnails": '"true"',
        # Low-memory XMB + Simplified Chinese safeguards (prevent RSX VRAM / XDR OOM)
        "menu_shader_pipeline": '"0"',
        "menu_scale_factor": '"0.950000"',
        "menu_enable_widgets": '"false"',
        "video_font_size": '"24.000000"',
        "xmb_shadows_enable": '"false"',
        "menu_dynamic_wallpaper_enable": '"false"',
        "xmb_font": '""',
        "video_font_path": f'"/dev_hdd0/game/{title_id}/USRDIR/assets/pkg/chinese-fallback-font.ttf"',
        # Video / CRT shader defaults
        "video_shader_enable": '"true"',
        "video_smooth": '"false"',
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
    dst_path.write_text("\n".join(lines), encoding="utf-8")
    return len(drivers)


def upload_ftp(pkg_path: Path, host: str) -> None:
    ftp = ftplib.FTP()
    last_err = None
    for attempt in range(3):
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
    parser.add_argument("--clean", action="store_true", help="Recompile all 8 core TUs instead of reusing unchanged .o")
    parser.add_argument("--menu-driver", choices=("rgui", "xmb"), default="xmb",
                        help="Default menu driver in bundled retroarch.cfg (default: xmb)")
    parser.add_argument("--lang", choices=("en", "chs"), default="chs",
                        help="Default user_language in bundled retroarch.cfg (en=0, chs=12, default: chs)")
    args = parser.parse_args()

    os.chdir(ROOT)
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    rel_out = OUT_DIR.relative_to(ROOT)

    assert (REL_DIR / "a.a").exists(), "Missing build-cellsdk-mmpork-release/a.a"
    assert (REL_DIR / "ps3_video_decouple.o").exists(), "Missing ps3_video_decouple.o"
    assert SALAMANDER_ELF.exists(), f"Missing RetroArch 1.10.3 Salamander ELF: {SALAMANDER_ELF}"
    assert (SPU_EPIC12_DIR / "epic12_spu_image.h").exists(), "Missing epic12_spu_image.h"
    assert (SPU_YMZ_DIR / "ymz770_spu_image.h").exists(), "Missing ymz770_spu_image.h"
    assert CRT_GEOM_DIR.exists(), f"Missing CRT Geom shader tree: {CRT_GEOM_DIR}"
    assert (CRT_EASY_DIR / "crt-easymode-ps3.cgp").exists(), f"Missing CRT EasyMode: {CRT_EASY_DIR}"

    n_drv = generate_cv1k_driverlist(OUT_DIR / "driverlist.h")
    print(f"Generated {rel_out}/driverlist.h with {n_drv} CV1000 drivers (Release)")

    shutil.copy2(REL_DIR / "ps3_video_decouple.o", OUT_DIR / "ps3_video_decouple.o")
    shutil.copy2(SPU_EPIC12_DIR / "epic12_spu.elf", OUT_DIR / "epic12_spu.elf")
    shutil.copy2(SPU_EPIC12_DIR / "epic12_spu_image.h", OUT_DIR / "epic12_spu_image.h")
    shutil.copy2(SPU_YMZ_DIR / "ymz770_spu.elf", OUT_DIR / "ymz770_spu.elf")
    shutil.copy2(SPU_YMZ_DIR / "ymz770_spu_image.h", OUT_DIR / "ymz770_spu_image.h")

    # Sync up-to-date .o files from EXP_DIR (checks mtime/size vs sources); always recompile d_cv1k.o & ps3_wrap_main.o
    sync_reusable_objs(clean=args.clean)
    for force_o in ("d_cv1k.o", "ps3_wrap_main.o"):
        p = OUT_DIR / force_o
        if p.exists():
            p.unlink()

    inc = " ".join([
        "-I/usr/local/cell/target/ppu/include",
        "-I/usr/local/cell/target/ppu/include/PSGL",
        f"-I{rel_out}",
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

    common_defs = [
        "-D__PS3__", "-D__LIBRETRO__", "-DWORDS_BIGENDIAN",
        "-DSH3_PPC_DRC_TEST=1",
        "-DSH3_PPC_CACHE_BYTES=8388608",
        "-DSH3_PPC_TABLE_SIZE=32768",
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
        "-DEPIC12_FIXED_REVERSE_ALPHA=1", "-DEPIC12_FIXED_ADDITIVE=1",
        "-DYMZ770_SPU_OFFLOAD=1",
        "-DYMZ770_SPU_ASYNC_FRAME=1",
        "-DCV1K_FLASH_NATIVE_READ=1",
        "-DCV1K_FLASH_RSX_CACHE=1", "-DCV1K_FLASH_RSX_WINDOW=1",
        "-DCV1K_FLASH_RSX_WINDOW_BYTES=983040", "-DCV1K_CACHE_SETS=64",
        "-DPS3_QUIET_FRAME_LOGS=1",
        "-DPS3_BENCH_FRAME_CENSUS=0",
        "-DPS3_FLASH_IO_PROFILE=0",
        "-DCV1K_FPS_STATS=0",
        "-DSH3_DRC_FASTMEM_PS3=1",
        "-DSALVIA_CV1K_STAMP_PROBE=2",
        "-DSH3_DRC_BLOCK_LINK=1",
        "-fno-asynchronous-unwind-tables", "-fno-unwind-tables",
    ]
    defines = " ".join(common_defs)

    core_tus = [
        "src/burn/burn.cpp:burn.o",
        "src/cpu/sh4/sh4.cpp:sh4.o",
        "src/burn/drv/cave/d_cv1k.cpp:d_cv1k.o",
        "src/burn/devices/epic12.cpp:epic12.o",
        "src/burn/snd/ymz770.cpp:ymz770.o",
        "src/burn/snd/mpeg_audio.cpp:mpeg_audio.o",
        "src/burner/libretro/ps3_benchmark.cpp:ps3_benchmark.o",
        "src/burner/libretro/libretro.cpp:libretro.o",
    ]

    print("=== [1/7] Incremental compiling Release TUs (CV1K_FPS_STATS=0, CV1K_NO_AUTOBOOT=1) ===")
    skip_ex = "0" if args.clean else "1"
    env = dict(os.environ, OUT=str(rel_out), INC=inc, DEF=defines, JOBS=str(os.cpu_count()), SKIP_EXISTING=skip_ex)
    subprocess.run(["bash", "tools/ps3_parallel_cc.sh"] + core_tus, cwd=ROOT, env=env, check=True)

    wrap_env = dict(os.environ, OUT=str(rel_out), INC=inc,
                    DEF=defines + " -DCV1K_NO_AUTOBOOT=1", JOBS="1", SKIP_EXISTING="0")
    subprocess.run(["bash", "tools/ps3_parallel_cc.sh", "src/burner/libretro/ps3_wrap_main.c:ps3_wrap_main.o"],
                   cwd=ROOT, env=wrap_env, check=True)

    print("=== [2/7] Stripping offline AOT objects from a.a & updating with Release objects ===")
    target_a = OUT_DIR / "a.a"
    if target_a.exists():
        target_a.unlink()
    shutil.copy2(REL_DIR / "a.a", target_a)

    aot_objs = [
        "cv1k_runtime.o", "sh3_interpret.o", "sh3_dispatch_table.o",
        "mmpork_hot_blocks.o", "mmpork_hot_blocks_ext.o",
    ] + [f"sh3_code_{i}.o" for i in range(16)]
    new_objs = (
        "burn.o sh4.o d_cv1k.o epic12.o ymz770.o mpeg_audio.o "
        "ps3_benchmark.o libretro.o ps3_wrap_main.o"
    )
    ppu_ar = f"{WINE} {PPU_BIN}/ppu-lv2-ar.exe"
    subprocess.run(
        ["docker", "run", "--rm", "-v", f"{SDK}:/usr/local/cell:ro",
         "-v", f"{OUT_DIR}:/b", "-w", "/b", IMAGE, "sh", "-c",
         f"{ppu_ar} d a.a {' '.join(aot_objs)} && {ppu_ar} r a.a {new_objs} && chmod 666 a.a"],
        check=True,
    )

    print("=== [3/7] Linking cv1k_jit_release.elf & patching savestate wrap ===")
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
        f"-o {rel_out}/cv1k_jit_release.elf && chmod 666 {rel_out}/cv1k_jit_release.elf"
    )
    with (OUT_DIR / "link.log").open("w") as log:
        subprocess.run(
            ["docker", "run", "--rm", "-v", f"{SDK}:/usr/local/cell:ro",
             "-v", f"{ROOT}:/work", "-v", f"{FRONTEND_OBJS_HOST}:/frontend_objs:ro",
             "-w", "/work", IMAGE, "sh", "-c", link_cmd],
            stdout=log, stderr=subprocess.STDOUT, check=True,
        )
    subprocess.run(["python3", "tools/patch_savestate_wrap.py", str(OUT_DIR / "cv1k_jit_release.elf")], check=True)

    print("=== [4/7] Signing compressed CEX 0x0001 core SELF (PS3HEN + CFW) ===")
    subprocess.run(
        ["docker", "run", "--rm", "-v", f"{OUT_DIR}:/b", "-w", "/b", PSL1GHT_IMAGE, "sh", "-c",
         "/opt/ps3dev-gcc13/bin/make_self cv1k_jit_release.elf fbneo_libretro_psl1ght.self && chmod 666 fbneo_libretro_psl1ght.self"],
        check=True,
    )
    self_path = OUT_DIR / "fbneo_libretro_psl1ght.self"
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
        ["docker", "run", "--rm", "-v", f"{OUT_DIR}:/b", "-w", "/b", PSL1GHT_IMAGE, "sh", "-c",
         f"/opt/ps3dev-gcc13/bin/make_self_npdrm retroarch-salamander_ps3.elf EBOOT.BIN {CONTENT_ID} && chmod 666 EBOOT.BIN"],
        check=True,
    )
    eboot_path = OUT_DIR / "EBOOT.BIN"
    ehdr = eboot_path.read_bytes()[:16].hex()
    assert ehdr.startswith("534345000000000200010001"), f"Unexpected NPDRM EBOOT header: {ehdr}"

    print(f"=== [6/7] Staging {TITLE_ID} Release PKG (configs + lite XMB/CHS assets + CRT shaders) ===")
    stage = OUT_DIR / "pkg_stage"
    if stage.exists():
        shutil.rmtree(stage)
    usrdir = stage / "USRDIR"
    cores_dir = usrdir / "cores"
    info_dir = usrdir / "info"
    cfg_core_dir = usrdir / "config" / "FinalBurn Neo"
    shaders_dir = usrdir / "shaders_cg"
    assets_dir = usrdir / "assets"
    for d in (cores_dir, info_dir, cfg_core_dir, shaders_dir, assets_dir):
        d.mkdir(parents=True, exist_ok=True)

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
    shutil.copy2(ROOT / "packages/mmpork/ICON0.PNG", stage / "ICON0.PNG")
    shutil.copy2(eboot_path, usrdir / "EBOOT.BIN")
    shutil.copy2(self_path, cores_dir / "fbneo_libretro_psl1ght.self")
    shutil.copy2(OUT_DIR / "epic12_spu.elf", cores_dir / "epic12_spu.elf")
    shutil.copy2(OUT_DIR / "epic12_spu.elf", usrdir / "epic12_spu.elf")

    info_src = ROOT / "packages/mmpork/USRDIR/info/fbneo_libretro.info"
    if info_src.exists():
        shutil.copy2(info_src, info_dir / "fbneo_libretro.info")

    (usrdir / "retroarch-salamander.cfg").write_text(
        f'libretro_path = "/dev_hdd0/game/{TITLE_ID}/USRDIR/cores/fbneo_libretro_psl1ght.self"\n',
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
    for p in (self_path, eboot_path, pkg_out, d_dst):
        if p.exists():
            print(f"  {p}: {p.stat().st_size:,} bytes | md5={hash_file(p, 'md5')} | sha256={hash_file(p, 'sha256')}")

    if not args.no_upload and args.host:
        print(f"=== [7/7] Uploading {PKG_NAME} to {args.host}:/dev_hdd0/packages/ ===")
        upload_ftp(pkg_out, args.host)


if __name__ == "__main__":
    main()
