"""The other side: one face for each kind of foe, named after its key in Units.json. Most of it is hidden, and one thing tells each from the rest."""
import numpy as np

from head_model import oval
from joined import PLAIN_LINE, tones
from person import Person, jaw, nose

BRASS, STRAW, IRON, DARK = (214, 166, 76), (206, 176, 112), (96, 103, 115), (70, 76, 88)
BROWN, INK, TEAL, WINE = (112, 74, 54), (56, 54, 66), (40, 112, 138), (160, 42, 68)


class Foe(Person):
    SKIN, SHADE = np.array((220., 174., 140.)), np.array((166., 106., 82.))
    HAIRLINE = PLAIN_LINE
    SCALP, INK = (36, 30, 30), (30, 24, 26)
    HAIR = tones((62, 52, 50), (50, 42, 41), (41, 34, 34), (28, 23, 24), (20, 16, 17))
    HAIR_INK, SHINE = (12, 8, 8), {"light": ((168, 146, 130), .4)}
    EYES = (44, 34, 30), (104, 78, 58), (60, 44, 36), (170, 138, 104)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = .94, .66, .12, .85, .55
    BROW, BROW_WIDE, BROW_COLOR = ((.95, 108.75), (2.1, 109.25), (3.6, 109.75), (4.9, 109.45)), (.20, .42, .42, .26, .03), (44, 36, 36)
    BLUSH, FRINGE = ((200, 124, 98), .15), 110.6
    MOUTH = ((1.0, 103.34), (.45, 103.46), (-.45, 103.46), (-1.0, 103.34))
    ROBE, TRIM = BROWN, (70, 46, 36)
    SEED, LOCK = 7, 102.6

    def make_hair(self):
        hair, part = self.start_hair(self.SEED), self.lie.on(6, 116.2, .2)
        self.crown(hair, 105.6, 22, 1.8, 84)
        self.fringe(hair, part, ((-12, 110.2, 1.3, .32, .04), (-26, 109.0, 1.3, .44, .06), (-40, 107.2, 1.2, .32, .07), (18, 110.0, 1.3, .44, -.04), (32, 108.6, 1.3, .32, -.06), (45, 107.0, 1.1, .44, -.05)))
        for s in (1, -1):
            self.sidelock(hair, s, self.LOCK, .9, 6.6, 2.4)
        return hair

    def dress(self, body):
        self.robe(body, self.ROBE)
        self.collar(body, (226, 216, 200), self.TRIM, self.ROBE)
        self.gear(body)

    def gear(self, body):
        """What tells this one from the others."""

    # ---- things to wear

    def cone(self, body, color, rim=11.2, low=111.2, top=121.0, band=None):
        self.hat = lambda r: top + (low - top) * np.clip(r / rim, 0, 1) ** 1.7 - .6          # no hair of a figure stands higher than this
        t, r = np.linspace(0, 2 * np.pi, 91), np.linspace(.02, 1, 22)[:, None]
        rib = .10 * np.cos(t * 30) * r
        p = np.stack(np.broadcast_arrays(-.2 + rim * r * np.cos(t), top + (low - top) * r ** 1.7 + rib + .5 * r * np.cos(t), rim * r * np.sin(t)), -1)
        body.sheet(p, color, (0, 104, 0))
        body.rod(p[-1], .20, tuple(np.array(color) * .72), 8)
        if band:
            body.rod(p[9] * (1, 1, 1) + (0, .1, 0), .30, band, 8)

    def helmet(self, body, color, rim=112.0, brow=True, crest=None, skirt=True):
        t, k = np.linspace(0, 2 * np.pi, 91), np.linspace(0, 1, 20)[:, None]
        over = np.cos(k * np.pi / 2)
        rib = .16 * np.abs(np.cos(t * 8)) ** 12
        body.sheet(np.stack(np.broadcast_arrays(AX + (9.3 + rib) * np.cos(t) * over, rim + 7.9 * np.sin(k * np.pi / 2) - .6 * (1 - np.cos(t)) * (1 - k), (8.1 + rib) * np.sin(t) * over), -1), color, (0, 108, 0))
        body.rod(np.stack((AX + 9.5 * np.cos(t), rim - .6 * (1 - np.cos(t)), 8.3 * np.sin(t)), 1), .34, tuple(np.array(color) * .7), 9)
        if brow:                                                # a peak over the eyes
            a, d = np.radians(np.linspace(-62, 62, 40)), np.linspace(0, 1, 8)[:, None]
            body.sheet(np.stack(np.broadcast_arrays(AX + (9.4 + 2.0 * d) * np.cos(a), rim - .25 - .9 * d - .6 * (1 - np.cos(a)), (8.3 + 1.4 * d) * np.sin(a)), -1), tuple(np.array(color) * .85), (0, 120, 0))
        if skirt:                                               # plates down the neck
            for i in range(3):
                a, d = np.radians(np.linspace(64, 296, 60)), np.linspace(0, 1, 8)[:, None]
                body.sheet(np.stack(np.broadcast_arrays(AX + (9.3 + .9 * i + .7 * d) * np.cos(a), rim - 1.0 - 2.5 * i - 2.8 * d, (8.1 + .9 * i + .7 * d) * np.sin(a)), -1), color if i % 2 else tuple(np.array(color) * .88), (0, 108, 0))
        if crest:
            crest(body, np.array((AX + 9.6, rim + 1.2, 0.)))

    def mask(self, body, color, high=105.0, low=99.6, off=.42, ridge=0., wide=80):
        """A cloth or an iron half-mask laid on the lower face."""
        a, y = np.radians(np.linspace(-wide, wide, 60)), np.linspace(high, low, 26)
        rows = []
        for h in y:
            top = h + .55 * np.cos(a) * (h - low) / (high - low)
            r = self.surface(a, np.maximum(top, 100.9)) + off + ridge * np.exp(-((top - 103.2) / .5) ** 2) * np.cos(a) ** 4
            rows.append(np.stack((AX + r * np.cos(a), top, r * np.sin(a)), 1))
        body.sheet(np.array(rows), color, (0, 103, 0))
        body.rod(rows[0], .13, tuple(np.array(color) * .7), 7)

    def veil(self, body):
        """The Registry's: a sheet of paper before the face, with the chancellor's seal."""
        a, b = np.meshgrid(np.linspace(-1, 1, 31), np.linspace(0, 1, 34))
        x = AX + 9.5 + .5 * b - 1.7 * a ** 2 + .12 * np.sin(b * 9 + a * 2)
        p = np.stack((x, 111.6 - 9.6 * b, 4.5 * a), -1)
        body.sheet(p, (246, 238, 218), (0, 106, 0))
        c, d = np.meshgrid(np.linspace(-1, 1, 15), np.linspace(-1, 1, 15))
        at = lambda u, v: np.stack((AX + 9.72 + .5 * (111.6 - v) / 9.6 - 1.7 * (u / 4.5) ** 2 + .12 * np.sin((111.6 - v) / 9.6 * 9 + u / 2.25), v, u), -1)
        body.sheet(at(c * 1.55, 105.6 + d * 1.55), (184, 44, 44), (0, 106, 0))
        for y, w in ((.95, 1.0), (.3, 1.0), (-.35, .6), (-1.0, 1.0)):
            body.rod(at(np.linspace(-w, w, 9), np.full(9, 105.6 + y)) + (.12, 0, 0), .11, (250, 232, 214), 6)
        body.rod(at(np.zeros(7), np.linspace(104.5, 106.7, 7)) + (.12, 0, 0), .11, (250, 232, 214), 6)

    def plates(self, body, colors, lace, rows=3):
        for s in (1, -1):
            for i in range(rows):
                turn, y = np.radians(np.linspace(50, 116, 30)), np.linspace(96.2 - 3.2 * i, 92.7 - 3.2 * i, 12)
                body.sheet(self.trunk(s * turn[None], y[:, None], .6 + .14 * i + .35 * np.linspace(0, 1, 12)[:, None] ** 2), colors[i % len(colors)], (0, 90, 0))
                for t in np.linspace(58, 108, 5):
                    body.rod([self.trunk(s * np.radians(t), 93.6 - 3.2 * i, .9 + .14 * i), self.trunk(s * np.radians(t), 92.8 - 3.2 * i, .98 + .14 * i)], .13, lace, 7)

    def breast(self, body, colors, lace):
        for i, (high, low, wide) in enumerate(((93.4, 90.8, 5.8), (91.1, 88.2, 6.3), (88.5, 85.4, 6.5), (85.7, 82.0, 6.4))):
            z, y = np.linspace(-wide, wide, 41), np.linspace(high, low, 10)
            body.sheet(np.array([[self.on_trunk(u, h, .95 + .10 * i) for u in z] for h in y]), colors[i % len(colors)], (0, 86, 0))
            for u in np.linspace(-wide + .9, wide - .9, 6):
                body.rod([self.on_trunk(u, low + .75, 1.14 + .10 * i), self.on_trunk(u, low + .05, 1.16 + .10 * i)], .13, lace, 7)

    def strap(self, body, color, side=1):
        self.band(body, ((side * 5.3, 95.5, .6), (side * 3.0, 92.4, .95), (side * .2, 88.6, 1.0), (-side * 2.8, 84.0, 1.0)), 1.1, .2, color)


