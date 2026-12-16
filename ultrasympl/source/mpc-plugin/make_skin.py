#!/usr/bin/env python3
"""ULTRASYMPL skin: chrome knurled caps, brushed dark metal, text buttons, grid matrix (Polyroute style).

Usage (from the SDK root):  python3 -I plugins/ULTRASYMPL/make_skin.py
1. runs tools/gen_ui.py on ui.json to get the base skin (pages, Q-Links, components)
2. replaces the film strips / buttons with the metal artwork rendered here
3. replaces the MATRIX tab by a 6 x 11 grid of small bipolar knobs (one per source/destination cell)
Output: plugins/ULTRASYMPL/skins/  (build.py then copies it verbatim)
"""
import json, os, shutil, subprocess, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
SDK = os.path.abspath(os.path.join(HERE, "..", ".."))
SK = os.path.join(HERE, "skins")
ORANGE = (255, 122, 26)
GREEN = (39, 197, 176)      # Brick palette (value / negative)
NF = 127

# ------------------------------------------------------------------ helpers
def over(dst, rgb, a):
    """dst (H,W,3) float, rgb tuple or array, a (H,W) alpha 0..1 (in place)."""
    a = a[..., None]
    dst[:] = dst * (1 - a) + np.asarray(rgb, dtype=np.float32) * a

def smooth(x, lo, hi):
    t = np.clip((x - lo) / (hi - lo), 0, 1)
    return t * t * (3 - 2 * t)

def ring(r, r0, r1, aa):
    return smooth(r, r0 - aa, r0 + aa) * (1 - smooth(r, r1 - aa, r1 + aa))

def to_img(rgb, alpha):
    out = np.dstack([np.clip(rgb, 0, 255), np.clip(alpha, 0, 1) * 255]).astype(np.uint8)
    return Image.fromarray(out, "RGBA")

# ------------------------------------------------------------------ brushed metal background
def brushed(w, h, seed, base=(40, 42, 46), contrast=1.0):
    rng = np.random.default_rng(seed)
    n = rng.normal(size=(h, w)).astype(np.float32)
    k = 90
    c = np.cumsum(np.pad(n, ((0, 0), (k, k)), mode="wrap"), axis=1)
    n = (c[:, 2 * k:] - c[:, :-2 * k]) / np.sqrt(2 * k)          # smoothed along x -> horizontal brushing
    n2 = rng.normal(size=(h, w)).astype(np.float32)
    c2 = np.cumsum(np.pad(n2, ((0, 0), (12, 12)), mode="wrap"), axis=1)
    n2 = (c2[:, 24:] - c2[:, :-24]) / np.sqrt(24)
    t = 0.65 * n + 0.35 * n2
    y = np.linspace(0, 1, h, dtype=np.float32)[:, None]
    x = np.linspace(0, 1, w, dtype=np.float32)[None, :]
    sheen = 7 * np.cos(2 * np.pi * (x * 0.8 + 0.1)) * 0.5 + 6 * (0.5 - y)       # broad light falloff
    v = t * 5.2 * contrast + sheen
    img = np.stack([base[0] + v, base[1] + v, base[2] + v * 1.05], axis=-1)
    return img

def bg_page():
    img = brushed(1280, 628, 7)
    a = np.ones((628, 1280), np.float32)
    # thin dark screws-line frame at the very edge
    img[:3, :] *= 0.7; img[-3:, :] *= 0.7
    return to_img(img, a)

