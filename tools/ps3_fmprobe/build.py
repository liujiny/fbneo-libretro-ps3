#!/usr/bin/env python3
"""Build standalone PS3 512MB Fastmem & Page-Fault Probe (Title ID: FMPRB0001).
Compiles tools/ps3_fmprobe/main.cpp with Cell SDK 4.75 + PSGL + cellDbgFont,
produces FSELF + NPDRM CEX EBOOT.BIN (PS3HEN + CFW) and CV1K_FMProbe_PS3.pkg.
"""
import hashlib
import os
import shutil
import subprocess
from pathlib import Path

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
SRC_DIR = ROOT / "tools/ps3_fmprobe"
OUT_DIR = ROOT / "build-ps3-fmprobe"
SDK = ROOT / ".cellsdk-4.75-full/4.75/cell"
IMAGE = "cellsdk-4.75-wine:bookworm"
PSL1GHT_IMAGE = "ps3dev-gcc13:rsxfix"
WINE = "/usr/lib/wine/wine"
PPU_BIN = "/usr/local/cell/host-win32/ppu/bin"
CONTENT_ID = "UP0001-FMPRB0001_00-0000000000000001"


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

    print("=== [1/4] Compiling & linking tools/ps3_fmprobe/main.cpp (Cell SDK 4.75 + PSGL) ===")
    inc = " ".join([
        "-I/usr/local/cell/target/ppu/include",
        "-I/usr/local/cell/target/ppu/include/PSGL",
    ])
    libs = (
        "-L/usr/local/cell/target/ppu/lib/PSGL/RSX/ultra-opt "
        "-lPSGL -lPSGLU -lPSGLcgc -ldbgfont -lcgc -lgcm_cmd -lgcm_sys_stub "
        "-lresc_stub -lm -lio_stub -lfs_stub -lsysutil_stub -lsysmodule_stub"
    )
    compile_cmd = (
        f"{WINE} {PPU_BIN}/ppu-lv2-g++.exe -O2 -Wall -Wextra -fno-exceptions -fno-rtti "
        f"-D__PS3__ {inc} tools/ps3_fmprobe/main.cpp -o {rel_out}/fmprobe.elf {libs} "
        f"&& chmod 666 {rel_out}/fmprobe.elf"
    )
    subprocess.run(
        [
            "docker", "run", "--rm",
            "-v", f"{SDK}:/usr/local/cell:ro",
            "-v", f"{ROOT}:/work",
            "-w", "/work",
            IMAGE, "sh", "-c", compile_cmd,
        ],
        check=True,
    )

    print("=== [2/4] Signing FSELF + NPDRM CEX EBOOT.BIN (PS3HEN + CFW) ===")
    subprocess.run(
        [
            "docker", "run", "--rm",
            "-v", f"{SDK}:/usr/local/cell:ro",
            "-v", f"{OUT_DIR}:/b",
            "-w", "/b",
            IMAGE, "sh", "-c",
            f"{WINE} /usr/local/cell/host-win32/bin/make_fself_npdrm.exe fmprobe.elf fmprobe_fself.self "
            "&& chmod 666 fmprobe_fself.self",
        ],
        check=True,
    )
    subprocess.run(
        [
            "docker", "run", "--rm",
            "-v", f"{OUT_DIR}:/b",
            "-w", "/b",
            PSL1GHT_IMAGE, "sh", "-c",
            f"/opt/ps3dev-gcc13/bin/make_self_npdrm fmprobe.elf EBOOT.BIN {CONTENT_ID} "
            "&& chmod 666 EBOOT.BIN",
        ],
        check=True,
    )
    eboot = OUT_DIR / "EBOOT.BIN"
    hdr = eboot.read_bytes()[:16].hex()
    print(f"  EBOOT.BIN header: {hdr}")
    assert hdr.startswith("534345000000000200010001"), f"Unexpected NPDRM SELF header: {hdr}"

    print("=== [3/4] Staging FMPRB0001 package directory & PARAM.SFO ===")
    stage = OUT_DIR / "pkg_stage"
    if stage.exists():
        shutil.rmtree(stage)
    (stage / "USRDIR").mkdir(parents=True, exist_ok=True)

    sfo_xml = OUT_DIR / "sfo.xml"
    sfo_xml.write_text(
        """<?xml version="1.0" ?>
<sfo>
\t<value name="APP_VER" type="string">01.00</value>
\t<value name="ATTRIBUTE" type="integer">0</value>
\t<value name="BOOTABLE" type="integer">1</value>
\t<value name="CATEGORY" type="string">HG</value>
\t<value name="LICENSE" type="string">CV1000 512MB Fastmem Page-Fault Probe</value>
\t<value name="PARENTAL_LEVEL" type="integer">0</value>
\t<value name="PS3_SYSTEM_VER" type="string">01.8000</value>
\t<value name="RESOLUTION" type="integer">63</value>
\t<value name="SOUND_FORMAT" type="integer">279</value>
\t<value name="TITLE" type="string">CV1K 512M Fastmem Probe</value>
\t<value name="TITLE_ID" type="string">FMPRB0001</value>
\t<value name="VERSION" type="string">01.00</value>
</sfo>
""",
        encoding="utf-8",
    )
    subprocess.run(
        [str(ROOT / "psl1ght-current-src/tools/sfo_pkg/sfo"),
         "-f", str(sfo_xml), str(stage / "PARAM.SFO")],
        check=True,
    )
    icon_src = ROOT / "psl1ght-current-src/tools/sfo_pkg/ICON0.PNG"
    if icon_src.exists():
        shutil.copy2(icon_src, stage / "ICON0.PNG")
    shutil.copy2(eboot, stage / "USRDIR/EBOOT.BIN")

    print("=== [4/4] Building CV1K_FMProbe_PS3.pkg & copying to /mnt/d/ ===")
    pkg_out = ROOT / "packages/CV1K_FMProbe_PS3.pkg"
    if pkg_out.exists():
        pkg_out.unlink()
    subprocess.run(
        [str(ROOT / "psl1ght-current-src/tools/sfo_pkg/pkg"),
         f"--contentid={CONTENT_ID}", str(stage), str(pkg_out)],
        check=True,
    )
    d_dst = Path("/mnt/d/CV1K_FMProbe_PS3.pkg")
    if Path("/mnt/d").exists():
        shutil.copy2(pkg_out, d_dst)

    print("\n=== CV1K 512MB Fastmem Probe Build Complete ===")
    for p in (eboot, OUT_DIR / "fmprobe_fself.self", pkg_out, d_dst):
        if p.exists():
            print(f"  {p}: {p.stat().st_size:,} bytes | md5={hash_file(p, 'md5')} | sha256={hash_file(p, 'sha256')}")


if __name__ == "__main__":
    main()
