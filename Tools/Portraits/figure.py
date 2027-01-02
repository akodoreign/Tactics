"""A whole person for the board, made from the same class as their portrait: the head and the clothes of the bust, with a body, sleeves, hands and a weapon.

    python figure.py MODULE CLASS WEAPON OUT_FOLDER [--mounted]      then figure_blender.py thins it out and writes the .fig
"""
import importlib
import sys
from pathlib import Path

sys.argv.append("--draft")                                  # small painted sheets are plenty on the board
import cv2
import numpy as np

from bust import Body
from head_model import grid_faces, spline

SHEET = 1024                                                # the picture: skin and hair above, one swatch for each plain colour below
GROUND = 27.                                                # where the soles are, in the units of the head
SADDLE = 25.                                                # how much higher a rider sits
STEEL, WOOD, DARK_IRON, BRASS, PAPER = (196, 202, 212), (118, 82, 52), (78, 82, 94), (226, 176, 74), (248, 242, 226)


WEAPON = 1.35                                               # and so do weapons, which tell a player who can do what
HORSE = 1.27
ROBES = "parasol", "silent", "fan", "lantern", "slips", "brush", "censer", "none"       # whoever holds these wears a long robe, everyone else trousers
HANDS = {                                                   # where the hands are: right (-z), left (+z)
    "bow": ((3.5, 84, -7.5), (17, 84, 8.5)), "spear": ((12, 79, -12.5), (7, 72, 11.5)), "harpoon": ((12, 79, -12.5), (7, 72, 11.5)), "hook": ((12, 79, -12.5), (7, 72, 11.5)),
    "halberd": ((12, 76, -12.5), (8, 72, 11.5)), "club": ((12, 74, -12.5), (6, 72, 12)), "maul": ((12, 74, -12.5), (6, 72, 12.5)), "sword": ((13, 74, -12.5), (6, 73, 12)),
    "ladle": ((12.5, 77, -12.5), (9, 75, 10.5)), "herbs": ((12, 78, -12.5), (12, 72, 9.5)), "pack": ((12, 77, -12.5), (9, 73, 9.5)), "parasol": ((13, 78, -12.5), (8, 73, 9.5)), "silent": ((12, 76, -12), (9, 74, 9)), "fan": ((13, 82, -11.5), (9, 74, 9.5)), "notes": ((12.5, 75, -12), (13.5, 80, 6.5)), "long": ((14, 75, -2.2), (12.5, 71, 2.0)), "chime": ((13, 75, -12.5), (9, 78, 10)), "knives": ((12, 77, -13), (12, 77, 13)), "fists": ((13, 82, -9), (15, 78, 9)), "shield": ((8, 73, -11.5), (13, 70, 5)),
    "lantern": ((11, 75, -11.5), (9, 73, 8)), "slips": ((13, 80, -11), (8, 74, 10)), "brush": ((11, 75, -11.5), (8, 74, 8)), "censer": ((13, 77, -11), (7, 73, 10)),
    "stick": ((12, 78, -12.5), (6, 72, 12)), "spade": ((12, 76, -12.5), (6, 72, 12)), "tower": ((11, 79, -13), (11, 72, 9)), "drum": ((15.5, 78, -7), (15.5, 81, 7)), "lance": ((11, 74, -12), (11, 72, 6)), "none": ((6, 68, -11), (6, 68, 11))}
# What a point belongs to, told by where in its patch of colour it looks (see M_Figure), and how each kind of thing is used in a blow.
BODY, TOOL, RIGHT_ARM, LEFT_ARM, LEFT_TOOL = 16, 4, 9, 23, 28
CHOP, THRUST, SHOT, RAISE, PUNCH, CHOP_BOTH = range(1, 7)
BLOWS = {"spear": THRUST, "harpoon": THRUST, "hook": THRUST, "lance": THRUST, "pack": THRUST, "herbs": THRUST, "bow": SHOT, "lantern": RAISE, "slips": RAISE, "brush": RAISE, "censer": RAISE, "silent": RAISE, "tower": THRUST, "drum": RAISE,
         "fists": PUNCH, "shield": PUNCH, "none": PUNCH, "long": CHOP_BOTH, "knives": CHOP_BOTH}           # everything else chops
HEAD = 1.16                                                 # from above, faces need to be a little larger than life


def grown(q):
    """The head and all that is worn on it, a little larger."""
    k = np.clip((q[:, 1] - 99.5) / 3, 0, 1)
    k = (1 + (HEAD - 1) * k * k * (3 - 2 * k))[:, None]
    return (q - (0, 100., 0)) * k + (0, 100., 0)


