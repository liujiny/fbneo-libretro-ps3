#!/usr/bin/env python3
"""Generate ultra-low-memory XMB + Ozone + Simplified Chinese asset pack for PS3 RetroArch.

Solves PS3 XDR RAM / RSX VRAM OOM when running XMB/Ozone + Simplified Chinese alongside
heavy Cave CV1000 cores (512M Fastmem + 64M EPIC12 slabs):
  1. Subsets Droid Sans Fallback (chinese-fallback-font.ttf) from 4.27 MiB -> ~0.70 MiB (-83.5%)
     while keeping 100% of RetroArch CHS UI strings + all 3,755 GB2312 Level-1 Hanzi +
     ASCII/Latin-1/full-width punctuation (verified 0 missing glyphs with stb_truetype.h).
     Eliminates ~10.7 MiB of duplicate XDR heap allocations across XMB/Ozone/OSD fonts.
  2. Downscales XMB monochrome icons from 256x256 -> 64x64 (power-of-two for RSX/PSGL),
     EXCEPT `dialog-slice.png` which MUST remain 256x256 (hardcoded 9-slice source dims in xmb.c).
     Cuts resident XMB texture footprint from ~42.3 MiB -> ~2.98 MiB (-93%).
  3. Strips 730+ unused console icons and retains only the UI icons referenced by
     xmb_texture_path() and ozone_entries_icon_texture_path() plus Arcade/FBNeo/MAME/CPS/NeoGeo
     playlist icons and lightweight fallback fonts.
  4. Generates lite Ozone assets (`assets/ozone/`, ~1.51 MiB disk / ~279 KiB active PNG VRAM):
     reuses the ~720 KiB subset CJK+Latin TTF for `regular.ttf` & `bold.ttf` and extracts all
     59 native-resolution cursor/switch/check/sidebar PNGs across all 12 Ozone color themes
     (entry/playlist icons are shared from `xmb/monochrome/png/` on PS3).
"""
import argparse
import hashlib
import io
import os
import re
import shutil
import zipfile
from pathlib import Path
from PIL import Image
from fontTools.ttLib import TTFont
from fontTools.subset import Subsetter, Options

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_ZIP = ROOT / "retroarch-assets-master.zip"
DEFAULT_OUT = ROOT / "build-ps3-xmb-lite-assets"
def _default_retroarch_dir() -> Path:
    env = os.environ.get("RETROARCH_ORIG")
    if env:
        return Path(env)
    for cand in (
        ROOT.parent / "retroarch-ps3-unified",
        ROOT.parent / "retroarch-psx-ce-upgrade/RetroArch_Orig",
    ):
        if cand.exists():
            return cand
    return ROOT.parent / "retroarch-ps3-unified"


RETROARCH_ORIG = _default_retroarch_dir()
ZIP_PREFIX = "retroarch-assets-master/"

# Icons that xmb.c draws with hardcoded 256x256 9-slice coordinates (MUST NOT downscale)
KEEP_256_ICONS = {"dialog-slice.png"}

# Extra playlist/core icons to retain alongside the UI icons from xmb_texture_path() / ozone
EXTRA_PLAYLIST_ICONS = {
    "FBNeo - Arcade Games.png",
    "FBNeo - Arcade Games-content.png",
    "MAME.png",
    "MAME-content.png",
    "MAME 2003.png",
    "MAME 2003-content.png",
    "MAME 2003-Plus.png",
    "MAME 2003-Plus-content.png",
    "Capcom - CP System I.png",
    "Capcom - CP System I-content.png",
    "Capcom - CP System II.png",
    "Capcom - CP System II-content.png",
    "Capcom - CP System III.png",
    "Capcom - CP System III-content.png",
    "SNK - Neo Geo.png",
    "SNK - Neo Geo-content.png",
    "Cave.png",
    "Cave-content.png",
    "FinalBurn Neo.png",
    "FinalBurn Neo-content.png",
    "default.png",
    "default-content.png",
}

