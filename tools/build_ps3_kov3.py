#!/usr/bin/env python3
"""
Build standalone PS3 Cell SDK executable and PKG for Knights of Valour 3 (kov3.zip / KOV300001).
Uses base archive from build-cellsdk-stage117-universal-v1-20261117 and compiles updated
PGM2 streaming cache + BE fixes + PS3 wrapper TUs via Cell SDK (cellsdk-4.75-wine:bookworm).
Does NOT touch ddpdfk/mmpork/ibara binaries and does NOT deploy to PS3.
"""
import hashlib
import os
import shutil
import subprocess
from pathlib import Path

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
BASE_DIR = ROOT / "build-cellsdk-stage117-universal-v1-20261117"
OUT_DIR = ROOT / "build-cellsdk-kov3"
SDK = ROOT / ".cellsdk-4.75-full/4.75/cell"
FRONTEND_OBJS = Path.home() / "src/retroarch-psx-ce-upgrade/RetroArch_Orig/objs/snc"
IMAGE = "cellsdk-4.75-wine:bookworm"
WINE = "/usr/lib/wine/wine"
PPU_BIN = "/usr/local/cell/host-win32/ppu/bin"


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def run_docker(mounts: list[tuple[str, str]], workdir: str, cmd: str) -> None:
    args = ["docker", "run", "--rm"]
    for host, cont in mounts:
        args.extend(["-v", f"{host}:{cont}"])
    args.extend(["-w", workdir, IMAGE, "sh", "-c", cmd])
    subprocess.run(args, check=True)


