"""The first company: Gorou, Nagi, Itsuki, Fumi and Haruka."""
import numpy as np

from head_model import bezier, oval
from person import Person, jaw, nose

BRASS = (226, 176, 74)


class Gorou(Person):
    """An old guard with a broad jaw, iron-grey hair in a short topknot, a trimmed beard and the kindest eyes in the company."""
    SKIN, SHADE = np.array((222., 178., 144.)), np.array((174., 112., 86.))
    SKULL = jaw(.30, .25)
    FORM = {**Person.FORM, "bridge": .58, "tip": .70, "nose wide": .66, "wings": .12, "chin": .22, "brow": .22}
    NECK = (.9, 3.2, 3.3, .22, 0.)
    SHOULDERS = tuple((y, side * (1.0 + .20 * min(1, (98 - y) / 3)), front * 1.12, back * 1.1) for y, side, front, back in Person.SHOULDERS)
    SCALP, INK = (92, 90, 94), (40, 34, 36)
    HAIR = {"light": (142, 142, 148), "plain": (122, 122, 130), "mid": (100, 100, 108), "dark": (70, 70, 78), "under": (52, 52, 58)}
    HAIR_INK, SHINE = (40, 40, 46), {"light": ((216, 218, 222), .55)}
    HAIRLINE = ((0, 113.6), (22, 113.5), (40, 112.4), (56, 111.4), (68, 108.6), (80, 107.6), (100, 105.6), (122, 103.6), (180, 102.8))
    EYES = (52, 40, 32), (112, 88, 66), (64, 46, 34), (176, 146, 110)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = .92, .72, -.10, .72, .40
    BROW, BROW_WIDE, BROW_COLOR = ((1.0, 109.05), (2.1, 109.55), (3.6, 109.50), (5.0, 108.75)), (.30, .52, .50, .34, .05), (104, 102, 108)
    BLUSH, FRINGE = ((214, 140, 112), .22), 112.4
    MOUTH = ((1.15, 103.62), (.45, 103.42), (-.45, 103.42), (-1.15, 103.62))
    CREASES = ((((1.30, 104.95), (1.75, 104.3), (1.80, 103.6)), (.02, .09, .02)), (((4.7, 107.5), (5.15, 107.25), (5.5, 106.9)), (.07, .05, .01)), (((4.65, 107.1), (5.05, 106.8), (5.3, 106.4)), (.06, .04, .01)),
               (((.5, 111.0), (1.6, 111.15), (2.8, 110.95)), (.02, .07, .02)))

    def marks(self, c):
        grey = (134, 132, 138)
        for s in (1, -1):                                       # moustache and a beard along the jaw
            c.stroke(np.array(((.10, 104.28), (.9, 104.22), (1.6, 103.72), (2.0, 102.95))) * (s, 1), (.16, .46, .44, .05), grey)
            c.fill(np.array(((.0, 102.75), (.75, 102.72), (1.35, 102.1), (2.6, 102.0), (4.0, 103.2), (5.2, 104.9), (5.75, 106.9), (6.1, 106.9), (5.9, 104.6), (4.8, 102.4), (3.0, 100.8), (.0, 100.3))) * (s, 1), grey, .20, .62)
            for k in np.linspace(.2, 5.1, 22):
                c.stroke(np.array(((k, 102.3 + max(0, k - 1.5) * .62), (k * .97, 101.6 + max(0, k - 1.5) * .6), (k * .92, 100.9 + max(0, k - 1.5) * .55))) * (s, 1), (.02, .07, .01), (92, 90, 98), .8)

    def make_hair(self):
        hair = self.start_hair(11)
        knot = np.array((-4.6, 117.2, 0.))
        self.comb(hair, knot, (-.4, 1., 0.))
        self.knot(hair, knot, .62)
        self.tail(hair, knot + (-.4, 1.4, 0), ((0, 0, 0), (-1.0, .9, 0), (-2.4, .8, 0), (-3.2, -.5, 0)), .5, 7, .8)
        return hair

    def dress(self, body):
        robe, iron = (104, 112, 124), (74, 80, 90)
        self.robe(body, robe)
        self.collar(body, (236, 232, 224), (52, 56, 64), robe)
        for s in (1, -1):                                       # plates on the shoulders, laced in red
            for i, (y0, y1, a0, a1) in enumerate(((96.0, 92.6, 52, 112), (92.9, 89.6, 48, 116), (89.9, 86.4, 46, 118))):
                turn, y = np.radians(np.linspace(a0, a1, 30)), np.linspace(y0, y1, 12)
                body.sheet(self.trunk(s * turn[None], y[:, None], .55 + .12 * i + .35 * np.linspace(0, 1, 12)[:, None] ** 2), iron if i % 2 else (88, 95, 106), (0, 90, 0))
                for t in np.linspace(a0 + 8, a1 - 8, 5):
                    body.rod([self.trunk(s * np.radians(t), y1 + .9, .86 + .12 * i), self.trunk(s * np.radians(t), y1 + .1, .92 + .12 * i)], .12, (176, 58, 46))
        self.charm(body, 91.6)