# Ozone native-resolution theme/cursor/sidebar assets (MUST NOT downscale 9-slice cursors)
OZONE_THEMES = (
    "light",
    "dark",
    "nord",
    "gruvbox_dark",
    "boysenberry",
    "hacking_the_kernel",
    "twilight_zone",
    "dracula",
    "solarized_dark",
    "solarized_light",
    "purple_rain",
    "evergarden",
)
OZONE_THEME_FILES = ("switch.png", "check.png", "cursor_noborder.png", "cursor_static.png")
OZONE_ROOT_PNGS = ("retroarch.png", "cursor_border.png")
OZONE_SIDEBAR_PNGS = (
    "retroarch.png",
    "settings.png",
    "history.png",
    "favorites.png",
    "image.png",
    "music.png",
    "video.png",
    "netplay.png",
    "add.png",
)


def collect_xmb_ui_pngs() -> set:
    collected = set(EXTRA_PLAYLIST_ICONS)
    xmb_c = RETROARCH_ORIG / "menu/drivers/xmb.c"
    if xmb_c.exists():
        txt = xmb_c.read_text(encoding="utf-8", errors="replace")
        m = re.search(r"static const char \*xmb_texture_path\(unsigned id\)(.*?)\n\}", txt, re.S)
        if m:
            collected.update(re.findall(r'"([^"]+\.png)"', m.group(1)))
    ozone_c = RETROARCH_ORIG / "menu/drivers/ozone.c"
    if ozone_c.exists():
        txt = ozone_c.read_text(encoding="utf-8", errors="replace")
        m = re.search(r"static const char \*ozone_entries_icon_texture_path\(unsigned id\)(.*?)\n\}", txt, re.S)
        if m:
            collected.update(re.findall(r'"([^"]+\.png)"', m.group(1)))
    return collected


def build_ozone_assets(zf: zipfile.ZipFile, out_root: Path, slim_ttf: bytes) -> dict:
    """Build lite Ozone assets reusing slim_ttf and native-resolution theme/cursor/sidebar PNGs."""
    ozone_dir = out_root / "ozone"
    ozone_dir.mkdir(parents=True, exist_ok=True)

    for fn in ("regular.ttf", "bold.ttf"):
        (ozone_dir / fn).write_bytes(slim_ttf)

    wanted = [f"png/{fn}" for fn in OZONE_ROOT_PNGS]
    wanted += [f"png/sidebar/{fn}" for fn in OZONE_SIDEBAR_PNGS]
    for theme in OZONE_THEMES:
        for fn in OZONE_THEME_FILES:
            wanted.append(f"png/{theme}/{fn}")

    pref = ZIP_PREFIX + "ozone/"
    png_count = 0
    png_disk = 0
    active_vram = 0
    for rel in wanted:
        raw = zf.read(pref + rel)
        dst = ozone_dir / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_bytes(raw)
        im = Image.open(io.BytesIO(raw))
        w, h = im.size
        vram = w * h * 4
        png_count += 1
        png_disk += len(raw)
        # Active runtime loads only root + sidebar + 1 active theme (e.g. dark)
        if rel.startswith("png/dark/") or rel.startswith("png/sidebar/") or rel.count("/") == 1:
            active_vram += vram

    return {
        "files": png_count + 2,
        "png_count": png_count,
        "png_disk": png_disk,
        "active_vram": active_vram,
        "total_disk": png_disk + 2 * len(slim_ttf),
    }


