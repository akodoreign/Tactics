"""Those who join along the road, and Chancellor Uzen."""
import numpy as np

from company import BRASS
from head_model import bezier, oval
from person import Person, jaw, nose

PLAIN_LINE = ((0, 112.9), (25, 112.8), (48, 111.9), (62, 110.2), (74, 108.3), (88, 107.9), (104, 105.6), (122, 103.6), (180, 102.8))


def tones(light, plain, mid, dark, under):
    return {"light": light, "plain": plain, "mid": mid, "dark": dark, "under": under}


class Rokuta(Person):
    """A harpooner who haggles: sunburnt, a striped cloth tied round the head, a gold tooth's worth of smile and one raised brow."""
    SKIN, SHADE = np.array((204., 144., 102.)), np.array((148., 86., 58.))
    SKULL = jaw(.22, .35, -.03)
    FORM = nose(.15, .22, .12)
    UNEVEN = .55
    SCALP, INK = (36, 28, 24), (28, 22, 22)
    HAIR = tones((66, 52, 44), (54, 42, 36), (44, 34, 30), (30, 23, 20), (22, 17, 15))
    HAIR_INK, SHINE = (14, 10, 8), {"light": ((186, 150, 116), .5)}
    HAIRLINE = PLAIN_LINE
    EYES = (40, 54, 40), (98, 128, 92), (52, 72, 52), (186, 210, 160)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = .98, .74, .06, .80, .55
    BROW_WIDE, BROW_COLOR = (.18, .42, .44, .28, .03), (40, 30, 26)
    BLUSH, FRINGE = ((204, 108, 74), .34), 111.0
    MOUTH = ((1.45, 104.05), (.60, 103.52), (-.50, 103.40), (-1.05, 103.48))

    def marks(self, c):
        for z, y in ((-2.2, 102.6), (-1.5, 102.0), (1.4, 102.0), (2.2, 102.6), (0, 101.6), (-.8, 101.7), (.8, 101.7), (-3.0, 103.3), (3.0, 103.3)):
            c.fill(oval(z, y, .75, .5), (118, 84, 66), .22, .30)                                   # unshaven
        c.stroke(np.array(((3.1, 110.45), (3.5, 109.9), (3.7, 109.0))), (.02, .16, .02), (232, 184, 150))   # a scar through the brow

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(61)
        self.crown(hair, 106.2, 20, 1.7, 88)
        part = on(0, 115.0, .2)
        self.fringe(hair, part, ((-30, 109.2, 1.2, .30, .05), (-42, 107.6, 1.1, .40, .05), (32, 109.6, 1.2, .30, -.05), (44, 107.8, 1.1, .40, -.05), (-16, 110.6, 1.0, .36, .03)))
        return hair

    def dress(self, body):
        robe = (36, 104, 128)
        self.robe(body, robe)
        self.collar(body, (226, 214, 186), (196, 92, 54), robe)
        t = np.linspace(0, 2 * np.pi, 90)                       # the head cloth, its knot over one ear
        for i, (high, color) in enumerate(((112.4, (232, 222, 200)), (113.0, (196, 92, 54)), (113.6, (232, 222, 200)))):
            path = np.array([self.lie.on(np.degrees(a), high + .35 * np.cos(a) - .5 * (1 - np.cos(a)), .95) for a in t])
            body.rod(path, .46, color, 10)
        at = self.lie.on(-62, 112.4, 1.2)
        for tip in ((1.2, -2.6, -1.4), (.2, -3.4, -.6)):
            body.rod([at, at + np.array(tip) * .5 + (0, .3, -.5), at + np.array(tip)], .34, (232, 222, 200), 9)
        ring = self.skin_at(0, 100, 0) * 0 + (-.4, 104.6, -6.7)
        body.rod([ring + (.42 * np.sin(a), .42 * np.cos(a), 0) for a in np.linspace(0, 2 * np.pi, 20)], .09, BRASS, 7)
        body.rod([self.on_trunk(z, y, .8) for z, y in ((5.0, 95.6), (2.6, 92.0), (-.6, 88.0), (-3.6, 84.0))], .42, (176, 152, 108))   # his line, coiled over a shoulder
        body.rod([self.on_trunk(z, y, .9) for z, y in ((5.9, 95.2), (3.5, 91.4), (.4, 87.4), (-2.6, 83.6))], .42, (158, 134, 92))
        self.charm(body, 91.9)