AX = 1.0
BROAD = tuple((y, side * (1.0 + .18 * min(1, (98 - y) / 3)), front * 1.12, back * 1.1) for y, side, front, back in Person.SHOULDERS)


class Levy(Foe):
    """Somebody's son with a spear: a straw hat too large for him, and worry."""
    SKULL, FORM = jaw(.02, -.15, .05), nose(-.1, -.1)
    EYE_SIZE, EYE_HIGH, EYE_TILT = 1.08, .92, -.10
    BROW, BROW_WIDE = ((1.0, 109.85), (2.1, 109.95), (3.5, 109.55), (4.8, 108.85)), (.14, .32, .32, .20, .02)
    MOUTH = ((.8, 103.28), (.35, 103.46), (-.35, 103.44), (-.85, 103.24))

    def gear(self, body):
        self.cone(body, STRAW, 11.0, 111.0, 122.0, (150, 62, 48))
        self.strap(body, (86, 58, 42))


class Archer(Foe):
    """A hood, a cloth over the nose, and one eye already measuring."""
    ROBE, TRIM, SEED, EYE_TILT, UNEVEN = (146, 112, 78), (92, 66, 46), 9, .22, .4

    def gear(self, body):
        self.mask(body, (120, 88, 62), 105.6)
        self.helmet(body, (132, 98, 68), 112.3, False, None, True)
        self.strap(body, (74, 48, 36), -1)


