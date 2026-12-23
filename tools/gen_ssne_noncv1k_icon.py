#!/usr/bin/env python3
"""Generate custom PS3 XMB ICON0.PNG (320x176 RGBA) for SSNE10001 RetroArch PSL1GHT Multi-Core Edition.

Distinct cobalt-blue & gold palette (contrasting with CAVE00099 magenta/cyan),
rendered at 4x supersampling (1280x704) and downscaled via LANCZOS for crisp PS3 XMB
typography, subtle CRT scanlines, classic controller/arcade motif, and rounded card bezel.
"""

from __future__ import annotations

import argparse
import math
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_OUT = ROOT / "tools" / "assets" / "ssne_noncv1k_icon0.png"

UBUNTU_VF = "/usr/share/fonts/truetype/ubuntu/UbuntuSans[wdth,wght].ttf"
DEJAVU_BOLD = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
MONO_BOLD = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf"


def load_font(size: int, weight: int = 700, width: int = 100, mono: bool = False) -> ImageFont.FreeTypeFont:
    if mono and Path(MONO_BOLD).exists():
        return ImageFont.truetype(MONO_BOLD, size)
    if Path(UBUNTU_VF).exists():
        f = ImageFont.truetype(UBUNTU_VF, size)
        try:
            f.set_variation_by_axes([width, weight])
        except Exception:
            pass
        return f
    return ImageFont.truetype(DEJAVU_BOLD, size)


def draw_tracked_text(
    draw: ImageDraw.ImageDraw,
    xy: tuple[float, float],
    text: str,
    font: ImageFont.FreeTypeFont,
    fill: tuple[int, int, int, int] | int,
    tracking: float = 0.0,
    anchor: str = "mm",
) -> tuple[float, float, float, float]:
    """Draw horizontally tracked text centered (mm) or left-aligned (lm)."""
    widths = [draw.textlength(ch, font=font) for ch in text]
    total_w = sum(widths) + tracking * max(0, len(text) - 1)
    bbox0 = draw.textbbox((0, 0), text, font=font)
    text_h = bbox0[3] - bbox0[1]

    cx, cy = xy
    if anchor == "mm":
        x = cx - total_w / 2.0
        y = cy - text_h / 2.0 - bbox0[1]
    elif anchor == "lm":
        x = cx
        y = cy - text_h / 2.0 - bbox0[1]
    else:
        x, y = cx, cy

    x0 = x
    for idx, ch in enumerate(text):
        draw.text((x, y), ch, font=font, fill=fill)
        x += widths[idx] + tracking
    return (x0, cy - text_h / 2.0, x0 + total_w, cy + text_h / 2.0)


def make_vertical_gradient(
    w: int,
    h: int,
    top: tuple[int, int, int],
    mid: tuple[int, int, int],
    bot: tuple[int, int, int],
) -> Image.Image:
    grad = Image.new("RGBA", (1, h))
    px = grad.load()
    for y in range(h):
        t = y / max(1, h - 1)
        if t < 0.52:
            u = t / 0.52
            c = tuple(int(top[i] * (1 - u) + mid[i] * u) for i in range(3))
        else:
            u = (t - 0.52) / 0.48
            c = tuple(int(mid[i] * (1 - u) + bot[i] * u) for i in range(3))
        px[0, y] = (*c, 255)
    return grad.resize((w, h), Image.Resampling.BILINEAR)


def add_radial_glow(
    base: Image.Image,
    center: tuple[float, float],
    radius: float,
    color: tuple[int, int, int],
    peak_alpha: int,
) -> None:
    w, h = base.size
    glow = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(glow)
    steps = 18
    for s in range(steps, 0, -1):
        frac = s / steps
        r = radius * frac
        a = int(peak_alpha * ((1.0 - frac) ** 1.7) * 0.45)
        if a <= 0:
            continue
        d.ellipse(
            (center[0] - r, center[1] - r, center[0] + r, center[1] + r),
            fill=(*color, a),
        )
    glow = glow.filter(ImageFilter.GaussianBlur(radius=max(4, radius * 0.14)))
    base.alpha_composite(glow)