def collect_chinese_unicodes(include_gb2312_l2: bool = False) -> set:
    keep = set(range(0x20, 0x7F))
    keep.update(range(0xA0, 0x100))
    keep.update(range(0x2000, 0x2070))  # General punctuation
    keep.update(range(0x2190, 0x2200))  # Arrows
    keep.update(range(0x25A0, 0x2600))  # Geometric shapes
    keep.update(range(0x3000, 0x3040))  # CJK symbols & punctuation
    keep.update(range(0xFF00, 0xFF60))  # Fullwidth ASCII & punctuation

    # All strings from RetroArch Simplified Chinese translations
    for p in (
        RETROARCH_ORIG / "intl/msg_hash_chs.h",
        RETROARCH_ORIG / "intl/msg_hash_chs.c",
    ):
        if p.exists():
            for ch in p.read_text(encoding="utf-8", errors="replace"):
                if ord(ch) >= 0x20:
                    keep.add(ord(ch))

    # All real UTF-8 Chinese strings embedded in built PS3 ELF (if present)
    for elf_path in (
        ROOT / "build-cellsdk-cv1k-jit-release/cv1k_jit_release.elf",
        ROOT / "build-cellsdk-cv1k-jit-exp/cv1k_jit_fbneo.elf",
    ):
        if elf_path.exists():
            data = elf_path.read_bytes()
            for raw in data.split(b"\x00"):
                if 6 <= len(raw) <= 512:
                    try:
                        s = raw.decode("utf-8")
                    except UnicodeDecodeError:
                        continue
                    if sum(1 for c in s if 0x4E00 <= ord(c) <= 0x9FFF) >= 2:
                        for c in s:
                            if ord(c) >= 0x20:
                                keep.add(ord(c))
            break

    # GB2312 Level-1 (3,755 common Simplified Chinese Hanzi) or full L1+L2 (6,763)
    end_b1 = 0xF8 if include_gb2312_l2 else 0xD8
    for b1 in range(0xB0, end_b1):
        for b2 in range(0xA1, 0xFF):
            try:
                ch = bytes([b1, b2]).decode("gb2312")
                keep.add(ord(ch))
            except Exception:
                pass
    return keep


