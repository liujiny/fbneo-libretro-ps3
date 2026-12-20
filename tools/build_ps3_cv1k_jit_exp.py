#!/usr/bin/env python3
"""Build Universal CV1000 SH-3 JIT Experimental PS3 SELF & PKG (Title ID: CAVE00099).

Architecture (SH3_STATIC_REC completely disabled — zero offline AOT):
  - All 32 CV1000 drivers registered (mmpork, ibara, ddpdfk, mushisam, espgal2, futari15,
    deathsml, pinkswts, dsmbl, dfkbl, ddpsdoj, akatana, etc.)
  - 512MB 1M+SPU_ALLOW Sparse Fastmem + cross-thread .text ACT_PATCH (SH3_DRC_FASTMEM_PS3=1)
  - 256 KiB 64B Write Stamps (SALVIA_CV1K_STAMP_PROBE=2, Shadow skips source_equal)
  - Static Block Linking + Sector-Epoch Unlinking (SH3_DRC_BLOCK_LINK=1, 512 KiB stub arena)
  - 8 MiB .text JIT code cache + 32,768-entry 4-way block table
  - 4-SPU EPIC12 Split-on-Hazard + 128B Lock-Line Doorbell (EPIC12_SPU_BELL=1)
  - 5th-SPU YMZ770C Asynchronous Audio Offload (YMZ770_SPU_OFFLOAD=1, YMZ770_SPU_ASYNC_FRAME=1)
  - Lightweight FPS & Phase Stats (CV1K_FPS_STATS=1 -> /dev_hdd0/tmp/cv1k_fps.log + fps_show=true)
  - Standalone Title ID CAVE00099 (coexists safely with CAVE00001/00002/00003)

Supports --mode=fastmem_link (default) or --mode=baseline (old DRC without Fastmem/Stamp/Link).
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

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
REL_DIR = ROOT / "build-cellsdk-mmpork-release"
SPU_EPIC12_DIR = ROOT / "build-epic12-spu-bell"
SPU_YMZ_DIR = ROOT / "build-ymz770-spu"
SDK = ROOT / ".cellsdk-4.75-full/4.75/cell"
IMAGE = "cellsdk-4.75-wine:bookworm"
PSL1GHT_IMAGE = "ps3dev-gcc13:rsxfix"
WINE = "/usr/lib/wine/wine"
PPU_BIN = "/usr/local/cell/host-win32/ppu/bin"
FRONTEND_OBJS_HOST = "/home/humor/src/retroarch-psx-ce-upgrade/RetroArch_Orig/objs/snc"

TITLE_ID = "CAVE00099"
CONTENT_ID = f"UP0001-{TITLE_ID}_00-0000000000000001"
PS3_HOST = "192.168.2.185"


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
        "// Auto-generated full CV1000 driver list for Universal SH-3 JIT PS3 build",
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
    try:
        with socket.create_connection((host, 21), timeout=2.5):
            pass
    except Exception as e:
        print(f"FTP skipped ({host} offline): {e}")
        return

    ftp = ftplib.FTP()
    ftp.connect(host, 21, timeout=30)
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
    parser.add_argument("--mode", choices=["fastmem_link", "baseline"], default="fastmem_link")
    parser.add_argument("--no-upload", action="store_true")
    args = parser.parse_args()

    os.chdir(ROOT)
    is_exp = (args.mode == "fastmem_link")
    out_dir = ROOT / ("build-cellsdk-cv1k-jit-exp" if is_exp else "build-cellsdk-cv1k-jit-base")
    out_dir.mkdir(parents=True, exist_ok=True)
    rel_out = out_dir.relative_to(ROOT)

    assert (REL_DIR / "a.a").exists(), "Missing build-cellsdk-mmpork-release/a.a"
    assert (REL_DIR / "ps3_video_decouple.o").exists(), "Missing ps3_video_decouple.o"
    assert (ROOT / "salamander_psl1ght.elf").exists(), "Missing salamander_psl1ght.elf"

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

    n_drv = generate_cv1k_driverlist(out_dir / "driverlist.h")
    print(f"Generated {rel_out}/driverlist.h with {n_drv} CV1000 drivers (mode={args.mode})")

    shutil.copy2(REL_DIR / "ps3_video_decouple.o", out_dir / "ps3_video_decouple.o")
    shutil.copy2(SPU_EPIC12_DIR / "epic12_spu.elf", out_dir / "epic12_spu.elf")
    shutil.copy2(SPU_EPIC12_DIR / "epic12_spu_image.h", out_dir / "epic12_spu_image.h")
    shutil.copy2(SPU_YMZ_DIR / "ymz770_spu.elf", out_dir / "ymz770_spu.elf")
    shutil.copy2(SPU_YMZ_DIR / "ymz770_spu_image.h", out_dir / "ymz770_spu_image.h")

    # Note: rel_out MUST come first so driverlist.h, epic12_spu_image.h, ymz770_spu_image.h resolve here.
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
        # Universal SH-3 PPC DRC (NO SH3_STATIC_REC, NO game-specific AOT!)
        "-DSH3_PPC_DRC_TEST=1",
        "-DSH3_PPC_CACHE_BYTES=8388608",
        "-DSH3_PPC_TABLE_SIZE=32768",
        "-DFRONTEND_SUPPORTS_RGB565=1", "-DFBNEO_DEFAULT_AUDIO_RATE=44100",
        "-DPS3_MEMORY_DIAGNOSTIC=0",
        "-DPS3_MEMORY_POOL_SIZE_MB=8", "-DPS3_NATIVE_MEMORY=1",
        # 4-SPU Split-on-Hazard + 128B Lock-Line Doorbell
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
        # 5th-SPU YMZ770C Asynchronous Audio Offload
        "-DYMZ770_SPU_OFFLOAD=1",
        "-DYMZ770_SPU_ASYNC_FRAME=1",
        # Flash RSX Cache
        "-DCV1K_FLASH_NATIVE_READ=1",
        "-DCV1K_FLASH_RSX_CACHE=1", "-DCV1K_FLASH_RSX_WINDOW=1",
        "-DCV1K_FLASH_RSX_WINDOW_BYTES=983040", "-DCV1K_CACHE_SETS=64",
        # Quiet frame logs + lightweight FPS stats
        "-DPS3_QUIET_FRAME_LOGS=1",
        "-DPS3_BENCH_FRAME_CENSUS=0",
        "-DPS3_FLASH_IO_PROFILE=0",
        "-DCV1K_FPS_STATS=1",
        "-fno-asynchronous-unwind-tables", "-fno-unwind-tables",
    ]
    if is_exp:
        common_defs += [
            "-DSH3_DRC_FASTMEM_PS3=1",
            "-DSALVIA_CV1K_STAMP_PROBE=2",
            "-DSH3_DRC_BLOCK_LINK=1",
            "-DCV1K_FPS_TAG=cv1k_jit_fm_stp_lnk_dic",
        ]
    else:
        common_defs += [
            "-DSH3_DRC_FASTMEM_PS3=0",
            "-DSALVIA_CV1K_STAMP_PROBE=0",
            "-DSH3_DRC_BLOCK_LINK=0",
            "-DCV1K_FPS_TAG=cv1k_jit_baseline",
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

    print(f"=== [1/7] Compiling {len(core_tus)} Universal JIT TUs (mode={args.mode}) ===")
    skip_ex = os.environ.get("SKIP_EXISTING", "0")
    env = dict(os.environ, OUT=str(rel_out), INC=inc, DEF=defines, JOBS=str(os.cpu_count()), SKIP_EXISTING=skip_ex)
    subprocess.run(["bash", "tools/ps3_parallel_cc.sh"] + core_tus, cwd=ROOT, env=env, check=True)

    # Compile ps3_wrap_main.c separately with CV1K_GAME_MMPORK=1 so launching CAVE00099 from XMB
    # defaults to /dev_hdd0/ROMS/mmpork.zip (overridable via /dev_hdd0/tmp/fbneo_launch_game.txt
    # or RetroArch's Load Content menu for any of the 32 CV1000 drivers).
    wrap_env = dict(os.environ, OUT=str(rel_out), INC=inc,
                    DEF=defines + " -DCV1K_GAME_MMPORK=1", JOBS="1", SKIP_EXISTING="0")
    subprocess.run(["bash", "tools/ps3_parallel_cc.sh", "src/burner/libretro/ps3_wrap_main.c:ps3_wrap_main.o"],
                   cwd=ROOT, env=wrap_env, check=True)

    print("=== [2/7] Stripping offline AOT objects from a.a & updating with Universal JIT objects ===")
    target_a = out_dir / "a.a"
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
         "-v", f"{out_dir}:/b", "-w", "/b", IMAGE, "sh", "-c",
         f"{ppu_ar} d a.a {' '.join(aot_objs)} && {ppu_ar} r a.a {new_objs} && chmod 666 a.a"],
        check=True,
    )

    print("=== [3/7] Linking cv1k_jit_fbneo.elf & patching savestate wrap ===")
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
        f"-o {rel_out}/cv1k_jit_fbneo.elf && chmod 666 {rel_out}/cv1k_jit_fbneo.elf"
    )
    with (out_dir / "link.log").open("w") as log:
        subprocess.run(
            ["docker", "run", "--rm", "-v", f"{SDK}:/usr/local/cell:ro",
             "-v", f"{ROOT}:/work", "-v", f"{FRONTEND_OBJS_HOST}:/frontend_objs:ro",
             "-w", "/work", IMAGE, "sh", "-c", link_cmd],
            stdout=log, stderr=subprocess.STDOUT, check=True,
        )
    subprocess.run(["python3", "tools/patch_savestate_wrap.py", str(out_dir / "cv1k_jit_fbneo.elf")], check=True)

    print("=== [4/7] Signing FSELF + compressed CEX 0x0001 core SELF (PS3HEN + CFW) ===")
    subprocess.run(
        ["docker", "run", "--rm", "-v", f"{SDK}:/usr/local/cell:ro",
         "-v", f"{out_dir}:/b", "-w", "/b", IMAGE, "sh", "-c",
         f"{WINE} /usr/local/cell/host-win32/bin/make_fself_npdrm.exe cv1k_jit_fbneo.elf cv1k_jit_fbneo.self && chmod 666 cv1k_jit_fbneo.self"],
        check=True,
    )
    subprocess.run(
        ["docker", "run", "--rm", "-v", f"{out_dir}:/b", "-w", "/b", PSL1GHT_IMAGE, "sh", "-c",
         "/opt/ps3dev-gcc13/bin/make_self cv1k_jit_fbneo.elf cv1k_jit_libretro_psl1ght.self && chmod 666 cv1k_jit_libretro_psl1ght.self"],
        check=True,
    )
    self_path = out_dir / "cv1k_jit_libretro_psl1ght.self"
    hdr = self_path.read_bytes()[:16].hex()
    assert hdr == "534345000000000200010001000003f0", f"Unexpected CEX SELF header: {hdr}"

    print(f"=== [5/7] Patching SSNE10001 -> {TITLE_ID} & signing CEX NPDRM Salamander EBOOT.BIN ===")
    sal_bytes = (ROOT / "salamander_psl1ght.elf").read_bytes()
    assert len(TITLE_ID) == 9, f"TITLE_ID must be 9 chars, got {TITLE_ID}"
    occ = sal_bytes.count(b"SSNE10001")
    assert occ == 2, f"Expected 2 occurrences of SSNE10001 in salamander_psl1ght.elf, found {occ}"
    sal_patched = sal_bytes.replace(b"SSNE10001", TITLE_ID.encode("ascii"))
    (out_dir / "salamander_psl1ght.elf").write_bytes(sal_patched)
    subprocess.run(
        ["docker", "run", "--rm", "-v", f"{out_dir}:/b", "-w", "/b", PSL1GHT_IMAGE, "sh", "-c",
         f"/opt/ps3dev-gcc13/bin/make_self_npdrm salamander_psl1ght.elf EBOOT.BIN {CONTENT_ID} && chmod 666 EBOOT.BIN"],
        check=True,
    )
    eboot_path = out_dir / "EBOOT.BIN"
    ehdr = eboot_path.read_bytes()[:16].hex()
    assert ehdr.startswith("534345000000000200010001"), f"Unexpected NPDRM EBOOT header: {ehdr}"

    print(f"=== [6/7] Staging {TITLE_ID} PKG directory & building PKG ===")
    stage = out_dir / "pkg_stage"
    if stage.exists():
        shutil.rmtree(stage)
    usrdir = stage / "USRDIR"
    cores_dir = usrdir / "cores"
    info_dir = usrdir / "info"
    cores_dir.mkdir(parents=True, exist_ok=True)
    info_dir.mkdir(parents=True, exist_ok=True)

    title_str = "CV1K Universal JIT (FM+Link)" if is_exp else "CV1K Universal JIT (Baseline)"
    sfo_xml = out_dir / "sfo.xml"
    sfo_xml.write_text(
        f"""<?xml version="1.0" ?>
