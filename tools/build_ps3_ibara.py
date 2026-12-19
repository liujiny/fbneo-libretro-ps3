#!/usr/bin/env python3
"""
Build standalone PS3 Cell SDK executable and PKG for Ibara (ibara.zip / CAVE00003).
Uses base archive from build-cellsdk-stage117-universal-v1-20261117 and compiles
ibara static recompiler blocks (standalone/gen_ibara/) + updated FBNeo C/C++ TUs.
Does NOT touch ddpdfk/mmpork binaries and does NOT deploy to PS3.
"""
import hashlib
import os
import shutil
import subprocess
from pathlib import Path

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
BASE_DIR = ROOT / "build-cellsdk-stage117-universal-v1-20261117"
OUT_DIR = ROOT / "build-cellsdk-ibara"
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
    assert (BASE_DIR / "epic12_spu.elf").exists(), f"Missing {BASE_DIR / 'epic12_spu.elf'}"
    assert (BASE_DIR / "epic12_spu_image.h").exists(), f"Missing {BASE_DIR / 'epic12_spu_image.h'}"
    assert (ROOT / "standalone/gen_ibara/sh3_code_0.c").exists(), "Missing standalone/gen_ibara/"
    assert (ROOT / "roms/ibara/ibara_ram_init.bin").exists(), "Missing roms/ibara/ibara_ram_init.bin"
    assert (ROOT / "reports/orig_salamander.bin").exists(), "Missing reports/orig_salamander.bin"

    if OUT_DIR.exists() and os.environ.get("REUSE_OBJS") != "1":
        # Remove via docker if root-owned files exist from earlier runs
        try:
            shutil.rmtree(OUT_DIR)
        except PermissionError:
            run_docker([(str(ROOT), "/work")], "/work", f"rm -rf {OUT_DIR.name}")
    OUT_DIR.mkdir(parents=True, exist_ok=True)

    shutil.copy2(BASE_DIR / "epic12_spu.elf", OUT_DIR / "epic12_spu.elf")
    shutil.copy2(BASE_DIR / "epic12_spu_image.h", OUT_DIR / "epic12_spu_image.h")

    (OUT_DIR / "driverlist.h").write_text(
        """// Minimal single-driver list for standalone Ibara PS3 release
#define DRV extern struct BurnDriver
DRV\t\tBurnDrvIbarao;
DRV\t\tBurnDrvIbara;
DRV\t\tBurnDrvIbarablka;
DRV\t\tBurnDrvIbarablk;

static struct BurnDriver* pDriver[] = {
\t&BurnDrvIbarao,
\t&BurnDrvIbara,
\t&BurnDrvIbarablka,
\t&BurnDrvIbarablk,
};

struct game_sourcefile_entry {
\tchar *game_name;
\tchar *sourcefile;
};

static game_sourcefile_entry sourcefile_table[] = {
\t{ "ibarao", "cave/d_cv1k.cpp"},
\t{ "ibara", "cave/d_cv1k.cpp"},
\t{ "ibarablka", "cave/d_cv1k.cpp"},
\t{ "ibarablk", "cave/d_cv1k.cpp"},
\t{ "\\0", "\\0"}
};
""",
        encoding="utf-8",
    )

    fresh_tus = [
        "src/burn/burn.cpp:burn.o",
        "src/burn/drv/cave/d_cv1k.cpp:d_cv1k.o",
        "src/cpu/sh4/sh4.cpp:sh4.o",
        "src/burn/devices/serflash.cpp:serflash.o",
        "src/burn/devices/epic12.cpp:epic12.o",
        "src/burn/snd/ymz770.cpp:ymz770.o",
        "src/burn/snd/mpeg_audio.cpp:mpeg_audio.o",
        "src/burn/ps3_memory_pool.c:ps3_memory_pool.o",
        "src/burner/libretro/ps3_wrap_main.c:ps3_wrap_main.o",
        "src/burner/libretro/ps3_benchmark.cpp:ps3_benchmark.o",
        "src/burner/libretro/libretro.cpp:libretro.o",
        "standalone/runtime/cv1k_runtime.c:cv1k_runtime.o",
        "standalone/runtime/sh3_interpret.c:sh3_interpret.o",
        "standalone/gen_ibara/sh3_dispatch_table.c:sh3_dispatch_table.o",
    ] + [f"standalone/gen_ibara/sh3_code_{i}.c:sh3_code_{i}.o" for i in range(16)]

    inc = " ".join([
        "-I/usr/local/cell/target/ppu/include",
        "-I/usr/local/cell/target/ppu/include/PSGL",
        f"-I{OUT_DIR.name}",
        "-Itools/sh3rec",
        "-Istandalone/gen_ibara",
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
    defs_list = [
        "-D__PS3__", "-D__LIBRETRO__", "-DWORDS_BIGENDIAN",
        "-DSH3_STATIC_REC=1", "-DSH3_PPC_DRC_TEST=1",
        "-DSH3_STATIC_HASH_DISPATCH=1",
        "-DSH3_PPC_CACHE_BYTES=65536", "-DSH3_PPC_TABLE_SIZE=2048",
        "-DSH3_STATIC_PRECISE_COPY=0", "-DSH3_STATIC_BUDGET_YIELD=1",
        "-DSH3_STATIC_TIMER_SYNC=0", "-DSH3_STATIC_FALLBACK_BATCH=1",
        "-DSH3_STATIC_NATIVE_SPAN=1", "-DSH3_STATIC_MISS_CACHE=1",
        "-DCV1K_GAME_IBARA=1", "-DIBARA_FLASH_PREWARM=1",
        "-DFRONTEND_SUPPORTS_RGB565=1", "-DFBNEO_DEFAULT_AUDIO_RATE=44100",
        f"-DPS3_MEMORY_DIAGNOSTIC={1 if bench_profile else 0}",
        "-DPS3_MEMORY_POOL_SIZE_MB=8",
        "-DPS3_NATIVE_MEMORY=1",
        "-DEPIC12_FIXED_FAST=1", "-DEPIC12_FIXED_VMX=1",
        "-DEPIC12_FIXED_VMX_LUT=1", "-DEPIC12_FIXED_VMX_HOIST=1",
        "-DEPIC12_FIXED_ROW_PREFETCH=1", "-DEPIC12_FIXED_VMX_DIRECT_LOOKUP=1",
        "-DEPIC12_PPU_WORKER=1", "-DEPIC12_PRESENT_VMX=1",
        "-DEPIC12_FIXED_VMX_ROLLING_LOAD=1", "-DEPIC12_SPU_SLAB_ADMISSION=1",
        "-DEPIC12_SPU_BATCH_RENDER=1", "-DEPIC12_SPU_BATCH_REPLACE=1",
        "-DEPIC12_SPU_SOURCE_WEIGHT=1", "-DEPIC12_SPU_MODE6=1",
        "-DEPIC12_CACHE_SPU_ROWS=1", "-DEPIC12_FULL_SLAB_FAST_PATH=1",
        "-DEPIC12_SPU_WIDE_BATCH=1", "-DEPIC12_SPU_STRIP_DRAW=1",
        "-DEPIC12_FIXED_REVERSE_ALPHA=1", "-DEPIC12_FIXED_ADDITIVE=1",
        "-DCV1K_FLASH_NATIVE_READ=1",
        "-DCV1K_FLASH_RSX_CACHE=1", "-DCV1K_FLASH_RSX_WINDOW=1",
        "-DCV1K_FLASH_RSX_WINDOW_BYTES=983040", "-DCV1K_CACHE_SETS=64",
        "-DPS3_QUIET_FRAME_LOGS=1",
        f"-DPS3_BENCH_FRAME_CENSUS={1 if bench_profile else 0}",
        f"-DPS3_FLASH_IO_PROFILE={1 if bench_profile else 0}",
        "-DSH3_STATIC_NATIVE_HOT=1", "-DSH3_HOT_FALLBACK_TEST=1",
        "-fno-asynchronous-unwind-tables", "-fno-unwind-tables",
    ]
    defs = " ".join(defs_list)

    env = os.environ.copy()
    env["OUT"] = str(OUT_DIR.relative_to(ROOT))
    env["INC"] = inc
    env["DEF"] = defs
    if os.environ.get("REUSE_OBJS") == "1":
        env["SKIP_EXISTING"] = "1"

    print("=== [1/5] Compiling Ibara objects via Cell SDK parallel cc ===")
    subprocess.run(["bash", "tools/ps3_parallel_cc.sh"] + fresh_tus, cwd=ROOT, env=env, check=True)

    print("=== [2/5] Updating archive a.a ===")
    target_a = OUT_DIR / "a.a"
    if target_a.exists():
        target_a.unlink()
    shutil.copyfile(BASE_DIR / "a.a", target_a)
    new_objs = " ".join(spec.split(":")[1] for spec in fresh_tus)
    ar_exe = f"{WINE} {PPU_BIN}/ppu-lv2-ar.exe"
    run_docker(
        [(str(SDK), "/usr/local/cell:ro"), (str(OUT_DIR), "/b")],
        "/b",
        f"{ar_exe} d a.a sh3_code_0.o || true; {ar_exe} r a.a {new_objs} && chmod 666 a.a",
    )

    print("=== [3/5] Linking ibara_fbneo.elf and patching savestate wrap ===")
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
        f"-o {OUT_DIR.name}/ibara_fbneo.elf && chmod 666 {OUT_DIR.name}/ibara_fbneo.elf"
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
        ["python3", "tools/patch_savestate_wrap.py", str(OUT_DIR / "ibara_fbneo.elf")],
        cwd=ROOT,
        check=True,
    )

    print("=== [4/5] Signing NPDRM SELF ===")
    mkfself = f"{WINE} /usr/local/cell/host-win32/bin/make_fself_npdrm.exe"
    run_docker(
        [(str(SDK), "/usr/local/cell:ro"), (str(OUT_DIR), "/b")],
        "/b",
        f"{mkfself} ibara_fbneo.elf ibara_fbneo.self && chmod 666 ibara_fbneo.self",
    )

    print("=== [5/5] Staging packages/ibara (CAVE00003) and building Ibara_PS3.pkg ===")
    pkg_dir = ROOT / "packages/ibara"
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
\t<value name="LICENSE" type="string">Cave CV1000 Standalone Static Recompiled</value>
\t<value name="PARENTAL_LEVEL" type="integer">0</value>
\t<value name="PS3_SYSTEM_VER" type="string">01.8000</value>
\t<value name="RESOLUTION" type="integer">63</value>
\t<value name="SOUND_FORMAT" type="integer">279</value>
\t<value name="TITLE" type="string">Ibara (鋳薔薇)</value>
\t<value name="TITLE_ID" type="string">CAVE00003</value>
\t<value name="VERSION" type="string">01.00</value>
</sfo>
"""
    (pkg_dir / "sfo.xml").write_text(sfo_xml, encoding="utf-8")
    if not (pkg_dir / "ICON0.PNG").exists():
        shutil.copy2(ROOT / "packages/mmpork/ICON0.PNG", pkg_dir / "ICON0.PNG")
    shutil.copy2(ROOT / "reports/orig_salamander.bin", usrdir / "EBOOT.BIN")
    shutil.copy2(OUT_DIR / "epic12_spu.elf", usrdir / "epic12_spu.elf")
    shutil.copy2(ROOT / "roms/ibara/ibara_ram_init.bin", usrdir / "ibara_ram_init.bin")
    shutil.copy2(OUT_DIR / "ibara_fbneo.self", cores_dir / "fbneo_libretro_psl1ght.self")
    shutil.copy2(
        ROOT / "packages/mmpork/USRDIR/info/fbneo_libretro.info",
        info_dir / "fbneo_libretro.info",
    )
    (usrdir / "retroarch-salamander.cfg").write_text(
        'libretro_path = "/dev_hdd0/game/CAVE00003/USRDIR/cores/fbneo_libretro_psl1ght.self"\n',
        encoding="utf-8",
    )
    ra_cfg = (ROOT / "packages/mmpork/USRDIR/retroarch.cfg").read_text(encoding="utf-8")
    ra_cfg = ra_cfg.replace("/dev_hdd0/game/CAVE00002/", "/dev_hdd0/game/CAVE00003/")
    (usrdir / "retroarch.cfg").write_text(ra_cfg, encoding="utf-8")

    subprocess.run(
        [
            str(ROOT / "psl1ght-current-src/tools/sfo_pkg/sfo"),
            "--fromxml", str(pkg_dir / "sfo.xml"),
            str(pkg_dir / "PARAM.SFO"),
        ],
        check=True,
    )
    artifacts = [
        OUT_DIR / "ibara_fbneo.elf",
        OUT_DIR / "ibara_fbneo.self",
        OUT_DIR / "epic12_spu.elf",
    ]
    if os.environ.get("BUILD_PKG") == "1":
        pkg_out = ROOT / "packages/Ibara_PS3.pkg"
        if pkg_out.exists():
            pkg_out.unlink()
        subprocess.run(
            [
                str(ROOT / "psl1ght-current-src/tools/sfo_pkg/pkg"),
                "--contentid=UP0001-CAVE00003_00-0000000000000001",
                str(pkg_dir),
                str(pkg_out),
            ],
            check=True,
        )
        artifacts.append(pkg_out)

    print("\n=== Ibara PS3 Build Complete ===")
    for p in artifacts:
        print(f"  {p.relative_to(ROOT)}: {p.stat().st_size} bytes, sha256={sha256_file(p)}")


if __name__ == "__main__":
    main()