class Warden(Foe):
    """A door with a grudge: broad as one, an iron jaw and an iron cap."""
    SKULL, NECK, SHOULDERS = jaw(.34, .20), (.9, 3.2, 3.3, .22, 0.), BROAD
    BROW_WIDE, ROBE = (.34, .60, .58, .36, .05), (92, 62, 48)

    def gear(self, body):
        self.plates(body, (DARK, (84, 90, 102)), (176, 66, 48))
        self.mask(body, DARK, 104.7, 99.4, .55, .35)
        self.helmet(body, (84, 90, 102), 112.4)


class Outrider(Foe):
    """Rides first and thinks at the next halt: wind-burnt, a red scarf, hair that has not met a comb."""
    SKIN, SEED, LOCK, EYE_HIGH = np.array((214., 158., 118.)), 15, 101.6, .84
    SKULL = jaw(.06, .15)

    def gear(self, body):
        red = (186, 54, 44)
        t = np.linspace(0, 2 * np.pi, 40)
        for i, high in enumerate((98.6, 97.2)):
            body.rod(np.stack((.3 + (4.7 + .4 * i) * np.cos(t), high - 1.3 * np.clip(np.cos(t), 0, 1), (4.8 + .4 * i) * np.sin(t)), 1), 1.05, red if i else (164, 44, 38), 14)
        for high in (112.0, 112.9):
            body.rod([self.lie.on(d, high, 1.0) for d in np.linspace(-175, 175, 60)], .42, red, 9)
        self.strap(body, (70, 46, 34))