# ------------------------------------------------------------------ chrome knurled knob
def render_knob(size, t, bipolar):
    S = 4 if size < 100 else 3
    N = size * S
    c = (N - 1) / 2
    yy, xx = np.mgrid[0:N, 0:N].astype(np.float32)
    dx, dy = xx - c, yy - c
    u = size / 90.0                                  # radii are authored for 90 px
    r = np.sqrt(dx * dx + dy * dy) / (S * u)         # in 90px units
    th = np.arctan2(dx, -dy)                         # 0 = up, clockwise positive
    aa = 0.6 / u
    rgb = np.zeros((N, N, 3), np.float32)
    alpha = np.zeros((N, N), np.float32)

    # recessed well + arc track
    well = ring(r, 0, 44.0, aa)
    over(rgb, (18, 19, 21), well); alpha = np.maximum(alpha, well)
    track = ring(r, 37.0, 42.5, aa)
    ang = -135.0 * np.pi / 180
    sweep = 270.0 * np.pi / 180
    rel = (th - ang) % (2 * np.pi)                   # 0..2pi from the start of the sweep
    inside = (rel <= sweep).astype(np.float32)
    over(rgb, (46, 48, 52), track * inside)
    # value arc
    val = ang + t * sweep
    ACC = ORANGE
    if bipolar:
        a0, a1 = sorted((0.0, val))
        if val < -0.01:
            ACC = GREEN
    else:
        a0, a1 = ang, val
    inarc = ((th >= a0) & (th <= a1)).astype(np.float32)
    if (a1 - a0) > 1e-3:
        glow = ring(r, 35.0, 44.0, 2.5) * inarc
        over(rgb, ACC, glow * 0.18)
        over(rgb, ACC, track * inarc)
        over(rgb, tuple(min(255, c + 70) for c in ACC), ring(r, 41.0, 42.5, aa) * inarc * 0.5)
    # centre notch of bipolar
    if bipolar:
        notch = ring(r, 35.5, 44.0, aa) * (np.abs(th) < 0.03)
        over(rgb, (120, 124, 130), notch * 0.9)

    # cap skirt shadow
    over(rgb, (0, 0, 0), ring(r, 30.0, 36.5, 2.4) * 0.55)
    # knurled band (rotates with the knob)
    rot = val
    band = ring(r, 0, 33.2, aa)
    teeth = 0.5 + 0.5 * np.cos(36 * (th - rot))
    lightA = 0.5 + 0.5 * np.cos(2 * (th - 0.6))                       # fixed key light (anisotropic lobes)
    lightB = 0.5 + 0.5 * np.cos(4 * (th + 0.4))
    base = 70 + 120 * (0.55 * lightA + 0.45 * lightB) ** 1.3
    kn = base * (0.62 + 0.38 * teeth)
    kn_rgb = np.stack([kn, kn * 1.01, kn * 1.04], axis=-1)
    over(rgb, kn_rgb, band * (r >= 27.0))
    # face (flat chrome, fine concentric brushing)
    face = ring(r, 0, 27.4, aa)
    fb = 95 + 105 * (0.6 * lightA + 0.4 * lightB) ** 1.15
    fb = fb * (1 - 0.05 * np.sin(r * 5.5)) - 14 * smooth(r, 20, 27)
    face_rgb = np.stack([fb, fb * 1.01, fb * 1.05], axis=-1)
    over(rgb, face_rgb, face)
    # rim highlights
    over(rgb, (235, 238, 244), ring(r, 27.0, 27.9, aa) * 0.55)
    over(rgb, (20, 20, 22), ring(r, 32.7, 33.7, aa) * 0.8)
    over(rgb, (240, 242, 247), ring(r, 32.3, 32.9, aa) * 0.30 * (np.cos(th - 0.8) > 0.2))
    # pointer: orange bar with dark edge
    px = np.sin(val); py = -np.cos(val)
    along = dx / (S * u) * px + dy / (S * u) * py
    across = -dx / (S * u) * py + dy / (S * u) * px
    bar = smooth(0.0 - np.abs(across), -2.4 - aa, -2.4 + aa) * 0 + (1 - smooth(np.abs(across), 1.5 - aa, 1.5 + aa)) * smooth(along, 8.0 - aa, 8.0 + aa) * (1 - smooth(along, 24.0 - aa, 24.0 + aa))
    edge = (1 - smooth(np.abs(across), 2.7 - aa, 2.7 + aa)) * smooth(along, 7.0 - aa, 7.0 + aa) * (1 - smooth(along, 25.0 - aa, 25.0 + aa))
    over(rgb, (25, 20, 18), edge * 0.8)
    over(rgb, ACC, bar)
    alpha = np.maximum(alpha, well)
    im = to_img(rgb, alpha).resize((size, size), Image.LANCZOS)
    return im

def knob_strip(size, bipolar, path):
    strip = Image.new("RGBA", (size, size * NF), (0, 0, 0, 0))
    for i in range(NF):
        strip.paste(render_knob(size, i / (NF - 1), bipolar), (0, i * size))
    strip.save(path)