def rings(body, rows, color, away=(0, 60, 0), columns=49, folds=0., count=11):
    """Cloth round an upright axis. rows: height, half the width, half the depth, how far forward."""
    rows = np.array(rows, float)
    y = np.linspace(rows[0, 0], rows[-1, 0], 30)
    order = np.argsort(rows[:, 0])
    wide, deep, ahead = (np.interp(y, rows[order, 0], rows[order, i])[:, None] for i in (1, 2, 3))
    t = np.linspace(0, 2 * np.pi, columns)
    wave = 1 + folds * np.linspace(0, 1, 30)[:, None] * np.cos(t * count)
    body.sheet(np.stack(np.broadcast_arrays(ahead + deep * np.cos(t) * wave, y[:, None], wide * np.sin(t) * wave), -1), color, away)


def limb(body, way, radii, color, sides=14):
    """A rounded tube of changing thickness, closed at both ends."""
    way = spline(np.array(way, float), 18)
    r = np.interp(np.linspace(0, 1, 18), np.linspace(0, 1, len(radii)), radii)
    ahead = np.gradient(way, axis=0)
    ahead /= np.linalg.norm(ahead, axis=1, keepdims=True)
    a = np.cross(ahead, (.99, .05, .1))
    a /= np.linalg.norm(a, axis=1, keepdims=True)
    b = np.cross(a, ahead)
    t = np.linspace(0, 2 * np.pi, sides + 1)[None, :, None]
    p = way[:, None] + r[:, None, None] * (np.cos(t) * a[:, None] + np.sin(t) * b[:, None])
    body.add(p, grid_faces(18, sides + 1, True), color)
    for end, s in ((0, -1), (-1, 1)):
        fan = np.array([(i, i + 1, sides + 1) for i in range(sides)])
        body.add(np.vstack((p[end], way[end] + ahead[end] * s * r[end] * .25)), fan if s > 0 else fan[:, ::-1], color)


def ball(body, at, radii, color):
    t, h = np.linspace(0, 2 * np.pi, 15), np.linspace(0, np.pi, 9)[:, None]
    p = np.stack(np.broadcast_arrays(at[0] + radii[0] * np.sin(h) * np.cos(t), at[1] + radii[1] * np.cos(h), at[2] + radii[2] * np.sin(h) * np.sin(t)), -1)
    body.sheet(p, color, at)


def blade(body, at, way, flat, long, wide, color, thick=.35):
    """A flat tapering blade from a place along a direction."""
    at, way, flat = np.array(at, float), np.array(way, float), np.array(flat, float)
    way /= np.linalg.norm(way)
    flat -= way * (flat @ way)
    flat /= np.linalg.norm(flat)
    out = np.cross(way, flat)
    rows = []
    for k in np.linspace(0, 1, 9):
        w = wide * (1 - .15 * k) * np.sqrt(max(.0004, 1 - max(0., (k - .78) / .22) ** 2))
        c = at + way * long * k + flat * wide * .5 * k * k
        rows.append([c - flat * w, c + out * thick, c + flat * w, c - out * thick, c - flat * w])
    body.sheet(np.array(rows), color, at + way * long / 2)