class Wrecker(Foe):
    """Takes boats apart for a living: a bare scarred brow, a salt-stained cloth, a ring in the ear."""
    SKIN, SEED, ROBE, TRIM = np.array((198., 142., 106.)), 19, (86, 98, 92), (54, 62, 60)
    SKULL = jaw(.24, .30)

    def marks(self, c):
        c.stroke(np.array(((-1.4, 110.8), (-2.2, 109.0), (-3.0, 106.0), (-3.3, 104.6))), (.03, .20, .18, .03), (236, 184, 156))
        for z, y in ((-2.2, 102.6), (-1.2, 101.9), (0, 101.6), (1.2, 101.9), (2.2, 102.6)):
            c.fill(oval(z, y, .8, .55), (108, 80, 66), .22, .36)

    def gear(self, body):
        t = np.linspace(-180, 180, 80)
        for i, color in enumerate(((168, 176, 164), (140, 150, 140))):
            body.rod([self.lie.on(d, 112.3 + .8 * i + .3 * np.cos(np.radians(d)), 1.0) for d in t], .58, color, 10)
        for s in (1, -1):
            body.rod([np.array((-.4, 104.5, s * 6.7)) + (.5 * np.sin(a), .5 * np.cos(a), 0) for a in np.linspace(0, 2 * np.pi, 20)], .10, BRASS, 7)
        body.rod([self.on_trunk(z, y, .8) for z, y in ((5.2, 95.6), (2.8, 92.0), (-.4, 88.0), (-3.4, 84.0))], .46, (170, 150, 110))


class Smoke(Foe):
    """Wrapped to the eyes, and the eyes are red: too many years beside the censer."""
    SEED, ROBE, TRIM = 21, (94, 88, 98), (58, 54, 66)
    EYES = (98, 20, 20), (206, 76, 48), (126, 32, 28), (255, 184, 110)
    EYE_HIGH = .74

    def marks(self, c):
        for s in (1, -1):
            c.fill(oval(s * 2.75, 106.9, 1.9, 1.3), (96, 74, 84), .30, .45)

    def gear(self, body):
        grey = (126, 120, 130)
        self.mask(body, grey, 106.0, 99.4, .5)
        self.helmet(body, (108, 102, 114), 111.6, False, None, True)
        for i in range(3):
            self.mask(body, (116 - 8 * i, 110 - 8 * i, 120 - 8 * i), 104.6 - 1.6 * i, 103.0 - 1.6 * i, .72)
        at = self.on_trunk(0, 89.6, 1.6)
        for s in (1, -1):
            body.rod([self.on_trunk(s * 3.0, 96.0, .9), self.on_trunk(s * 2.0, 92.6, 1.1), at + (0, .6, 0)], .13, BRASS, 7)
        t, h = np.linspace(0, 2 * np.pi, 31), np.linspace(0, np.pi, 15)[:, None]
        body.sheet(np.stack(np.broadcast_arrays(at[0] + 1.2 * np.sin(h) * np.cos(t), at[1] - .6 + 1.2 * np.cos(h), at[2] + 1.35 * np.sin(h) * np.sin(t)), -1), (182, 138, 62), at - (0, .6, 0))


