"""What the company's faces have in common: skulls, a face painted from a few numbers, and pieces of hairstyles."""
import numpy as np

from bust import Bust
from head_model import AXIS, Canvas, Hair, Lie, bezier, oval

# height, front, side, back, roundness: a soft oval face
OVAL = ((96.7, 1.7, .32, .5, 1.9), (99.7, 2.2, .45, .2, 1.9), (100.4, 4.1, .95, -.3, 1.85), (100.9, 6.0, 1.45, -.9, 1.8), (101.3, 7.5, 1.95, -1.4, 1.75), (101.8, 8.25, 2.55, -2.0, 1.72),
        (102.4, 8.56, 3.30, -2.7, 1.76), (103.1, 8.72, 4.10, -3.5, 1.84), (104.0, 8.84, 4.92, -4.4, 1.94), (105.0, 8.88, 5.50, -5.1, 2.03), (106.2, 8.84, 5.86, -5.9, 2.10), (107.6, 8.80, 6.04, -6.3, 2.14),
        (109.0, 8.98, 6.10, -6.45, 2.15), (110.0, 9.05, 6.10, -6.45, 2.15))


def jaw(wide, low=0., cheek=0.):
    """The same face with a broader (wide > 0) or finer jaw, a longer chin (low, in units) and fuller or hollower cheeks."""
    rows = []
    for y, front, side, back, power in OVAL:
        k, c = np.exp(-((y - 102.2) / 1.5) ** 2), np.exp(-((y - 104.9) / 1.3) ** 2)
        rows.append((y - low * np.clip((104.5 - y) / 3, 0, 1) * (y > 100), front, side * (1 + wide * k + cheek * c), back, power + .35 * max(wide, 0) * k))
    return tuple(rows)


def nose(long=0., strong=0., wide=0.):
    """A nose that ends lower (long), stands out more (strong) or is broader, than the plain one."""
    return {"bridge": .42 + strong * .8, "tip": .58 + strong * .4, "tip y": 105.35 - long, "nose wide": .50 + wide, "wings": .05 + wide * .5, "mouth y": 103.5, "cheek": .16, "cheek y": 105.1, "socket": .28}