class Sumire(Person):
    """A courteous twin-blade who forgets nothing: violet-black hair cut straight at the jaw, a painted lip, a small closed smile."""
    SKIN, SHADE = np.array((248., 220., 204.)), np.array((208., 148., 138.))
    SKULL = jaw(-.18, .10, .05)
    FORM = nose(.0, -.10, -.08)
    SCALP, INK = (36, 22, 44), (34, 18, 34)
    HAIR = tones((78, 52, 96), (64, 42, 80), (52, 34, 66), (36, 22, 46), (26, 16, 34))
    HAIR_INK, SHINE = (18, 8, 26), {"light": ((206, 170, 226), .62)}
    HAIRLINE = PLAIN_LINE
    EYES = (62, 32, 96), (132, 86, 176), (78, 44, 116), (222, 184, 246)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = 1.08, .84, .16, 1.15, 1.0
    BROW, BROW_WIDE, BROW_COLOR = ((1.05, 109.45), (2.2, 110.0), (3.6, 110.15), (4.8, 109.6)), (.06, .18, .20, .12, .01), (52, 32, 62)
    BLUSH = (244, 150, 156), .32
    MOUTH = ((.95, 103.66), (.40, 103.44), (-.40, 103.44), (-.95, 103.66))

    def marks(self, c):
        lips = np.concatenate((bezier(((.85, 103.58), (.35, 103.86), (0, 103.62), (-.35, 103.86), (-.85, 103.58)), 30), bezier(((-.85, 103.58), (-.3, 103.10), (.3, 103.10), (.85, 103.58)), 30)))
        c.fill(lips, (196, 62, 78), .02, .85)
        c.fill(oval(-2.0, 102.9, .07, .07, 16), (70, 34, 44), .005, .9)

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(71)
        for i, turn in enumerate(np.arange(54, 308, 11)):       # cut in one line at the jaw
            hair.fall(on(turn, 104.2, .55), .80, 1.9, .58, off=.36 + .10 * (i % 2), tone="light" if i % 2 else "plain", strands=0, root=.6, taper=.6, waist=.9, blunt=.8, flick=None)
        for s in (1, -1):
            for turn, low, x in ((58, 101.7, 3.9), (70, 101.5, 2.6), (84, 101.4, 1.0), (100, 101.3, -.8), (118, 101.3, -2.6), (138, 101.4, -4.4), (160, 101.6, -5.8)):
                r = np.radians(turn)
                hair.sweep(((s * 10, 117.2, .1), (s * turn * .7, 115.4, .42), (s * turn, 111.0, .50), (s * turn, 106.4, .55)), 1.9, .5, "light" if turn % 4 else "plain", rows=34, root=.35, taper=.5, waist=.92, blunt=.85, end=(x + .3, low, s * 7.2 * np.sin(r) ** .6))
        part = on(0, 116.6, .2)
        self.fringe(hair, part, tuple((turn, 109.35, 1.35, .32 + .1 * (i % 2), 0.) for i, turn in enumerate(range(-44, 50, 11))), .48)
        return hair

    def dress(self, body):
        robe = (150, 42, 78)
        self.robe(body, robe)
        self.collar(body, (250, 242, 240), (74, 48, 96), robe)
        for s in (1, -1):                                       # the hilts of both knives at her back
            a = np.array((-3.6, 95.4, s * 4.6))
            body.rod([a, a + (-.6, 4.0, s * 2.0)], .36, (58, 40, 66))
            body.rod([a + (-.55, 3.7, s * 1.85), a + (-.66, 4.4, s * 2.2)], .46, BRASS)
        pin = self.lie.on(-58, 112.6, 1.0)
        for a in np.arange(0, 2 * np.pi, 2 * np.pi / 5):        # a violet over one ear
            body.rod([pin + (.15, 0, -.1), pin + (.35, .62 * np.cos(a), .62 * np.sin(a))], .28, (176, 128, 214), 9)
        body.rod([pin + (.2, 0, -.1), pin + (.55, 0, -.1)], .2, (250, 220, 120), 9)
        self.charm(body, 91.8)


