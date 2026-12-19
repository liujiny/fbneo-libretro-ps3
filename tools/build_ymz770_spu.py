#!/usr/bin/env python3
"""Compile src/burn/snd/spu/ymz770_spu.c -> ymz770_spu.elf + ymz770_spu_image.h
via Cell SDK 4.75 spu-lv2-gcc.exe inside cellsdk-4.75-wine:bookworm.

Usage:
  python3 tools/build_ymz770_spu.py --out build-ymz770-spu
  python3 tools/build_ymz770_spu.py --out build-ymz770-spu --opt=-O3
"""
import argparse
import hashlib
import subprocess
from pathlib import Path

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
SDK = ROOT / ".cellsdk-4.75-full/4.75/cell"
IMAGE = "cellsdk-4.75-wine:bookworm"
WINE = "/usr/lib/wine/wine"
SPU_BIN = "/usr/local/cell/host-win32/spu/bin"


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="build-ymz770-spu", help="Output directory")
    ap.add_argument("--opt", default="-O2", choices=("-O2", "-O3", "-Os"), help="Optimization level")
    args = ap.parse_args()

    out_dir = Path(args.out)
    if not out_dir.is_absolute():
        out_dir = ROOT / out_dir
    out_dir.mkdir(parents=True, exist_ok=True)
    rel_out = out_dir.relative_to(ROOT)

    elf_rel = rel_out / "ymz770_spu.elf"
    map_rel = rel_out / "ymz770_spu.map"
    cmd_str = (
        f"{WINE} {SPU_BIN}/spu-lv2-gcc.exe {args.opt} -std=gnu99 -Wall -Wextra"
        f" -Isrc/burn/snd/spu -I/usr/local/cell/target/spu/include"
        f" -Wl,-Map={map_rel} -o {elf_rel} src/burn/snd/spu/ymz770_spu.c"
        f" && {WINE} {SPU_BIN}/spu-lv2-size.exe {elf_rel}"
        f" && chmod 666 {elf_rel} {map_rel}"
    )

    subprocess.run(
        [
            "docker", "run", "--rm",
            "-v", f"{SDK}:/usr/local/cell:ro",
            "-v", f"{ROOT}:/work",
            "-w", "/work",
            IMAGE, "sh", "-c", cmd_str,
        ],
        check=True,
    )

    elf_bytes = (out_dir / "ymz770_spu.elf").read_bytes()
    header_text = (
        "static const unsigned char ymz770_spu_image[] __attribute__((aligned(128))) = {\n"
        + ",".join(str(b) for b in elf_bytes)
        + "};\n"
    )
    (out_dir / "ymz770_spu_image.h").write_text(header_text, encoding="utf-8")
    print(f"Generated {elf_rel} ({len(elf_bytes)} bytes, sha256={sha256_bytes(elf_bytes)})")
    print(f"Generated {rel_out / 'ymz770_spu_image.h'} ({len(header_text)} bytes)")


if __name__ == "__main__":
    main()