<sfo>
\t<value name="APP_VER" type="string">01.00</value>
\t<value name="ATTRIBUTE" type="integer">0</value>
\t<value name="BOOTABLE" type="integer">1</value>
\t<value name="CATEGORY" type="string">HG</value>
\t<value name="LICENSE" type="string">Cave CV1000 Universal SH-3 JIT (512M Fastmem + Stamp + Link + 5-SPU)</value>
\t<value name="PARENTAL_LEVEL" type="integer">0</value>
\t<value name="PS3_SYSTEM_VER" type="string">01.8000</value>
\t<value name="RESOLUTION" type="integer">63</value>
\t<value name="SOUND_FORMAT" type="integer">279</value>
\t<value name="TITLE" type="string">{title_str}</value>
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
    shutil.copy2(out_dir / "epic12_spu.elf", cores_dir / "epic12_spu.elf")
    shutil.copy2(out_dir / "epic12_spu.elf", usrdir / "epic12_spu.elf")
    info_src = ROOT / "packages/mmpork/USRDIR/info/fbneo_libretro.info"
    if info_src.exists():
        shutil.copy2(info_src, info_dir / "fbneo_libretro.info")

    (usrdir / "retroarch-salamander.cfg").write_text(
        f'libretro_path = "/dev_hdd0/game/{TITLE_ID}/USRDIR/cores/fbneo_libretro_psl1ght.self"\n',
        encoding="utf-8",
    )
    ra_cfg = (ROOT / "packages/mmpork/USRDIR/retroarch.cfg").read_text(encoding="utf-8", errors="replace")
    ra_cfg = ra_cfg.replace("/dev_hdd0/game/CAVE00002/", f"/dev_hdd0/game/{TITLE_ID}/")
    ra_cfg = ra_cfg.replace('fps_show = "false"', 'fps_show = "true"')
    (usrdir / "retroarch.cfg").write_text(ra_cfg, encoding="utf-8")

    pkg_name = "CV1K_Universal_JIT_Exp_PS3.pkg" if is_exp else "CV1K_Universal_JIT_Baseline_PS3.pkg"
    pkg_out = ROOT / "packages" / pkg_name
    if pkg_out.exists():
        pkg_out.unlink()
    subprocess.run(
        [str(ROOT / "psl1ght-current-src/tools/sfo_pkg/pkg"),
         f"--contentid={CONTENT_ID}", str(stage), str(pkg_out)],
        check=True,
    )

    d_dst = Path("/mnt/d") / pkg_name
    if Path("/mnt/d").exists():
        shutil.copy2(pkg_out, d_dst)

    print(f"\n=== CV1K Universal JIT Build Complete ({args.mode}, {n_drv} drivers, {TITLE_ID}) ===")
    for p in (self_path, eboot_path, pkg_out, d_dst):
        if p.exists():
            print(f"  {p}: {p.stat().st_size:,} bytes | md5={hash_file(p, 'md5')} | sha256={hash_file(p, 'sha256')}")

    if not args.no_upload:
        print(f"=== [7/7] Uploading {pkg_name} to {PS3_HOST}:/dev_hdd0/packages/ ===")
        upload_ftp(pkg_out, PS3_HOST)


if __name__ == "__main__":
    main()