class Nagi(Person):
    """A boat spear: sun-browned, sea-blue short hair, half-closed eyes that have already counted your money, shells on a cord."""
    SKIN, SHADE = np.array((206., 150., 112.)), np.array((150., 90., 64.))
    SKULL = jaw(.10, .55, -.05)
    FORM = nose(.28, .28, .02)
    UNEVEN = .45
    SCALP, INK = (24, 38, 52), (22, 24, 32)
    HAIR = {"light": (48, 84, 110), "plain": (40, 70, 94), "mid": (32, 56, 78), "dark": (22, 38, 54), "under": (16, 28, 40)}
    HAIR_INK, SHINE = (10, 20, 30), {"light": ((132, 196, 210), .62)}
    HAIRLINE = ((0, 112.9), (25, 112.8), (48, 111.9), (62, 110.2), (74, 108.3), (88, 107.9), (104, 105.6), (122, 103.6), (180, 102.8))
    EYES = (14, 58, 72), (46, 142, 158), (20, 78, 96), (148, 226, 222)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH = 1.0, .60, .04, .95
    BROW, BROW_COLOR = ((1.0, 109.15), (2.1, 109.35), (3.6, 109.65), (4.9, 109.45)), (28, 44, 58)
    BLUSH = (204, 118, 84), .30
    MOUTH = ((1.15, 103.40), (.45, 103.34), (-.45, 103.30), (-1.15, 103.30))

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(23)
        self.crown(hair, 107.0, 20, 1.8, 84)
        part = on(-16, 116.2, .2)
        self.fringe(hair, part, ((30, 108.3, 1.3, .34, -.05), (18, 109.0, 1.35, .48, -.05), (6, 109.5, 1.3, .32, -.04), (-6, 110.1, 1.15, .44, -.02), (40, 107.2, 1.2, .44, -.04)))
        self.fringe(hair, part, ((-28, 109.6, 1.25, .36, .05), (-38, 108.3, 1.2, .46, .06), (-47, 106.9, 1.1, .32, .05)))
        for s in (1, -1):
            self.sidelock(hair, s, 103.0 if s > 0 else 102.2, 1.15, 6.9, 2.4)
            for turn, low in ((78, 103.6), (100, 102.8), (126, 102.0), (152, 101.6)):
                hair.fall(on(s * turn, low + 2.0, .25), .78, 1.6, .55, off=.36, tone="mid" if turn > 110 else "plain", strands=1, root=.6, taper=1.0, waist=.55, flick=on(s * turn, low + 3, .4))
        return hair

    def dress(self, body):
        robe = (44, 122, 148)
        self.robe(body, robe)
        self.collar(body, (232, 236, 230), (24, 62, 84), robe)
        cord = [self.on_trunk(z, y, .95) for z, y in ((2.9, 96.3), (2.4, 94.4), (1.2, 92.6), (0, 92.0), (-1.2, 92.6), (-2.4, 94.4), (-2.9, 96.3))]
        body.rod(cord, .13, (196, 176, 134))
        for z, y in ((0, 91.7), (1.1, 92.2), (-1.1, 92.2), (1.95, 93.3), (-1.95, 93.3)):    # shells
            at = self.on_trunk(z, y, 1.25)
            t, r = np.linspace(0, 2 * np.pi, 21), np.linspace(.01, np.pi / 2, 7)[:, None]
            body.sheet(np.stack(np.broadcast_arrays(at[0] + .28 * np.cos(r), at[1] - .1 + .55 * np.sin(r) * np.cos(t), at[2] + .36 * np.sin(r) * np.sin(t)), -1), (244, 230, 208), at - (1, 0, 0))
        self.band(body, ((5.2, 95.6, .5), (3.2, 92.4, .9), (.4, 88.4, 1.0), (-2.6, 84.0, 1.0)), 1.0, .2, (150, 124, 84))


