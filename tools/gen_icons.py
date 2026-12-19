#!/usr/bin/env python3
"""Generate crisp white-on-transparent 256px LMGUI icons (4x supersampled)."""
from PIL import Image, ImageDraw
import os

OUT = os.path.join(os.path.dirname(__file__), "..", "app", "src", "main", "assets", "lm")
COL = (246, 246, 248, 255)
CLEAR = (0, 0, 0, 0)
S = 4
W = 256 * S


def canvas():
    return Image.new("RGBA", (W, W), CLEAR)


def p(x, y):
    return (int(x * S), int(y * S))


def line(d, pts, width=14):
    d.line([p(x, y) for x, y in pts], fill=COL, width=int(width * S), joint="curve")


def ell(d, box, width=None, fill=False):
    b = [int(v * S) for v in box]
    if fill:
        d.ellipse(b, fill=COL)
    else:
        d.ellipse(b, outline=COL, width=int((width or 14) * S))


def rect(d, box, width=None, fill=False, radius=0):
    b = [int(v * S) for v in box]
    if fill:
        d.rounded_rectangle(b, radius=radius * S, fill=COL)
    else:
        d.rounded_rectangle(b, radius=radius * S, outline=COL, width=int((width or 14) * S))


def arc(d, box, start, end, width=14):
    d.arc([int(v * S) for v in box], start, end, fill=COL, width=int(width * S))


def poly(d, pts, fill=True, width=14):
    pp = [p(x, y) for x, y in pts]
    if fill:
        d.polygon(pp, fill=COL)
    else:
        d.line(pp + [pp[0]], fill=COL, width=int(width * S), joint="curve")


def save(im, name):
    im.resize((256, 256), Image.LANCZOS).save(os.path.join(OUT, name))


def icon_aim(im, d):
    ell(d, (40, 40, 216, 216), 14)
    ell(d, (96, 96, 160, 160), 12)
    for a in ((128, 22, 128, 56), (128, 200, 128, 234),
              (22, 128, 56, 128), (200, 128, 234, 128)):
        line(d, [a[:2], a[2:]], 14)


def icon_target(im, d):
    ell(d, (32, 32, 224, 224), 14)
    ell(d, (86, 86, 170, 170), 14)
    ell(d, (116, 116, 140, 140), fill=True)
    line(d, [(128, 16), (128, 58)], 14)
    line(d, [(128, 198), (128, 240)], 14)
    line(d, [(16, 128), (58, 128)], 14)
    line(d, [(198, 128), (240, 128)], 14)


def icon_crosshair(im, d):
    line(d, [(128, 28), (128, 94)], 16)
    line(d, [(128, 162), (128, 228)], 16)
    line(d, [(28, 128), (94, 128)], 16)
    line(d, [(162, 128), (228, 128)], 16)
    ell(d, (112, 112, 144, 144), fill=True)
    for i in range(4):
        pass


def icon_eye(im, d):
    line(d, [(24, 128), (64, 86), (128, 68), (192, 86), (232, 128),
             (192, 170), (128, 188), (64, 170), (24, 128)], 14)
    ell(d, (94, 94, 162, 162), 14)
    ell(d, (118, 118, 138, 138), fill=True)


def icon_esp(im, d):
    line(d, [(44, 96), (44, 52), (96, 52)], 16)
    line(d, [(160, 52), (212, 52), (212, 96)], 16)
    line(d, [(44, 160), (44, 204), (96, 204)], 16)
    line(d, [(160, 204), (212, 204), (212, 160)], 16)
    ell(d, (92, 92, 164, 164), 14)
    ell(d, (120, 120, 136, 136), fill=True)


def icon_mem(im, d):
    rect(d, (64, 64, 192, 192), 14, radius=18)
    rect(d, (102, 102, 154, 154), 12, radius=6)
    for x in (88, 128, 168):
        line(d, [(x, 34), (x, 64)], 12)
        line(d, [(x, 192), (x, 222)], 12)
    for y in (88, 128, 168):
        line(d, [(34, y), (64, y)], 12)
        line(d, [(192, y), (222, y)], 12)


def icon_set(im, d):
    import math
    pts = []
    teeth = 8
    for i in range(teeth * 4):
        ang = (i / (teeth * 4)) * math.tau
        r = 98 if i % 4 in (0, 1) else 72
        pts.append((128 + r * math.cos(ang), 128 + r * math.sin(ang)))
    poly(d, pts, fill=True)
    d.ellipse([int(98 * S), int(98 * S), int(158 * S), int(158 * S)], fill=CLEAR)
    ell(d, (76, 76, 180, 180), 12)


