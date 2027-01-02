"""Arai Kanae, bell-founder: black hair tied up out of the fire's way, amber eyes, soot on one cheek, a founder's gold robe and leather apron."""
import numpy as np

from bust import Bust
from head_model import AXIS, Canvas, Hair, Lie, bezier, bump, oval


class Kanae(Bust):
    SKIN = np.array((240., 204., 176.))
    SHADE = np.array((196., 132., 108.))
    INK = (30, 20, 22)
    SCALP = (30, 24, 28)
    EAR_LINE = (142, 84, 68)
    SKULL = (                                               # height, front, side, back, roundness
        (96.7, 1.7, .32, .5, 1.9),
        (99.7, 2.2, .45, .2, 1.9),
        (100.4, 4.1, .95, -.3, 1.85),
        (100.9, 6.0, 1.45, -.9, 1.8),
        (101.3, 7.5, 1.95, -1.4, 1.75),
        (101.8, 8.25, 2.55, -2.0, 1.72),
        (102.4, 8.56, 3.30, -2.7, 1.76),
        (103.1, 8.72, 4.10, -3.5, 1.84),
        (104.0, 8.84, 4.92, -4.4, 1.94),
        (105.0, 8.88, 5.50, -5.1, 2.03),
        (106.2, 8.84, 5.86, -5.9, 2.10),
        (107.6, 8.80, 6.04, -6.3, 2.14),
        (109.0, 8.98, 6.10, -6.45, 2.15),
        (110.0, 9.05, 6.10, -6.45, 2.15))
    FORM = {"bridge": .42, "tip": .58, "tip y": 105.35, "nose wide": .50, "wings": .05, "mouth y": 103.5, "cheek": .16, "cheek y": 105.1, "socket": .28}
    EYE_LINE = 107.3
    EAR = {"x": -.8, "y": 106.5, "z": 5.9, "turn": 32, "size": 1.0}
    HAIRLINE = ((0, 112.9), (25, 112.8), (48, 111.9), (62, 110.2), (74, 108.3), (88, 107.9), (104, 105.6), (122, 103.6), (180, 102.8))
    HAIR = {"light": (62, 50, 58), "plain": (50, 40, 48), "mid": (40, 32, 39), "dark": (28, 22, 27), "under": (20, 16, 20)}
    HAIR_INK = (12, 8, 12)
    SHINE = {"light": ((196, 158, 150), .62)}
    LINES = 4
    PAINT_SEED = 52
    lie = Lie((AXIS, 109.4, 0.), front=9.0, back=8.3, top=8.3, low=8.6, right=7.05, left=7.05)
    KNOT = np.array((-5.2, 117.6, 0.))

    ROBE, TRIM, UNDER, APRON, STRAP = (214, 150, 52), (122, 52, 40), (246, 240, 226), (112, 70, 46), (84, 50, 34)

    def make_hair(self):
        on, knot = self.lie.on, self.KNOT
        hair = Hair(self.lie, (-.5, 117.3, 0.), self.TONES, seed=77)
        hair.cap(self, 117.2, sink=.16)
        rise = np.array((-.45, 1., 0.))
        hair.comb(lambda turn: self.hairline(turn) - .42, knot, rise, root=.62)

        # The knot: a coil of thick locks wound round, its ends stuck out at the back like a brush.
        for turn in np.arange(0, 360, 30):
            a, b = np.radians((turn, turn + 150))
            ring = lambda k, far, up: knot + np.array((np.cos(k) * far * .95 - up * .45, .5 + up, np.sin(k) * far))
            hair.lock([ring(a, .9, -.2), ring(a + .5, 2.15, .45), ring((a + b) / 2, 2.5, 1.35), ring(b - .5, 2.0, 2.3), ring(b, .7, 2.75)], 1.55, .8, "light" if turn % 60 else "plain",
                      rows=26, body=knot + (-.5, 1.3, 0), taper=1.4, waist=.75, root=.7, shine=False)
        for z, up, long in ((.9, 1.7, 4.2), (-.5, 2.3, 4.8), (.2, 1.2, 3.6), (-1.3, 1.5, 3.9), (1.6, .9, 3.2)):
            hair.lock([knot + (-.8, 1.9, z * .3), knot + (-2.2, 2.3 + up * .7, z), knot + (-3.0, 2.3 + up * 1.5, z * 2.0), knot + (-2.7 - long * .3, 1.8 + up * 1.3 + long * .35, z * 2.9)], .95, .5, "light",
                      rows=24, body=knot, taper=.9, waist=.45, root=.5, shine=False)

        # The fringe, swept from a parting over her right eye to her left.
        part = on(20, 116.0, .2)
        for i, (turn, y, wide, off, bend) in enumerate(((8, 110.5, 1.15, .42, .03), (-2, 109.9, 1.30, .30, .05), (-12, 109.4, 1.35, .48, .07), (-23, 108.7, 1.35, .32, .08), (-34, 107.9, 1.30, .46, .09), (-44, 106.9, 1.15, .32, .08))):
            hair.fall(on(turn, y, .35), .70, wide, .52, off=off, tone="light" if i % 2 else "plain", start=part, side=bend, strands=1, taper=.85, waist=.58, root=.5, steps=(.15, .35, .55))
        for turn, y, off, lean in ((24, 111.2, .30, -.02), (17, 110.9, .40, .0), (12, 111.3, .26, .02)):
            hair.fall(on(turn, y, .32), .70, .95, .42, off=off, tone="plain", start=part, side=lean, strands=1, taper=.9, waist=.55, root=.6, steps=(.15, .35, .55))
        for i, (turn, y, wide, off) in enumerate(((30, 110.0, 1.15, .36), (40, 108.6, 1.15, .46), (49, 106.8, 1.0, .32))):
            hair.fall(on(turn, y, .35), .70, wide, .50, off=off, tone="plain" if i % 2 else "light", start=part, side=-.05, strands=1, taper=.85, waist=.58, root=.5, steps=(.15, .35, .55))

        # A long lock before each ear, never of one length, and short hairs that got away.
        for s, low, wide in ((1, 101.2, 1.0), (-1, 100.0, 1.15)):
            hair.sweep(((s * 40, 114.6, .15), (s * 58, 112.0, .40), (s * 66, 108.8, .45)), wide, .55, "light", strands=1, rows=40, root=.25, taper=1.0, waist=.5, end=(3.1, low, s * 6.3))
            hair.sweep(((s * 46, 113.8, .1), (s * 68, 110.8, .32), (s * 76, 107.6, .38)), .80, .40, "plain", strands=0, rows=34, root=.25, taper=1.0, waist=.45, end=(2.0, low + 2.4, s * 6.9))
        for turn, y, out in ((96, 103.2, 1.3), (-100, 102.6, 1.4), (118, 101.6, 1.5), (-122, 101.0, 1.2)):
            hair.sweep(((turn, 107.0, .15), (turn + 2, 105.0, .5), (turn - 2, y, out)), .5, .25, "plain", rows=22, root=.3)
        for turn, tip in ((14, 1.5), (-10, 1.9), (-30, 1.3)):
            a = on(turn, 116.4, .2)
            hair.lock([a, a + (.3, 1.0, .1), a + (1.3, tip, -.4 if turn < 0 else .4)], .22, .12, "plain", rows=20, body=self.lie.middle, shine=False)
        return hair

    def paint_face(self):
        c, skin_shade = Canvas(self.SKIN), self.SHADE
        for s in (1, -1):
            c.fill(oval(s * 3.6, 105.2, 1.3, .62), (238, 150, 128), .40, .42)
        z = np.linspace(-7, 7, 240)
        edge = 110.2 - .07 * z + .5 * np.abs(((z * .36 + .1) % 1) - .5) * 2 - .03 * z * z     # the fringe throws a shadow
        c.fill(np.concatenate((np.stack((z, edge), 1), ((7, 113), (-7, 113)))), skin_shade, .03, .48)
        amber = (92, 44, 14), (206, 124, 32), (116, 58, 18), (255, 208, 96)
        for s in (1, -1):
            c.eye(s, {
                "at": (2.70, self.EYE_LINE), "size": 1.12, "ink": self.INK, "colors": amber, "hollow": skin_shade, "white": (252, 248, 242), "white shade": (206, 188, 184), "lid": .32,
                "upper": ((-1.38, -.18), (-.90, .56), (.45, .84), (1.60, .52)),
                "lower": ((1.56, .46), (1.22, -.86), (-.30, -1.22), (-1.38, -.18)),
                "iris": (.04, -.06, .86, .96), "pupil": (0, .06, .27, .34), "pupil color": (34, 16, 10), "lights": ((.28, .34, .19, .22), (-.32, -.40, .10, .12)),
                "lash": ((-1.46, -.30), (-.94, .54), (.45, .90), (1.72, .56)), "wing": ((2.00, .58), (2.26, .78)),
                "lash wide": (.04, .18, .27, .31, .37, .30, .02),
                "lashes": ((((1.52, .36), (1.84, .34), (2.06, .44)), (.13, .08, .01)), (((1.40, -.02), (1.64, -.12), (1.82, -.12)), (.08, .05, .01))),
                "lines": ((((1.48, .12), (1.14, -.86), (.1, -1.16), (-.60, -1.00)), (.04, .08, .07, .01), (150, 84, 66)),
                          (((-1.05, .84), (-.35, 1.24), (.6, 1.30), (1.66, 1.02)), (.02, .06, .06, .02), (176, 110, 90)))})
            brow = np.array(((.92, 109.02), (2.0, 109.66), (3.5, 110.02), (4.95, 109.62)))    # straight to the point
            c.stroke(brow * (s, 1), (.14, .34, .36, .24, .02), (44, 32, 38))
        # Soot, wiped across her left cheek with the back of a hand.
        for z, y, a, b, k in ((-3.55, 104.75, .62, .15, .50), (-3.05, 104.42, .46, .11, .38), (-4.15, 105.0, .30, .10, .34)):
            turn = oval(0, 0, a, b) @ np.array(((.94, .34), (-.34, .94)))
            c.fill(turn + (z, y), (92, 74, 74), .05, k)
        c.fill(bezier(((.38, 105.70), (.0, 105.98), (-.42, 105.70), (.0, 105.38), (.38, 105.70)), 40), (255, 236, 216), .025, .85)
        c.stroke(np.array(((.05, 105.00), (-.08, 104.86), (-.02, 104.68))), (.02, .10, .02), (150, 86, 70))
        c.stroke(np.array(((1.02, 103.60), (.45, 103.38), (-.50, 103.40), (-1.14, 103.78))), (.03, .10, .11, .10, .03), (134, 62, 54))   # half a smile
        c.stroke(np.array(((.36, 102.80), (0, 102.70), (-.36, 102.80))), (.01, .07, .01), (204, 134, 112))
        return c

    def dress(self, body):
        """Robe, collar and apron; a brass charm on a cord at the breast, and a bell-shaped pin through the knot."""
        self.robe(body, self.ROBE)
        self.collar(body, self.UNDER, self.TRIM, self.ROBE)
        self.apron(body, self.APRON, self.STRAP)
        self.charm(body, 90.9)
        k = self.KNOT
        brass = (226, 176, 74)
        body.rod((k + (-.3, 1.0, 5.4), k + (-.6, 1.5, -5.0)), .17, brass)
        body.bell(k + (-.6, 1.45, -5.1), .62, brass)
