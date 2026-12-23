#!/usr/bin/env python3
"""Generate custom PS3 XMB ICON0.PNG (320x176 RGBA) for CV1000 Universal SH-3 JIT (CAVE00099).

Rendered at 4x supersampling (1280x704) and downscaled via LANCZOS for crisp typography,
smooth anti-aliased bullet-hell glow effects, and clean rounded PS3 XMB card edges.
"""

from __future__ import annotations

import math
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_OUT = ROOT / "tools" / "assets" / "cv1k_icon0.png"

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
    fill: tuple[int, int, int, int],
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


def make_vertical_gradient(w: int, h: int, top: tuple[int, int, int], mid: tuple[int, int, int], bot: tuple[int, int, int]) -> Image.Image:
    grad = Image.new("RGBA", (1, h))
    px = grad.load()
    for y in range(h):
        t = y / max(1, h - 1)
        if t < 0.55:
            u = t / 0.55
            c = tuple(int(top[i] * (1 - u) + mid[i] * u) for i in range(3))
        else:
            u = (t - 0.55) / 0.45
            c = tuple(int(mid[i] * (1 - u) + bot[i] * u) for i in range(3))
        px[0, y] = (*c, 255)
    return grad.resize((w, h), Image.Resampling.BILINEAR)


def add_radial_glow(base: Image.Image, center: tuple[float, float], radius: float, color: tuple[int, int, int], peak_alpha: int) -> None:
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


def draw_danmaku_orb(
    glow_draw: ImageDraw.ImageDraw,
    core_draw: ImageDraw.ImageDraw,
    x: float,
    y: float,
    r: float,
    outer_rgb: tuple[int, int, int],
    alpha: int = 235,
) -> None:
    # Outer bloom halo
    gr = r * 2.5
    glow_draw.ellipse((x - gr, y - gr, x + gr, y + gr), fill=(*outer_rgb, int(alpha * 0.55)))
    # Crisp colored ring
    core_draw.ellipse((x - r, y - r, x + r, y + r), fill=(*outer_rgb, alpha))
    # Hot white core
    ir = r * 0.52
    core_draw.ellipse((x - ir, y - ir, x + ir, y + ir), fill=(255, 250, 255, min(255, alpha + 20)))


def draw_danmaku_needle(
    glow_draw: ImageDraw.ImageDraw,
    core_draw: ImageDraw.ImageDraw,
    x: float,
    y: float,
    angle_rad: float,
    length: float,
    width: float,
    rgb: tuple[int, int, int],
    alpha: int = 220,
) -> None:
    dx = math.cos(angle_rad) * length * 0.5
    dy = math.sin(angle_rad) * length * 0.5
    px = -math.sin(angle_rad) * width * 0.5
    py = math.cos(angle_rad) * width * 0.5
    pts = [
        (x - dx, y - dy),
        (x + px, y + py),
        (x + dx, y + dy),
        (x - px, y - py),
    ]
    glow_draw.polygon(pts, fill=(*rgb, int(alpha * 0.65)))
    core_draw.polygon(pts, fill=(*rgb, alpha))
    pts_in = [
        (x - dx * 0.65, y - dy * 0.65),
        (x + px * 0.45, y + py * 0.45),
        (x + dx * 0.65, y + dy * 0.65),
        (x - px * 0.45, y - py * 0.45),
    ]
    core_draw.polygon(pts_in, fill=(255, 252, 255, min(255, alpha + 25)))


def draw_pcb_traces(canvas: Image.Image) -> None:
    """Draw subtle arcade PCB circuit traces along left and right edges."""
    w, h = canvas.size
    layer = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    c_cyan = (0, 210, 255, 42)
    c_mag = (255, 48, 150, 38)
    c_pad = (110, 230, 255, 72)

    # Left PCB traces
    left_paths = [
        [(36, 170), (140, 170), (185, 215), (260, 215)],
        [(36, 220), (112, 220), (162, 270), (225, 270)],
        [(36, 470), (125, 470), (175, 420), (255, 420)],
        [(36, 520), (150, 520), (195, 475), (270, 475)],
        [(36, 570), (205, 570), (240, 535)],
    ]
    for idx, pts in enumerate(left_paths):
        col = c_cyan if idx % 2 == 0 else c_mag
        d.line(pts, fill=col, width=4, joint="curve")
        ex, ey = pts[-1]
        d.ellipse((ex - 7, ey - 7, ex + 7, ey + 7), outline=c_pad, width=3)

    # Right PCB traces (mirrored)
    for idx, pts in enumerate(left_paths):
        mpts = [(w - x, y) for (x, y) in pts]
        col = c_mag if idx % 2 == 0 else c_cyan
        d.line(mpts, fill=col, width=4, joint="curve")
        ex, ey = mpts[-1]
        d.ellipse((ex - 7, ey - 7, ex + 7, ey + 7), outline=c_pad, width=3)

    # Subtle perspective horizontal scanlines
    for y in range(28, h - 28, 12):
        d.line([(20, y), (w - 20, y)], fill=(0, 0, 0, 24), width=2)

    canvas.alpha_composite(layer)