def icon_hud(im, d):
    rect(d, (30, 50, 226, 176), 14, radius=14)
    line(d, [(92, 214), (164, 214)], 16)
    line(d, [(128, 176), (128, 214)], 14)
    line(d, [(64, 142), (64, 116)], 12)
    line(d, [(100, 142), (100, 86)], 12)
    line(d, [(136, 142), (136, 102)], 12)
    line(d, [(172, 142), (172, 72)], 12)


def icon_lock(im, d):
    rect(d, (64, 114, 192, 212), 16, radius=20)
    arc(d, (86, 46, 170, 150), 180, 360, 16)
    line(d, [(86, 98), (86, 120)], 16)
    line(d, [(170, 98), (170, 120)], 16)
    ell(d, (118, 146, 138, 166), fill=True)
    line(d, [(128, 160), (128, 186)], 14)


def icon_info(im, d):
    ell(d, (36, 36, 220, 220), 16)
    ell(d, (118, 66, 138, 86), fill=True)
    rect(d, (118, 106, 138, 188), fill=True, radius=10)


def icon_radar(im, d):
    ell(d, (34, 34, 222, 222), 14)
    ell(d, (82, 82, 174, 174), 12)
    ell(d, (118, 118, 138, 138), fill=True)
    line(d, [(128, 128), (198, 56)], 14)
    ell(d, (160, 124, 180, 144), fill=True)
    ell(d, (88, 156, 104, 172), fill=True)


def icon_shield(im, d):
    line(d, [(128, 30), (204, 60), (204, 126), (180, 178), (128, 228),
             (76, 178), (52, 126), (52, 60), (128, 30)], 16)
    line(d, [(90, 130), (118, 160), (170, 98)], 16)


def icon_health(im, d):
    d.ellipse([int(42 * S), int(58 * S), int(134 * S), int(150 * S)], fill=COL)
    d.ellipse([int(122 * S), int(58 * S), int(214 * S), int(150 * S)], fill=COL)
    poly(d, [(46, 118), (210, 118), (128, 222)], fill=True)
    line(d, [(74, 126), (108, 126), (124, 98), (144, 154), (162, 126), (184, 126)], 10)


def icon_speed(im, d):
    poly(d, [(152, 24), (62, 140), (120, 140), (100, 232), (196, 110), (138, 110)], fill=True)


def icon_box(im, d):
    line(d, [(44, 102), (44, 56), (92, 56)], 16)
    line(d, [(164, 56), (212, 56), (212, 102)], 16)
    line(d, [(44, 154), (44, 200), (92, 200)], 16)
    line(d, [(164, 200), (212, 200), (212, 154)], 16)


def icon_line(im, d):
    line(d, [(50, 206), (206, 50)], 16)
    ell(d, (28, 184, 72, 228), fill=True)
    ell(d, (184, 28, 228, 72), fill=True)


def icon_dist(im, d):
    rect(d, (22, 88, 234, 168), 14, radius=12)
    for i, x in enumerate((54, 86, 118, 150, 182, 214)):
        y2 = 122 if i % 2 == 0 else 108
        line(d, [(x, 92), (x, y2 + 0)], 10)
        line(d, [(x, 132), (x, 166)], 10)


def icon_skull(im, d):
    ell(d, (52, 34, 204, 186), fill=True)
    rect(d, (86, 152, 170, 224), fill=True, radius=16)
    d.ellipse([int(88 * S), int(88 * S), int(126 * S), int(126 * S)], fill=CLEAR)
    d.ellipse([int(130 * S), int(88 * S), int(168 * S), int(126 * S)], fill=CLEAR)
    poly(d, [(128, 126), (114, 156), (142, 156)], fill=False, width=10)
    for x in (106, 128, 150):
        line(d, [(x, 184), (x, 214)], 8)


ICONS = {
    "icon_aim.png": icon_aim,
    "icon_esp.png": icon_esp,
    "icon_mem.png": icon_mem,
    "icon_set.png": icon_set,
    "icon_target.png": icon_target,
    "icon_crosshair.png": icon_crosshair,
    "icon_eye.png": icon_eye,
    "icon_hud.png": icon_hud,
    "icon_lock.png": icon_lock,
    "icon_info.png": icon_info,
    "icon_radar.png": icon_radar,
    "icon_shield.png": icon_shield,
    "icon_health.png": icon_health,
    "icon_speed.png": icon_speed,
    "icon_box.png": icon_box,
    "icon_line.png": icon_line,
    "icon_dist.png": icon_dist,
    "icon_skull.png": icon_skull,
}

for name, fn in ICONS.items():
    im = canvas()
    d = ImageDraw.Draw(im)
    fn(im, d)
    save(im, name)
    print("wrote", name)