def draw_arcade_grid(card: Image.Image) -> None:
    """Draw subtle synth-arcade perspective horizon grid and diagonal light beams."""
    w, h = card.size
    layer = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)

    horizon_y = int(h * 0.54)
    # Horizontal perspective lines below horizon
    for idx in range(1, 10):
        t = (idx / 9.0) ** 1.85
        y = int(horizon_y + t * (h - horizon_y))
        alpha = int(22 + 42 * t)
        d.line([(0, y), (w, y)], fill=(66, 178, 255, alpha), width=2)

    # Radiating perspective verticals
    cx = w / 2.0
    for k in range(-9, 10):
        x_top = cx + k * 54
        x_bot = cx + k * 215
        alpha = 46 if abs(k) <= 4 else 26
        d.line([(x_top, horizon_y), (x_bot, h)], fill=(48, 152, 245, alpha), width=2)

    # Subtle horizon glow strip
    d.line([(0, horizon_y), (w, horizon_y)], fill=(255, 196, 68, 70), width=4)

    # Diagonal light streaks in upper half
    for offset, col in ((-340, (255, 178, 44, 18)), (260, (46, 206, 255, 18))):
        poly = [
            (cx + offset, 0),
            (cx + offset + 150, 0),
            (cx + offset - 90, horizon_y),
            (cx + offset - 240, horizon_y),
        ]
        d.polygon(poly, fill=col)

    card.alpha_composite(layer)


def draw_arcade_buttons_motif(card: Image.Image) -> None:
    """Subtle left/right arcade button & joystick silhouette accents."""
    w, h = card.size
    layer = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)

    # Left: subtle arcade joystick balltop + rings
    jx, jy = 148, 330
    for r, a in ((74, 24), (54, 40), (36, 70)):
        d.ellipse((jx - r, jy - r, jx + r, jy + r), outline=(255, 198, 72, a), width=4)
    d.ellipse((jx - 22, jy - 22, jx + 22, jy + 22), fill=(255, 146, 36, 65))
    d.ellipse((jx - 11, jy - 13, jx - 1, jy - 3), fill=(255, 246, 210, 110))

    # Right: classic 6-button NeoGeo / Capcom arcade layout motif
    btn_colors = [
        (255, 76, 76),
        (255, 196, 52),
        (64, 214, 128),
        (68, 176, 255),
        (255, 138, 48),
        (178, 126, 255),
    ]
    bx0, by0 = w - 216, 294
    positions = [
        (bx0, by0 + 10),
        (bx0 + 50, by0 - 6),
        (bx0 + 100, by0 + 4),
        (bx0 - 6, by0 + 62),
        (bx0 + 44, by0 + 46),
        (bx0 + 94, by0 + 56),
    ]
    for (bx, by), rgb in zip(positions, btn_colors):
        d.ellipse((bx - 21, by - 21, bx + 21, by + 21), outline=(*rgb, 95), width=4)
        d.ellipse((bx - 13, by - 13, bx + 13, by + 13), fill=(*rgb, 55))

    layer = layer.filter(ImageFilter.GaussianBlur(radius=1.0))
    card.alpha_composite(layer)


def add_crt_scanlines(card: Image.Image) -> None:
    w, h = card.size
    scan = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(scan)
    for y in range(0, h, 8):
        d.rectangle((0, y, w, y + 2), fill=(0, 4, 14, 34))
    card.alpha_composite(scan)