class Itsuki(Person):
    """An archer of a house of dyers: fine-boned, long wine-dark hair tied at the nape with a red thread, and a look that finds your collar crooked."""
    SKIN, SHADE = np.array((246., 216., 196.)), np.array((204., 144., 128.))
    SKULL = jaw(-.16, .60, -.07)
    FORM = nose(.22, .20, -.08)
    SCALP, INK = (54, 20, 32), (38, 16, 24)
    HAIR = {"light": (112, 42, 62), "plain": (94, 34, 52), "mid": (76, 27, 42), "dark": (52, 18, 30), "under": (38, 13, 22)}
    HAIR_INK, SHINE = (30, 8, 16), {"light": ((232, 150, 150), .62)}
    HAIRLINE = ((0, 112.9), (25, 112.8), (48, 111.9), (62, 110.2), (74, 108.3), (88, 107.9), (104, 105.6), (122, 103.6), (180, 102.8))
    EYES = (84, 20, 42), (176, 62, 88), (104, 28, 52), (246, 168, 170)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = 1.0, .68, .34, 1.05, 1.05
    BROW, BROW_WIDE, BROW_COLOR = ((1.05, 109.0), (2.2, 109.75), (3.6, 110.35), (4.9, 110.1)), (.08, .22, .24, .16, .01), (76, 28, 42)
    BLUSH = (240, 160, 150), .28
    MOUTH = ((.72, 103.30), (.30, 103.34), (-.30, 103.36), (-.80, 103.58))

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(31)
        nape = np.array((-7.6, 104.2, 0.))
        for turn, y in ((62, 109.4), (78, 107.0), (96, 106.0), (116, 105.4), (138, 105.0), (160, 104.8)):       # combed smooth to the nape
            for s in (1, -1):
                hair.sweep(((s * 12, 117.3, .15), (s * turn * .62, 115.2, .38), (s * turn, (y + 113) / 2, .42), (s * (turn + 22), y, .36)), 1.9, .5, "light" if turn % 4 else "plain", rows=34, root=.5, taper=1.2, waist=.72, end=nape + (.5, .3, s * .4))
        self.tail(hair, nape, ((0, 0, 0), (-.7, -2.5, -.8), (.3, -6.5, -2.4), (2.4, -11.0, -4.0), (4.6, -16.0, -4.6)), .9, 11, 1.25)
        part = on(6, 116.6, .2)
        self.fringe(hair, part, ((-10, 110.3, 1.15, .32, .05), (-20, 109.3, 1.25, .46, .07), (-31, 108.0, 1.25, .32, .08), (-42, 106.4, 1.15, .44, .08)), .48)
        self.fringe(hair, part, ((18, 110.0, 1.15, .32, -.05), (29, 108.8, 1.2, .44, -.06), (40, 107.2, 1.15, .32, -.06)), .48)
        self.sidelock(hair, 1, 99.6, 1.0, 5.8)
        self.sidelock(hair, -1, 98.0, 1.1, 5.9)
        return hair

    def dress(self, body):
        robe = (174, 46, 74)
        self.robe(body, robe)
        self.collar(body, (250, 240, 232), (70, 24, 42), robe)
        self.band(body, ((-5.3, 95.7, .5), (-3.2, 92.6, .9), (-.4, 88.6, 1.0), (2.6, 84.0, 1.0)), 1.15, .2, (74, 42, 40))
        for z, y, size in ((4.6, 91.2, .62), (6.3, 88.6, .50), (5.3, 86.2, .42)):                 # safflowers dyed into the cloth
            at = self.on_trunk(z, y, .34)
            for a in np.arange(0, 2 * np.pi, 2 * np.pi / 7):
                t, r = np.linspace(0, 2 * np.pi, 13), np.array((.0, .34))[:, None] * size
                petal = np.stack(np.broadcast_arrays(at[0] - .02 * r, at[1] + np.cos(a) * size * .55 + r * np.cos(t), at[2] + np.sin(a) * size * .55 + r * np.sin(t)), -1)
                body.sheet(petal, (246, 196, 120), at - (1, 0, 0))
        self.charm(body, 91.8)