class Hatsu(Person):
    """A shieldbearer out of the mines who feeds people whether they like it or not: broad, warm, hair under a kerchief, sleeves tied back."""
    SKIN, SHADE = np.array((226., 176., 142.)), np.array((174., 108., 82.))
    SKULL = jaw(.32, -.05, .10)
    FORM = nose(.0, .10, .12)
    SHOULDERS = tuple((y, side * (1.0 + .15 * min(1, (98 - y) / 3)), front * 1.14, back * 1.1) for y, side, front, back in Person.SHOULDERS)
    SCALP, INK = (54, 34, 26), (38, 24, 22)
    HAIR = tones((112, 72, 50), (96, 60, 42), (78, 49, 35), (54, 33, 24), (40, 24, 18))
    HAIR_INK, SHINE = (32, 16, 10), {"light": ((220, 168, 122), .5)}
    HAIRLINE = PLAIN_LINE
    EYES = (64, 38, 22), (140, 88, 50), (80, 48, 28), (222, 170, 110)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = 1.02, .86, -.06, .85, .55
    BROW, BROW_WIDE, BROW_COLOR = ((1.0, 109.05), (2.1, 109.55), (3.6, 109.75), (5.0, 109.25)), (.20, .42, .42, .28, .03), (72, 44, 32)
    BLUSH, FRINGE = ((232, 128, 98), .46), 111.2
    MOUTH = ((1.25, 103.80), (.50, 103.44), (-.50, 103.44), (-1.25, 103.80))
    CREASES = ((((1.40, 104.8), (1.78, 104.3), (1.85, 103.8)), (.01, .06, .01)),)

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(83)
        knot = np.array((-7.2, 110.4, 0.))
        self.comb(hair, knot, (-1., .2, 0.))
        self.knot(hair, knot, 1.0)
        part = on(10, 115.0, .2)
        self.fringe(hair, part, ((-14, 111.2, 1.3, .34, .08), (-28, 109.9, 1.3, .46, .10), (-42, 108.0, 1.2, .34, .10), (26, 110.9, 1.2, .34, -.07), (40, 108.6, 1.2, .44, -.08)))
        for s in (1, -1):
            self.sidelock(hair, s, 103.4, .75, 6.5, 2.4, 66)
        return hair

    def dress(self, body):
        robe, cloth = (110, 116, 124), (206, 84, 62)
        self.robe(body, robe)
        self.collar(body, (238, 230, 216), (70, 74, 82), robe)
        self.apron(body, (150, 128, 98), (116, 94, 68))
        turn, rise = np.radians(np.linspace(-118, 118, 70)), np.linspace(0, 1, 14)         # the kerchief
        grid = np.array([[self.lie.on(np.degrees(a), 112.7 + 3.1 * r + 1.1 * np.cos(a) - 1.1, .85 + .25 * np.sin(np.pi * r)) for a in turn] for r in rise])
        body.sheet(grid, cloth, self.lie.middle)
        for r in (.18, .82):
            body.rod([self.lie.on(np.degrees(a), 112.7 + 3.1 * r + 1.1 * np.cos(a) - 1.1, 1.05) for a in turn], .10, (244, 220, 180), 7)


class Jinpachi(Person):
    """A ward-caster sure that all will end badly, and delighted about it: ash-blond tufts in all directions, paper charms, tired eyes, a crooked smile."""
    SKIN, SHADE = np.array((240., 206., 180.)), np.array((194., 134., 112.))
    SKULL = jaw(-.06, .67, -.09)
    FORM = nose(.30, .18, .0)
    UNEVEN = .30
    SCALP, INK = (128, 104, 72), (48, 36, 34)
    HAIR = tones((206, 176, 124), (186, 156, 106), (160, 132, 90), (122, 98, 66), (94, 74, 50))
    HAIR_INK, SHINE, RIM = (84, 60, 36), {"light": ((255, 240, 196), .6)}, .65
    HAIRLINE = PLAIN_LINE
    EYES = (60, 74, 86), (128, 152, 164), (78, 96, 108), (214, 232, 234)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = 1.04, .76, -.16, .82, .36
    BROW, BROW_WIDE, BROW_COLOR = ((.95, 109.95), (2.0, 110.05), (3.4, 109.75), (4.7, 109.0)), (.12, .30, .30, .20, .02), (140, 112, 74)
    BLUSH = (232, 146, 124), .26
    MOUTH = ((1.35, 104.0), (.50, 103.42), (-.50, 103.34), (-1.05, 103.44))

    def marks(self, c):
        for s in (1, -1):                                       # he has not slept since he read the omens
            c.fill(oval(s * 2.75, 105.55, 1.15, .22), (150, 100, 110), .10, .42)

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(97)
        dice = np.random.default_rng(5)
        self.crown(hair, 107.4, 22, 1.7, 86)
        for turn in np.arange(-170, 180, 24):                   # tufts that no comb has beaten
            a = on(turn, dice.uniform(112.5, 116.2), .1)
            out = (a - self.lie.middle) / np.linalg.norm(a - self.lie.middle)
            side = np.array((-np.sin(np.radians(turn)), 0, np.cos(np.radians(turn)))) * dice.choice((-1, 1))
            for k in (1, .72):
                hair.lock([a - out * .1, a + out * .55 * k + side * .7, a + out * 1.0 * k + side * 1.7 * k, a + out * 1.25 * k + side * 2.9 * k + (0, -.3, 0)], 1.0 * k, .42, "light" if k == 1 else "plain", rows=26, taper=1.0, waist=.35, root=.8, shine=False)
        part = on(-12, 116.3, .2)
        self.fringe(hair, part, ((28, 109.4, 1.35, .44, -.05), (16, 110.2, 1.2, .62, -.03), (4, 109.2, 1.3, .40, -.02), (-9, 110.4, 1.2, .62, .02), (-22, 109.3, 1.35, .44, .04), (-35, 108.3, 1.25, .58, .06), (40, 108.0, 1.25, .56, -.05)))
        for s in (1, -1):
            self.sidelock(hair, s, 103.0, .95, 7.4, 2.4)
        return hair

    def dress(self, body):
        robe = (232, 188, 98)
        self.robe(body, robe)
        self.collar(body, (250, 246, 238), (92, 74, 120), robe)
        for z, y, lean in ((-4.5, 93.2, .2), (-5.6, 91.0, -.25), (4.9, 92.6, .1), (3.9, 89.4, -.2), (-3.3, 89.2, .1)):    # wards pinned on, in case
            at = self.on_trunk(z, y, .45)
            a, b = np.meshgrid(np.linspace(-.55, .55, 5), np.linspace(-1.25, 1.25, 7))
            p = np.stack((at[0] + .12 * np.cos(b), at[1] + b * np.cos(lean) + a * np.sin(lean), at[2] + a * np.cos(lean) - b * np.sin(lean)), -1)
            body.sheet(p, (252, 248, 232), at - (2, 0, 0))
            for k in (-.7, -.2, .3, .75):
                body.rod([(at[0] + .2, at[1] + k + .1, at[2] - .24 - k * np.sin(lean)), (at[0] + .2, at[1] + k - .05, at[2] + .26 - k * np.sin(lean))], .07, (190, 48, 40), 6)
        self.charm(body, 91.5)