def render_ssne_icon(out_path: Path) -> None:
    W, H = 1280, 704
    PAD = 24
    RAD = 52

    # 1. Deep royal-navy -> cobalt -> obsidian vertical gradient
    card = make_vertical_gradient(W, H, (8, 22, 56), (12, 34, 78), (5, 11, 28))

    # Rich warm-gold and electric-sky atmospheric glows
    add_radial_glow(card, (240, 170), 360, (255, 168, 32), 145)
    add_radial_glow(card, (W - 230, 190), 390, (0, 196, 255), 145)
    add_radial_glow(card, (W / 2, 340), 480, (28, 96, 210), 120)

    draw_arcade_grid(card)
    draw_arcade_buttons_motif(card)
    add_crt_scanlines(card)

    # 2. Top badges: "SSNE10001" (left) and "PSL1GHT · RSX" (right)
    f_badge = load_font(34, weight=800, width=96, mono=True)
    top_layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    td = ImageDraw.Draw(top_layer)

    td.rounded_rectangle((74, 56, 366, 114), radius=18, fill=(8, 16, 40, 195), outline=(255, 196, 68, 215), width=3)
    draw_tracked_text(td, (220, 85), "SSNE10001", f_badge, (255, 224, 128, 255), tracking=2.0, anchor="mm")

    td.rounded_rectangle((W - 434, 56, W - 74, 114), radius=18, fill=(8, 16, 40, 195), outline=(56, 208, 255, 215), width=3)
    draw_tracked_text(td, (W - 254, 85), "PSL1GHT · RSX", f_badge, (164, 238, 255, 255), tracking=1.8, anchor="mm")
    card.alpha_composite(top_layer)

    # 3. Hero title: "RETROARCH"
    f_hero = load_font(156, weight=900, width=92)
    hero_text = "RETROARCH"
    hero_y = 296

    # Dual amber-gold + cyan bloom behind hero lettering
    bloom_g = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    draw_tracked_text(ImageDraw.Draw(bloom_g), (W / 2 - 12, hero_y + 4), hero_text, f_hero, (255, 164, 24, 205), tracking=5, anchor="mm")
    bloom_g = bloom_g.filter(ImageFilter.GaussianBlur(radius=24))
    card.alpha_composite(bloom_g)

    bloom_b = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    draw_tracked_text(ImageDraw.Draw(bloom_b), (W / 2 + 12, hero_y - 2), hero_text, f_hero, (0, 212, 255, 185), tracking=5, anchor="mm")
    bloom_b = bloom_b.filter(ImageFilter.GaussianBlur(radius=22))
    card.alpha_composite(bloom_b)

    shadow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    draw_tracked_text(ImageDraw.Draw(shadow), (W / 2, hero_y + 12), hero_text, f_hero, (3, 6, 16, 245), tracking=5, anchor="mm")
    shadow = shadow.filter(ImageFilter.GaussianBlur(radius=7))
    card.alpha_composite(shadow)

    outline_layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    od = ImageDraw.Draw(outline_layer)
    for ox, oy in ((-5, 0), (5, 0), (0, -5), (0, 5), (-4, -4), (4, -4), (-4, 4), (4, 4)):
        draw_tracked_text(od, (W / 2 + ox, hero_y + oy), hero_text, f_hero, (6, 12, 30, 255), tracking=5, anchor="mm")
    card.alpha_composite(outline_layer)

    hero_mask = Image.new("L", (W, H), 0)
    hero_bbox = draw_tracked_text(ImageDraw.Draw(hero_mask), (W / 2, hero_y), hero_text, f_hero, 255, tracking=5, anchor="mm")
    hero_grad = make_vertical_gradient(W, H, (255, 252, 236), (255, 224, 124), (255, 152, 36))
    hero_grad.putalpha(hero_mask)
    card.alpha_composite(hero_grad)

    # 4. Subtitle banner: "MULTI-CORE EDITION"
    f_sub = load_font(58, weight=800, width=94)
    sub_text = "MULTI-CORE EDITION"
    sub_y = 456
    sub_glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    draw_tracked_text(ImageDraw.Draw(sub_glow), (W / 2, sub_y), sub_text, f_sub, (0, 204, 255, 185), tracking=8, anchor="mm")
    sub_glow = sub_glow.filter(ImageFilter.GaussianBlur(radius=12))
    card.alpha_composite(sub_glow)

    sub_layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    subd = ImageDraw.Draw(sub_layer)
    draw_tracked_text(subd, (W / 2, sub_y + 4), sub_text, f_sub, (5, 10, 24, 235), tracking=8, anchor="mm")
    sub_bbox = draw_tracked_text(subd, (W / 2, sub_y), sub_text, f_sub, (152, 240, 255, 255), tracking=8, anchor="mm")

    bar_y = int(sub_y)
    left_bar_x1 = int(sub_bbox[0]) - 24
    right_bar_x0 = int(sub_bbox[2]) + 24
    if left_bar_x1 > 100:
        subd.rounded_rectangle((90, bar_y - 4, left_bar_x1, bar_y + 4), radius=4, fill=(255, 186, 48, 235))
    if right_bar_x0 < W - 100:
        subd.rounded_rectangle((right_bar_x0, bar_y - 4, W - 90, bar_y + 4), radius=4, fill=(46, 210, 255, 235))
    card.alpha_composite(sub_layer)

    # 5. Bottom footer strip: "ARCADE · CONSOLE · RA 1.22.2"
    f_foot = load_font(36, weight=700, width=95)
    foot_y = 576
    foot_layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    fd = ImageDraw.Draw(foot_layer)
    fd.rounded_rectangle((148, 540, W - 148, 612), radius=20, fill=(6, 14, 34, 188), outline=(100, 178, 255, 140), width=3)
    foot_bbox = draw_tracked_text(
        fd,
        (W / 2, foot_y),
        "ARCADE · CONSOLE · RA 1.22.2",
        f_foot,
        (228, 240, 255, 255),
        tracking=3.0,
        anchor="mm",
    )
    card.alpha_composite(foot_layer)

    # Bottom glowing gold -> electric-blue accent bar
    accent = Image.new("RGBA", (W, 14), (0, 0, 0, 0))
    apx = accent.load()
    for x in range(W):
        u = x / max(1, W - 1)
        r = int(255 * (1 - u) + 32 * u)
        g = int(176 * (1 - u) + 214 * u)
        b = int(38 * (1 - u) + 255 * u)
        for y in range(14):
            apx[x, y] = (r, g, b, 240)
    card.alpha_composite(accent, (0, H - PAD - 22))

    # 6. Rounded card mask + sleek outer bezel on transparent PS3 XMB canvas
    mask = Image.new("L", (W, H), 0)
    ImageDraw.Draw(mask).rounded_rectangle((PAD, PAD, W - PAD, H - PAD), radius=RAD, fill=255)

    out_hi = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    drop = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ImageDraw.Draw(drop).rounded_rectangle((PAD + 2, PAD + 6, W - PAD + 2, H - PAD + 6), radius=RAD, fill=(0, 0, 0, 145))
    drop = drop.filter(ImageFilter.GaussianBlur(radius=10))
    out_hi.alpha_composite(drop)

    clipped = card.copy()
    clipped.putalpha(ImageChops.multiply(card.getchannel("A"), mask))
    out_hi.alpha_composite(clipped)

    bezel = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    bd = ImageDraw.Draw(bezel)
    bd.rounded_rectangle((PAD, PAD, W - PAD, H - PAD), radius=RAD, outline=(255, 204, 88, 220), width=6)
    bd.rounded_rectangle((PAD + 6, PAD + 6, W - PAD - 6, H - PAD - 6), radius=RAD - 6, outline=(56, 208, 255, 130), width=3)
    out_hi.alpha_composite(bezel)

    # Downscale 4x -> exact PS3 XMB 320x176 RGBA
    final = out_hi.resize((320, 176), Image.Resampling.LANCZOS)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    final.save(out_path, format="PNG", optimize=True)

    print(f"Generated {out_path} ({final.size[0]}x{final.size[1]} {final.mode}, {out_path.stat().st_size:,} bytes)")
    print(f"  hero_bbox (4x): {tuple(round(v, 1) for v in hero_bbox)}")
    print(f"  sub_bbox  (4x): {tuple(round(v, 1) for v in sub_bbox)}")
    print(f"  foot_bbox (4x): {tuple(round(v, 1) for v in foot_bbox)}")


def main() -> None:
    ap = argparse.ArgumentParser(description="Generate SSNE10001 Non-CV1000 PS3 XMB ICON0.PNG (320x176 RGBA).")
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT, help=f"Output PNG path (default: {DEFAULT_OUT})")
    args = ap.parse_args()
    render_ssne_icon(args.out)


if __name__ == "__main__":
    main()