def main() -> None:
    assert (BASE_DIR / "a.a").exists(), f"Missing {BASE_DIR / 'a.a'}"
    assert (ROOT / "reports/orig_salamander.bin").exists(), "Missing reports/orig_salamander.bin"

    if OUT_DIR.exists():
        try:
            shutil.rmtree(OUT_DIR)
        except PermissionError:
            run_docker([(str(ROOT), "/work")], "/work", f"rm -rf {OUT_DIR.name}")
    OUT_DIR.mkdir(parents=True, exist_ok=True)

    (OUT_DIR / "driverlist.h").write_text(
        """// Minimal single-driver list for standalone KOV3 PS3 release
#define DRV extern struct BurnDriver
DRV\t\tBurnDrvkov3;
DRV\t\tBurnDrvkov3_102;
DRV\t\tBurnDrvkov3_101;
DRV\t\tBurnDrvkov3_100;
DRV\t\tBurnDrvkov3d;
DRV\t\tBurnDrvkov3d_100;
DRV\t\tBurnDrvkov3d_101;
DRV\t\tBurnDrvkov3d_102;

static struct BurnDriver* pDriver[] = {
\t&BurnDrvkov3,
\t&BurnDrvkov3_102,
\t&BurnDrvkov3_101,
\t&BurnDrvkov3_100,
\t&BurnDrvkov3d,
\t&BurnDrvkov3d_100,
\t&BurnDrvkov3d_101,
\t&BurnDrvkov3d_102,
};

struct game_sourcefile_entry {
\tchar *game_name;
\tchar *sourcefile;
};

static game_sourcefile_entry sourcefile_table[] = {
\t{ "kov3", "pgm2/d_pgm2.cpp"},
\t{ "kov3_102", "pgm2/d_pgm2.cpp"},
\t{ "kov3_101", "pgm2/d_pgm2.cpp"},
\t{ "kov3_100", "pgm2/d_pgm2.cpp"},
\t{ "kov3d", "pgm2/d_pgm2.cpp"},
\t{ "kov3d_100", "pgm2/d_pgm2.cpp"},
\t{ "kov3d_101", "pgm2/d_pgm2.cpp"},
\t{ "kov3d_102", "pgm2/d_pgm2.cpp"},
\t{ "\\0", "\\0"}
};
""",
        encoding="utf-8",
    )

    fresh_tus = [
        "src/burn/burn.cpp:burn.o",
        "src/burn/drv/pgm2/d_pgm2.cpp:d_pgm2.o",
        "src/burn/drv/pgm2/pgm2_run.cpp:pgm2_run.o",
        "src/burn/drv/pgm2/pgm2_draw.cpp:pgm2_draw.o",
        "src/burn/drv/pgm2/pgm2_crypt.cpp:pgm2_crypt.o",
        "src/burn/snd/ymz770.cpp:ymz770.o",
        "src/burn/snd/mpeg_audio.cpp:mpeg_audio.o",
        "src/cpu/arm9/arm9.cpp:arm9.o",
        "src/burn/ps3_memory_pool.c:ps3_memory_pool.o",
        "src/burner/libretro/ps3_benchmark.cpp:ps3_benchmark.o",
        "src/burner/libretro/ps3_wrap_main.c:ps3_wrap_main.o",
        "src/burner/libretro/libretro.cpp:libretro.o",
        "standalone/gen_kov3/arm9_dispatch_table.c:arm9_dispatch_table.o",
    ] + [f"standalone/gen_kov3/arm9_code_{i}.c:arm9_code_{i}.o" for i in range(8)]

    inc = " ".join([
        "-I/usr/local/cell/target/ppu/include",
        "-I/usr/local/cell/target/ppu/include/PSGL",
        f"-I{OUT_DIR.name}",
        "-Istandalone/gen_kov3",
        "-Isrc/burner/win32",
        "-Isrc/burner/libretro/libretro-common/include",
        "-Isrc/burner/libretro",
        "-Isrc/burn",
        "-Isrc/burn/drv/pgm2",
        "-Isrc/cpu",
        "-Isrc/cpu/arm9",
        "-Isrc/cpu/arm7",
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
    defs = " ".join([
        "-D__PS3__", "-D__LIBRETRO__", "-DWORDS_BIGENDIAN",
        "-DPGM2_GAME_KOV3=1", "-DPS3_PGM2_FILE_CACHE=1",
        "-DFRONTEND_SUPPORTS_RGB565=1", "-DFBNEO_DEFAULT_AUDIO_RATE=44100",
        f"-DPS3_MEMORY_DIAGNOSTIC={1 if bench_profile else 0}",
        "-DPS3_MEMORY_POOL_SIZE_MB=8",
        "-DPS3_NATIVE_MEMORY=1",
        "-DPS3_PGM_MASK_FILE_CACHE=1", "-DPS3_PGM_COLOR_FILE_CACHE=1",
        "-DPS3_QUIET_FRAME_LOGS=1",
        f"-DPS3_BENCH_FRAME_CENSUS={1 if bench_profile else 0}",
        "-DKOV3_ARM9_STATIC_REC=1",
    ])

    env = os.environ.copy()
    env["OUT"] = str(OUT_DIR.relative_to(ROOT))
    env["INC"] = inc
    env["DEF"] = defs

    print("=== [1/5] Compiling KOV3 / PGM2 objects via Cell SDK parallel cc ===")
    subprocess.run(["bash", "tools/ps3_parallel_cc.sh"] + fresh_tus, cwd=ROOT, env=env, check=True)

    print("=== [2/5] Updating archive a.a ===")
    target_a = OUT_DIR / "a.a"
    shutil.copy2(BASE_DIR / "a.a", target_a)
    new_objs = " ".join(spec.split(":")[1] for spec in fresh_tus)
    ar_exe = f"{WINE} {PPU_BIN}/ppu-lv2-ar.exe"
    run_docker(
        [(str(SDK), "/usr/local/cell:ro"), (str(OUT_DIR), "/b")],
        "/b",
        f"{ar_exe} r a.a {new_objs} && chmod 666 a.a",
    )

    print("=== [3/5] Linking kov3_fbneo.elf and patching savestate wrap ===")
    wraps = " ".join([
        "-Wl,--wrap=cellGameBootCheck",
        "-Wl,--wrap=cellGameContentPermit",
        "-Wl,--wrap=main",
        "-Wl,--wrap=content_save_state",
        "-Wl,--wrap=content_load_state",
        "-Wl,--wrap=psglCreateDeviceExtended",
        "-Wl,--wrap=glMapBuffer",
        "-Wl,--wrap=glUnmapBuffer",
        "-Wl,--wrap=glBufferData",
        "-Wl,--wrap=retroarch_fail",
        "-Wl,--wrap=exit",
    ])
    gpp_exe = f"{WINE} {PPU_BIN}/ppu-lv2-g++.exe"
    link_cmd = (
        f"{gpp_exe} -oformat=elf "
        "/frontend_objs/griffin/griffin.ppu.o "
        "/frontend_objs/gfx/drivers_shader/ps3_stock_shader.ppu.o "
        "/frontend_objs/gfx/drivers/gl_shaders/stock_ps3.fpo.o "
        "/frontend_objs/gfx/drivers/gl_shaders/stock_ps3.vpo.o "
        f"{wraps} "
        "-L/usr/local/cell/target/ppu/lib/PSGL/RSX/ultra-opt -lPSGL -lPSGLcgc "
        f"{OUT_DIR.name}/a.a "
        "-lcgc -lgcm_cmdasm -lgcm_sys_stub -lresc_stub -lm -lio_stub -lfs_stub "
        "-lsysutil_stub -lsysutil_game_stub -lsysutil_screenshot_stub -lsysutil_np_stub "
        "-lpngdec_stub -lsysmodule_stub -laudio_stub -lnet_stub -lnetctl_stub -lpthread "
        f"-o {OUT_DIR.name}/kov3_fbneo.elf && chmod 666 {OUT_DIR.name}/kov3_fbneo.elf"
    )
    run_docker(
        [
            (str(SDK), "/usr/local/cell:ro"),
            (str(ROOT), "/work"),
            (str(FRONTEND_OBJS), "/frontend_objs:ro"),
        ],
        "/work",
        link_cmd,
    )

    subprocess.run(
        ["python3", "tools/patch_savestate_wrap.py", str(OUT_DIR / "kov3_fbneo.elf")],
        cwd=ROOT,
        check=True,
    )

    print("=== [4/5] Signing NPDRM SELF ===")
    mkfself = f"{WINE} /usr/local/cell/host-win32/bin/make_fself_npdrm.exe"
    run_docker(
        [(str(SDK), "/usr/local/cell:ro"), (str(OUT_DIR), "/b")],
        "/b",
        f"{mkfself} kov3_fbneo.elf kov3_fbneo.self && chmod 666 kov3_fbneo.self",
    )

    print("=== [5/5] Staging packages/kov3 (KOV300001) and building Kov3_PS3.pkg ===")
    pkg_dir = ROOT / "packages/kov3"
    if pkg_dir.exists():
        shutil.rmtree(pkg_dir)
    usrdir = pkg_dir / "USRDIR"
    cores_dir = usrdir / "cores"
    info_dir = usrdir / "info"
    cores_dir.mkdir(parents=True, exist_ok=True)
    info_dir.mkdir(parents=True, exist_ok=True)

    sfo_xml = """<?xml version="1.0" ?>
<sfo>
\t<value name="APP_VER" type="string">01.00</value>
\t<value name="ATTRIBUTE" type="integer">0</value>
\t<value name="BOOTABLE" type="integer">1</value>
\t<value name="CATEGORY" type="string">HG</value>
\t<value name="LICENSE" type="string">IGS PGM2 PS3 Streaming Cache Edition</value>
\t<value name="PARENTAL_LEVEL" type="integer">0</value>
\t<value name="PS3_SYSTEM_VER" type="string">01.8000</value>
\t<value name="RESOLUTION" type="integer">63</value>
\t<value name="SOUND_FORMAT" type="integer">279</value>
\t<value name="TITLE" type="string">Knights of Valour 3 (三国战纪3)</value>
\t<value name="TITLE_ID" type="string">KOV300001</value>
\t<value name="VERSION" type="string">01.00</value>
</sfo>
"""
    (pkg_dir / "sfo.xml").write_text(sfo_xml, encoding="utf-8")
    if not (pkg_dir / "ICON0.PNG").exists():
        shutil.copy2(ROOT / "packages/mmpork/ICON0.PNG", pkg_dir / "ICON0.PNG")
    shutil.copy2(ROOT / "reports/orig_salamander.bin", usrdir / "EBOOT.BIN")
    shutil.copy2(OUT_DIR / "kov3_fbneo.self", cores_dir / "fbneo_libretro_psl1ght.self")
    shutil.copy2(
        ROOT / "packages/mmpork/USRDIR/info/fbneo_libretro.info",
        info_dir / "fbneo_libretro.info",
    )
    (usrdir / "retroarch-salamander.cfg").write_text(
        'libretro_path = "/dev_hdd0/game/KOV300001/USRDIR/cores/fbneo_libretro_psl1ght.self"\n',
        encoding="utf-8",
    )
    ra_cfg = (ROOT / "packages/mmpork/USRDIR/retroarch.cfg").read_text(encoding="utf-8")
    ra_cfg = (
        ra_cfg.replace("/dev_hdd0/game/CAVE00002/", "/dev_hdd0/game/KOV300001/")
        .replace('audio_sync = "true"', 'audio_sync = "false"')
        .replace('video_vsync = "false"', 'video_vsync = "true"')
    )
    (usrdir / "retroarch.cfg").write_text(ra_cfg, encoding="utf-8")

    subprocess.run(
        [
            str(ROOT / "psl1ght-current-src/tools/sfo_pkg/sfo"),
            "--fromxml", str(pkg_dir / "sfo.xml"),
            str(pkg_dir / "PARAM.SFO"),
        ],
        check=True,
    )
    pkg_out = ROOT / "packages/Kov3_PS3.pkg"
    if pkg_out.exists():
        pkg_out.unlink()
    subprocess.run(
        [
            str(ROOT / "psl1ght-current-src/tools/sfo_pkg/pkg"),
            "--contentid=UP0001-KOV300001_00-0000000000000001",
            str(pkg_dir),
            str(pkg_out),
        ],
        check=True,
    )

    print("\n=== KOV3 PS3 Build Complete ===")
    for p in [
        OUT_DIR / "kov3_fbneo.elf",
        OUT_DIR / "kov3_fbneo.self",
        pkg_out,
    ]:
        print(f"  {p.relative_to(ROOT)}: {p.stat().st_size} bytes, sha256={sha256_file(p)}")


if __name__ == "__main__":
    main()