class Fumi(Person):
    """A healer of sixty who has heard every excuse: white hair in a soft knot, spectacles of brass, a lantern-yellow robe and shawl."""
    SKIN, SHADE = np.array((238., 202., 178.)), np.array((190., 130., 108.))
    SKULL = jaw(.12, -.10, .07)
    FORM = nose(.10, .05, .08)
    SCALP, INK = (190, 184, 180), (52, 40, 42)
    HAIR = {"light": (236, 232, 228), "plain": (220, 215, 212), "mid": (198, 192, 190), "dark": (168, 160, 160), "under": (138, 130, 132)}
    HAIR_INK, SHINE, RIM = (124, 112, 116), {"light": ((255, 255, 252), .6)}, .55
    HAIRLINE = ((0, 113.0), (25, 112.9), (48, 111.9), (62, 110.2), (74, 108.3), (88, 107.9), (104, 105.6), (122, 103.6), (180, 102.8))
    EYES = (70, 52, 22), (158, 124, 56), (92, 66, 28), (236, 208, 130)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = 1.0, .78, -.14, .78, .46
    BROW, BROW_WIDE, BROW_COLOR = ((1.05, 109.5), (2.1, 110.05), (3.5, 110.0), (4.8, 109.2)), (.12, .26, .26, .16, .02), (176, 166, 166)
    BLUSH, FRINGE = ((234, 142, 122), .40), 111.2
    MOUTH = ((1.05, 103.72), (.45, 103.42), (-.45, 103.42), (-1.05, 103.72))
    CREASES = ((((1.35, 104.85), (1.75, 104.35), (1.85, 103.75)), (.01, .07, .01)), (((4.6, 107.0), (5.0, 106.75), (5.3, 106.4)), (.06, .04, .01)), (((1.7, 105.75), (2.7, 105.5), (3.7, 105.7)), (.01, .05, .01)))

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(41)
        knot = np.array((-5.4, 116.6, 0.))
        self.comb(hair, knot, (-.45, 1., 0.), layers=((14, 0.), (20, 2.4)))
        self.knot(hair, knot, 1.02)
        part = on(0, 116.4, .2)
        self.fringe(hair, part, ((-16, 111.9, 1.5, .34, .10), (-32, 110.4, 1.6, .46, .14), (-48, 108.2, 1.4, .34, .14)), .5)
        self.fringe(hair, part, ((16, 111.9, 1.5, .34, -.10), (32, 110.4, 1.6, .46, -.14), (48, 108.2, 1.4, .34, -.14)), .5)
        for s in (1, -1):
            self.sidelock(hair, s, 104.0, .62, 6.3, 2.2, 66)
        return hair

    def dress(self, body):
        robe, shawl = (226, 180, 86), (246, 226, 184)
        self.robe(body, robe)
        self.collar(body, (250, 246, 238), (150, 84, 52), robe)
        for s in (1, -1):                                       # the shawl, loose over both shoulders
            turn, y = np.radians(np.linspace(34, 178, 60)), np.linspace(97.0, 84.0, 50)
            fold = .22 * np.sin(np.degrees(turn)[None] * .16 + y[:, None] * .9)
            edge = np.radians(34 + 9 * np.sin((y - 84) * .5))[:, None]
            body.sheet(self.trunk(s * np.maximum(turn[None], edge), y[:, None], .75 + fold), shawl, (0, 90, 0))
        self.charm(body, 91.4)
        for s in (1, -1):                                       # spectacles
            t = np.linspace(0, 2 * np.pi, 49)
            ring = np.array([self.skin_at(s * (2.72 + 1.72 * np.cos(a)), 107.1 + 1.42 * np.sin(a), 0) for a in t])
            ring[:, 0] = ring[:, 0] * .15 + 9.75 * .85 - .10 * np.abs(ring[:, 2])
            body.rod(ring, .085, BRASS, 8)
            body.rod([(ring[:, 0].min(), 107.2, s * 4.45), (5.0, 107.2, s * 6.2), (.2, 107.0, s * 6.6)], .08, BRASS, 8)
        body.rod([(9.45, 107.3, 1.05), (9.75, 107.55, 0), (9.45, 107.3, -1.05)], .085, BRASS, 8)