class Skirmisher(Foe):
    """Shoots, turns, is gone: a broad dark hat tipped low, a feather for every wager won."""
    SEED, LOCK, ROBE, TRIM = 25, 101.0, (126, 92, 56), (78, 54, 38)
    SKULL, EYE_TILT = jaw(-.06, .20), .24

    def gear(self, body):
        self.cone(body, (82, 60, 48), 11.6, 111.6, 120.8, (186, 142, 66))
        for i, color in enumerate(((240, 232, 214), (196, 74, 52), (240, 232, 214))):
            a = np.array((2.4 - 1.2 * i, 115.6, -7.0))
            body.rod([a, a + (-1.0, 2.6, -.6), a + (-2.8, 4.8 + .5 * i, -.4)], .24, color, 8)
        self.mask(body, (150, 64, 48), 103.9, 99.4, .5)
        self.strap(body, (70, 46, 34))


class Reeve(Foe):
    """No face at all: the Registry's paper, and the chancellor's seal where a mouth should be."""
    ROBE, TRIM, SEED = INK, (150, 44, 46), 27

    def gear(self, body):
        self.helmet(body, (48, 46, 58), 111.8, False, None, False)
        self.veil(body)
        self.plates(body, ((66, 64, 78), (54, 52, 64)), (168, 52, 50), 2)


class Sealbow(Foe):
    """The Registry's paper again, under a hood, with a quiver of sealed orders."""
    ROBE, TRIM, SEED = (70, 68, 82), (150, 44, 46), 29

    def gear(self, body):
        self.helmet(body, (62, 60, 74), 112.2, False, None, True)
        self.veil(body)
        self.strap(body, (126, 42, 44), -1)


class RidgeGuard(Foe):
    """Ishigane iron from crown to collar. Somewhere inside, a miner."""
    SKULL, NECK, SHOULDERS = jaw(.30, .10), (.9, 3.2, 3.3, .22, 0.), BROAD
    ROBE, TRIM, SEED = (84, 92, 104), (52, 56, 66), 33

    def gear(self, body):
        self.plates(body, (IRON, DARK), (210, 176, 96))
        self.breast(body, (IRON, DARK), (210, 176, 96))
        self.mask(body, DARK, 104.6, 99.4, .55, .35)
        self.helmet(body, IRON, 112.2)


class RidgeCaptain(RidgeGuard):
    """The same iron with the face left open, because a captain should be seen."""
    SEED, LOCK = 35, 103.6
    BROW_WIDE = (.30, .58, .56, .36, .05)

    def marks(self, c):
        for s in (1, -1):
            c.stroke(np.array(((.12, 104.26), (.9, 104.2), (1.6, 103.6), (1.9, 102.6))) * (s, 1), (.12, .36, .32, .03), (52, 46, 46))
        c.fill(np.array(((-.9, 102.5), (.9, 102.5), (.7, 101.2), (0, 100.4), (-.7, 101.2))), (52, 46, 46), .07, .85)

    def gear(self, body):
        self.plates(body, (IRON, DARK), (222, 180, 84))
        self.breast(body, (IRON, DARK), (222, 180, 84))

        def crest(b, at):                                       # a mountain in brass
            b.rod([at + (0, -.6, -2.6), at + (.3, 1.6, -1.3), at + (.3, .9, -.7), at + (.5, 3.4, 0), at + (.3, .9, .7), at + (.3, 1.6, 1.3), at + (0, -.6, 2.6)], .30, (226, 180, 80), 9)
        self.helmet(body, IRON, 112.6, True, crest)


class TideSpear(Foe):
    """Shiomi: barefoot somewhere below the picture, a wet straw hat and a patient look."""
    ROBE, TRIM, SEED, EYE_TILT = TEAL, (24, 62, 84), 37, .02
    SKIN, SKULL = np.array((206., 152., 114.)), jaw(.08, .30)
    HAIR = tones((44, 72, 92), (36, 60, 78), (29, 49, 65), (20, 34, 46), (15, 25, 34))

    def gear(self, body):
        self.cone(body, (170, 158, 118), 11.6, 111.2, 121.4, (36, 92, 116))
        self.strap(body, (150, 124, 84))