def arm(body, h, free, kind):
    """What is held: h is the right hand, at -z, and the left is at free."""

    def pole(low, high, lean=(0, 1, 0), thick=.62, color=WOOD):
        lean = np.array(lean, float) / np.linalg.norm(lean)
        body.rod([h + lean * low, h + lean * high], thick, color, 9)
        return h + lean * high, lean
    if kind == "sword":
        body.rod([h + (-1.2, -2.6, 0), h + (1.0, 2.2, 0)], .7, (60, 42, 50), 9)
        body.rod([h + (.95, 2.1, 0), h + (1.25, 2.75, 0)], 1.5, BRASS, 12)
        blade(body, h + (1.2, 2.7, 0), (.42, .9, 0), (.9, -.42, 0), 27, 1.5, STEEL)
    elif kind == "ladle":                                   # the abbot's good ladle, as long as he is
        end, way = pole(-40, 24, (.10, 1, -.08), .8, (120, 76, 48))
        k, t = np.linspace(0, np.pi / 2 - .02, 9)[:, None], np.linspace(0, 2 * np.pi, 31)
        at = end + way * 4.6
        for size, color, away in ((1., (196, 142, 70), 0.), (.88, (120, 82, 46), 60.)):
            body.sheet(np.stack(np.broadcast_arrays(at[0] + 3.0 - size * 5.4 * np.sin(k), at[1] + size * 5.4 * np.cos(k) * np.cos(t), at[2] + size * 5.4 * np.cos(k) * np.sin(t))[::1], -1), color, at + ((3, 0, 0) if size == 1 else (-60, 0, 0)))
        body.rod(np.stack((at[0] + 3.0 + 0 * t, at[1] + 5.2 * np.cos(t), at[2] + 5.2 * np.sin(t)), 1), .5, BRASS, 8)
    elif kind == "herbs":                                   # a barge pole, and a basket of green things on the other arm
        end, _ = pole(-44, 40, (.04, 1, -.03), .62, (176, 156, 96))
        for k in (-20, 2, 24):
            body.rod([h + (.04 * k, k, -.03 * k), h + (.04 * k, k + .9, -.03 * k)], .8, (140, 120, 70), 9)
        t, k = np.linspace(0, 2 * np.pi, 31), np.linspace(0, 1, 7)[:, None]
        at = free + (1.5, -7.5, 1.)
        r = 4.2 + 1.9 * k ** .7
        body.sheet(np.stack(np.broadcast_arrays(at[0] + r * np.cos(t), at[1] + 5.4 * k, at[2] + r * np.sin(t)), -1), (190, 148, 92), at + (0, 3, 0))
        body.rod(np.stack((at[0] + 6.1 * np.cos(t), at[1] + 5.4 + 0 * t, at[2] + 6.1 * np.sin(t)), 1), .5, (150, 110, 66), 8)
        u = np.linspace(0, np.pi, 15)
        body.rod(np.stack((at[0] + 0 * u, at[1] + 5.4 + 6.0 * np.sin(u), at[2] + 6.0 * np.cos(u)), 1), .45, (150, 110, 66), 8)
        dice = np.random.default_rng(6)
        for i in range(26):
            a, far = dice.uniform(0, 2 * np.pi), 4.8 * np.sqrt(dice.uniform())
            low = at + (far * np.cos(a), 3.6, far * np.sin(a))
            out = np.array((np.cos(a), 0, np.sin(a)))
            blade(body, low, out * far * .12 + (0, 1, 0), np.cross(out, (0, 1, 0)), dice.uniform(3.6, 6.2), .75, ((96, 142, 74), (124, 164, 84), (74, 120, 78), (206, 190, 226))[i % 7 % 4], .18)
    elif kind == "pack":                                    # a tall staff, and a shop on his back
        end, _ = pole(-44, 27, (.03, 1, 0), .8)
        body.rod([end, end + (0, 1.6, 0)], 1.2, BRASS, 10)
        for lo, hi, deep, wide, color in ((72, 88, 7.5, 7.6, (132, 92, 58)), (88, 96.5, 6.2, 6.6, (176, 138, 84))):
            corners = [(-6.0 - deep * (1 - c), s * wide) for c, s in ((1, -1), (0, -1), (0, 1), (1, 1))]
            ring = np.array([(x, y, z) for y in (lo, hi) for x, z in (*corners, corners[0])]).reshape(2, 5, 3)
            body.sheet(ring, color, (-6.0 - deep / 2, (lo + hi) / 2, 0))
            body.sheet(np.array([[(x, hi, z) for x, z in corners[:2]], [(x, hi, z) for x, z in (corners[3], corners[2])]]), tuple(int(v * 1.1) for v in color), (-9, lo, 0))
        for z in (-4, 4):
            body.sheet(np.stack((np.full((2, 2), -14.0), np.array(((72, 72), (88, 88))), np.array(((z - .7, z + .7),) * 2)), -1), (70, 46, 38), (0, 80, z))
        body.rod([(-10, 98.6, -9.5), (-10, 98.6, 9.5)], 2.5, (74, 110, 112), 14)        # a rolled blanket
        for z in (-5.5, 5.5):
            body.rod([(-10, 98.6, z - .5), (-10, 98.6, z + .5)], 2.7, (214, 178, 92), 14)
        body.rod([(-9.5, 84, -8.2), (-9.5, 80, -9.4)], 1.9, (150, 58, 48), 12)          # a kettle, or possibly a helmet
    elif kind == "parasol":                                 # red paper on many ribs, held out to the side
        end, way = pole(-13, 21, (.05, 1, -.34), .5, (70, 46, 40))
        out = np.cross(way, (1, 0, 0)); out /= np.linalg.norm(out); up = np.cross(out, way)
        k, t = np.linspace(.02, 1, 8)[:, None], np.linspace(0, 2 * np.pi, 49)
        r = 12.2 * k * (1 - .035 * (np.arange(49) % 4 == 2))
        for off, color, away in ((0., (188, 46, 48), -30.), (-.15, (150, 40, 44), 40.)):
            q = [end[i] + way[i] * (off - 4.6 * k ** 1.5) + r * (np.cos(t) * out[i] + np.sin(t) * up[i]) for i in range(3)]
            body.sheet(np.stack(np.broadcast_arrays(*q), -1), color, end + way * away)
        for lo, hi in ((.50, .60), (.94, 1.0)):
            k2 = np.linspace(lo, hi, 3)[:, None]
            q = [end[i] + way[i] * (.18 - 4.6 * k2 ** 1.5) + 12.25 * k2 * (1 - .035 * (np.arange(49) % 4 == 2)) * (np.cos(t) * out[i] + np.sin(t) * up[i]) for i in range(3)]
            body.sheet(np.stack(np.broadcast_arrays(*q), -1), (244, 228, 196), end - way * 30)
        body.rod([end, end + way * 1.8], .6, BRASS, 8)
    elif kind == "silent":                                  # a staff with a crook, and a bell in it that has no tongue
        end, _ = pole(-44, 30)
        k = np.linspace(0, np.pi, 12)
        body.rod([end + (4.6 * (1 - np.cos(u)) / 1.0, 6.0 * np.sin(u), 0) for u in k], .6, WOOD, 8)
        top = end + (9.2, -.4, 0)
        body.rod([top + (0, .6, 0), top + (0, -1.8, 0)], .18, (176, 58, 46), 6)
        k, t = np.linspace(0, 1, 14)[:, None], np.linspace(0, 2 * np.pi, 31)
        r = 2.0 + 1.1 * k + 1.0 * k ** 7
        for inner in (1., .86):
            body.sheet(np.stack(np.broadcast_arrays(top[0] + r * inner * np.cos(t), top[1] - 1.6 - 7.0 * k, top[2] + r * inner * np.sin(t)), -1), (112, 150, 132) if inner == 1 else (52, 66, 62), top - (0, 5 if inner == 1 else 1e3, 0))
        body.sheet(np.stack(np.broadcast_arrays(top[0] + 2.0 * k * np.cos(t), top[1] - 1.5 + 0 * t, top[2] + 2.0 * k * np.sin(t)), -1), (112, 150, 132), top - (0, 20, 0))
    elif kind == "fan":                                     # an iron fan, open, red with a white disc
        a, r = np.radians(np.linspace(-62, 62, 25)), np.linspace(0, 1, 7)[:, None]
        fold = .28 * (np.arange(25) % 2) * r
        leaf = lambda near, far, off: np.stack(np.broadcast_arrays(h[0] + 1.0 + (near + (far - near) * r) * np.cos(a) * .35 + fold + off, h[1] + (near + (far - near) * r) * np.cos(a), h[2] + (near + (far - near) * r) * np.sin(a)), -1)
        body.sheet(leaf(4.5, 13.5, 0), (176, 52, 52), h - (6, 0, 0))
        body.sheet(leaf(4.5, 13.5, -.12), (150, 44, 46), h + (20, 6, 0))
        body.sheet(leaf(12.9, 13.9, .05), (214, 178, 92), h - (6, 0, 0))
        for k in a[::4]:
            body.rod([h + (.6, -.8, 0), h + (1.1 + 13.2 * np.cos(k) * .35, 13.2 * np.cos(k), 13.2 * np.sin(k))], .22, DARK_IRON, 6)
    elif kind == "notes":                                   # an iron truncheon with a hook for blades, and a notebook
        body.rod([h + (-1.4, -4.0, 0), h + (1.3, 3.6, 0)], .9, (128, 44, 40), 10)
        body.rod([h + (1.3, 3.6, 0), h + (7.2, 20.5, 0)], .75, DARK_IRON, 9)
        body.rod([h + (1.9, 5.3, 0), h + (4.2, 5.2, 0), h + (5.4, 8.4, 0)], .5, DARK_IRON, 8)
        z, y = np.meshgrid(np.linspace(-3.6, 3.6, 5), np.linspace(-4.6, 4.6, 5))
        for depth, size, color in ((.5, 1.06, (52, 84, 66)), (0., 1., PAPER)):
            at = free + (1.6, 3.2, 0)
            p = np.stack((at[0] + depth - y * .42, at[1] + y * .80 * size - depth * .6, at[2] + z * size), -1)
            body.sheet(p, color, p.mean((0, 1)) + (4 if depth == 0 else -4, 0, 0))
    elif kind == "long":                                    # held in both hands before them
        body.rod([h + (-3.2, -7.5, 3.2), h + (1.0, 2.4, -1.1)], .8, (46, 40, 58), 9)
        body.rod([h + (.9, 2.2, -1.0), h + (1.2, 2.9, -1.3)], 1.9, DARK_IRON, 14)
        blade(body, h + (1.2, 2.9, -1.3), (.38, .90, -.38), (.9, -.42, 0), 31, 1.6, STEEL)
    elif kind in ("club", "maul"):
        big = kind == "maul"
        end, way = pole(-22, 20, (.12, 1, 0), .85)
        body.rod([end - way * 5, end + way * 8], 3.4 if big else 2.6, DARK_IRON, 14)
        for k in (-3.5, 1.5, 6.5):
            body.rod([end + way * k, end + way * (k + .8)], 3.8 if big else 3.0, BRASS, 14)
    elif kind in ("spear", "harpoon", "halberd", "hook"):
        end, way = pole(-44, 36, (.06, 1, -.02))
        blade(body, end, way, (1, 0, 0), *((16, 2.9, STEEL, .5) if kind == "halberd" else (11, 1.7, STEEL, .6)))
        if kind in ("harpoon", "hook"):
            body.rod([end + way * 2, end + way * 5 + (3.2, 0, 0), end + (3.6, -1.5, 0)], .5, STEEL, 8)
        body.rod([end - way * 1.5, end - way * .2], 1.1, (176, 58, 46), 10)
    elif kind == "lance":
        way = np.array((.86, .5, 0))
        body.rod([h - way * 24, h + way * 46], .75, WOOD, 9)
        blade(body, h + way * 46, way, (0, 1, 0), 11, 1.3, STEEL, .6)
    elif kind == "bow":
        grip = free - (0, 5, 0)
        body.rod([grip + (-9.5 * u * u, 25 * u + 5, 0) for u in np.linspace(-1, 1, 21)], .85, (150, 58, 44), 10)
        for end in (30, -20):                               # the string, drawn back to the other hand
            body.rod([grip + (-9.5, end, 0), h], .2, PAPER, 5)
        body.rod([h, grip + (2.5, 5, 0)], .28, WOOD, 6)
        blade(body, grip + (2.5, 5, 0), (1, .02, -.02), (0, 1, 0), 3.2, .8, STEEL)
        for i in range(4):                                  # arrows at the back
            a = np.array((-6.4 - .5 * (i % 2), 76., -2.5 - 1.5 * i))
            body.rod([a, a + (-3.0, 27 + i % 2, -2.0)], .32, WOOD, 6)
            body.rod([a + (-2.5, 20.5 + i % 2, -1.7), a + (-2.9, 26.5 + i % 2, -2.0)], 1.1, PAPER, 6)
    elif kind == "lantern":
        end, _ = pole(-44, 30)
        body.rod([end, end + (4, 2, 0), end + (7, 0, 0)], .45, WOOD, 7)
        ball(body, end + np.array((7, -5.5, 0)), (3.6, 4.4, 3.6), (255, 214, 130))
        for k in (-1.3, -9.7):
            body.rod([end + (7, k, 0), end + (7, k - .7, 0)], 2.0, (70, 48, 40), 12)
    elif kind == "slips":
        end, _ = pole(-20, 26)
        for i in range(5):
            at = end + (1.2, -3.2 * i - 1, 1.6 * (-1) ** i)
            p = np.array([at + (0, 1.5 * u, 1.1 * w) for u in (-1, 1) for w in (-1, 1)])
            body.add(p, np.array(((0, 1, 3), (0, 3, 2), (3, 1, 0), (2, 3, 0))), PAPER)
    elif kind == "knives":
        for side in (1, -1):
            at = h * (1, 1, side)
            body.rod([at + (-.8, -1.8, 0), at + (.8, 1.8, 0)], .6, (58, 40, 66), 8)
            blade(body, at + (.9, 2.0, 0), (.6, .8, 0), (.8, -.6, 0), 22, 1.3, STEEL)
    elif kind == "shield":
        z, y = np.meshgrid(np.linspace(-9.5, 9.5, 9), np.linspace(40, 86, 9))
        body.sheet(np.stack((15.5 - .024 * z ** 2, y, z - 3), -1), (112, 78, 50), (0, 60, -3))
        for k in (48, 63, 78):
            body.sheet(np.stack((16.1 - .024 * z ** 2, k + (y - 63) * .07, z - 3), -1), DARK_IRON, (0, 60, -3))
    elif kind == "spade":                                   # a long handle and a worn blade, carried blade up
        end, way = pole(-34, 18, (.08, 1, 0), .8)
        z, y = np.meshgrid(np.linspace(-1, 1, 9), np.linspace(0, 1, 12))
        wide = 3.6 * np.minimum(1, 1.9 * np.sqrt(np.maximum(0, 1.02 - y)))
        for off, color in ((0., (150, 156, 166)), (-.5, (112, 118, 128))):
            body.sheet(np.stack((end[0] + .9 + off - .7 * z ** 2 + .8 * y, end[1] - .6 + 11.5 * y, end[2] + z * wide), -1), color, end + ((-30, 4, 0) if off == 0 else (30, 4, 0)))
        body.rod([end, end + way * 3.4], 1.15, (92, 96, 106), 10)
    elif kind == "stick":
        pole(-38, 22, (.08, 1, 0), .8)
    elif kind == "tower":                                   # a door of a shield, and a short spear beside it
        end, way = pole(-30, 22)
        limb(body, [end, end + way * 3, end + way * 9], (.9, 1.9, .1), STEEL)
        z, y = np.meshgrid(np.linspace(-8.5, 8.5, 9), np.linspace(36, 92, 11))
        body.sheet(np.stack((15.2 - .030 * z ** 2, y, z + 8), -1), (58, 56, 70), (0, 62, 8))
        for k in (40, 64, 88):
            body.sheet(np.stack((15.9 - .030 * z ** 2, k + (y - 64) * .07, z + 8), -1), DARK_IRON, (0, 62, 8))
        a, r = np.meshgrid(np.linspace(0, 2 * np.pi, 25), np.linspace(.01, 1, 5))
        body.sheet(np.stack((16.3 - .030 * (5 * r * np.cos(a)) ** 2, 76 + 5 * r * np.sin(a), 8 + 5 * r * np.cos(a)), -1), (184, 44, 44), (0, 76, 8))
    elif kind == "drum":                                    # slung before the belly, with a stick in each hand
        a, k = np.meshgrid(np.linspace(0, 2 * np.pi, 33), np.linspace(-1, 1, 9))
        swell = 8.6 - 1.5 * k ** 2
        body.sheet(np.stack((12.5 + swell * np.cos(a), 68 + 6.4 * k, swell * np.sin(a)), -1), (150, 44, 38), (12.5, 68, 0))
        r = np.linspace(.01, 7.1, 6)[:, None]
        body.sheet(np.stack(np.broadcast_arrays(12.5 + r * np.cos(a[0]), 74.5 + 0 * r, r * np.sin(a[0])), -1), (240, 226, 196), (12.5, 60, 0))
        for high in (62.0, 74.2):
            t = np.linspace(0, 2 * np.pi, 33)
            body.rod(np.stack((12.5 + 7.3 * np.cos(t), high + 0 * t, 7.3 * np.sin(t)), 1), .6, BRASS, 8)
        for side in (1, -1):
            at = h if side == 1 else np.array(free, float)
            body.rod([at + (-1.5, 2.0, 0), at + (5, 5.5, -side * 2.2), at + (9, 7.5, -side * 3.4)], .6, (226, 196, 140), 8)
            ball(body, at + np.array((9.2, 7.6, -side * 3.5)), (1.2, 1.2, 1.2), (196, 60, 48))
    elif kind == "chime":
        end, _ = pole(-3, 3, (.5, .9, 0), .7, (92, 74, 120))
        way = np.array((.5, .9, 0))
        blade(body, end, way, (.9, -.5, 0), 24, 1.5, (206, 210, 224))
        for i in range(4):
            at = end + way * (5 + 4 * i)
            body.rod([at + (1.4, 0, 0), at + (1.7, -2.4, 0)], .45, BRASS, 7)
    elif kind == "censer":
        for i in range(3):
            body.rod([h, h + (5.5 + .4 * i, -9, 1.2 * (i - 1))], .18, BRASS, 5)
            ball(body, h + np.array((6.4 + 1.4 * i, -6.6 + 3.4 * i, .9 * (-1) ** i)), (1.5 + .5 * i,) * 3, (150, 142, 152))
        ball(body, h + np.array((5.6, -11, 0)), (2.6, 2.4, 2.6), (168, 124, 56))
    elif kind == "brush":
        end, way = pole(-16, 22, (.1, 1, 0), .6, (52, 44, 52))
        body.rod([end, end + way * 2], 1.3, BRASS, 10)
        limb(body, [end + way * 2, end + way * 5, end + way * 10], (1.5, 1.7, .1), (26, 24, 32))


