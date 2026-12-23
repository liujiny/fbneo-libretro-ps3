#!/usr/bin/env python3
"""Build PS3 low-memory CV1000 thumbnail pack & RetroArch playlist (FBNeo - Arcade Games.lpl).

Fetches official thumbnails for all 32 Cave CV1000 drivers from GitHub
`libretro-thumbnails/FBNeo_-_Arcade_Games` via `gh api`, optimizes them for PS3
XMB low-VRAM safety (<= 320px max side, 8-bit non-interlaced PNG), caches them
under `build-ps3-cv1k-thumbs/`, and writes a verified RetroArch 1.10.3 JSON v1.5
playlist whose sanitized labels match 100% of bundled thumbnails.
"""

from __future__ import annotations

import argparse
import base64
import concurrent.futures
import io
import json
import re
import subprocess
import xml.etree.ElementTree as ET
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_OUT = ROOT / "build-ps3-cv1k-thumbs"
CV1K_CPP = ROOT / "src/burn/drv/cave/d_cv1k.cpp"
ARCADE_DAT = ROOT / "dats/FinalBurn Neo (ClrMame Pro XML, Arcade only).dat"
THUMB_REPO = "libretro-thumbnails/FBNeo_-_Arcade_Games"
PLAYLIST_NAME = "FBNeo - Arcade Games"

# Exact RetroArch gfx_thumbnail_path.c scrub table:
# strpbrk(path_data->content_img, "&*/:`\"<>?\\|") -> '_'
SCRUB_RE = re.compile(r'[&*/:`"<>?\\|]')


def sanitize_thumb_name(label: str) -> str:
    return SCRUB_RE.sub("_", label) + ".png"


def parse_cv1k_drivers() -> list[dict[str, str]]:
    """Return all 32 CV1000 drivers with official FBNeo DAT descriptions."""
    txt = CV1K_CPP.read_text(encoding="utf-8", errors="replace")
    parsed: list[dict[str, str]] = []
    for m in re.finditer(
        r'struct\s+BurnDriver\s+(\w+)\s*=\s*\{\s*"([^"]+)",\s*(?:"([^"]*)"|NULL),\s*'
        r'(?:"([^"]*)"|NULL),\s*(?:"([^"]*)"|NULL),\s*"([^"]+)",\s*"([^"]+)"',
        txt,
    ):
        rom = m.group(2)
        parent = m.group(3) or ""
        year = m.group(6)
        raw_title = m.group(7).replace("\\0", "")
        parsed.append({"rom": rom, "parent": parent, "year": year, "label": raw_title})

    if ARCADE_DAT.exists():
        rom_set = {d["rom"] for d in parsed}
        dat_root = ET.parse(ARCADE_DAT).getroot()
        dat_desc: dict[str, str] = {}
        for g in dat_root.findall("game"):
            name = g.attrib.get("name", "")
            if name in rom_set:
                desc = g.findtext("description")
                if desc:
                    dat_desc[name] = desc
        for d in parsed:
            if d["rom"] in dat_desc:
                d["label"] = dat_desc[d["rom"]]

    assert len(parsed) >= 30, f"Unexpectedly few CV1000 drivers: {len(parsed)}"
    return parsed


def gh_json(endpoint: str) -> dict:
    out = subprocess.check_output(["gh", "api", endpoint], text=True)
    return json.loads(out)


def optimize_png_bytes(raw: bytes, max_dim: int) -> bytes:
    """Resize if larger than max_dim and re-encode as compact non-interlaced 8-bit PNG."""
    with Image.open(io.BytesIO(raw)) as im:
        im.load()
        if im.mode not in ("RGB", "RGBA"):
            im = im.convert("RGBA" if "transparency" in im.info else "RGB")
        elif im.mode == "RGBA":
            # Drop redundant alpha channel if fully opaque to save ~25% size
            alpha = im.getchannel("A")
            if alpha.getextrema() == (255, 255):
                im = im.convert("RGB")
        w, h = im.size
        if max(w, h) > max_dim:
            scale = max_dim / float(max(w, h))
            nw = max(1, int(round(w * scale)))
            nh = max(1, int(round(h * scale)))
            im = im.resize((nw, nh), Image.Resampling.LANCZOS)
        buf = io.BytesIO()
        im.save(buf, format="PNG", optimize=True, compress_level=9)
        return buf.getvalue()


def fetch_blob(sha: str) -> bytes:
    blob = gh_json(f"repos/{THUMB_REPO}/git/blobs/{sha}")
    return base64.b64decode(blob["content"])