class Suzu(Person):
    """A horse archer who means every word and aims at none of it: two short tails, sunny eyes, a grass stem's worth of green."""
    SKIN, SHADE = np.array((240., 198., 164.)), np.array((192., 126., 98.))
    SKULL = jaw(.06, -.50, .10)
    FORM = nose(-.34, -.24, .0)
    SCALP, INK = (40, 32, 24), (38, 26, 22)
    HAIR = tones((86, 70, 52), (72, 58, 43), (58, 47, 35), (40, 31, 23), (29, 22, 17))
    HAIR_INK, SHINE = (20, 14, 8), {"light": ((220, 196, 142), .6)}
    HAIRLINE = PLAIN_LINE
    EYES = (98, 60, 14), (222, 160, 46), (128, 80, 22), (255, 232, 134)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH = 1.34, 1.10, .02, .95
    BROW, BROW_COLOR = ((1.0, 109.75), (2.1, 110.4), (3.4, 110.55), (4.7, 110.0)), (62, 48, 34)
    BLUSH = (244, 142, 116), .48
    MOUTH = ((1.15, 103.90), (.50, 103.40), (-.50, 103.40), (-1.15, 103.90))

    def marks(self, c):
        top = bezier(((1.05, 103.84), (.4, 103.50), (-.4, 103.50), (-1.05, 103.84)), 40)
        low = bezier(((-1.05, 103.84), (-.55, 102.80), (.55, 102.80), (1.05, 103.84)), 40)
        m = np.concatenate((top, low))
        c.fill(m, (168, 72, 64), .01)
        c.fill(np.concatenate((top, top[::-1] - (0, .18))), (255, 252, 246), .005, 1., c.mask(m))
        c.fill(np.concatenate((np.array(((.95, 105.72), (-.95, 105.72))), np.array(((-.95, 105.48), (.95, 105.48))))), (250, 240, 224), .01, .9)    # a plaster over the nose

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(101)
        for s in (1, -1):
            knot = on(s * 122, 112.6, .9)
            for turn, y in ((30, 115.6), (52, 113.6), (70, 111.0), (86, 108.6), (104, 106.8), (124, 105.6), (146, 105.0), (168, 105.4)):
                hair.sweep(((s * turn, y, .15), (s * (turn * .6 + 122 * .4), (y + 112.6) / 2 + .6, .42)), 1.9, .5, "light" if turn % 4 else "plain", rows=26, root=.6, taper=1.2, waist=.75, end=knot)
            for i in range(9):
                a = 2 * np.pi * i / 9
                off = np.array((np.cos(a), .2 * np.sin(a), np.sin(a))) * .9
                hair.lock([knot, knot + (-1.0, 1.0, s * 1.5) + off, knot + (-1.4, -1.6, s * 2.7) + off * 1.3, knot + (-1.2, -5.2 + .5 * np.sin(i * 2.), s * 3.0) + off * .6], 1.25, .6, "light" if i % 2 else "plain", rows=30, body=knot + (-1.2, -1.6, s * 1.8), taper=.9, waist=.5, root=.6, shine=False)
        part = on(0, 116.6, .2)
        self.fringe(hair, part, ((33, 108.9, 1.3, .36, -.03), (21, 109.9, 1.3, .48, -.02), (9, 109.5, 1.25, .34, -.01), (-3, 110.1, 1.2, .48, .01), (-15, 109.5, 1.3, .34, .02), (-27, 109.5, 1.3, .48, .03), (-40, 107.9, 1.2, .36, .04), (44, 107.9, 1.1, .46, -.04)))
        for s in (1, -1):
            self.sidelock(hair, s, 103.6, .8, 6.6, 2.8)
        return hair

    def dress(self, body):
        robe = (122, 168, 74)
        self.robe(body, robe)
        self.collar(body, (250, 246, 232), (212, 148, 58), robe)
        self.band(body, ((5.3, 95.5, .6), (3.0, 92.4, .95), (.2, 88.6, 1.0), (-2.8, 84.0, 1.0)), 1.0, .2, (120, 78, 46))
        for s in (1, -1):                                       # red cords round both tails
            at = self.lie.on(s * 122, 112.6, 1.0)
            body.rod([at + (.62 * np.sin(a), .62 * np.cos(a), .1 * np.sin(2 * a)) for a in np.linspace(0, 2 * np.pi, 24)], .26, (214, 70, 54), 9)
        for i in range(4):                                      # arrows over a shoulder
            a = np.array((-4.4 + .2 * i, 94.0, 5.2 + .62 * i))
            body.rod([a, a + (-.6, 7.2 + .4 * (i % 2), 1.0)], .11, (176, 136, 88), 7)
            for w in (-1, 1):
                tip = a + (-.58, 6.9 + .4 * (i % 2), .95)
                body.add(np.array((tip, tip + (0, -1.8, -.25), tip + (.1, -2.0, w * .42 - .25), tip + (.1, -.2, w * .42))), np.array(((0, 1, 2), (0, 2, 3), (2, 1, 0), (3, 2, 0))), (250, 244, 230))
        self.charm(body, 91.6)