# ------------------------------------------------------------------ chrome fader (horizontal strip, 248x36)
def render_fader(t, W=248, H=36):
    S = 4
    w, h = W * S, H * S
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    tr_y0, tr_y1 = int(h * 0.5 - 4 * S), int(h * 0.5 + 4 * S)
    x0, x1 = 16 * S, (W - 16) * S
    d.rounded_rectangle([x0 - 6 * S, tr_y0 - S, x1 + 6 * S, tr_y1 + S], radius=5 * S, fill=(14, 15, 17, 255))
    d.rounded_rectangle([x0 - 4 * S, tr_y0 + S, x1 + 4 * S, tr_y1 - S], radius=3 * S, fill=(40, 42, 46, 255))
    tx = x0 + t * (x1 - x0)
    d.rounded_rectangle([x0 - 4 * S, tr_y0 + S, tx, tr_y1 - S], radius=3 * S, fill=ORANGE + (255,))
    # chrome thumb
    tw, th_ = 12 * S, 30 * S
    th_img = Image.new("RGBA", (tw, th_), (0, 0, 0, 0))
    a = np.zeros((th_, tw, 3), np.float32)
    xs = np.linspace(0, 1, tw, dtype=np.float32)[None, :]
    ys = np.linspace(0, 1, th_, dtype=np.float32)[:, None]
    L = 85 + 120 * (0.5 + 0.5 * np.cos(2 * np.pi * (xs * 1.0 - 0.15))) ** 1.2
    L = L * (1 - 0.18 * np.abs(ys - 0.5) * 2)
    grooves = 0.9 + 0.1 * np.cos(2 * np.pi * xs * 3)
    L = L * grooves
    a[:] = np.stack([L * np.ones_like(ys), L * np.ones_like(ys) * 1.01, L * np.ones_like(ys) * 1.04], axis=-1)
    m = Image.new("L", (tw, th_), 0)
    ImageDraw.Draw(m).rounded_rectangle([0, 0, tw - 1, th_ - 1], radius=3 * S, fill=255)
    th_img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
    th_img.putalpha(m)
    d2 = ImageDraw.Draw(th_img)
    d2.rounded_rectangle([0, 0, tw - 1, th_ - 1], radius=3 * S, outline=(18, 18, 20, 255), width=S)
    d2.line([tw // 2, 4 * S, tw // 2, th_ - 4 * S], fill=ORANGE + (255,), width=2 * S)
    img.alpha_composite(th_img, (int(tx - tw / 2), (h - th_) // 2))
    return img.resize((W, H), Image.LANCZOS)

def fader_strip(path):
    strip = Image.new("RGBA", (248, 36 * NF), (0, 0, 0, 0))
    for i in range(NF):
        strip.paste(render_fader(i / (NF - 1)), (0, i * 36))
    strip.save(path)

# ------------------------------------------------------------------ text buttons (segments)
def button(w, h, on):
    S = 4
    W, H = w * S, h * S
    ys = np.linspace(0, 1, H, dtype=np.float32)[:, None]
    xs = np.linspace(0, 1, W, dtype=np.float32)[None, :]
    if on:
        top, bot = np.array([86, 48, 20], np.float32), np.array([52, 29, 13], np.float32)
    else:
        top, bot = np.array([62, 65, 70], np.float32), np.array([36, 38, 41], np.float32)
    g = top[None, None, :] * (1 - ys[..., None]) + bot[None, None, :] * ys[..., None]
    g = g * np.ones((1, W, 1), np.float32)
    # faint brushing
    rng = np.random.default_rng(3 if on else 4)
    n = rng.normal(size=(H, 1)).astype(np.float32) * 2.2
    g = g + n[..., None]
    m = Image.new("L", (W, H), 0)
    ImageDraw.Draw(m).rounded_rectangle([0, 0, W - 1, H - 1], radius=7 * S, fill=255)
    im = Image.fromarray(np.clip(g, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
    im.putalpha(m)
    d = ImageDraw.Draw(im)
    if on:
        d.rounded_rectangle([S, S, W - S - 1, H - S - 1], radius=7 * S, outline=ORANGE + (255,), width=2 * S)
        d.rounded_rectangle([3 * S, 3 * S, W - 3 * S - 1, H - 3 * S - 1], radius=5 * S, outline=(255, 150, 70, 90), width=S)
    else:
        d.rounded_rectangle([0, 0, W - 1, H - 1], radius=7 * S, outline=(14, 14, 16, 255), width=2 * S)
        d.line([8 * S, 2 * S, W - 8 * S, 2 * S], fill=(120, 124, 130, 255), width=S)         # top bevel light
    return im.resize((w, h), Image.LANCZOS)

# ------------------------------------------------------------------ matrix backdrop with Polyroute-like grid
GX0, GY0 = 100, 44            # first cell origin (inside the tab)
CW, CH = 83, 88               # cell pitch
SRC_ID = ["LFO1", "LFO2", "Env2", "Vel", "Whl", "Key"]
DST_ID = ["O1Wav", "O2Wav", "O1Pit", "O2Pit", "Mut1", "Mut2", "Cut", "Res", "F2Cut", "Amp", "Drive"]
SRC_LAB = ["LFO 1", "LFO 2", "ENV 2", "VELOCITY", "MOD WHEEL", "KEY"]
DST_LAB = ["O1 WAVE", "O2 WAVE", "O1 PITCH", "O2 PITCH", "MUT 1", "MUT 2", "CUTOFF", "RESO", "F2 CUT", "AMP", "DRIVE"]

def matrix_bg():
    img = brushed(1280, 628, 11, base=(36, 38, 42))
    a = np.ones((628, 1280), np.float32)
    im = to_img(img, a)
    d = ImageDraw.Draw(im)
    try:
        fb = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 13)
        ft = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 15)
    except Exception:
        fb = ft = ImageFont.load_default()
    # panel
    px0, py0 = GX0 - 94, 4
    px1, py1 = GX0 + CW * 11 + 8, GY0 + CH * 6 + 6
    d.rounded_rectangle([px0, py0, px1, py1], radius=10, fill=(22, 23, 26, 255), outline=(14, 14, 16, 255), width=2)
    # column header plates
    for j, lab in enumerate(DST_LAB):
        x = GX0 + j * CW
        d.rounded_rectangle([x + 2, 9, x + CW - 3, GY0 - 6], radius=5, fill=(52, 54, 59, 255), outline=(14, 14, 16, 255))
        d.line([x + 8, 11, x + CW - 9, 11], fill=(130, 134, 140, 255))
        tw = d.textlength(lab, font=fb)
        d.text((x + (CW - tw) / 2, 17), lab, font=fb, fill=(225, 228, 233, 255))
        d.polygon([(x + CW // 2 - 4, GY0 - 12), (x + CW // 2 + 4, GY0 - 12), (x + CW // 2, GY0 - 7)], fill=ORANGE + (255,))
    # row header plates
    for i, lab in enumerate(SRC_LAB):
        y = GY0 + i * CH
        d.rounded_rectangle([px0 + 8, y + 6, GX0 - 6, y + CH - 6], radius=5, fill=(52, 54, 59, 255), outline=(14, 14, 16, 255))
        d.line([px0 + 14, y + 8, GX0 - 12, y + 8], fill=(130, 134, 140, 255))
        parts = [lab] if lab != "MOD WHEEL" else ["MOD", "WHEEL"]
        for k, part in enumerate(parts):
            tw = d.textlength(part, font=fb)
            yy = y + CH / 2 - 9 - (len(parts) - 1) * 9 + k * 18
            d.text((px0 + 8 + (GX0 - 6 - px0 - 8 - tw) / 2, yy), part, font=fb, fill=(225, 228, 233, 255))
    # cells
    for i in range(6):
        for j in range(11):
            x, y = GX0 + j * CW, GY0 + i * CH
            d.rounded_rectangle([x + 3, y + 3, x + CW - 4, y + CH - 4], radius=8, fill=(30, 31, 35, 255), outline=(12, 12, 14, 255), width=2)
            d.line([x + 10, y + 4, x + CW - 11, y + 4], fill=(70, 73, 79, 255))
    tt = "SOURCES  →  DESTINATIONS"
    d.text((px0 + 10, py1 + 8), "MATRICE DE MODULATION  ·  toucher une case = régler, double-tap = édition fine", font=ft, fill=(150, 154, 161, 255))
    return im


# ------------------------------------------------------------------ vertical fader with graduation, text buttons, panels
def render_vfader(t, H, W=64):
    S = 4
    w, h = W * S, H * S
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    m = 18 * S                                   # thumb travel margin
    x_c = w // 2
    d.rounded_rectangle([x_c - 5 * S, m - 6 * S, x_c + 5 * S, h - m + 6 * S], radius=4 * S, fill=(12, 13, 15, 255))
    d.rounded_rectangle([x_c - 3 * S, m - 4 * S, x_c + 3 * S, h - m + 4 * S], radius=3 * S, fill=(40, 42, 46, 255))
    ty = (h - m) - t * (h - 2 * m)
    d.rounded_rectangle([x_c - 3 * S, ty, x_c + 3 * S, h - m + 4 * S], radius=3 * S, fill=ORANGE + (255,))
    # graduation, both sides, 0..10
    for i in range(11):
        y = int((h - m) - i * (h - 2 * m) / 10)
        ln = 11 * S if i % 5 == 0 else 6 * S
        col = (190, 194, 200, 255) if i % 5 == 0 else (120, 124, 130, 255)
        d.line([4 * S, y, 4 * S + ln, y], fill=col, width=S)
        d.line([w - 4 * S - ln, y, w - 4 * S, y], fill=col, width=S)
    # chrome thumb
    tw, th_ = 46 * S, 24 * S
    ys_ = np.linspace(0, 1, th_, dtype=np.float32)[:, None]
    xs_ = np.linspace(0, 1, tw, dtype=np.float32)[None, :]
    L = 75 + 150 * (0.5 + 0.5 * np.cos(2 * np.pi * (ys_ * 1.0 - 0.1))) ** 1.3
    L = L * (0.92 + 0.08 * np.cos(2 * np.pi * xs_ * 14)) * (1 - 0.12 * np.abs(xs_ - 0.5) * 2)
    arr = np.stack([L * np.ones_like(xs_), L * np.ones_like(xs_) * 1.01, L * np.ones_like(xs_) * 1.04], axis=-1)
    mk = Image.new("L", (tw, th_), 0)
    ImageDraw.Draw(mk).rounded_rectangle([0, 0, tw - 1, th_ - 1], radius=3 * S, fill=255)
    thumb = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
    thumb.putalpha(mk)
    d2 = ImageDraw.Draw(thumb)
    d2.rounded_rectangle([0, 0, tw - 1, th_ - 1], radius=3 * S, outline=(16, 16, 18, 255), width=S)
    d2.line([5 * S, th_ // 2, tw - 5 * S, th_ // 2], fill=ORANGE + (255,), width=2 * S)
    img.alpha_composite(thumb, (x_c - tw // 2, int(ty - th_ / 2)))
    return img.resize((W, H), Image.LANCZOS)

def vfader_strip(path, H, n=NF):
    strip = Image.new("RGBA", (64, H * n), (0, 0, 0, 0))
    for i in range(n):
        strip.paste(render_vfader(i / (n - 1), H), (0, i * H))
    strip.save(path)

FONT_L = "/usr/share/fonts/truetype/google-fonts/Poppins-Light.ttf"
FONT_R = "/usr/share/fonts/truetype/google-fonts/Poppins-Regular.ttf"
FONT_B = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

def text_button(w, h, label, on, glyph=None):
    S = 4
    W, H = w * S, h * S
    ys = np.linspace(0, 1, H, dtype=np.float32)[:, None]
    if on:
        top, bot = np.array([84, 47, 20], np.float32), np.array([50, 28, 12], np.float32)
    else:
        top, bot = np.array([58, 61, 66], np.float32), np.array([34, 36, 39], np.float32)
    g = (top[None, None, :] * (1 - ys[..., None]) + bot[None, None, :] * ys[..., None]) * np.ones((1, W, 1), np.float32)
    g = g + np.random.default_rng(5).normal(size=(H, 1)).astype(np.float32)[..., None] * 1.6
    mk = Image.new("L", (W, H), 0)
    ImageDraw.Draw(mk).rounded_rectangle([0, 0, W - 1, H - 1], radius=3 * S, fill=255)
    im = Image.fromarray(np.clip(g, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
    im.putalpha(mk)
    d = ImageDraw.Draw(im)
    if on:
        d.rounded_rectangle([S // 2, S // 2, W - S // 2 - 1, H - S // 2 - 1], radius=3 * S, outline=ORANGE + (255,), width=2 * S)
    else:
        d.rounded_rectangle([0, 0, W - 1, H - 1], radius=3 * S, outline=(12, 12, 14, 255), width=2 * S)
        d.line([5 * S, 2 * S, W - 5 * S, 2 * S], fill=(112, 116, 122, 255), width=S)
    fg = (255, 245, 232, 255) if on else (200, 204, 210, 255)
    if glyph:
        gw, gh = int(w * 0.5) * S, int(h * 0.5) * S
        x0, y0 = (W - gw) // 2, (H - gh) // 2
        pts = []
        N = 120
        for i in range(N + 1):
            u = i / N
            if glyph == "Sine": v = np.sin(2 * np.pi * u)
            elif glyph == "Tri": v = 1 - 4 * abs(((u - .25) % 1) - .5)
            elif glyph == "Saw": v = 1 - 2 * ((u * 2) % 1)
            elif glyph == "Square": v = 1 if (u * 2) % 1 < .5 else -1
            else: v = [.6, -.4, .9, -.8, .2, -.2, .7, -.6][min(7, int(u * 8))]
            pts.append((x0 + u * gw, y0 + gh / 2 - v * gh / 2))
        if glyph in ("Saw", "Square"):   # vertical edges instead of diagonal joins
            pass
        d.line(pts, fill=fg, width=int(1.8 * S), joint="curve")
    else:
        f = ImageFont.truetype(FONT_R if on else FONT_L, int(h * 0.46) * S)
        tw = d.textlength(label, font=f)
        d.text(((W - tw) / 2, H / 2), label, font=f, fill=fg, anchor="lm")
    return im.resize((w, h), Image.LANCZOS)

def page_bg(panels, texts=(), seed=7, base=(40, 42, 46)):
    img = brushed(1280, 628, seed, base=base)
    im = to_img(img, np.ones((628, 1280), np.float32))
    d = ImageDraw.Draw(im)
    ft = ImageFont.truetype(FONT_B, 15)
    fc = ImageFont.truetype(FONT_R, 13)
    for (x0, y0, x1, y1, title) in panels:
        d.rectangle([x0 + 2, y0 + 2, x1 - 2, y1 - 2], fill=(33, 35, 39, 120))
        d.rectangle([x0, y0, x1, y1], outline=(8, 8, 10, 255), width=2)            # thin black square frame
        d.line([x0 + 3, y0 + 3, x1 - 3, y0 + 3], fill=(86, 89, 95, 255))
        d.text((x0 + 14, y0 + 9), title, font=ft, fill=(176, 180, 187, 255))
    for (x, y, t) in texts:
        d.text((x, y), t, font=fc, fill=(140, 144, 151, 255))
    return im

# ------------------------------------------------------------------ TUI.json builders
def lab(name, kind, height, colour, just, text=None, style="Regular", rect="0 0 10 10"):
    data = {"version": 1, "textStyle": {"version": 1, "font": {"version": 1, "name": "Titillium Web", "style": style, "height": float(height)},
            "colour": colour, "justification": just, "case": "Original"}, "type": kind, "handleName": "Data"}
    if text is not None:
        data["text"] = text
    return {"version": 2, "componentData": {"version": 1, "name": name, "type": "Label", "data": data},
            "handle remapping": {"version": 1, "map": []},
            "bounds": {"version": 1, "acceptsHWFocus": "No", "showWhenDataModelInvalid": "Show", "whenVisible": "Always", "boundsType": "Absolute", "bounds": rect}}

def widget(name, typ, data, rect, when="Always", hw="No", inv="Show"):
    return {"version": 2, "componentData": {"version": 1, "name": name, "type": typ, "data": data},
            "handle remapping": {"version": 1, "map": []},
            "bounds": {"version": 1, "acceptsHWFocus": hw, "showWhenDataModelInvalid": inv, "whenVisible": when, "boundsType": "Absolute", "bounds": rect}}

def focus(w, h):
    return widget("focus", "Focus", {"version": 1, "backgroundColour": "19ffffff", "outlineColour": "ffff7a1a", "backgroundInset": 4.0, "outlineThickness": 1.0}, f"0 0 {w} {h}", when="WhenFocussed")

def cdef(actions, comps):
    return {"version": 2, "actions": actions,
            "backgroundData": {"version": 1, "focussed": {"version": 1, "colour": "00000000", "image": ""}, "unfocussed": {"version": 1, "colour": "00000000", "image": ""}},
            "ignoreMousePresses": False, "disableCoarseDataWheel": False, "componentsData": comps}

def strip(film, n=NF):
    return {"version": 2, "knobType": "FilmStrip", "filmStrip": film, "numFrames": n, "invert": False, "handleName": "Data"}

CNAME, CVAL = "ffb3b6bb", "fff4f1ea"
C = "horizontallyCentred verticallyCentred"

# ------------------------------------------------------------------ main
def main():
    if os.path.isdir(SK):
        shutil.rmtree(SK)
    subprocess.check_call([sys.executable, os.path.join(SDK, "tools", "gen_ui.py"),
                           "--params", os.path.join(HERE, "build", "params.json"),
                           "--ui", os.path.join(HERE, "ui.json"), "--out", SK,
                           "--kit-cache", os.path.join(HERE, "build")])
    out = lambda n: os.path.join(SK, n)
    # ---- artwork
    knob_strip(90, False, out("knob_uni.png")); knob_strip(90, True, out("knob_bi.png")); knob_strip(56, True, out("knob_small_bi.png"))
    knob_strip(150, False, out("knob_big.png"))
    vfader_strip(out("fader_v190.png"), 190); vfader_strip(out("fader_v260.png"), 260); vfader_strip(out("fader_v430.png"), 430, 96)
    matrix_bg().save(out("bg_matrix.png"))

    pj = json.load(open(os.path.join(HERE, "build", "params.json")))
    plist = pj["params"]
    idx = {p["name"]: i for i, p in enumerate(plist)}
    choices = {p["name"]: p["choices"] for p in plist}
    tui_path = out("TUI.json")
    j = json.load(open(tui_path))
    pd = j["pageData"]
    defs = pd["componentDefinitions"]["localComponentDefinitions"]
    cd = {c["key"]: c["value"] for c in defs}
    A_UNI, A_BI, A_MENU = cd["knobUni"]["actions"], cd["knobBi"]["actions"], cd["knobUniMenu"]["actions"]
    A_RADIO = cd["radio3"]["actions"]
    newdefs = {}

    # matrix cell (small chrome bipolar knob + value)
    cell = json.loads(json.dumps(cd["knobBi"]))
    for e in cell["componentsData"]:
        nm = e["componentData"]["name"]
        if nm == "focus": e["bounds"]["bounds"] = f"0 0 {CW} {CH}"
        elif nm == "knob":
            e["componentData"]["data"]["filmStrip"] = "knob_small_bi.png"; e["bounds"]["bounds"] = f"{(CW - 56) // 2} 3 56 56"
        elif nm == "value":
            ts = e["componentData"]["data"]["textStyle"]; ts["font"]["height"] = 22.0; ts["colour"] = CVAL; ts["justification"] = C
            e["bounds"]["bounds"] = f"0 {CH - 27} {CW} 24"
    cell["componentsData"] = [e for e in cell["componentsData"] if e["componentData"]["name"] != "name"]
    newdefs["mxCell"] = cell

    def knob_def(key, W, H, film, ks, actions, nh, vh):
        ky = nh + 4
        newdefs[key] = cdef(actions, [focus(W, H),
            lab("name", "Name", nh - 4, CNAME, C, rect=f"0 0 {W} {nh}"),
            widget("knob", "Knob", strip(film), f"{(W - ks) // 2} {ky} {ks} {ks}"),
            lab("value", "Value", vh - 6, CVAL, C, rect=f"0 {ky + ks + 2} {W} {vh}")])
        return key
    K = {}
    K["uni"] = knob_def("k_uni", 150, 150, "knob_uni.png", 90, A_UNI, 26, 28)
    K["bi"] = knob_def("k_bi", 150, 150, "knob_bi.png", 90, A_BI, 26, 28)
    K["menu"] = knob_def("k_menu", 150, 150, "knob_uni.png", 90, A_MENU, 26, 28)
    K["big"] = knob_def("k_big", 240, 250, "knob_big.png", 150, A_UNI, 30, 36)
    K["bigmenu"] = knob_def("k_bigmenu", 240, 250, "knob_big.png", 150, A_MENU, 30, 36)

    def fader_def(label, hs):
        key = f"fv_{hs}_{label}"
        if key in newdefs: return key
        W, H = 130, hs + 64
        newdefs[key] = cdef(A_UNI, [focus(W, H),
            lab("name", "Text", 22, CNAME, C, text=label, rect=f"0 0 {W} 28"),
            widget("knob", "Knob", strip(f"fader_v{hs}.png", 96 if hs == 430 else NF), f"{(W - 64) // 2} 30 64 {hs}"),
            lab("value", "Value", 22, CVAL, C, rect=f"0 {hs + 32} {W} 30")])
        return key

    BW, BH, BG = 120, 34, 6
    def radio_def(tag, labels, w, h, horizontal=False, cols=1, glyphs=False):
        key = f"r_{tag}"
        n = len(labels)
        comps = []
        rows = (n + cols - 1) // cols
        W = cols * w + (cols - 1) * BG; H = rows * h + (rows - 1) * BG
        for i, t in enumerate(labels):
            c, r = i % cols, i // cols
            for on in (True, False):
                text_button(w, h, t, on, t if glyphs else None).save(out(f"btn_{tag}_{i}_{'on' if on else 'off'}.png"))
            comps.append(widget(f"b{i}", "Button", {"version": 2, "onImage": f"btn_{tag}_{i}_on.png", "offImage": f"btn_{tag}_{i}_off.png",
                         "buttonId": i, "numButtonsInGroup": n, "handleName": "Data", "gestureBehaviour": "Instant"},
                         f"{c * (w + BG)} {r * (h + BG)} {w} {h}"))
        newdefs[key] = cdef(A_RADIO, comps)
        return key, W, H

    mut = ["Off", "FM", "Sync", "PWM", "WavStack"]
    R_MUT, MW, MH = radio_def("mut", mut, 120, 34)
    R_F1, F1W, F1H = radio_def("f1", choices["F1 Type"], 120, 34)
    R_F2, F2W, F2H = radio_def("f2", choices["F2 Type"], 120, 34)
    R_RT, RTW, RTH = radio_def("rt", choices["Routing"], 130, 34)
    R_O3, O3W, O3H = radio_def("o3", choices["O3 Wave"], 130, 34, cols=2)
    R_LS, LSW, LSH = radio_def("ls", choices["LFO1 Shape"], 140, 44, glyphs=True)

    # ---- page layouts: instances (key, param, x, y, w, h)
    pages = {}
    panels = {}
    texts = {}
    qrows = {}
    def inst(pg, key, param, x, y, w, h):
        pages.setdefault(pg, []).append((key, param, x, y, w, h))

    # OSC
    panels["OSC"] = []; texts["OSC"] = []; qrows["OSC"] = []
    for o in (1, 2):
        y0 = 4 + (o - 1) * 312
        panels["OSC"].append((6, y0, 1274, y0 + 306, f"OSC {o}"))
        texts["OSC"].append((530, y0 + 38, "MUTANT"))
        P = f"O{o} "
        inst("OSC", K["uni"], P + "Wave", 24, y0 + 78, 150, 150)
        inst("OSC", K["bi"], P + "Semi", 184, y0 + 78, 150, 150)
        inst("OSC", K["bi"], P + "Fine", 344, y0 + 78, 150, 150)
        inst("OSC", R_MUT, P + "Mutant", 530, y0 + 62, MW, MH)
        inst("OSC", K["uni"], P + "Mut Amt", 690, y0 + 78, 150, 150)
        inst("OSC", K["uni"], P + "Mut Ratio", 850, y0 + 78, 150, 150)
        inst("OSC", fader_def("LEVEL", 190), P + "Level", 1070, y0 + 24, 130, 254)
        qrows["OSC"] += [[P + "Wave", P + "Semi", P + "Fine", P + "Level"], [P + "Mutant", P + "Mut Amt", P + "Mut Ratio"]]
    # OSC 3
    panels["OSC 3"] = [(6, 4, 1274, 470, "OSC 3  ·  NOISE  ·  RING")]
    texts["OSC 3"] = [(30, 122, "WAVEFORM")]
    inst("OSC 3", R_O3, "O3 Wave", 30, 148, O3W, O3H)
    inst("OSC 3", K["bi"], "O3 Semi", 360, 150, 150, 150)
    inst("OSC 3", K["uni"], "Noise", 540, 150, 150, 150)
    inst("OSC 3", K["uni"], "Ring 1x2", 720, 150, 150, 150)
    inst("OSC 3", fader_def("LEVEL", 260), "O3 Level", 1010, 60, 130, 324)
    qrows["OSC 3"] = [["O3 Wave", "O3 Semi", "O3 Level"], ["Noise", "Ring 1x2"]]
    # FILTER
    panels["FILTER"] = [(6, 4, 1274, 312, "FILTER 1"), (6, 316, 1274, 624, "FILTER 2")]
    texts["FILTER"] = [(820, 402, "ROUTING")]
    inst("FILTER", R_F1, "F1 Type", 24, 72, F1W, F1H)
    inst("FILTER", K["big"], "F1 Cutoff", 170, 40, 240, 250)
    for k, (kk, nm) in enumerate([("uni", "F1 Reso"), ("uni", "F1 Drive"), ("bi", "F1 Env"), ("uni", "F1 Key")]):
        inst("FILTER", K[kk], nm, 440 + k * 170, 74, 150, 150)
    inst("FILTER", R_F2, "F2 Type", 24, 404, F2W, F2H)
    inst("FILTER", K["big"], "F2 Cutoff", 170, 352, 240, 250)
    for k, nm in enumerate(["F2 Reso", "Balance"]):
        inst("FILTER", K["uni"], nm, 440 + k * 170, 386, 150, 150)
    inst("FILTER", R_RT, "Routing", 820, 428, RTW, RTH)
    qrows["FILTER"] = [["F1 Type", "F1 Cutoff", "F1 Reso", "F1 Drive"], ["F1 Env", "F1 Key"], ["F2 Type", "F2 Cutoff", "F2 Reso", "Routing"], ["Balance"]]
    # ENV
    panels["ENV"] = [(6, 4, 636, 624, "AMP ENV"), (644, 4, 1274, 624, "FILTER ENV")]
    texts["ENV"] = []
    for blk, (px, pre) in enumerate([(6, "Amp "), (644, "Mod ")]):
        for k, (lbl, st) in enumerate([("ATTACK", "A"), ("DECAY", "D"), ("SUSTAIN", "S"), ("RELEASE", "R")]):
            inst("ENV", fader_def(lbl, 430), pre + st, px + 24 + k * 150, 54, 130, 494)
    qrows["ENV"] = [["Amp A", "Amp D", "Amp S", "Amp R"], ["Mod A", "Mod D", "Mod S", "Mod R"]]
    # LFO
    panels["LFO"] = [(6, 120, 636, 520, "LFO 1"), (644, 120, 1274, 520, "LFO 2")]
    texts["LFO"] = []
    for n, px in ((1, 6), (2, 644)):
        inst("LFO", R_LS, f"LFO{n} Shape", px + 90, 183, LSW, LSH)
        inst("LFO", K["big"], f"LFO{n} Rate", px + 300, 180, 240, 250)
    qrows["LFO"] = [["LFO1 Shape", "LFO1 Rate", "LFO2 Shape", "LFO2 Rate"]]
    # FX
    panels["FX"] = [(6, 110, 486, 440, "DELAY"), (494, 110, 814, 440, "REVERB"), (822, 110, 1274, 440, "MASTER")]
    texts["FX"] = []
    for k, nm in enumerate(["Dly Time", "Dly FB", "Dly Mix"]):
        inst("FX", K["uni"], nm, 18 + k * 156, 190, 150, 150)
    for k, nm in enumerate(["Rev Size", "Rev Mix"]):
        inst("FX", K["uni"], nm, 506 + k * 156, 190, 150, 150)
    inst("FX", K["big"], "Volume", 838, 160, 240, 250)
    inst("FX", K["uni"], "Bend", 1100, 190, 150, 150)
    qrows["FX"] = [["Dly Time", "Dly FB", "Dly Mix"], ["Rev Size", "Rev Mix", "Bend", "Volume"]]
    # MATRIX handled below
    # ---- backgrounds
    for name, fn in (("OSC", "bg_osc.png"), ("OSC 3", "bg_osc3.png"), ("FILTER", "bg_filter.png"), ("ENV", "bg_env.png"), ("LFO", "bg_lfo.png"), ("FX", "bg_fx.png")):
        page_bg(panels[name], texts[name]).save(out(fn))
    bgfile = {"OSC": "bg_osc.png", "OSC 3": "bg_osc3.png", "FILTER": "bg_filter.png", "ENV": "bg_env.png", "LFO": "bg_lfo.png", "FX": "bg_fx.png", "MATRIX": "bg_matrix.png"}

    # ---- register new component definitions, recolour
    for k, v in newdefs.items():
        defs.append({"key": k, "value": v})
    txt = json.dumps(j).replace("ff7c8493", CNAME).replace("ffe4e8ef", CVAL)
    j = json.loads(txt)
    pd = j["pageData"]

    def entry(key, param, x, y, w, h):
        return {"version": 2,
                "componentData": {"version": 1, "name": param, "type": key, "data": {"version": 1, "handleName": "Data"}},
                "handle remapping": {"version": 1, "map": [{"key": "Data", "value": f"Parameter {idx[param]}"}]},
                "bounds": {"version": 1, "acceptsHWFocus": "Yes", "showWhenDataModelInvalid": "Hide", "whenVisible": "Always",
                           "boundsType": "Absolute", "bounds": f"{x} {y} {w} {h}"}}

    qmap = {}
    for tabi, tab in enumerate(pd["tabs"]):
        nm = tab["tabName"]
        bd = tab["componentDefinition"]["backgroundData"]
        bd["focussed"]["image"] = bgfile[nm]; bd["unfocussed"]["image"] = bgfile[nm]
        tab["qlinkBoundsData"] = []
        if nm == "MATRIX":
            comps = []
            for a in range(6):
                for b in range(11):
                    comps.append(entry("mxCell", f"{SRC_ID[a]}>{DST_ID[b]}", GX0 + b * CW, GY0 + a * CH, CW, CH))
            tab["componentDefinition"]["componentsData"] = comps
            continue
        tab["componentDefinition"]["componentsData"] = [entry(*t) for t in pages[nm]]
        rows = qrows[nm]
        q = {f"Q-Link {n}": -1 for n in range(1, 17)}
        for g, row in enumerate(rows[:4]):
            for c, p in enumerate(row[:4]):
                q[f"Q-Link {13 - 4 * g + c}"] = idx[p]
        qmap[tabi + 1] = q
    json.dump(j, open(tui_path, "w"), indent=1)

    ql = json.load(open(out("Q-Links.json")))
    for ent in ql["Screen Mode Q-Links"]["map"]:
        if ent["Tab"] in qmap:
            ent["Q-Links"] = qmap[ent["Tab"]]
    json.dump(ql, open(out("Q-Links.json"), "w"), indent=4)
    print("skin written to", SK)

if __name__ == "__main__":
    main()