def build_thumbnails(
    drivers: list[dict[str, str]],
    thumbs_root: Path,
    max_dim: int = 320,
    force: bool = False,
) -> dict[str, int]:
    """Ensure all 32 CV1000 thumbnails exist in Named_Snaps, Named_Titles, Named_Boxarts."""
    sys_dir = thumbs_root / PLAYLIST_NAME
    categories = ("Named_Snaps", "Named_Titles", "Named_Boxarts")
    for cat in categories:
        (sys_dir / cat).mkdir(parents=True, exist_ok=True)

    # Check if cache is already complete
    needed: list[tuple[str, dict[str, str], Path]] = []
    for cat in categories:
        for d in drivers:
            fname = sanitize_thumb_name(d["label"])
            dst = sys_dir / cat / fname
            if force or not dst.exists() or dst.stat().st_size == 0:
                needed.append((cat, d, dst))

    if not needed:
        return {cat: len(drivers) for cat in categories}

    print(f"Fetching {len(needed)} CV1000 thumbnail entries from GitHub {THUMB_REPO}...")
    root_tree = gh_json(f"repos/{THUMB_REPO}/git/trees/master")
    subdir_shas = {e["path"]: e["sha"] for e in root_tree["tree"] if e["type"] == "tree"}

    cat_maps: dict[str, dict[str, str]] = {}
    for cat in categories:
        if cat in subdir_shas:
            t = gh_json(f"repos/{THUMB_REPO}/git/trees/{subdir_shas[cat]}")
            cat_maps[cat] = {e["path"]: e["sha"] for e in t["tree"] if e["type"] == "blob"}
        else:
            cat_maps[cat] = {}

    by_rom = {d["rom"]: d for d in drivers}

    # Resolve target blob SHA for each needed (cat, driver)
    blob_cache: dict[str, bytes] = {}
    tasks: list[tuple[str, Path, str]] = []
    missing: list[tuple[str, str]] = []

    for cat, d, dst in needed:
        fname = sanitize_thumb_name(d["label"])
        sha = cat_maps.get(cat, {}).get(fname)
        # Fallback for missing Boxarts only: parent boxart -> own title screen
        if not sha and cat == "Named_Boxarts":
            if d["parent"] and d["parent"] in by_rom:
                p_fname = sanitize_thumb_name(by_rom[d["parent"]]["label"])
                sha = cat_maps.get("Named_Boxarts", {}).get(p_fname)
            if not sha:
                sha = cat_maps.get("Named_Titles", {}).get(fname)
        if sha:
            tasks.append((cat, dst, sha))
        else:
            missing.append((cat, fname))

    if missing:
        raise RuntimeError(f"Missing required CV1000 thumbnails upstream: {missing}")

    unique_shas = sorted({sha for _, _, sha in tasks})
    print(f"  Downloading {len(unique_shas)} unique blobs (deduplicated across clones)...")

    def _download_and_opt(sha: str) -> tuple[str, bytes]:
        raw = fetch_blob(sha)
        return sha, optimize_png_bytes(raw, max_dim=max_dim)

    with concurrent.futures.ThreadPoolExecutor(max_workers=8) as pool:
        for sha, opt_bytes in pool.map(_download_and_opt, unique_shas):
            blob_cache[sha] = opt_bytes

    for _, dst, sha in tasks:
        dst.write_bytes(blob_cache[sha])

    counts = {cat: sum(1 for d in drivers if (sys_dir / cat / sanitize_thumb_name(d["label"])).is_file()) for cat in categories}
    return counts


def build_playlist(
    drivers: list[dict[str, str]],
    playlist_path: Path,
    title_id: str,
    core_self_name: str,
    rom_dir: str,
) -> int:
    """Write RetroArch JSON v1.5 playlist for all 32 CV1000 drivers."""
    core_path = f"/dev_hdd0/game/{title_id}/USRDIR/cores/{core_self_name}"
    core_name = "Arcade (FB Neo)"
    rom_base = rom_dir.rstrip("/")

    # Sort nicely: parent sets grouped with clones, alphabetical by label
    sorted_drivers = sorted(drivers, key=lambda d: d["label"].lower())

    items = []
    for d in sorted_drivers:
        items.append(
            {
                "path": f"{rom_base}/{d['rom']}.zip",
                "label": d["label"],
                "core_path": core_path,
                "core_name": core_name,
                "crc32": "DETECT",
                "db_name": f"{PLAYLIST_NAME}.lpl",
            }
        )

    payload = {
        "version": "1.5",
        "default_core_path": core_path,
        "default_core_name": core_name,
        "label_display_mode": 0,
        "right_thumbnail_mode": 0,
        "left_thumbnail_mode": 0,
        "sort_mode": 0,
        "items": items,
    }
    playlist_path.parent.mkdir(parents=True, exist_ok=True)
    playlist_path.write_text(json.dumps(payload, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return len(items)


def main() -> None:
    parser = argparse.ArgumentParser(description="Build PS3 CV1000 low-memory thumbnails & RetroArch playlist.")
    parser.add_argument("--out", default=str(DEFAULT_OUT), help="Output root containing thumbnails/ and playlists/")
    parser.add_argument("--title-id", default="CAVE00099", help="PS3 Title ID (default: CAVE00099)")
    parser.add_argument("--core-self", default="fbneo_libretro_ps3.self", help="Core SELF filename")
    parser.add_argument("--rom-dir", default="/dev_hdd0/ROMS", help="PS3 ROM directory inside playlist")
    parser.add_argument("--max-dim", type=int, default=320, help="Max thumbnail width/height in pixels (default: 320)")
    parser.add_argument("--force", action="store_true", help="Re-download and re-optimize all thumbnails")
    args = parser.parse_args()

    out_root = Path(args.out)
    thumbs_root = out_root / "thumbnails"
    playlists_root = out_root / "playlists"

    drivers = parse_cv1k_drivers()
    counts = build_thumbnails(drivers, thumbs_root, max_dim=args.max_dim, force=args.force)
    pl_path = playlists_root / f"{PLAYLIST_NAME}.lpl"
    n_items = build_playlist(
        drivers,
        pl_path,
        title_id=args.title_id,
        core_self_name=args.core_self,
        rom_dir=args.rom_dir,
    )

    total_bytes = sum(p.stat().st_size for p in thumbs_root.rglob("*.png"))
    print(f"Built CV1000 thumbnails + playlist in {out_root}:")
    for cat, cnt in counts.items():
        cat_bytes = sum(p.stat().st_size for p in (thumbs_root / PLAYLIST_NAME / cat).glob("*.png"))
        print(f"  {cat:14s}: {cnt:2d}/{len(drivers)} PNGs ({cat_bytes / 1024:.1f} KiB)")
    print(f"  Total thumbnails: {total_bytes / (1024 * 1024):.2f} MiB (max_dim={args.max_dim}px)")
    print(f"  Playlist        : {pl_path} ({n_items} entries, rom_dir={args.rom_dir})")


if __name__ == "__main__":
    main()