def horse(body, coat, mane, cloth):
    """Stands under a rider who has been lifted."""
    limb(body, [(-17, 62, 0), (-9, 63, 0), (4, 62, 0), (15, 64, 0)], (6.5, 9.8, 9.4, 7.5), coat, 18)
    limb(body, [(13, 66, 0), (20, 76, 0), (25, 86, 0)], (6.6, 4.9, 3.9), coat, 16)
    limb(body, [(23, 88, 0), (29, 85, 0), (36, 79, 0)], (4.4, 3.5, 2.5), coat, 14)
    for z in (-1.7, 1.7):
        limb(body, [(23, 90, z), (22.6, 92.5, z * 1.2), (22.4, 95, z * 1.1)], (1.2, 1.1, .2), coat, 7)
        ball(body, (29.6, 87, z * 1.75), (.9, 1.0, .6), (26, 20, 20))
        body.rod([(33, 82, z * 1.5), (22, 84, z * 3), (10, 84, z * 1.8)], .28, (66, 42, 34), 6)
    for x, back in ((-15, -1), (13, 1)):
        for z in (-4.5, 4.5):
            limb(body, [(x - back * 2, 64, z * .7), (x, 56, z), (x + back * 1.2, 45, z), (x - back * .4, 34, z), (x, GROUND + 2, z)], (2.5, 4.6, 2.5, 1.7, 2.0), coat, 10)
            body.rod([(x, GROUND + 3, z), (x, GROUND, z)], 2.2, (46, 36, 34), 10)
    for i in range(9):
        at = np.array((12 + 11 * i / 8, 72 + 20 * i / 8, 0))
        limb(body, [at, at + (-2.4, .8, 1.5 * (-1) ** i), at + (-4.2, -4, 2.6 * (-1) ** i)], (1.6, 1.5, .2), mane, 7)
    limb(body, [(-22, 64, 0), (-29, 60, 0), (-30, 44, 0), (-27, 36, 0)], (1.5, 2.8, 2.4, .3), mane, 9)
    t, x = np.radians(np.linspace(-118, 118, 21)), np.linspace(-11, 9, 9)[:, None]
    body.sheet(np.stack(np.broadcast_arrays(x, 62 + 11.0 * np.cos(t), 11.2 * np.sin(t)), -1), cloth, (0, 60, 0))