class Haruka(Person):
    """A rider off the open plains: freckled, wind-tangled chestnut hair in a high tail, a scarf against the dust, and a grin."""
    SKIN, SHADE = np.array((232., 186., 148.)), np.array((182., 116., 84.))
    SKULL = jaw(.13, -.38, .08)
    FORM = nose(-.28, -.18, .04)
    SCALP, INK = (64, 36, 20), (40, 24, 18)
    HAIR = {"light": (152, 88, 46), "plain": (130, 73, 38), "mid": (106, 58, 30), "dark": (72, 38, 20), "under": (52, 27, 15)}
    HAIR_INK, SHINE = (44, 20, 10), {"light": ((246, 190, 116), .62)}
    HAIRLINE = ((0, 112.9), (25, 112.8), (48, 111.9), (62, 110.2), (74, 108.3), (88, 107.9), (104, 105.6), (122, 103.6), (180, 102.8))
    EYES = (36, 66, 20), (104, 158, 52), (54, 92, 28), (206, 236, 128)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH = 1.26, 1.10, -.04, .9
    BROW, BROW_COLOR = ((.95, 109.25), (2.1, 110.0), (3.5, 110.35), (4.9, 109.85)), (92, 50, 26)
    BLUSH = (236, 142, 106), .44
    MOUTH = ((1.35, 103.98), (.60, 103.42), (-.60, 103.42), (-1.35, 103.98))

    def marks(self, c):
        dice = np.random.default_rng(4)
        for _ in range(70):
            z, y = dice.normal(0, 2.3), 105.5 + dice.normal(0, .34)
            if .5 < abs(z) < 4.6:
                c.fill(oval(z, y, *dice.uniform(.05, .085, 2), 14), (186, 116, 74), .008, .7)
        top = bezier(((1.35, 103.98), (.5, 103.50), (-.5, 103.50), (-1.35, 103.98)), 40)                                       # the grin
        low = bezier(((-1.35, 103.98), (-.7, 102.72), (.7, 102.72), (1.35, 103.98)), 40)
        open_mouth = np.concatenate((top, low))
        c.fill(open_mouth, (150, 62, 54), .01)
        c.fill(np.concatenate((top, top[::-1] - (0, .24))), (255, 252, 246), .005, 1., c.mask(open_mouth))
        c.stroke(low, (.02, .08, .02), (120, 50, 42))

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(59)
        knot = np.array((-5.6, 117.0, 0.))
        self.comb(hair, knot, (-.5, 1., 0.))
        self.knot(hair, knot, .5)
        self.tail(hair, knot + (-.3, .9, 0), ((0, 0, 0), (-2.0, 1.8, .6), (-4.6, .8, 1.8), (-6.0, -4.0, 3.2), (-5.4, -10.0, 4.4)), 1.3, 13, 1.5)
        part = on(-4, 116.4, .2)
        self.fringe(hair, part, ((26, 109.5, 1.3, .40, -.03), (14, 110.0, 1.25, .54, -.02), (2, 109.6, 1.2, .38, .02), (-10, 110.2, 1.25, .54, .03), (-22, 109.4, 1.3, .40, .04), (-35, 108.2, 1.25, .52, .05), (38, 108.2, 1.25, .50, -.04)))
        for s, low in ((1, 102.6), (-1, 101.6)):
            self.sidelock(hair, s, low, 1.0, 7.3, 2.2)
            hair.sweep(((s * 70, 110.6, .3), (s * 78, 107.6, .5)), .6, .3, "plain", rows=26, root=.3, end=(1.4, low + 2.6, s * 8.0))
        for turn, tip in ((20, 1.6), (-14, 2.0), (-36, 1.5), (44, 1.4)):
            a = on(turn, 116.0, .2)
            hair.lock([a, a + (.3, 1.0, .2), a + (1.2, tip, .5 if turn > 0 else -.5)], .3, .16, "light", rows=20, body=self.lie.middle, shine=False)
        return hair

    def dress(self, body):
        robe, scarf = (96, 146, 70), (222, 142, 66)
        self.robe(body, robe)
        self.collar(body, (244, 240, 226), (54, 84, 42), robe)
        for i, (high, off, color) in enumerate(((98.1, 1.5, scarf), (97.0, 1.9, (206, 120, 54)))):       # a scarf against the dust, wound twice
            t = np.linspace(np.pi, 3 * np.pi, 40)
            body.rod(np.stack((.3 + (3.2 + off) * np.cos(t), high - 1.5 * np.clip(np.cos(t), 0, 1) - .2 * np.sin(t + i), (3.3 + off) * np.sin(t)), 1), .95, color, 14)
        self.band(body, ((-5.3, 95.4, .6), (-3.0, 92.4, .95), (-.2, 88.6, 1.0), (2.8, 84.0, 1.0)), .9, .2, (126, 84, 50))
        self.charm(body, 90.6)
