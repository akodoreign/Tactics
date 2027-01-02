"""People of the Low Fields, who join in part two."""
import numpy as np

from head_model import oval
from joined import PLAIN_LINE, tones
from person import Person, jaw, nose

WORN = ((0, 113.5), (22, 113.5), (40, 112.5), (56, 111.0), (68, 108.6), (80, 107.6), (100, 105.6), (122, 103.6), (180, 102.8))


class Kiyo(Person):
    """A ditch-keeper who trusts a spade and a count of days: sun-browned, chestnut hair in one thick plait, freckles, level green eyes, a cloth over the hair."""
    SKIN, SHADE = np.array((218., 166., 126.)), np.array((160., 104., 76.))
    SKULL, FORM = jaw(-.02, .10, .04), nose(-.02, .05, .02)
    SCALP, INK = (70, 42, 28), (44, 28, 24)
    HAIR = tones((150, 96, 62), (126, 78, 50), (102, 62, 40), (74, 44, 30), (54, 32, 22))
    HAIR_INK, SHINE = (34, 20, 14), {"light": ((232, 186, 136), .5)}
    HAIRLINE = PLAIN_LINE
    EYES = (40, 66, 36), (104, 142, 78), (60, 90, 48), (198, 224, 156)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = 1.06, .80, .08, 1.0, .75
    BROW, BROW_WIDE, BROW_COLOR = ((1.0, 109.2), (2.2, 109.5), (3.7, 109.75), (4.9, 109.35)), (.12, .32, .32, .18, .02), (92, 56, 38)
    BLUSH, FRINGE = ((216, 118, 88), .34), 111.0
    MOUTH = ((1.0, 103.40), (.40, 103.44), (-.40, 103.44), (-1.0, 103.40))

    def marks(self, c):
        for z, y in ((1.9, 105.6), (2.7, 105.9), (3.3, 105.3), (2.3, 105.0), (3.9, 105.8), (.5, 106.1)):
            for s in (1, -1):
                c.fill(oval(s * z, y, .11, .10), (168, 104, 72), .03, .55)

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(307)
        self.crown(hair, 106.0, 22, 1.7, 88)
        part = on(10, 115.6, .2)
        self.fringe(hair, part, ((-10, 109.4, 1.3, .42, .05), (-24, 108.2, 1.3, .36, .06), (-38, 106.6, 1.2, .46, .07), (24, 109.0, 1.2, .38, -.05), (40, 107.0, 1.1, .44, -.06)))
        self.sidelock(hair, 1, 101.6, .9, 6.2, 2.6)
        for i in range(8):                                      # the plait, forward over the left shoulder
            y, turn = 101.0 - 2.35 * i, (-1) ** i
            a = np.array((-1.0 + .9 * i, y + 1.5, -6.6 - .2 * i)) if i < 2 else np.array((1.4, 97.5, -7.1)) if i == 2 else np.array((3.2, 95.5, -6.9)) if i == 3 else self.on_trunk(-6.4 + .2 * i, 93.4 - 2.3 * (i - 4), 1.7)
            for side in (1, -1):
                hair.lock([a + (0, .5, side * .8), a + (.9, -.5, side * 1.15), a + (.9, -1.8, side * .6), a + (.3, -2.9, -side * .25)], 1.15, .8, "plain" if side == turn else "mid", rows=18, body=np.array((-3., y, -5.)), taper=.9, waist=.3, root=.8, shine=False)
        return hair

    def dress(self, body):
        robe = (94, 122, 96)
        self.robe(body, robe)
        self.collar(body, (236, 226, 202), (150, 92, 54), robe)
        t = np.linspace(-118, 118, 90)                          # a faded cloth over the hair, tied behind
        for i, color in enumerate(((206, 112, 72), (222, 134, 90), (206, 112, 72), (190, 98, 62))):
            body.rod([self.lie.on(d, 112.3 + .85 * i + .5 * np.cos(np.radians(d)) * (1 - .1 * i), .95 - .06 * i) for d in t], .58, color, 10)
        for s in (1, -1):                                       # sleeves tied back with a cord
            self.band(body, ((s * 6.4, 95.2, .6), (s * 4.0, 91.6, 1.0), (s * .6, 88.0, 1.1), (-s * 2.6, 84.0, 1.1)), .55, .22, (226, 214, 184))
        self.charm(body, 92.2)