class Tsuzura(Person):
    """A scout of no house who trusts paper over people: hooded, short uneven hair, watchful grey eyes, ink on the fingers and the cheek."""
    SKIN, SHADE = np.array((222., 182., 156.)), np.array((168., 116., 98.))
    SKULL = jaw(-.14, .25, -.06)
    FORM = nose(.12, .05, -.05)
    SCALP, INK = (44, 46, 50), (30, 30, 36)
    HAIR = tones((98, 102, 108), (82, 86, 92), (66, 70, 76), (46, 48, 54), (34, 36, 40))
    HAIR_INK, SHINE = (22, 24, 30), {"light": ((206, 214, 220), .5)}
    HAIRLINE = PLAIN_LINE
    EYES = (44, 52, 66), (112, 128, 148), (60, 70, 86), (200, 214, 228)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = 1.02, .70, .22, .95, .70
    BROW, BROW_WIDE, BROW_COLOR = ((.95, 108.95), (2.1, 109.30), (3.6, 109.75), (4.9, 109.65)), (.12, .30, .30, .18, .02), (56, 58, 64)
    BLUSH = (206, 130, 112), .22
    MOUTH = ((.95, 103.46), (.35, 103.46), (-.35, 103.48), (-.95, 103.42))

    def marks(self, c):
        for z, y, a, b in ((-3.5, 104.5, .16, .34), (-3.95, 104.3, .13, .28), (-3.1, 104.35, .10, .2)):      # fingers that were inky
            c.fill(oval(z, y, a, b), (44, 42, 62), .03, .62)

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(113)
        self.crown(hair, 107.0, 24, 1.6, 90)
        part = on(18, 116.2, .2)
        self.fringe(hair, part, ((-4, 108.2, 1.35, .40, .06), (-16, 106.9, 1.4, .52, .08), (-28, 105.9, 1.35, .38, .09), (8, 109.9, 1.2, .52, .03), (-41, 105.4, 1.2, .50, .09), (30, 109.0, 1.2, .36, -.04), (42, 107.4, 1.15, .46, -.05)))
        for s, low in ((1, 102.0), (-1, 100.8)):
            self.sidelock(hair, s, low, .95, 6.0, 3.3)
        return hair

    def dress(self, body):
        robe, hood = (104, 96, 86), (74, 70, 66)
        self.robe(body, robe)
        self.collar(body, (220, 212, 196), (58, 54, 52), robe)
        turn, rise = np.radians(np.linspace(52, 308, 90)), np.linspace(0, 1, 40)          # the hood, up
        grid = np.empty((40, 90, 3))
        for i, r in enumerate(rise):
            y = 98.0 + 20.6 * np.sin(r * np.pi / 2)
            for j, a in enumerate(turn):
                wide = 9.0 - 1.2 * (1 - min(1, r * 2.5)) + .25 * np.sin(j * .35 + i * .12)
                over = np.sqrt(max(0., 1 - max(0., (y - 110.5) / 8.1) ** 2))
                grid[i, j] = (.4 + (wide + .9) * np.cos(a) * over, y, wide * np.sin(a) * over)
        body.sheet(grid, hood, (0, 108, 0))
        for a in (0, -1):
            body.rod(grid[:-2, a], .26, (60, 56, 54), 9)
        for s in (1, -1):
            self.band(body, ((s * 3.4, 96.9, 1.0), (s * 3.2, 94.0, 1.0), (s * 3.6, 90.5, 1.0), (s * 4.4, 84.0, 1.0)), 2.6, .22, hood)
        for i, (z, y) in enumerate(((-.2, 88.6), (.5, 88.2))):  # letters kept close
            at = self.on_trunk(z, y, 1.3 + .1 * i)
            a, b = np.meshgrid(np.linspace(-1.5, 1.5, 5), np.linspace(-1.5, 1.5, 5))
            body.sheet(np.stack((at[0] + 0 * a, at[1] + b + a * .12, at[2] + a - b * .12), -1), ((246, 236, 212), (232, 218, 188))[i], at - (2, 0, 0))
        body.rod([self.on_trunk(.5, 88.2, 1.55), self.on_trunk(.5, 88.2, 1.75)], .34, (182, 46, 40), 12)
        self.charm(body, 92.4)