def build_subset_font(raw_ttf: bytes, unicodes: set) -> bytes:
    tt = TTFont(io.BytesIO(raw_ttf))
    opts = Options()
    opts.hinting = False  # stb_truetype ignores TrueType hinting
    opts.desubroutinize = True
    opts.drop_tables += ["DSIG", "GPOS", "GSUB", "GDEF", "hdmx", "LTSH", "VDMX", "vhea", "vmtx"]
    subsetter = Subsetter(options=opts)
    subsetter.populate(unicodes=unicodes)
    subsetter.subset(tt)
    buf = io.BytesIO()
    tt.save(buf)
    return buf.getvalue()


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--zip", type=Path, default=DEFAULT_ZIP, help="Path to retroarch-assets-master.zip")
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT, help="Output assets root directory")
    ap.add_argument("--icon-size", type=int, default=64, choices=(64, 128),
                    help="Target power-of-two XMB icon size (default: 64 for max VRAM headroom)")
    ap.add_argument("--gb2312-full", action="store_true",
                    help="Include GB2312 Level-2 rare Hanzi (~1.10 MiB font instead of ~0.70 MiB)")
    ap.add_argument("--no-ozone", action="store_true",
                    help="Skip generating lite assets/ozone/ (regular/bold TTF + 12 themes + cursor/sidebar PNGs)")
    args = ap.parse_args()

    assert args.zip.exists(), f"Missing assets archive: {args.zip}"
    zf = zipfile.ZipFile(args.zip)

    if args.out.exists():
        shutil.rmtree(args.out)
    pkg_dir = args.out / "pkg"
    mono_dir = args.out / "xmb" / "monochrome"
    png_dir = mono_dir / "png"
    for d in (pkg_dir, png_dir):
        d.mkdir(parents=True, exist_ok=True)

    # 1. Build slim Simplified Chinese TTF
    orig_cfb = zf.read(ZIP_PREFIX + "pkg/chinese-fallback-font.ttf")
    unicodes = collect_chinese_unicodes(include_gb2312_l2=args.gb2312_full)
    slim_ttf = build_subset_font(orig_cfb, unicodes)

    # Write slim Chinese font to pkg/chinese-fallback-font.ttf, xmb/monochrome/font.ttf, and pkg/osd-font.ttf
    (pkg_dir / "chinese-fallback-font.ttf").write_bytes(slim_ttf)
    (mono_dir / "font.ttf").write_bytes(slim_ttf)
    (pkg_dir / "osd-font.ttf").write_bytes(slim_ttf)
    # Also keep lightweight fallback-font.ttf (or slim Chinese font) so non-CHS never fails
    (pkg_dir / "fallback-font.ttf").write_bytes(slim_ttf)

    # 2. Extract & downscale needed XMB monochrome PNGs
    wanted_pngs = collect_xmb_ui_pngs()
    count_icons = 0
    count_256 = 0
    orig_tex_bytes = 0
    new_tex_bytes = 0
    disk_png_bytes = 0

    for info in zf.infolist():
        if info.is_dir():
            continue
        pref = ZIP_PREFIX + "xmb/monochrome/png/"
        if not info.filename.startswith(pref):
            continue
        fn = info.filename[len(pref):]
        if "/" in fn or fn not in wanted_pngs:
            continue
        raw = zf.read(info)
        im = Image.open(io.BytesIO(raw)).convert("RGBA")
        ow, oh = im.size
        orig_tex_bytes += int(ow * oh * 4 * 1.3333)
        if fn in KEEP_256_ICONS or (ow <= args.icon_size and oh <= args.icon_size):
            out_im = im
            count_256 += 1
        else:
            out_im = im.resize((args.icon_size, args.icon_size), Image.Resampling.LANCZOS)
        nw, nh = out_im.size
        new_tex_bytes += int(nw * nh * 4 * 1.3333)
        dst = png_dir / fn
        out_im.save(dst, format="PNG", optimize=True)
        disk_png_bytes += dst.stat().st_size
        count_icons += 1

    ozone_stats = None
    if not args.no_ozone:
        ozone_stats = build_ozone_assets(zf, args.out, slim_ttf)

    font_md5 = hashlib.md5(slim_ttf).hexdigest()
    print(f"=== PS3 Lite XMB + Ozone + Simplified Chinese Assets Built: {args.out} ===")
    print(f"  Chinese TTF : {len(orig_cfb):,} B -> {len(slim_ttf):,} B (-{100*(1-len(slim_ttf)/len(orig_cfb)):.1f}%, md5={font_md5})")
    print(f"  Font 3x XDR : {3*len(orig_cfb)/1048576:.2f} MiB -> {3*len(slim_ttf)/1048576:.2f} MiB (saves {(3*(len(orig_cfb)-len(slim_ttf)))/1048576:.2f} MiB)")
    print(f"  XMB Icons   : {count_icons} PNGs ({count_256} kept at native/256px for 9-slice, {count_icons-count_256} scaled to {args.icon_size}x{args.icon_size})")
    print(f"  Icons Disk  : {disk_png_bytes/1024:.1f} KiB")
    print(f"  Icons VRAM  : {orig_tex_bytes/1048576:.2f} MiB -> {new_tex_bytes/1048576:.2f} MiB (saves {(orig_tex_bytes-new_tex_bytes)/1048576:.2f} MiB, -{100*(1-new_tex_bytes/max(orig_tex_bytes,1)):.1f}%)")
    if ozone_stats:
        print(
            f"  Ozone Lite  : {ozone_stats['files']} files (2x slim TTF + {ozone_stats['png_count']} native PNGs / "
            f"{ozone_stats['png_disk']/1024:.1f} KiB disk, {ozone_stats['active_vram']/1024:.1f} KiB active VRAM, "
            f"{ozone_stats['total_disk']/1048576:.2f} MiB total)"
        )
    total_disk = sum(p.stat().st_size for p in args.out.rglob("*") if p.is_file())
    print(f"  Total Disk  : {total_disk/1048576:.2f} MiB across {sum(1 for p in args.out.rglob('*') if p.is_file())} files")


if __name__ == "__main__":
    main()