class Sode(Person):
    """Headwoman of the Low Fields: iron-grey hair pinned up with a planting peg, a brow that has done sums at night, tired brown eyes that do not look away."""
    SKIN, SHADE = np.array((210., 158., 122.)), np.array((152., 98., 74.))
    SKULL = jaw(.10, .20, .02)
    FORM = {**nose(.06, .15, .06), "brow": .10}
    SCALP, INK = (92, 92, 98), (48, 38, 40)
    HAIR = tones((178, 180, 188), (150, 152, 162), (124, 126, 136), (92, 94, 104), (68, 70, 80))
    HAIR_INK, SHINE = (46, 46, 56), {"light": ((238, 240, 246), .5)}
    HAIRLINE = WORN
    EYES = (56, 36, 24), (126, 88, 56), (74, 50, 34), (208, 168, 120)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = .98, .66, .02, .85, .5
    BROW, BROW_WIDE, BROW_COLOR = ((1.0, 109.0), (2.2, 109.6), (3.7, 109.9), (5.0, 109.3)), (.16, .36, .36, .22, .03), (104, 104, 112)
    BLUSH, FRINGE = ((196, 112, 90), .18), 112.2
    MOUTH = ((1.15, 103.20), (.45, 103.42), (-.45, 103.42), (-1.15, 103.20))
    CREASES = ((((1.5, 105.0), (1.95, 104.4), (2.05, 103.7)), (.02, .08, .02)), (((4.7, 107.2), (5.1, 107.0), (5.5, 106.6)), (.07, .05, .01)), (((-.5, 110.0), (-.35, 110.6)), (.05, .02)), (((1.8, 105.8), (2.7, 105.6), (3.6, 105.9)), (.01, .06, .01)))

    def make_hair(self):
        hair = self.start_hair(353)
        knot = np.array((-4.4, 117.2, 0.))
        self.comb(hair, knot, (-.4, 1., 0.))
        self.knot(hair, knot, .8)
        for s in (1, -1):
            self.sidelock(hair, s, 102.4, .55, 6.2, 1.8, 78)
        return hair

    def dress(self, body):
        robe = (74, 78, 104)
        self.robe(body, robe)
        self.collar(body, (226, 216, 196), (168, 140, 84), robe)
        at = np.array((-4.2, 118.2, 0.))                        # a planting peg for a hairpin
        body.rod([at + (0, -.6, -4.8), at + (0, .2, 0), at + (0, 1.0, 4.8)], .36, (150, 108, 66), 9)
        for s in (1, -1):
            self.band(body, ((s * 6.0, 95.6, .6), (s * 5.2, 91.6, .9), (s * 4.6, 88.0, 1.0), (s * 4.2, 84.0, 1.0)), 2.2, .25, (116, 92, 70))
        self.charm(body, 92.0)


class Chota(Person):
    """A drummer who has never once come in on time and would follow you anywhere: round cheeks, ginger tufts, ears, a smile a little too early."""
    SKIN, SHADE = np.array((238., 190., 154.)), np.array((188., 122., 94.))
    SKULL = jaw(.24, -.25, .12)
    FORM = nose(-.10, -.10, .10)
    SHOULDERS = tuple((y, side * (1.0 + .10 * min(1, (98 - y) / 3)), front * 1.14, back * 1.1) for y, side, front, back in Person.SHOULDERS)
    SCALP, INK = (110, 54, 26), (56, 30, 20)
    HAIR = tones((226, 134, 66), (200, 108, 50), (168, 84, 38), (122, 58, 28), (90, 42, 22))
    HAIR_INK, SHINE = (70, 32, 16), {"light": ((255, 214, 150), .5)}
    HAIRLINE = PLAIN_LINE
    EYES = (40, 44, 78), (96, 112, 168), (54, 62, 104), (190, 206, 246)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = 1.14, .96, -.08, .85, .45
    BROW, BROW_WIDE, BROW_COLOR = ((1.0, 110.0), (2.2, 110.5), (3.6, 110.4), (4.8, 109.6)), (.14, .36, .36, .20, .02), (150, 76, 36)
    BLUSH, FRINGE = ((240, 130, 100), .46), 111.2
    MOUTH = ((1.5, 104.02), (.6, 103.36), (-.6, 103.36), (-1.5, 104.02))

    def marks(self, c):
        for s in (1, -1):
            c.fill(oval(s * 3.5, 104.8, 1.3, .8), (240, 128, 100), .5, .30)

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(331)
        self.crown(hair, 107.2, 24, 1.8, 92)
        part = on(-4, 116.0, .2)
        self.fringe(hair, part, ((0, 110.4, 1.3, .7, .05), (-14, 109.8, 1.3, .8, .08), (-28, 108.8, 1.2, .6, .08), (14, 110.0, 1.3, .8, -.07), (28, 108.9, 1.2, .6, -.08), (42, 107.6, 1.1, .7, -.05), (-42, 107.6, 1.1, .7, .05)))
        for turn, high in ((-30, 3.0), (8, 3.8), (44, 2.6), (150, 2.8), (200, 3.2)):                     # tufts that no comb has ever settled
            a = on(turn, 116.6, .1)
            way = a - np.array((1., 108., 0.))
            way = way / np.linalg.norm(way)
            hair.lock([a, a + way * high * .5 + (.3, .5, .2), a + way * high + (.8, .1, .5)], 1.0, .5, "plain", rows=18, body=np.array((1., 108., 0.)), taper=1.2, waist=.4, root=.8)
        for s in (1, -1):
            self.sidelock(hair, s, 104.2, .9, 6.4, 1.6)
        return hair

    def dress(self, body):
        robe = (232, 176, 72)
        self.robe(body, robe)
        self.collar(body, (244, 238, 222), (70, 98, 148), robe)
        t = np.linspace(-180, 180, 80)
        for i, color in enumerate(((70, 98, 148), (238, 232, 214), (70, 98, 148))):
            body.rod([self.lie.on(d, 112.1 + .7 * i + .3 * np.cos(np.radians(d)), 1.0) for d in t], .44, color, 10)
        self.band(body, ((5.3, 95.5, .6), (3.0, 92.4, .95), (.2, 88.6, 1.0), (-2.8, 84.0, 1.0)), 1.3, .2, (150, 60, 48))
        for s, lean in ((1, .3), (-1, -.3)):                    # drumsticks in the collar
            at = self.on_trunk(-3.4 + .9 * s, 91.6, 1.4)
            body.rod([at, at + (.5, 5.6, lean)], .30, (226, 196, 140), 8)
        self.charm(body, 92.0)