def draw_danmaku_layer(canvas: Image.Image) -> None:
    """Draw CAVE-inspired symmetrical bullet-hell patterns on the flanks."""
    w, h = canvas.size
    glow = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    core = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    cd = ImageDraw.Draw(core)

    magenta = (255, 36, 146)
    cyan = (0, 226, 255)
    gold = (255, 198, 48)
    violet = (178, 92, 255)

    # Left & Right spiral bullet arcs (originating off-edge so center text stays crystal clear)
    origins = [
        (-70, h * 0.48, 1.0),
        (w + 70, h * 0.48, -1.0),
    ]
    for ox, oy, sign in origins:
        # Outer fan of magenta orbs
        for i in range(9):
            ang = math.radians(-58 + i * 14.5)
            for ring_idx, dist in enumerate((210, 295, 375)):
                a2 = ang + ring_idx * 0.08 * sign
                x = ox + math.cos(a2) * dist * sign
                y = oy + math.sin(a2) * dist
                if x < 18 or x > w - 18 or y < 22 or y > h - 22:
                    continue
                # Keep central typography box clear
                if 265 < x < w - 265 and 165 < y < h - 145:
                    continue
                col = magenta if (i + ring_idx) % 2 == 0 else cyan
                r = 12.5 - ring_idx * 1.8
                alpha = 235 - ring_idx * 35
                draw_danmaku_orb(gd, cd, x, y, r, col, alpha=alpha)

        # Diagonal needle/laser shards in gold & violet
        for i in range(6):
            ang = math.radians(-46 + i * 18.5)
            dist = 250 + (i % 2) * 65
            x = ox + math.cos(ang) * dist * sign
            y = oy + math.sin(ang) * dist
            if 250 < x < w - 250 and 160 < y < h - 145:
                continue
            dir_ang = ang if sign > 0 else (math.pi - ang)
            draw_danmaku_needle(
                gd, cd, x, y, dir_ang,
                length=44, width=13,
                rgb=gold if i % 2 == 0 else violet,
                alpha=215,
            )

    # Subtle star/gem sparkles near upper corners
    sparkles = [
        (335, 132, 7.5, cyan),
        (w - 335, 132, 7.5, magenta),
        (292, 540, 8.5, gold),
        (w - 292, 540, 8.5, gold),
        (405, 565, 5.5, cyan),
        (w - 405, 565, 5.5, magenta),
    ]
    for sx, sy, sr, col in sparkles:
        draw_danmaku_orb(gd, cd, sx, sy, sr, col, alpha=210)

    glow = glow.filter(ImageFilter.GaussianBlur(radius=14))
    canvas.alpha_composite(glow)
    canvas.alpha_composite(core)


def draw_pill_badge(
    canvas: Image.Image,
    x0: int,
    y0: int,
    x1: int,
    y1: int,
    text: str,
    border_rgb: tuple[int, int, int],
    text_rgb: tuple[int, int, int],
    font: ImageFont.FreeTypeFont,
) -> None:
    layer = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    r = (y1 - y0) // 2
    d.rounded_rectangle((x0, y0, x1, y1), radius=r, fill=(8, 12, 32, 205), outline=(*border_rgb, 230), width=4)
    draw_tracked_text(d, ((x0 + x1) / 2.0, (y0 + y1) / 2.0), text, font, (*text_rgb, 255), tracking=2.5, anchor="mm")
    canvas.alpha_composite(layer)


