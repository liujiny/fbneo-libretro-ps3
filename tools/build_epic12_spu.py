#!/usr/bin/env python3
"""Compile src/burn/devices/spu/epic12_spu_probe.c -> epic12_spu.elf + epic12_spu_image.h
via Cell SDK 4.75 spu-lv2-gcc.exe inside cellsdk-4.75-wine:bookworm.

Usage:
  python3 tools/build_epic12_spu.py --out build-epic12-spu-bell --bell 1
  python3 tools/build_epic12_spu.py --out build-epic12-spu-snr  --bell 0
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
    ap.add_argument("--out", required=True, help="Output directory (relative to repo root or absolute)")
    ap.add_argument("--bell", type=int, default=1, choices=(0, 1), help="Enable 128B lock-line doorbell (EPIC12_SPU_BELL)")
    ap.add_argument("--opt", default="-O2", choices=("-O2", "-O3", "-Os"), help="Optimization level (default -O2 for LS headroom)")
    ap.add_argument("--profile", type=int, default=0, choices=(0, 1), help="Enable EPIC12_SPU_INTERNAL_PROFILE")
    args = ap.parse_args()

    out_dir = Path(args.out)
    if not out_dir.is_absolute():
        out_dir = ROOT / out_dir
    out_dir.mkdir(parents=True, exist_ok=True)
    rel_out = out_dir.relative_to(ROOT)

    defines = [
        "-DEPIC12_SPU_BATCH=1",
        "-DE12_SPU_BATCH_CAP=304",
        "-DEPIC12_SPU_MASKED_ROWS=1",
        "-DEPIC12_SPU_LUT=1",
        "-DEPIC12_SPU_PIPELINE=1",
        "-DEPIC12_SPU_TILE_CACHE=1",
        "-DEPIC12_SPU_TILE_PREFETCH=1",
        "-DEPIC12_SPU_CACHE_ROW_MAP=1",
        "-DEPIC12_SPU_MULTI_BAND=1",
        "-DEPIC12_SPU_OPAQUE_NO_DEST=1",
        f"-DEPIC12_SPU_BELL={args.bell}",
        f"-DEPIC12_SPU_INTERNAL_PROFILE={args.profile}",
    ]

    elf_rel = rel_out / "epic12_spu.elf"
    map_rel = rel_out / "epic12_spu.map"
    cmd_str = (
        f"{WINE} {SPU_BIN}/spu-lv2-gcc.exe {args.opt} -std=gnu99 -Wall -Wextra "
        + " ".join(defines)
        + f" -Isrc/burn/devices/spu -I/usr/local/cell/target/spu/include"
        + f" -Wl,-Map={map_rel} -o {elf_rel} src/burn/devices/spu/epic12_spu_probe.c"
        + f" && {WINE} {SPU_BIN}/spu-lv2-size.exe {elf_rel}"
        + f" && chmod 666 {elf_rel} {map_rel}"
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

    elf_bytes = (out_dir / "epic12_spu.elf").read_bytes()
    header_text = (
        "static const unsigned char e12_spu_image[] __attribute__((aligned(128))) = {\n"
        + ",".join(str(b) for b in elf_bytes)
        + "};\n"
    )
    (out_dir / "epic12_spu_image.h").write_text(header_text, encoding="utf-8")
    print(f"Generated {elf_rel} ({len(elf_bytes)} bytes, sha256={sha256_bytes(elf_bytes)})")
    print(f"Generated {rel_out / 'epic12_spu_image.h'} ({len(header_text)} bytes)")


if __name__ == "__main__":
    main()