class Person(Bust):
    SKULL = OVAL
    FORM = {"bridge": .42, "tip": .58, "tip y": 105.35, "nose wide": .50, "wings": .05, "mouth y": 103.5, "cheek": .16, "cheek y": 105.1, "socket": .28}
    EYE_LINE = 107.3
    EAR = {"x": -.8, "y": 106.5, "z": 5.9, "turn": 32, "size": 1.0}
    LINES = 4
    lie = Lie((AXIS, 109.4, 0.), front=9.0, back=8.3, top=8.3, low=8.6, right=7.05, left=7.05)

    # the painted face
    EYES = (92, 44, 14), (206, 124, 32), (116, 58, 18), (255, 208, 96)      # rim, colour, shade, glow
    EYE_SIZE, EYE_HIGH, EYE_TILT = 1.10, 1.0, .0                            # how large, how open, how far the outer corner rises
    LASH, WING = 1.0, .78                                                   # how heavy, how high the last stroke
    BROW = ((.92, 109.02), (2.0, 109.66), (3.5, 110.02), (4.95, 109.62))
    BROW_WIDE = (.14, .34, .36, .24, .02)
    BROW_COLOR = (44, 32, 38)
    BLUSH = (238, 150, 128), .36
    MOUTH = ((1.02, 103.60), (.45, 103.38), (-.50, 103.40), (-1.14, 103.78))
    FRINGE = 110.4                                                          # where the hair's shadow ends on the forehead
    UNEVEN = 0.                                                             # how much higher one brow is than the other
    CREASES = ()                                                            # lines of age: (points, widths), drawn on both sides

    def paint_face(self):
        c, shade = Canvas(self.SKIN), self.SHADE
        for s in (1, -1):
            c.fill(oval(s * 3.6, 105.2, 1.3, .62), self.BLUSH[0], .40, self.BLUSH[1])
        z = np.linspace(-7, 7, 240)
        edge = self.FRINGE + .5 * np.abs(((z * .36 + .1) % 1) - .5) * 2 - .03 * z * z
        c.fill(np.concatenate((np.stack((z, edge), 1), ((7, 113), (-7, 113)))), shade, .03, .46)
        h, t, line = self.EYE_HIGH, self.EYE_TILT, tuple(np.array(shade) * .78)
        for s in (1, -1):
            c.eye(s, {
                "at": (2.70, self.EYE_LINE), "size": self.EYE_SIZE, "ink": self.INK, "colors": self.EYES, "hollow": shade, "white": (252, 248, 242), "white shade": (204, 190, 188), "lid": .30 * h,
                "upper": ((-1.38, -.18 - t), (-.90, .56 * h), (.45, .84 * h + t * .4), (1.60, .48 * h + t)),
                "lower": ((1.56, .42 * h + t), (1.22, -.86 * h + t * .6), (-.30, -1.22 * h), (-1.38, -.18 - t)),
                "iris": (.04, -.06, .84, .94), "pupil": (0, .06, .27, .34), "pupil color": (22, 14, 14), "lights": ((.28, .30 * h, .19, .22 * h), (-.32, -.40 * h, .10, .12)),
                "lash": ((-1.46, -.30 - t), (-.94, .54 * h), (.45, .90 * h + t * .4), (1.72, .52 * h + t)), "wing": ((2.00, .54 * h + t), (2.22, self.WING * h + t)),
                "lash wide": tuple(np.array((.04, .18, .27, .31, .37, .30, .02)) * self.LASH),
                "lashes": ((((1.52, .34 * h + t), (1.84, .32 * h + t), (2.04, .42 * h + t)), (.12 * self.LASH, .07 * self.LASH, .01)),),
                "lines": ((((1.48, .10 * h + t), (1.14, -.86 * h + t * .6), (.1, -1.16 * h), (-.60, -1.00 * h)), (.04, .08, .07, .01), line),
                          (((-1.05, .84 * h), (-.35, 1.24 * h), (.6, 1.30 * h + t * .5), (1.66, 1.00 * h + t)), (.02, .06, .06, .02), line))})
            c.stroke((np.array(self.BROW) + (0, self.UNEVEN * (s > 0))) * (s, 1), self.BROW_WIDE, self.BROW_COLOR)
            for points, widths in self.CREASES:
                c.stroke(np.array(points) * (s, 1), widths, line)
        self.marks(c)
        n = self.FORM["tip y"] - 105.35
        c.fill(bezier(((.38, 105.70), (.0, 105.98), (-.42, 105.70), (.0, 105.38), (.38, 105.70)), 40) + (0, n), np.minimum(self.SKIN + 30, 255), .025, .8)
        c.stroke(np.array(((.05, 105.00), (-.08, 104.86), (-.02, 104.68))) + (0, n), (.02, .10, .02), line)
        c.stroke(np.array(self.MOUTH), (.03, .10, .11, .10, .03), tuple(np.array(shade) * .55))
        c.stroke(np.array(((.36, 102.80), (0, 102.70), (-.36, 102.80))), (.01, .07, .01), shade)
        return c

    def marks(self, canvas):
        """Freckles, scars, a beard."""

    # ---- pieces of hairstyles

    def start_hair(self, seed, top=117.2):
        hair = Hair(self.lie, (-.5, 117.3, 0.), self.TONES, seed=seed)
        hair.cap(self, top, sink=.16)
        return hair

    def comb(self, hair, knot, rise, **more):
        """Combed up to a knot, from a little below the painted hairline, so that no bare edge shows."""
        hair.comb(lambda turn: self.hairline(turn) - .42, knot, rise, **{"root": .62, **more})

    def fringe(self, hair, part, pieces, thick=.52):
        """Locks that fall from a parting: (turn, height of the tip, how wide, off the head, sideways bend)."""
        for i, (turn, y, wide, off, bend) in enumerate(pieces):
            hair.fall(self.lie.on(turn, y, .35), .70, wide, thick, off=off, tone="light" if i % 2 else "plain", start=part, side=bend, strands=1, taper=.85, waist=.58, root=.5, steps=(.15, .35, .55))

    def sidelock(self, hair, s, low, wide, out=6.3, front=3.1, turn=62):
        hair.sweep(((s * (turn - 22), 114.6, .15), (s * (turn - 4), 112.0, .40), (s * (turn + 4), 108.8, .45)), wide, .55, "light", strands=1, rows=40, root=.25, taper=1.0, waist=.5, end=(front, low, s * out))

    def crown(self, hair, low=111.0, step=24, wide=1.9, back=70):
        """Locks from the whorl down the sides and the back, for hair that is not tied up."""
        for i, turn in enumerate(np.arange(back, 360 - back + 1, step)):
            hair.fall(self.lie.on(turn, low + .6 * np.sin(i * 2.1), .2), .74, wide, .55, off=.30 + .12 * (i % 2), tone="light" if i % 2 else "plain", strands=1, root=.6, taper=1.1, waist=.6)

    def tail(self, hair, knot, way, spread=1.1, locks=11, wide=1.15, seed=5, tone="light"):
        """A gathered tail from a knot along a way of points."""
        dice = np.random.default_rng(seed)
        way = np.array(way, float)
        for i in range(locks):
            a = 2 * np.pi * i / locks
            off = np.array((np.cos(a) * .7, 0, np.sin(a))) * spread
            k = np.linspace(.25, 1, len(way))[:, None]
            points = knot + way + off * k * np.array([1.0, *([1.25] * (len(way) - 2)), .55])[:, None]
            points[-1] += (0, dice.uniform(-1.4, 1.0), dice.uniform(-.4, .4))
            hair.lock(points, wide, .62, tone if i % 2 else "plain", rows=36, body=knot + way.mean(0) * (1, 1, 0), taper=1.0, waist=.55, root=.55, shine=False)

    def knot(self, hair, at, size=1.0):
        for turn in np.arange(0, 360, 36):
            a, b = np.radians((turn, turn + 150))
            ring = lambda k, far, up: at + size * np.array((np.cos(k) * far * .95 - up * .45, .4 + up, np.sin(k) * far))
            hair.lock([ring(a, .9, -.2), ring(a + .5, 2.1, .4), ring((a + b) / 2, 2.4, 1.3), ring(b - .5, 1.9, 2.1), ring(b, .6, 2.6)], 1.55 * size, .8 * size, "light" if turn % 72 else "plain",
                      rows=24, body=at + np.array((-.5, 1.2, 0)) * size, taper=1.4, waist=.75, root=.7, shine=False)