class TideCaptain(Foe):
    """A ferry-house captain: weather-white hair tied back, a coral pin, shells for every crew brought home."""
    ROBE, TRIM, SEED = (30, 92, 118), (226, 212, 180), 39
    SKIN, SKULL, FORM = np.array((204., 150., 112.)), jaw(.12, .40), nose(.15, .2, .04)
    SCALP, HAIR = (150, 156, 160), tones((214, 220, 222), (194, 201, 205), (168, 176, 182), (132, 140, 148), (104, 112, 120))
    HAIR_INK, BROW_COLOR, LOCK = (92, 100, 110), (150, 156, 162), 100.6
    CREASES = ((((1.3, 104.9), (1.7, 104.3), (1.75, 103.6)), (.01, .07, .01)), (((4.6, 107.1), (5.0, 106.8), (5.3, 106.4)), (.06, .04, .01)))

    def gear(self, body):
        for i in range(9):
            z = -4.0 + i
            at = self.on_trunk(z, 92.3 + .16 * z * z, 1.0)
            t, r = np.linspace(0, 2 * np.pi, 21), np.linspace(.01, np.pi / 2, 7)[:, None]
            body.sheet(np.stack(np.broadcast_arrays(at[0] + .30 * np.cos(r), at[1] + .62 * np.sin(r) * np.cos(t), at[2] + .42 * np.sin(r) * np.sin(t)), -1), (246, 232, 212), at - (1, 0, 0))
        pin = self.lie.on(-64, 112.4, 1.0)
        for tip in ((.3, 2.4, -.6), (.6, 1.4, -1.6), (.2, .6, -2.2), (.5, 2.0, .5)):
            body.rod([pin, pin + np.array(tip) * .5 + (.1, .1, 0), pin + tip], .20, (232, 98, 84), 8)
        self.plates(body, ((52, 118, 142), (40, 100, 124)), (232, 216, 180), 2)


class SilkBow(Foe):
    """Kurehana: a red veil to the eyes, and lashes painted for the occasion."""
    ROBE, TRIM, SEED, LOCK = WINE, (78, 26, 46), 41, 100.2
    SKIN, SHADE, SKULL = np.array((244., 212., 192.)), np.array((202., 142., 126.)), jaw(-.12, .25)
    HAIR = tones((74, 38, 50), (61, 31, 42), (50, 25, 34), (34, 17, 24), (25, 12, 17))
    EYES = (78, 24, 42), (166, 66, 84), (100, 32, 52), (240, 166, 166)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = 1.02, .76, .28, 1.2, 1.1
    BROW_WIDE = (.08, .20, .22, .14, .01)

    def gear(self, body):
        self.mask(body, (204, 64, 88), 105.3, 99.2, .45)
        self.strap(body, (76, 42, 40), -1)


class SilkCaptain(Foe):
    """Half a mask of black lacquer, over one eye, a smile under it, and nothing in the smile."""
    ROBE, TRIM, SEED, LOCK = (132, 30, 54), (228, 184, 92), 43, 98.8
    SKIN, SHADE, SKULL, FORM = np.array((246., 216., 198.)), np.array((204., 146., 132.)), jaw(-.15, .55, -.05), nose(.2, .15, -.06)
    HAIR = tones((56, 30, 44), (46, 24, 36), (37, 19, 29), (26, 13, 20), (19, 9, 14))
    EYES = (98, 62, 12), (222, 166, 48), (130, 86, 20), (255, 232, 140)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH = 1.0, .66, .34, 1.1
    MOUTH = ((.75, 103.40), (.30, 103.38), (-.35, 103.38), (-1.05, 103.86))

    def marks(self, c):
        lacquer, edge = (44, 34, 44), (236, 190, 96)
        for s in (-1,):
            outline = np.array(((.0, 107.9), (.8, 108.9), (2.4, 110.5), (5.0, 110.9), (6.3, 109.4), (5.6, 106.4), (3.9, 105.3), (1.6, 105.5), (.0, 106.5))) * (s, 1)
            c.fill(outline, lacquer, .01, 1., 1 - c.mask(np.stack((s * (2.70 + 1.72 * np.cos(a := np.linspace(0, 2 * np.pi, 60))), 107.35 + 1.12 * np.sin(a) + .34 * np.cos(a)), 1)))
            c.stroke(outline[1:], (.10, .12, .12, .12, .12, .12, .10), edge)

    def gear(self, body):
        self.plates(body, ((150, 34, 58), (120, 26, 46)), (232, 188, 96), 2)
        for i in range(5):                                      # a fan of gold pins
            a = np.radians(-50 + 25 * i)
            at = np.array((-3.4, 116.4, 0.))
            body.rod([at, at + (-.6, 4.6 * np.cos(a), 4.6 * np.sin(a))], .13, (236, 190, 96), 7)