class Orie(Person):
    """The last who remembers Naruko: long silver-lilac hair, chimes at both ears, pale violet eyes that count names, a violet robe."""
    SKIN, SHADE = np.array((240., 212., 200.)), np.array((188., 140., 142.))
    SKULL = jaw(-.12, .30, .0)
    FORM = nose(.10, -.05, -.06)
    SCALP, INK = (120, 108, 134), (44, 34, 56)
    HAIR = tones((204, 194, 220), (184, 173, 203), (158, 147, 180), (118, 107, 140), (90, 80, 110))
    HAIR_INK, SHINE, RIM = (78, 64, 100), {"light": ((250, 244, 255), .62)}, .65
    HAIRLINE = PLAIN_LINE
    EYES = (74, 62, 118), (150, 136, 202), (94, 80, 142), (230, 222, 252)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = 1.14, .82, -.16, 1.05, .50
    BROW, BROW_WIDE, BROW_COLOR = ((1.0, 109.75), (2.1, 110.15), (3.5, 110.1), (4.8, 109.5)), (.06, .18, .20, .12, .01), (140, 126, 160)
    BLUSH = (226, 150, 166), .28
    MOUTH = ((.90, 103.50), (.38, 103.42), (-.38, 103.42), (-.90, 103.50))

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(127)
        self.crown(hair, 104.6, 20, 2.0, 80)
        for s in (1, -1):
            for turn, x, z, y in ((88, .4, 7.3, 88.0), (106, -1.6, 7.0, 86.4), (126, -3.4, 6.0, 85.4), (148, -4.8, 4.0, 84.8), (168, -5.4, 1.6, 84.6)):
                hair.sweep(((s * 10, 117.2, .1), (s * turn * .7, 115.4, .42), (s * turn, 110.6, .55), (s * turn, 105.4, .62)), 2.1, .6, "light" if turn % 4 else "plain", rows=46, root=.4, taper=1.0, waist=.7, end=(x, y, s * z))
            hair.sweep(((s * 30, 115.8, .15), (s * 54, 112.6, .45), (s * 64, 108.0, .55), (s * 64, 104.0, .7)), 1.25, .55, "light", strands=1, rows=46, root=.3, taper=1.0, waist=.7, end=(4.9, 90.6, s * 4.6))
        part = on(0, 116.6, .2)
        self.fringe(hair, part, ((-9, 111.0, 1.2, .34, .05), (-20, 110.0, 1.3, .46, .08), (-32, 108.6, 1.3, .34, .10), (-44, 106.8, 1.2, .44, .10), (9, 111.0, 1.2, .34, -.05), (20, 110.0, 1.3, .46, -.08), (32, 108.6, 1.3, .34, -.10), (44, 106.8, 1.2, .44, -.10)))
        return hair

    def dress(self, body):
        robe = (126, 100, 166)
        self.robe(body, robe)
        self.collar(body, (250, 246, 252), (206, 188, 226), robe)
        for s in (1, -1):                                       # chimes
            at = np.array((2.6, 106.2, s * 7.5))
            body.rod([at + (0, 1.6, -s * .2), at], .06, BRASS, 6)
            for k, long in ((-.45, 1.5), (0, 2.2), (.45, 1.8)):
                body.rod([at + (k, 0, 0), at + (k, -long, 0)], .13, (216, 222, 232), 8)
            body.rod([at + (-.65, 0, 0), at + (.65, 0, 0)], .10, BRASS, 7)
        marks = ((244, 236, 252), .05)
        for s in (1, -1):                                       # names, written down both edges of the robe
            for i in range(7):
                at = self.on_trunk(s * 5.4 + .3 * np.sin(i), 94.2 - 1.35 * i, .35)
                body.rod([at + (0, .4, -.28), at + (0, .35, .28)], .07, marks[0], 6)
                body.rod([at + (0, .55, 0), at + (0, -.35, .05 * (-1) ** i)], .07, marks[0], 6)
                body.rod([at + (0, -.1, -.22), at + (0, -.05 - .1 * (i % 3), .26)], .07, marks[0], 6)
        self.charm(body, 91.8)