def render_cv1k_icon(out_path: Path) -> None:
    W, H = 1280, 704  # 4x PS3 standard 320x176
    PAD = 16
    RAD = 52

    # 1. Card background with rich CAVE midnight-neon palette
    card = make_vertical_gradient(W, H, (7, 11, 30), (17, 11, 46), (26, 8, 44))
    add_radial_glow(card, (W * 0.22, H * 0.46), 440, (255, 28, 138), 165)
    add_radial_glow(card, (W * 0.78, H * 0.46), 440, (0, 208, 255), 165)
    add_radial_glow(card, (W * 0.50, H * 0.42), 380, (125, 58, 255), 115)

    # Subtle dark center vignette strip behind hero title for maximum contrast
    vignette = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    vd = ImageDraw.Draw(vignette)
    vd.ellipse((210, 115, W - 210, H - 115), fill=(4, 6, 20, 125))
    vignette = vignette.filter(ImageFilter.GaussianBlur(radius=48))
    card.alpha_composite(vignette)

    draw_pcb_traces(card)
    draw_danmaku_layer(card)

    # Glossy XMB top highlight sheen
    sheen = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    sd = ImageDraw.Draw(sheen)
    sd.ellipse((-220, -460, W + 220, 215), fill=(255, 255, 255, 26))
    card.alpha_composite(sheen)

    # 2. Top-left and Top-right pill badges
    f_badge = load_font(34, weight=700)
    draw_pill_badge(card, 56, 46, 360, 108, "CAVE SH-3", (0, 224, 255), (190, 248, 255), f_badge)
    draw_pill_badge(card, W - 388, 46, W - 56, 108, "PS3 · 5-SPU", (255, 198, 54), (255, 236, 168), f_badge)

    # 3. Hero Title: "CV1000" with metallic gradient, dark stroke, and dual neon bloom
    f_hero = load_font(224, weight=800, width=96)
    hero_y = 298
    hero_text = "CV1000"

    # Outer magenta/cyan bloom behind letters
    bloom_m = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    draw_tracked_text(ImageDraw.Draw(bloom_m), (W / 2 - 10, hero_y + 4), hero_text, f_hero, (255, 32, 142, 210), tracking=8, anchor="mm")
    bloom_m = bloom_m.filter(ImageFilter.GaussianBlur(radius=24))
    card.alpha_composite(bloom_m)

    bloom_c = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    draw_tracked_text(ImageDraw.Draw(bloom_c), (W / 2 + 10, hero_y - 2), hero_text, f_hero, (0, 228, 255, 195), tracking=8, anchor="mm")
    bloom_c = bloom_c.filter(ImageFilter.GaussianBlur(radius=22))
    card.alpha_composite(bloom_c)

    # Crisp dark drop shadow + outline
    shadow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    sdraw = ImageDraw.Draw(shadow)
    draw_tracked_text(sdraw, (W / 2, hero_y + 12), hero_text, f_hero, (3, 4, 14, 245), tracking=8, anchor="mm")
    shadow = shadow.filter(ImageFilter.GaussianBlur(radius=7))
    card.alpha_composite(shadow)

    # Solid dark contour ring around hero letters for razor-sharp edge
    outline_layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    od = ImageDraw.Draw(outline_layer)
    for ox, oy in ((-5, 0), (5, 0), (0, -5), (0, 5), (-4, -4), (4, -4), (-4, 4), (4, 4)):
        draw_tracked_text(od, (W / 2 + ox, hero_y + oy), hero_text, f_hero, (8, 10, 28, 255), tracking=8, anchor="mm")
    card.alpha_composite(outline_layer)

    # Metallic white -> ice-cyan vertical gradient fill clipped to hero text alpha
    hero_mask = Image.new("L", (W, H), 0)
    md = ImageDraw.Draw(hero_mask)
    hero_bbox = draw_tracked_text(md, (W / 2, hero_y), hero_text, f_hero, 255, tracking=8, anchor="mm")
    hero_grad = make_vertical_gradient(W, H, (255, 255, 255), (242, 250, 255), (128, 232, 255))
    hero_grad.putalpha(hero_mask)
    card.alpha_composite(hero_grad)

    # 4. Subtitle banner: "UNIVERSAL JIT" with flanking neon accent bars
    f_sub = load_font(64, weight=800, width=96)
    sub_y = 468
    sub_glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    draw_tracked_text(ImageDraw.Draw(sub_glow), (W / 2, sub_y), "UNIVERSAL JIT", f_sub, (255, 168, 0, 180), tracking=12, anchor="mm")
    sub_glow = sub_glow.filter(ImageFilter.GaussianBlur(radius=12))
    card.alpha_composite(sub_glow)

    sub_layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    subd = ImageDraw.Draw(sub_layer)
    draw_tracked_text(subd, (W / 2, sub_y + 4), "UNIVERSAL JIT", f_sub, (10, 8, 22, 235), tracking=12, anchor="mm")
    sub_bbox = draw_tracked_text(subd, (W / 2, sub_y), "UNIVERSAL JIT", f_sub, (255, 220, 92, 255), tracking=12, anchor="mm")

    # Flanking glowing rules left/right of UNIVERSAL JIT
    bar_y = int(sub_y)
    left_bar_x1 = int(sub_bbox[0]) - 28
    right_bar_x0 = int(sub_bbox[2]) + 28
    if left_bar_x1 > 120:
        subd.rounded_rectangle((110, bar_y - 4, left_bar_x1, bar_y + 4), radius=4, fill=(255, 42, 146, 235))
    if right_bar_x0 < W - 120:
        subd.rounded_rectangle((right_bar_x0, bar_y - 4, W - 110, bar_y + 4), radius=4, fill=(0, 224, 255, 235))
    card.alpha_composite(sub_layer)

    # 5. Bottom footer strip: "FINALBURN NEO  ·  32 GAMES  ·  CELL SDK"
    f_foot = load_font(36, weight=700, width=95)
    foot_y = 582
    foot_layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    fd = ImageDraw.Draw(foot_layer)
    fd.rounded_rectangle((140, 546, W - 140, 618), radius=20, fill=(6, 10, 28, 175), outline=(92, 130, 210, 120), width=3)
    foot_bbox = draw_tracked_text(
        fd,
        (W / 2, foot_y),
        "FINALBURN NEO  ·  32 GAMES  ·  CELL SDK",
        f_foot,
        (210, 232, 255, 255),
        tracking=3.0,
        anchor="mm",
    )
    card.alpha_composite(foot_layer)

    # Bottom glowing magenta -> cyan accent bar
    accent = Image.new("RGBA", (W, 14), (0, 0, 0, 0))
    apx = accent.load()
    for x in range(W):
        u = x / max(1, W - 1)
        r = int(255 * (1 - u) + 0 * u)
        g = int(42 * (1 - u) + 228 * u)
        b = int(146 * (1 - u) + 255 * u)
        for y in range(14):
            apx[x, y] = (r, g, b, 240)
    card.alpha_composite(accent, (0, H - PAD - 22))

    # 6. Rounded card mask + sleek outer bezel on transparent PS3 XMB canvas
    mask = Image.new("L", (W, H), 0)
    ImageDraw.Draw(mask).rounded_rectangle((PAD, PAD, W - PAD, H - PAD), radius=RAD, fill=255)

    out_hi = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    # Subtle outer drop shadow behind rounded card
    drop = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ImageDraw.Draw(drop).rounded_rectangle((PAD + 2, PAD + 6, W - PAD + 2, H - PAD + 6), radius=RAD, fill=(0, 0, 0, 140))
    drop = drop.filter(ImageFilter.GaussianBlur(radius=10))
    out_hi.alpha_composite(drop)

    clipped = card.copy()
    clipped.putalpha(ImageChops.multiply(card.getchannel("A"), mask))
    out_hi.alpha_composite(clipped)

    # Metallic double bezel border
    bezel = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    bd = ImageDraw.Draw(bezel)
    bd.rounded_rectangle((PAD, PAD, W - PAD, H - PAD), radius=RAD, outline=(120, 178, 255, 210), width=6)
    bd.rounded_rectangle((PAD + 6, PAD + 6, W - PAD - 6, H - PAD - 6), radius=RAD - 6, outline=(255, 62, 165, 110), width=3)
    out_hi.alpha_composite(bezel)

    # Downscale 4x -> exact PS3 XMB 320x176
    final = out_hi.resize((320, 176), Image.Resampling.LANCZOS)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    final.save(out_path, format="PNG", optimize=True)

    print(f"Generated {out_path} ({final.size[0]}x{final.size[1]} {final.mode}, {out_path.stat().st_size:,} bytes)")
    print(f"  hero_bbox (4x): {tuple(round(v, 1) for v in hero_bbox)}")
    print(f"  sub_bbox  (4x): {tuple(round(v, 1) for v in sub_bbox)}")
    print(f"  foot_bbox (4x): {tuple(round(v, 1) for v in foot_bbox)}")


if __name__ == "__main__":
    render_cv1k_icon(DEFAULT_OUT)