class Runner(Foe):
    """Seventeen valleys a week and a letter that matters: a cloth round the hair, a satchel, dust to the eyebrows."""
    SKULL, FORM = jaw(-.05, .05, .05), nose(-.05, .0)
    SKIN, SEED, ROBE, TRIM = np.array((212., 162., 124.)), 57, (128, 132, 84), (226, 210, 170)
    EYE_SIZE, EYE_HIGH, EYE_TILT = 1.04, .84, .04
    BROW = ((1.0, 109.35), (2.1, 109.75), (3.6, 109.75), (4.9, 109.15))

    def marks(self, c):
        for s, z, y in ((1, 3.2, 104.0), (-1, 4.0, 103.4)):
            c.fill(oval(s * z, y, 1.1, .6), (150, 112, 84), .20, .35)

    def gear(self, body):
        t = np.linspace(-180, 180, 80)
        for i, color in enumerate(((236, 226, 200), (214, 202, 172), (236, 226, 200))):
            body.rod([self.lie.on(d, 112.0 + .8 * i + .3 * np.cos(np.radians(d)), 1.0) for d in t], .54, color, 10)
        self.strap(body, (122, 78, 48))
        self.strap(body, (150, 104, 64), -1)


class Bulwark(Foe):
    """The Registry's paper under a rim of iron. Whoever it is stands where they were put."""
    SKULL, NECK, SHOULDERS = jaw(.30, .10), (.9, 3.2, 3.3, .22, 0.), BROAD
    ROBE, TRIM, SEED = (66, 64, 80), (150, 44, 46), 47

    def gear(self, body):
        self.veil(body)
        self.breast(body, ((70, 68, 84), (54, 52, 66)), (168, 52, 50))
        self.plates(body, ((70, 68, 84), (54, 52, 66)), (168, 52, 50))
        self.helmet(body, (62, 62, 76), 112.4)


class Duellist(Foe):
    """A sword for hire: an old cut, a loose lock of hair, and no hurry at all."""
    ROBE, TRIM, SEED, LOCK = (62, 78, 92), (186, 158, 104), 51, 98.0
    SKULL, FORM = jaw(-.05, .45, .05), nose(.15, .2)
    EYE_HIGH, EYE_TILT, LASH = .60, .22, 1.0
    MOUTH = ((.95, 103.52), (.40, 103.42), (-.40, 103.40), (-1.0, 103.34))

    def marks(self, c):
        c.stroke(np.array(((1.5, 106.0), (2.6, 105.2), (3.8, 104.0), (4.6, 102.9))), (.03, .18, .17, .03), (196, 120, 104))

    def gear(self, body):
        self.strap(body, (70, 48, 40), -1)
        self.band(body, ((5.6, 95.6, 1.0), (4.6, 92.0, 1.2), (3.6, 88.0, 1.3), (2.8, 84.0, 1.3)), 1.5, .25, (150, 52, 46))
        at = np.array((-4.2, 116.0, 0.))                        # hair tied high with a red cord
        body.rod([at + (0, 0, -1.6), at + (0, .3, 1.6)], .55, (176, 48, 44), 8)