class Kanbei(Person):
    """A captain proud of his house and ashamed of what it did: heavy brows, a black topknot, a scar on the jaw, iron at the throat."""
    SKIN, SHADE = np.array((214., 166., 130.)), np.array((162., 100., 76.))
    SKULL = jaw(.26, .30)
    FORM = {**Person.FORM, "bridge": .62, "tip": .70, "nose wide": .58, "wings": .10, "chin": .24, "brow": .26}
    NECK = (.9, 3.15, 3.25, .22, 0.)
    SHOULDERS = tuple((y, side * (1.0 + .18 * min(1, (98 - y) / 3)), front * 1.12, back * 1.1) for y, side, front, back in Person.SHOULDERS)
    SCALP, INK = (32, 32, 38), (26, 24, 28)
    HAIR = tones((60, 60, 70), (48, 48, 57), (38, 38, 46), (27, 27, 33), (19, 19, 24))
    HAIR_INK, SHINE = (10, 10, 14), {"light": ((168, 174, 190), .5)}
    HAIRLINE = ((0, 113.5), (22, 113.4), (40, 112.5), (56, 111.0), (68, 108.6), (80, 107.6), (100, 105.6), (122, 103.6), (180, 102.8))
    EYES = (40, 42, 50), (92, 96, 108), (52, 54, 64), (170, 176, 190)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = .96, .72, .12, .85, .55
    BROW, BROW_WIDE, BROW_COLOR = ((.90, 108.55), (2.0, 109.20), (3.6, 109.85), (5.1, 109.45)), (.30, .56, .54, .34, .04), (36, 36, 42)
    BLUSH, FRINGE = ((200, 118, 90), .18), 112.3
    MOUTH = ((1.05, 103.30), (.45, 103.46), (-.45, 103.46), (-1.05, 103.30))
    CREASES = ((((.55, 109.3), (.62, 109.8), (.50, 110.3)), (.02, .07, .01)), (((1.40, 104.7), (1.75, 104.2), (1.80, 103.6)), (.01, .06, .01)))

    def marks(self, c):
        c.stroke(np.array(((-4.6, 104.6), (-3.7, 103.7), (-3.0, 102.4))), (.03, .20, .03), (236, 186, 158))
        c.fill(np.array(((-.45, 102.5), (.45, 102.5), (.35, 101.2), (0, 100.8), (-.35, 101.2))), (44, 44, 50), .05, .85)

    def make_hair(self):
        hair = self.start_hair(131)
        knot = np.array((-4.4, 117.3, 0.))
        self.comb(hair, knot, (-.4, 1., 0.))
        self.knot(hair, knot, .6)
        self.tail(hair, knot + (-.4, 1.4, 0), ((0, 0, 0), (-1.4, 1.6, 0), (-3.4, 1.2, 0), (-4.8, -1.6, 0)), .6, 9, 1.0)
        for s in (1, -1):
            self.sidelock(hair, s, 103.8, .55, 6.4, 2.6, 66)
        return hair

    def dress(self, body):
        robe, iron = (64, 70, 80), (112, 120, 132)
        self.robe(body, robe)
        self.collar(body, (232, 230, 226), (150, 120, 62), robe)
        t = np.linspace(-np.pi * .98, np.pi * .98, 80)          # a gorget and a breastplate of wide plates
        for i, (high, low, wide) in enumerate(((93.6, 91.2, 5.9), (91.5, 88.8, 6.4), (89.1, 86.2, 6.6), (86.5, 83.4, 6.5), (83.7, 80.0, 6.4))):
            z, y = np.linspace(-wide, wide, 41), np.linspace(high, low, 10)
            body.sheet(np.array([[self.on_trunk(u, h, .95 + .10 * i) for u in z] for h in y]), iron if i % 2 else (96, 103, 115), (0, 86, 0))
            for u in np.linspace(-wide + .9, wide - .9, 6):
                body.rod([self.on_trunk(u, low + .75, 1.14 + .10 * i), self.on_trunk(u, low + .05, 1.16 + .10 * i)], .13, (196, 160, 84), 7)
        for s in (1, -1):
            for i, (y0, y1, a0, a1) in enumerate(((96.2, 92.6, 52, 114), (92.9, 89.4, 50, 117), (89.7, 86.0, 48, 120))):
                turn, y = np.radians(np.linspace(a0, a1, 30)), np.linspace(y0, y1, 12)
                body.sheet(self.trunk(s * turn[None], y[:, None], .6 + .14 * i + .35 * np.linspace(0, 1, 12)[:, None] ** 2), iron if i % 2 else (96, 103, 115), (0, 90, 0))
            self.band(body, ((s * 4.0, 93.2, 1.15), (s * 4.5, 94.8, .85), (s * 4.9, 96.0, .5)), 1.0, .2, (72, 52, 40))


