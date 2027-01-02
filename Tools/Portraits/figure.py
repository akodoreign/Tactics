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
SADDLE = 13.                                                # how much higher a rider sits
STEEL, WOOD, DARK_IRON, BRASS, PAPER = (196, 202, 212), (118, 82, 52), (78, 82, 94), (226, 176, 74), (248, 242, 226)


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


def arm(body, h, kind):
    """What is held in the right hand, at h (-z is their right here). Returns where the left hand goes."""
    free = np.array((5.5, 74., 11.))

    def pole(low, high, lean=(0, 1, 0), thick=.62, color=WOOD):
        lean = np.array(lean, float) / np.linalg.norm(lean)
        body.rod([h + lean * low, h + lean * high], thick, color, 9)
        return h + lean * high, lean
    if kind == "sword":
        body.rod([h + (-1.2, -2.6, 0), h + (1.0, 2.2, 0)], .7, (60, 42, 50), 9)
        body.rod([h + (.95, 2.1, 0), h + (1.25, 2.75, 0)], 1.5, BRASS, 12)
        blade(body, h + (1.2, 2.7, 0), (.42, .9, 0), (.9, -.42, 0), 27, 1.15, STEEL)
    elif kind in ("club", "maul"):
        big = kind == "maul"
        end, way = pole(-22, 20, (.12, 1, 0), .85)
        body.rod([end - way * 5, end + way * 8], 3.4 if big else 2.6, DARK_IRON, 14)
        for k in (-3.5, 1.5, 6.5):
            body.rod([end + way * k, end + way * (k + .8)], 3.8 if big else 3.0, BRASS, 14)
    elif kind in ("spear", "harpoon", "halberd", "hook"):
        end, way = pole(-44, 36, (.06, 1, -.02))
        blade(body, end, way, (1, 0, 0), *((15, 2.0, STEEL, .45) if kind == "halberd" else (11, 1.35, STEEL, .6)))
        if kind in ("harpoon", "hook"):
            body.rod([end + way * 2, end + way * 5 + (3.2, 0, 0), end + (3.6, -1.5, 0)], .5, STEEL, 8)
        body.rod([end - way * 1.5, end - way * .2], 1.1, (176, 58, 46), 10)
    elif kind == "lance":
        way = np.array((.86, .5, 0))
        body.rod([h - way * 24, h + way * 46], .75, WOOD, 9)
        blade(body, h + way * 46, way, (0, 1, 0), 11, 1.3, STEEL, .6)
    elif kind == "bow":
        grip = np.array((8.5, 79., 11.5))
        body.rod([grip + (-7.5 * u * u, 25 * u + 5, 0) for u in np.linspace(-1, 1, 21)], .62, (96, 44, 44), 9)
        body.rod([grip + (-7.5, 30, 0), grip + (-7.5, -20, 0)], .14, PAPER, 5)
        for i in range(4):                                  # arrows at the back
            a = np.array((-5.4 - .5 * (i % 2), 78., -3.5 - 1.1 * i))
            body.rod([a, a + (-3.0, 25 + i % 2, -2.0)], .22, WOOD, 6)
            body.rod([a + (-2.5, 20.5 + i % 2, -1.7), a + (-2.9, 24.5 + i % 2, -2.0)], .75, PAPER, 6)
        return grip + (0, 5., 0)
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
            blade(body, at + (.9, 2.0, 0), (.6, .8, 0), (.8, -.6, 0), 15, .9, STEEL)
        return h * (1, 1, -1)
    elif kind == "shield":
        z, y = np.meshgrid(np.linspace(-9.5, 9.5, 9), np.linspace(40, 86, 9))
        body.sheet(np.stack((15.5 - .024 * z ** 2, y, z - 3), -1), (112, 78, 50), (0, 60, -3))
        for k in (48, 63, 78):
            body.sheet(np.stack((16.1 - .024 * z ** 2, k + (y - 63) * .07, z - 3), -1), DARK_IRON, (0, 60, -3))
        return np.array((13., 70., 5.))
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
    return free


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

    def take(body, flip, move=lift, change=lambda q: q):
        if body.p:
            q, f, c = (np.concatenate(v) for v in (body.p, body.f, body.c))
            out.append((change(q) * (turn if flip else 1) + move, f[:, ::-1] if flip else f, c))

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
        out.append((slim(q) * turn + lift, f[:, ::-1], np.broadcast_to(np.array(person.SKIN, float), q.shape)))

    own, shoe = Body(), (52, 42, 42)
    if mounted:
        rings(own, ((82, 6.6, 5.2, .3), (78, 6.9, 5.4, .2), (68, 9.6, 8.2, -.4), (60, 11.5, 11, -1.5)), lower, folds=.05)
    else:
        rings(own, ((82, 6.6, 5.2, .3), (76, 6.9, 5.4, .2), (60, 8.2, 6.6, 0), (GROUND + 2.5, 9.6, 7.8, -.4)), lower, folds=.05)
    rings(own, ((84.2, 7.0, 5.9, .4), (77.5, 7.2, 5.9, .3)), sash)
    for s in (1, -1):
        if mounted:
            limb(own, [(1, 72, s * 7), (6, 62, s * 12.5), (3, 47, s * 12.8)], (4.6, 3.8, 2.6), lower)
            ball(own, (5, 45, s * 12.8), (3.6, 1.8, 1.9), shoe)
        else:
            ball(own, (2.2, GROUND + 1.6, s * 3.6), (4.2, 1.8, 2.1), shoe)

    tools = Body()
    right = np.array((9.5, 73., -11.5))
    left = arm(tools, right, kind)
    wide = max(row[1] for row in person.SHOULDERS)
    for s, hand in ((-1, right), (1, left)):
        joint = np.array((-.2, 94.2, s * wide * .58))
        shoulder = np.array((-.3, 92.9, s * wide * .80))
        elbow = (shoulder + hand) / 2 + (-3.2, -2.2, s * 2.4)
        limb(own, [joint, shoulder, elbow, hand + (elbow - hand) * .16], (1.6, 3.5, 3.5, 4.3), robe * .94)
        limb(own, [hand + (elbow - hand) * .24, hand + (elbow - hand) * .17, hand + (elbow - hand) * .1], (3.7, 3.7, 3.6), (244, 238, 226))
        ball(own, hand, (1.75, 1.9, 1.75), person.SKIN)
    take(own, False)
    take(tools, False)
    if mounted:
        ride = Body()
        horse(ride, *coat)
        take(ride, False, 0)
    return out, lift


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

    plain, lift = groups(person, kind, mounted, coat)
    parts = {}
    for name, part, across in zip(("skin", "hair"), person.build(), (0, .5)):
        q, uv, _, f, _ = part.join()
        parts[name] = grown(q) + lift, np.clip(uv, 0, 1) * .5 + (across, 0), f
    points, places, faces, n = [], [], [], 0
    for q, f, c in plain:
        colors, back = np.unique(np.clip(np.round(c), 0, 255).astype(int), axis=0, return_inverse=True)
        points.append(q)
        places.append(np.array([swatch(tuple(v)) for v in colors])[back.ravel()])
        faces.append(f + n)
        n += len(q)
    parts["body"] = np.concatenate(points), np.concatenate(places), np.concatenate(faces)
    for name, (q, uv, f) in parts.items():
        np.savez(folder / f"{name}.npz", p=q - (0, GROUND, 0), uv=uv, f=f)
    cv2.imwrite(str(folder / "sheet.png"), sheet[..., ::-1])


if __name__ == "__main__":
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    who = getattr(importlib.import_module(sys.argv[1]), sys.argv[2])()
    write(who, sys.argv[3], Path(sys.argv[4]), "--mounted" in sys.argv)