class Drummer(Foe):
    """All cheer and no sleep: a knotted band round the brow, red paint on the cheeks, a voice gone hoarse."""
    SKIN, SEED, ROBE, TRIM = np.array((206., 152., 114.)), 53, (168, 66, 46), (240, 222, 186)
    SKULL, SHOULDERS = jaw(.20, .0, .05), BROAD
    EYE_SIZE, EYE_HIGH = 1.06, .88
    MOUTH = ((1.3, 103.72), (.5, 103.30), (-.5, 103.30), (-1.3, 103.72))

    def marks(self, c):
        for s in (1, -1):
            for i in range(2):
                c.stroke(np.array(((s * 2.6, 105.2 - .8 * i), (s * 3.8, 105.5 - .8 * i), (s * 5.0, 106.1 - .8 * i))), (.05, .22, .04), (186, 50, 42))

    def gear(self, body):
        t = np.linspace(-180, 180, 80)
        for i, color in enumerate(((244, 236, 220), (196, 56, 46), (244, 236, 220))):
            body.rod([self.lie.on(d, 111.9 + .75 * i + .3 * np.cos(np.radians(d)), 1.0) for d in t], .46, color, 10)
        for s in (1, -1):                                       # the ends of the knot
            at = self.lie.on(62, 112.6, 1.3)
            body.rod([at, at + (.6, 1.7 * s, 1.3), at + (.2, 3.0 * s, 2.4)], .42, (244, 236, 220), 8)
        self.strap(body, (120, 78, 48))


class Unrested(Foe):
    """One of the dead whose name was filed away: grave-pale, hollow, lit from within, and not angry. Only lost."""
    SKIN, SHADE = np.array((178., 200., 188.)), np.array((104., 132., 126.))
    SKULL = jaw(-.10, .35, -.14)
    ROBE, TRIM, SEED, LOCK = (126, 140, 134), (84, 96, 94), 47, 97.6
    SCALP, HAIR = (92, 108, 106), tones((166, 184, 178), (146, 164, 158), (122, 140, 135), (90, 106, 102), (68, 82, 80))
    HAIR_INK, BROW_COLOR, INK = (58, 72, 72), (96, 114, 110), (40, 58, 58)
    EYES = (150, 236, 214), (214, 255, 240), (176, 246, 226), (255, 255, 255)
    EYE_SIZE, EYE_HIGH, EYE_TILT = 1.08, .88, -.18
    BROW = ((1.0, 109.9), (2.1, 109.9), (3.5, 109.45), (4.8, 108.8))
    BLUSH, MOUTH = ((110, 136, 130), .5), ((.7, 103.36), (.3, 103.42), (-.3, 103.42), (-.7, 103.34))

    def marks(self, c):
        for s in (1, -1):
            c.fill(oval(s * 2.75, 106.7, 2.0, 1.5), (70, 96, 94), .35, .42)
            c.fill(oval(s * 2.72, 107.3, .55, .6), (255, 255, 250), .12, .95)        # no pupils
        for crack in (((-4.6, 109.6), (-3.9, 108.4), (-4.3, 107.2), (-3.6, 105.0), (-4.0, 103.6)), ((3.4, 104.6), (3.0, 103.4), (3.4, 102.4)), ((1.2, 112.0), (.8, 111.0), (1.3, 110.2))):
            for a, b in zip(crack, crack[1:]):
                c.stroke(np.linspace(a, b, 14), (.05, .11, .05), (58, 82, 80))

    def gear(self, body):
        at = self.on_trunk(0, 91.0, 1.0)                        # the cord is there. The charm is not.
        for s in (1, -1):
            body.rod([self.on_trunk(s * 2.5, 96.6, .75), self.on_trunk(s * 1.7, 94.2, .85), self.on_trunk(s * .7, 92.0, .95), at + (0, -.4 * (s > 0), -.3 * s)], .11, (128, 84, 82))