class Uzen(Person):
    """Chancellor Uzen, who found a scraped line at twenty and has been careful ever since: thin, immaculate, white at the temples, a tall black cap."""
    SKIN, SHADE = np.array((230., 206., 186.)), np.array((172., 132., 122.))
    SKULL = jaw(-.14, .75, -.10)
    FORM = {**Person.FORM, "bridge": .60, "tip": .62, "nose wide": .46, "cheek": .24, "chin": .16}
    SCALP, INK = (70, 68, 76), (36, 32, 40)
    HAIR = tones((128, 126, 136), (108, 106, 116), (84, 82, 92), (58, 56, 64), (42, 40, 48))
    HAIR_INK, SHINE = (34, 32, 40), {"light": ((220, 220, 230), .5)}
    HAIRLINE = ((0, 113.6), (25, 113.4), (48, 112.2), (62, 110.4), (74, 108.3), (88, 107.9), (104, 105.6), (122, 103.6), (180, 102.8))
    EYES = (52, 48, 62), (116, 108, 128), (68, 62, 80), (196, 190, 206)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = .94, .62, .08, .85, .46
    BROW, BROW_WIDE, BROW_COLOR = ((1.05, 109.25), (2.2, 109.95), (3.6, 110.15), (4.9, 109.35)), (.08, .22, .24, .16, .01), (112, 110, 122)
    BLUSH, FRINGE = ((196, 140, 130), .12), 112.5
    MOUTH = ((.95, 103.40), (.40, 103.44), (-.40, 103.44), (-.95, 103.40))
    CREASES = ((((1.25, 104.95), (1.62, 104.2), (1.70, 103.3)), (.02, .09, .02)), (((1.6, 105.7), (2.7, 105.35), (3.8, 105.7)), (.01, .07, .01)), (((4.6, 107.0), (5.0, 106.7), (5.3, 106.3)), (.06, .04, .01)),
               (((.4, 111.1), (1.6, 111.3), (2.9, 111.0)), (.01, .06, .01)), (((3.6, 104.9), (3.3, 103.7), (2.7, 102.6)), (.01, .08, .01)))

    def marks(self, c):
        for s in (1, -1):                                       # a moustache as thin as his patience, and a narrow beard
            c.stroke(np.array(((.12, 104.22), (.8, 104.16), (1.5, 103.7), (1.9, 102.7))) * (s, 1), (.05, .18, .14, .01), (96, 94, 106))
        c.fill(np.array(((-.5, 102.55), (.5, 102.55), (.45, 101.4), (0, 100.4), (-.45, 101.4))), (112, 110, 122), .05, .9)

    def make_hair(self):
        hair = self.start_hair(139)
        knot = np.array((-3.6, 117.4, 0.))
        self.comb(hair, knot, (-.3, 1., 0.))
        self.tail(hair, np.array((7.2, 101.5, 0.)), ((0, 0, 0), (.5, -1.4, 0), (.2, -3.4, 0), (-.5, -5.6, 0)), .30, 8, .55)
        return hair

    def dress(self, body):
        robe, trim = (48, 46, 58), (150, 40, 44)
        self.robe(body, robe)
        self.collar(body, (246, 244, 240), trim, robe)
        t = np.linspace(0, 2 * np.pi, 61)                       # the cap of the registry
        at = np.array((-.6, 114.9, 0.))
        for r0, r1, y0, y1, color in ((6.0, 5.6, 0., 1.5, (40, 38, 48)), (5.3, 4.5, 1.5, 6.2, (34, 32, 42)), (4.5, .05, 6.2, 6.5, (44, 42, 54))):
            k = np.linspace(0, 1, 8)[:, None]
            r = r0 + (r1 - r0) * k
            body.sheet(np.stack(np.broadcast_arrays(at[0] + r * 1.08 * np.cos(t) - .14 * (y0 + (y1 - y0) * k), at[1] + y0 + (y1 - y0) * k + .9 * np.cos(t) * (y0 < 1), at[2] + r * np.sin(t)), -1), color, at + (0, 2, 0))
        for s in (1, -1):                                       # a chain of office, and the seal he trusts more than himself
            body.rod([self.on_trunk(s * z, y, .7) for z, y in ((4.9, 95.4), (4.0, 92.6), (2.4, 90.2), (.0, 89.0))], .24, (208, 168, 84), 9)
        c = self.on_trunk(0, 88.0, 1.1)
        a, b = np.meshgrid(np.linspace(-1, 1, 9), np.linspace(-1, 1, 9))
        body.sheet(np.stack((c[0] + .25 - .2 * np.maximum(np.abs(a), np.abs(b)) ** 6, c[1] + b * 1.05, c[2] + a * 1.05), -1), (176, 44, 46), c - (2, 0, 0))
        for k in (-.5, 0, .5):
            body.rod([c + (.4, k + .05, -.6), c + (.4, k, .6)], .09, (250, 226, 190), 6)