def groups(person, kind, mounted, coat):
    """Every plainly coloured part as (points, triangles, colours), with their left at +z as Head.build gives the head."""
    turn = np.array((1, 1, -1))                             # the bust's clothes are made with their right at +z
    lift = np.array((0, SADDLE if mounted else 0., 0))
    out = []

    def take(body, flip, move=lift, change=lambda q: q, part=BODY):
        if body.p:
            q, f, c = (np.concatenate(v) for v in (body.p, body.f, body.c))
            q = change(q)
            out.append((q * (turn if flip else 1) + move, f[:, ::-1] if flip else f, c, part(q) if callable(part) else np.full(len(q), part)))

    dress = Body()
    person.dress(dress)
    robe = np.array(getattr(person, "ROBE", None) or dress.c[0][0], float)
    lower = np.array(getattr(person, "LEGS", None) or robe * .62, float)
    sash = np.array(getattr(person, "TRIM", None) or robe * .45, float)

    def slim(q):                                            # the bust's broad sides were arms. Here the arms are their own
        q = grown(person.lifted(q))
        return q * np.stack((np.ones(len(q)), np.ones(len(q)), np.interp(q[:, 1], (74, 84, 93, 97), (.60, .62, .82, 1.))), 1)
    take(dress, True, change=slim)
    if hasattr(dress, "chest"):
        q, f = dress.chest
        out.append((slim(q) * turn + lift, f[:, ::-1], np.broadcast_to(np.array(person.SKIN, float), q.shape), np.full(len(q), BODY)))

    own, shoe = Body(), (52, 42, 42)
    rings(own, ((84.2, 7.0, 5.9, .4), (77.5, 7.2, 5.9, .3)), sash)
    right, left = (np.array(v, float) for v in HANDS[kind])
    if mounted:
        rings(own, ((82, 6.6, 5.2, .3), (78, 6.9, 5.4, .2), (70, 9.6, 8.2, -.4), (62, 12.5, 11.5, -1.5)), lower, folds=.05)
        for s in (1, -1):
            limb(own, [(1, 73, s * 7), (7, 62, s * 14), (4, 47, s * 14.5)], (4.8, 4.4, 3.4), lower)
            ball(own, (6, 44, s * 14.5), (4.2, 2.0, 2.2), shoe)
    elif kind in ROBES:
        rings(own, ((82, 6.6, 5.2, .3), (76, 7.0, 5.6, .2), (58, 9.0, 7.6, .2), (GROUND + 5, 12.5, 11.0, .4)), lower, folds=.07)
        rings(own, ((GROUND + 7.5, 11.6, 10.2, .4), (GROUND + 3.2, 11.0, 9.6, .4)), (236, 228, 212))      # the hem of the robe beneath
        for s, x in ((1, 5.5), (-1, 2.5)):
            ball(own, (x, GROUND + 1.8, s * 4.8), (5.2, 2.0, 2.5), shoe)
    else:                                                   # trousers, wide as the country wears them, and a stance: the left foot first
        rings(own, ((82, 6.6, 5.2, .3), (74, 7.6, 6.2, .2), (66, 8.8, 7.0, .2)), lower, folds=.03)
        for s, x in ((1, 7.5), (-1, -5.5)):
            knee = (x * .75 + 2.2, 54, s * 6.4)
            limb(own, [(.2, 73, s * 3.2), (x * .35 + .8, 64, s * 4.6), knee, (x, 42, s * 7.6), (x, GROUND + 8, s * 8.0)], (4.6, 5.8, 6.3, 6.9, 6.6), lower, 16)
            limb(own, [(x, GROUND + 9, s * 8.0), (x + .2, GROUND + 5, s * 8.0), (x + .3, GROUND + 2, s * 8.0)], (2.7, 2.5, 2.3), (222, 212, 192))   # wound cloth at the shins
            ball(own, (x + 1.8, GROUND + 1.9, s * 8.3), (5.0, 2.1, 2.6), shoe)
        for s in (1, -1):                                   # the coat's two skirts over them
            a, k = np.radians(np.linspace(18, 162, 15)), np.linspace(0, 1, 8)[:, None]
            own.sheet(np.stack(np.broadcast_arrays((6.4 + 2.6 * k) * np.cos(a) + .3, 78 - 17 * k, s * (7.6 + 3.2 * k) * np.sin(a)), -1), robe * .86, (0, 70, 0))

    tools = Body()
    arm(tools, right, left, kind)

    def larger(q):
        if kind in ("knives", "fists", "none", "shield", "drum"):
            return q
        if kind == "tower":                                 # only the spear grows
            return np.where(q[:, 2:] > -2, q, right + (q - right) * WEAPON)
        if kind == "pack":                                  # the staff grows, the pack does not
            return np.where(q[:, :1] < -4, q, right + (q - right) * WEAPON * (1, .78, 1))
        k = np.where((q[:, :1] < 0) & (kind == "bow"), 1., WEAPON)                       # the quiver stays where it is slung
        at = left if kind == "bow" else right
        q = at + (q - at) * k
        if kind == "bow":                                   # but the string still ends at the hand
            near = np.linalg.norm((q - at) / k - (right - at), axis=1) < .6
            q[near] = right
        q[:, 1] = np.maximum(q[:, 1], GROUND + .3)
        return q
    wide = max(row[1] for row in person.SHOULDERS)
    take(own, False)
    for s, hand in ((-1, right), (1, left)):
        own = Body()
        joint = np.array((-.2, 94.2, s * wide * .58))
        shoulder = np.array((-.3, 92.9, s * wide * .80))
        elbow = (shoulder + hand) / 2 + (-3.2, -3.0, s * 3.2)
        limb(own, [joint, shoulder, elbow, hand + (elbow - hand) * .18], (1.6, 3.6, 4.0, 5.4), robe * .94)
        limb(own, [hand + (elbow - hand) * .26, hand + (elbow - hand) * .19, hand + (elbow - hand) * .12], (4.6, 4.6, 4.5), (244, 238, 226))
        limb(own, [hand + (elbow - hand) * .30, hand], (1.5, 1.4), person.SKIN)
        ball(own, hand, (2.1, 2.3, 2.1), person.SKIN)
        take(own, False, part=RIGHT_ARM if s < 0 else LEFT_ARM)

    def held(q):
        """What is slung on the back stays there. The rest goes with the hand on its side."""
        if kind == "drum":                                  # the drum hangs on the belt, the sticks go with the hands
            return np.where(q[:, 1] < 75.6, BODY, np.where(q[:, 2] > 0, LEFT_TOOL, TOOL))
        side = np.where(q[:, 2] > (-2 if kind == "tower" else 2.5), LEFT_TOOL, TOOL) if kind in ("tower", "bow", "shield", "notes", "herbs", "knives") else np.full(len(q), TOOL)
        return np.where((q[:, 0] < -4) & (kind in ("bow", "pack")), BODY, side)
    take(tools, False, change=larger, part=held)
    if mounted:
        ride = Body()
        horse(ride, *coat)
        take(ride, False, 0, lambda q: (q - (2, GROUND, 0)) * (HORSE, HORSE, HORSE) + (2, GROUND, 0))
    return out, lift, (left if kind == "bow" else right) + lift


def write(person, kind, folder, mounted=False, coat=((150, 104, 66), (66, 44, 34), (150, 52, 46))):
    folder.mkdir(parents=True, exist_ok=True)
    half = SHEET // 2
    sheet = np.zeros((SHEET, SHEET, 3), np.uint8)
    sheet[:half, :half] = cv2.resize(person.paint_skin(), (half, half), interpolation=cv2.INTER_AREA)
    sheet[:half, half:] = cv2.resize(person.paint_hair(), (half, half), interpolation=cv2.INTER_AREA)
    swatches = {}

    def swatch(color):
        if color not in swatches:
            i = len(swatches)
            x, y = (i % 32) * 32, half + (i // 32) * 32
            sheet[y:y + 32, x:x + 32] = color
            swatches[color] = (x + 16) / SHEET, (y + 16) / SHEET
        return swatches[color]

    plain, lift, hand = groups(person, kind, mounted, coat)
    parts = {}
    for name, part, across in zip(("skin", "hair"), person.build(), (0, .5)):
        q, uv, _, f, _ = part.join()
        if name == "hair" and hasattr(person, "hat"):       # pressed down under a straw hat
            q[:, 1] = np.minimum(q[:, 1], person.hat(np.hypot(q[:, 0] + .2, q[:, 2])))
        parts[name] = grown(q) + lift, np.clip(uv, 0, 1) * .5 + (across, 0), f
    points, places, faces, n = [], [], [], 0
    for q, f, c, part in plain:
        colors, back = np.unique(np.clip(np.round(c), 0, 255).astype(int), axis=0, return_inverse=True)
        points.append(q)
        places.append(np.array([swatch(tuple(v)) for v in colors])[back.ravel()] + np.stack(((part - 16) / SHEET, 0 * part), 1))
        faces.append(f + n)
        n += len(q)
    parts["body"] = np.concatenate(points), np.concatenate(places), np.concatenate(faces)
    for name, (q, uv, f) in parts.items():
        if not (np.isfinite(q).all() and np.isfinite(uv).all()):
            sys.exit(f"the {name} has points that are nowhere")
        np.savez(folder / f"{name}.npz", p=q - (0, GROUND, 0), uv=uv, f=f)
    np.save(folder / "hold.npy", np.array((BLOWS.get(kind, CHOP), hand[0], hand[2], hand[1] - GROUND), np.float32))
    cv2.imwrite(str(folder / "sheet.png"), sheet[..., ::-1])


if __name__ == "__main__":
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    who = getattr(importlib.import_module(sys.argv[1]), sys.argv[2])()
    write(who, sys.argv[3], Path(sys.argv[4]), "--mounted" in sys.argv)
