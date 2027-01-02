"""The Travelers: optional recruits, some twelve years older than when anyone last wrote about them, and in their prime. Drawn anew, all of them."""
import numpy as np

from head_model import bezier, oval
from joined import PLAIN_LINE, tones
from person import Person, jaw, nose

WORN = ((0, 113.5), (22, 113.5), (40, 112.5), (56, 111.0), (68, 108.6), (80, 107.6), (100, 105.6), (122, 103.6), (180, 102.8))


class Natsuko(Person):
    """A wrestler of thirty-two who has lost count: weathered, broad, cropped black hair, a nose broken twice and a grin that was not."""
    SKIN, SHADE = np.array((206., 150., 110.)), np.array((150., 92., 66.))
    SKULL = jaw(.26, .10, .05)
    FORM = {**nose(.10, .20, .12), "chin": .18}
    SHOULDERS = tuple((y, side * (1.0 + .17 * min(1, (98 - y) / 3)), front * 1.12, back * 1.1) for y, side, front, back in Person.SHOULDERS)
    NECK = (.7, 3.05, 3.15, .2, .1)
    SCALP, INK = (40, 34, 36), (34, 24, 24)
    HAIR = tones((66, 56, 58), (54, 45, 48), (44, 37, 40), (31, 26, 28), (23, 19, 21))
    HAIR_INK, SHINE = (14, 10, 12), {"light": ((196, 178, 168), .5)}
    HAIRLINE = PLAIN_LINE
    EYES = (62, 44, 22), (146, 104, 48), (84, 60, 28), (226, 186, 112)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = .98, .78, -.06, .82, .5
    BROW, BROW_WIDE, BROW_COLOR, UNEVEN = ((1.0, 109.2), (2.1, 109.8), (3.6, 109.95), (5.0, 109.3)), (.18, .42, .44, .28, .03), (48, 40, 42), .35
    BLUSH, FRINGE = ((214, 118, 88), .36), 111.0
    MOUTH = ((1.45, 104.02), (.60, 103.44), (-.60, 103.44), (-1.45, 104.02))
    CREASES = ((((1.42, 104.85), (1.85, 104.35), (1.95, 103.85)), (.01, .06, .01)),)
    ROBE, TRIM, LEGS = (172, 122, 74), (74, 52, 44), (92, 78, 70)

    def marks(self, c):
        c.stroke(np.array(((.75, 106.15), (0, 106.35), (-.75, 106.1))), (.03, .16, .03), (236, 186, 152))      # twice broken
        c.stroke(np.array(((-4.3, 105.6), (-3.7, 104.4), (-3.9, 103.2))), (.02, .15, .02), (232, 182, 148))
        for z, y in ((-2.9, 105.5), (-3.3, 105.2), (3.0, 105.4), (3.5, 105.1), (2.6, 105.1)):
            c.fill(oval(z, y, .06, .06, 14), (162, 100, 70), .008, .7)

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(151)
        self.crown(hair, 107.6, 20, 1.6, 84)
        part = on(20, 116.0, .2)
        self.fringe(hair, part, ((2, 110.6, 1.3, .40, .05), (-12, 110.0, 1.3, .54, .07), (-26, 109.2, 1.3, .40, .08), (-40, 107.8, 1.2, .52, .08), (32, 110.0, 1.2, .40, -.04), (44, 108.0, 1.1, .5, -.05)))
        for s, low in ((1, 105.0), (-1, 104.4)):
            self.sidelock(hair, s, low, .9, 7.0, 2.2)
        return hair

    def dress(self, body):
        self.robe(body, self.ROBE)
        self.collar(body, (232, 222, 204), self.TRIM, self.ROBE)
        t = np.linspace(np.pi, 3 * np.pi, 40)                       # a road-worn cloth round the neck
        body.rod(np.stack((.3 + 4.7 * np.cos(t), 97.6 - 1.5 * np.clip(np.cos(t), 0, 1), 4.9 * np.sin(t)), 1), .95, (70, 96, 104), 13)
        self.band(body, ((-5.2, 95.5, .6), (-3.0, 92.4, .95), (-.2, 88.6, 1.0), (2.8, 84.0, 1.0)), 1.0, .2, (96, 66, 46))
        bowl = self.on_trunk(3.6, 88.8, 1.0)                    # her own bowl, tied on, in case
        h, a = np.linspace(0, np.pi / 2, 9)[:, None], np.linspace(0, 2 * np.pi, 25)
        body.sheet(np.stack(np.broadcast_arrays(bowl[0] + .9 * np.cos(h), bowl[1] + 1.7 * np.sin(h) * np.cos(a), bowl[2] + 1.7 * np.sin(h) * np.sin(a)), -1), (164, 52, 44), bowl - (2, 0, 0))
        self.charm(body, 90.8)


class Rensei(Person):
    """A bodyguard of twenty-nine who listens more than he looks: lean, badly shaven, long white hair tied back, a small mole on the left cheek, a cut through one brow, and a coat slept in."""
    SKIN, SHADE = np.array((218., 172., 136.)), np.array((160., 104., 84.))
    SKULL = jaw(.02, .36, -.10)
    FORM = {**nose(.24, .30, .04), "cheek": .18, "brow": .12, "chin": .14}
    NECK = (.6, 3.0, 3.1, .18, .1)
    SHOULDERS = tuple((y, side * (1.0 + .10 * min(1, (98 - y) / 3)), front * 1.05, back * 1.05) for y, side, front, back in Person.SHOULDERS)
    SCALP, INK = (186, 186, 192), (34, 32, 40)
    HAIR = tones((240, 240, 244), (222, 223, 230), (198, 200, 210), (164, 166, 180), (134, 136, 152))
    HAIR_INK, SHINE, RIM = (104, 106, 122), {"light": ((255, 255, 255), .55)}, .5
    HAIRLINE = WORN
    EYES = (46, 56, 62), (108, 130, 136), (62, 78, 86), (184, 204, 206)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = 1.04, .80, .04, 1.0, .62
    BROW, BROW_WIDE, BROW_COLOR = ((.95, 108.85), (2.0, 109.35), (3.6, 109.65), (5.0, 109.0)), (.16, .38, .38, .22, .02), (132, 132, 146)
    BLUSH, FRINGE = ((204, 126, 100), .16), 111.6
    MOUTH = ((1.10, 103.56), (.45, 103.42), (-.45, 103.42), (-1.15, 103.46))
    CREASES = ((((1.9, 105.7), (2.7, 105.5), (3.5, 105.75)), (.01, .05, .01)),)

    def marks(self, c):
        dice = np.random.default_rng(3)
        for s in (1, -1):                                       # three nights unshaven
            c.fill(np.array(((0, 102.8), (1.2, 102.8), (2.3, 103.4), (3.8, 103.6), (5.3, 105.2), (5.8, 105.2), (4.8, 102.6), (3.0, 100.8), (0, 100.2))) * (s, 1), (132, 106, 100), .5, .16)
            c.fill(np.array(((.15, 104.35), (1.3, 104.15), (1.7, 103.6), (1.2, 103.85), (.15, 104.0))) * (s, 1), (132, 106, 100), .12, .14)
        for _ in range(34):
            z, k = dice.uniform(-4.6, 4.6), dice.uniform(0, 1)
            low, high = 100.5 + max(0, abs(z) - 2) * .8, 102.5 + max(0, abs(z) - 1.5) * .55
            y = low + k * (high - low)
            c.stroke(np.array(((z, y + .12), (z, y), (z * .99, y - .12))), (.01, .04, .01), (112, 98, 100), .6)
        c.fill(oval(2.55, 104.75, .17, .17), (74, 46, 42), .03)
        c.stroke(np.array(((-3.5, 110.9), (-3.1, 109.5), (-3.3, 108.4))), (.03, .24, .03), (236, 192, 164))      # the cut through the brow

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(167)
        knot = np.array((-5.4, 116.2, 0.))
        self.comb(hair, knot, (-.6, .9, 0.))
        self.tail(hair, knot, ((0, 0, 0), (-2.6, .2, .2), (-4.6, -5.0, .6), (-4.6, -13.0, 1.0), (-3.6, -18.0, 1.2)), .8, 9, 1.0)
        part = on(8, 115.6, .25)
        self.fringe(hair, part, ((40, 107.0, 1.0, .9, .10), (26, 109.6, .7, .9, .04), (-38, 109.0, .7, .9, -.08), (-50, 106.0, 1.0, .8, -.10)))
        for s, low in ((1, 102.4), (-1, 103.4)):
            self.sidelock(hair, s, low, .6, 6.6, 2.7, 64)
        return hair

    def dress(self, body):
        robe = (70, 84, 112)
        self.robe(body, robe)
        self.collar(body, (222, 214, 200), (58, 50, 52), robe)
        cloak = (128, 104, 82)                                  # a travelling coat over the shoulders, patched at one of them
        for s in (1, -1):
            turn, y = np.radians(np.linspace(38, 178, 40)), np.linspace(97.0, 78.4, 50)
            fold = .22 * np.sin(turn[None] * 11 + y[:, None] * .3) * np.clip((95 - y[:, None]) / 6, 0, 1)
            edge = self.trunk(s * turn[None], y[:, None], .75 + fold)
            body.sheet(edge, cloak, (0, 90, 0))
            body.rod(edge[:, 0], .24, (92, 72, 58), 8)
        a, h = np.radians(np.linspace(58, 80, 9)), np.linspace(92.6, 89.4, 9)
        body.sheet(self.trunk(a[None], h[:, None], 1.12), (96, 110, 92), (0, 90, 0))
        for k in np.linspace(90, 92.2, 4):
            for turn in (58, 80):
                body.rod([self.trunk(np.radians(turn - 1.6), k, 1.2), self.trunk(np.radians(turn + 1.6), k + .1, 1.2)], .07, (226, 214, 190), 6)
        self.charm(body, 91.2)


class Gendo(Person):
    """A magistrate of forty who has given it up twice: round and unhurried, black hair with the first grey in it, a small exact beard, thin round spectacles of gold, a soft green cap, and eyes that have already counted the spoons."""
    SKIN, SHADE = np.array((228., 184., 152.)), np.array((178., 118., 94.))
    SKULL = jaw(.24, .12, .08)
    FORM = {**nose(.10, .22, .12), "chin": .14, "cheek": .18}
    NECK = (.7, 3.05, 3.15, .2, .1)
    SHOULDERS = tuple((y, side * (1.0 + .14 * min(1, (98 - y) / 3)), front * (1.1 + .03 * max(0, 94 - y)), back * 1.1) for y, side, front, back in Person.SHOULDERS)
    SCALP, INK = (36, 34, 38), (30, 26, 30)
    HAIR = tones((92, 90, 98), (50, 48, 56), (42, 40, 47), (30, 28, 34), (21, 20, 25))
    HAIR_INK, SHINE = (12, 11, 15), {"light": ((178, 180, 196), .45)}
    HAIRLINE = WORN
    EYES = (40, 48, 36), (96, 116, 76), (54, 68, 46), (176, 194, 138)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = .98, .74, -.02, .86, .46
    BROW, BROW_WIDE, BROW_COLOR, UNEVEN = ((.95, 109.15), (2.1, 109.85), (3.7, 109.95), (5.4, 108.9)), (.20, .46, .46, .28, .03), (44, 42, 48), .45
    BLUSH, FRINGE = ((222, 134, 110), .22), 112.4
    MOUTH = ((1.10, 103.62), (.45, 103.42), (-.45, 103.42), (-1.05, 103.52))
    CREASES = ((((1.42, 104.9), (1.82, 104.3), (1.9, 103.7)), (.01, .07, .01)), (((.5, 111.2), (1.7, 111.4), (2.9, 111.1)), (.01, .05, .01)))

    def marks(self, c):
        black = (50, 46, 52)
        for s in (1, -1):                                       # trimmed each morning against a ruler
            c.fill(np.array(((.12, 104.32), (.9, 104.26), (1.55, 103.8), (1.75, 103.25), (1.4, 103.6), (.8, 103.92), (.12, 104.0))) * (s, 1), black, .05, .85)
        c.fill(np.array(((-.62, 102.65), (.62, 102.65), (.7, 101.7), (.3, 100.9), (-.3, 100.9), (-.7, 101.7))), black, .08, .85)

    def make_hair(self):
        hair = self.start_hair(181)
        self.crown(hair, 106.0, 20, 1.5, 78)
        for s in (1, -1):
            self.sidelock(hair, s, 104.6, .8, 6.9, 2.2, 74)
        return hair

    def dress(self, body):
        robe, green = (62, 96, 78), (52, 84, 66)
        self.robe(body, robe)
        self.collar(body, (240, 234, 222), (176, 140, 70), robe)
        t, k = np.linspace(0, 2 * np.pi, 91), np.linspace(0, 1, 22)[:, None]
        over = np.cos(k * np.pi / 2) ** .62                     # a soft cap, a little flat on top, with a broad band
        sag = .5 * np.sin(t * 2 + .6) * np.sin(k * np.pi)
        x0 = self.lie.middle[0]
        body.sheet(np.stack(np.broadcast_arrays(x0 + 9.7 * np.cos(t) * over, 113.0 + 5.9 * np.sin(k * np.pi / 2) + sag - .5 * np.cos(t) * (k - .2), 8.5 * np.sin(t) * over), -1), green, (0, 108, 0))
        for y, r, color in ((112.5, 0., (38, 62, 50)), (113.2, .05, (38, 62, 50)), (113.9, .42, (176, 140, 70))):
            body.rod(np.stack((x0 + (9.5 + r) * np.cos(t), y - .35 * np.cos(t), (8.3 + r) * np.sin(t)), 1), .48 if color[0] < 100 else .16, color, 9)
        body.rod([np.array((x0 - .2, 118.6, 0)), np.array((x0 - .2, 119.5, 0))], .8, (176, 140, 70), 12)
        gold = (222, 182, 92)
        for s in (1, -1):                                       # spectacles, thin and round
            ring = np.array([self.skin_at(s * (2.72 + 1.62 * np.cos(a)), 107.05 + 1.5 * np.sin(a), 0) for a in np.linspace(0, 2 * np.pi, 49)])
            ring[:, 0] = ring[:, 0] * .15 + 9.75 * .85 - .10 * np.abs(ring[:, 2])
            body.rod(ring, .07, gold, 8)
            body.rod([(ring[:, 0].min(), 107.2, s * 4.35), (5.0, 107.2, s * 6.3), (.2, 107.0, s * 6.8)], .07, gold, 8)
        body.rod([(9.45, 107.3, 1.12), (9.75, 107.55, 0), (9.45, 107.3, -1.12)], .07, gold, 8)
        self.charm(body, 91.0)


class Shizue(Person):
    """A tactician of thirty with the friendliest round face on the road: brown hair to the jaw, laughing eyes, and a game stone always within reach."""
    SKIN, SHADE = np.array((242., 204., 174.)), np.array((198., 134., 108.))
    SKULL = jaw(.20, -.30, .15)
    FORM = nose(-.05, -.06, .08)
    SCALP, INK = (84, 56, 40), (46, 30, 28)
    HAIR = tones((150, 104, 70), (126, 84, 56), (104, 68, 46), (76, 48, 34), (56, 36, 27))
    HAIR_INK, SHINE = (40, 24, 18), {"light": ((240, 198, 150), .55)}
    HAIRLINE = PLAIN_LINE
    EYES = (62, 40, 24), (136, 94, 52), (80, 52, 30), (222, 176, 112)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = 1.08, .80, -.08, .86, .52
    BROW, BROW_WIDE, BROW_COLOR, UNEVEN = ((1.05, 109.45), (2.2, 110.15), (3.6, 110.3), (4.9, 109.55)), (.10, .28, .28, .18, .02), (98, 64, 46), .18
    BLUSH, FRINGE = ((240, 142, 120), .46), 111.2
    MOUTH = ((1.45, 104.0), (.62, 103.46), (-.62, 103.46), (-1.45, 104.0))
    CREASES = ()

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(193)
        for i, turn in enumerate(np.arange(60, 302, 12)):       # down to the jaw, and turned in there
            hair.fall(on(turn, 102.6 + .3 * (i % 3), .55), .80, 1.8, .60, off=.50 + .12 * (i % 2), tone="light" if i % 2 else "plain", strands=0, root=.6, taper=.8, waist=.95)
        for s in (1, -1):
            for turn, low, x in ((56, 102.2, 4.6), (68, 101.7, 3.0), (82, 101.5, 1.4), (98, 101.5, -.6), (118, 101.6, -2.6)):
                r = np.radians(turn)
                hair.sweep(((s * 10, 117.2, .1), (s * turn * .7, 115.4, .50), (s * turn, 111.0, .75), (s * turn, 106.0, .85)), 1.7, .55, "light" if turn % 4 else "plain", rows=34, root=.35, taper=.9, waist=.9, end=(x, low, s * (6.0 + .5 * np.sin(r))))
        part = on(-16, 116.4, .2)
        self.fringe(hair, part, ((44, 107.6, 1.25, .55, -.06), (32, 109.0, 1.3, .42, -.05), (19, 110.0, 1.3, .55, -.04), (7, 110.5, 1.2, .42, -.03), (-5, 110.9, 1.1, .55, .0), (-16, 110.9, 1.1, .46, .03), (-28, 110.2, 1.2, .42, .04), (-40, 108.2, 1.25, .55, .06)))
        return hair

    def dress(self, body):
        robe, dark = (150, 124, 160), (72, 56, 84)
        self.robe(body, robe)
        self.collar(body, (250, 244, 236), dark, robe)
        for s in (1, -1):                                       # a border of little squares, like a board, down both edges
            for i, y in enumerate(np.linspace(94.2, 80.4, 13)):
                for j in range(2):
                    at = self.on_trunk(s * (5.7 + 1.0 * j + (94.2 - y) * .03), y, .32)
                    a, b = np.meshgrid(np.linspace(-.5, .5, 3), np.linspace(-.56, .56, 3))
                    body.sheet(np.stack((at[0] - .25 * s * a + 0 * b, at[1] + b, at[2] + a), -1), (246, 240, 230) if (i + j) % 2 else dark, at - (2, 0, 0))
        pin = self.lie.on(-62, 110.6, 1.35)                     # two stones of the game for a hairpin
        for off, color in ((0., (32, 30, 36)), (1.25, (246, 244, 238))):
            at = pin + np.array((.2, -.45 * off, -.15))
            t, h = np.linspace(0, 2 * np.pi, 21), np.linspace(0, np.pi, 9)[:, None]
            at = at + (.9 * off, 0, 0)
            body.sheet(np.stack(np.broadcast_arrays(at[0] + .74 * np.sin(h) * np.cos(t), at[1] + .74 * np.sin(h) * np.sin(t), at[2] + .36 * np.cos(h)), -1), color, at)
        self.charm(body, 91.4)


class Haruki(Person):
    """A priest of thirty-two who answers people nobody else can see: short brown hair that lies down for no one, thick brows, and a very attentive sort of calm."""
    SKIN, SHADE = np.array((232., 190., 156.)), np.array((182., 120., 96.))
    SKULL = jaw(.10, .20, .02)
    FORM = {**nose(.10, .16, .06), "chin": .12, "brow": .14}
    NECK = (.5, 2.95, 3.05, .17, .1)
    SHOULDERS = tuple((y, side * (1.0 + .07 * min(1, (98 - y) / 3)), front * 1.03, back * 1.03) for y, side, front, back in Person.SHOULDERS)
    SCALP, INK = (62, 42, 32), (38, 28, 26)
    HAIR = tones((122, 88, 62), (100, 70, 49), (82, 56, 40), (58, 40, 30), (43, 30, 23))
    HAIR_INK, SHINE = (28, 18, 14), {"light": ((214, 176, 136), .45)}
    HAIRLINE = PLAIN_LINE
    EYES = (44, 52, 58), (104, 122, 128), (62, 74, 82), (188, 204, 204)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = 1.06, .84, -.10, .84, .42
    BROW, BROW_WIDE, BROW_COLOR, UNEVEN = ((.90, 109.25), (2.0, 109.85), (3.7, 110.0), (5.15, 109.15)), (.34, .64, .62, .42, .06), (72, 50, 38), .22
    BLUSH, FRINGE = ((226, 140, 114), .26), 111.0
    MOUTH = ((1.15, 103.72), (.48, 103.42), (-.48, 103.42), (-1.15, 103.72))

    def make_hair(self):
        on, hair, dice = self.lie.on, self.start_hair(211), np.random.default_rng(14)
        self.crown(hair, 107.6, 20, 1.6, 84)
        for turn in np.arange(40, 321, 16):                   # it was combed this morning, and it did not care
            a = on(turn, dice.uniform(113.0, 116.8), .1)
            out = (a - self.lie.middle) / np.linalg.norm(a - self.lie.middle)
            side = np.array((-np.sin(np.radians(turn)), 0, np.cos(np.radians(turn)))) * dice.choice((-1, 1))
            k = dice.uniform(.6, .95)
            down = np.cross(side, out) * np.sign(np.cross(side, out)[1]) * -1
            hair.lock([a - out * .1, a + out * .55 + down * .8 + side * .3, a + out * .75 + down * 2.0 + side * 1.0, a + out * .8 * k + down * 3.4 + side * 2.0], 1.15 * k, .40, "light" if k > .78 else "plain", rows=26, taper=1.0, waist=.4, root=.8, shine=False)
        part = on(14, 116.3, .2)
        self.fringe(hair, part, ((38, 109.4, 1.1, .5, -.05), (26, 110.6, 1.1, .62, .05), (13, 110.1, 1.15, .45, -.03), (1, 110.9, 1.1, .6, .05), (-12, 110.2, 1.2, .45, .03), (-25, 109.5, 1.2, .62, .06), (-38, 108.9, 1.1, .5, -.04)))
        for s in (1, -1):
            self.sidelock(hair, s, 105.6, .8, 6.9, 2.3)
        return hair

    def dress(self, body):
        robe, stole = (212, 202, 184), (76, 92, 112)
        self.robe(body, robe)
        self.collar(body, (250, 246, 238), stole, robe)
        for s in (1, -1):                                       # a stole over both shoulders
            self.band(body, ((s * 4.3, 96.6, .6), (s * 4.9, 92.0, .8), (s * 5.0, 86.0, .85), (s * 4.9, 79.0, .8)), 1.15, .2, stole)
            self.band(body, ((s * 4.3, 96.6, .85), (s * 4.9, 92.0, 1.05), (s * 5.0, 86.0, 1.1), (s * 4.9, 79.0, 1.05)), .12, .08, (196, 160, 92))
        t, h = np.linspace(0, 2 * np.pi, 15), np.linspace(0, np.pi, 9)[:, None]
        for i, u in enumerate(np.linspace(-1, 1, 17)):          # large wooden beads, worn smooth by one thumb
            at = self.on_trunk(3.7 * np.sin(u * np.pi / 2), 87.2 + 8.6 * u * u, 1.5)
            r, color = (.86, (176, 62, 48)) if i == 8 else (.66, (122, 78, 52) if i % 2 else (140, 92, 60))
            body.sheet(np.stack(np.broadcast_arrays(at[0] + r * np.sin(h) * np.cos(t), at[1] + r * np.cos(h), at[2] + r * np.sin(h) * np.sin(t)), -1), color, at)
        self.charm(body, 92.4)


class Mitsue(Person):
    """An actress of thirty-five who has been a great many people, some of them on a stage: black hair combed back from a red half mask, and a smile that knows which seat you are in."""
    SKIN, SHADE = np.array((248., 218., 198.)), np.array((206., 144., 130.))
    SKULL = jaw(-.10, .30, -.06)
    FORM = nose(.08, .08, -.08)
    SCALP, INK = (34, 30, 40), (32, 20, 28)
    HAIR = tones((66, 62, 78), (52, 48, 62), (42, 38, 50), (29, 26, 36), (20, 18, 26))
    HAIR_INK, SHINE = (10, 8, 14), {"light": ((178, 180, 214), .62)}
    HAIRLINE = ((0, 113.3), (22, 113.1), (42, 112.1), (56, 110.7), (68, 108.5), (80, 107.8), (100, 105.6), (122, 103.6), (180, 102.8))
    EYES = (40, 62, 46), (98, 150, 108), (58, 92, 68), (190, 232, 186)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = 1.06, .80, .16, 1.25, 1.1
    BROW, BROW_WIDE, BROW_COLOR = ((1.0, 111.3), (2.2, 112.0), (3.6, 112.1), (4.8, 111.4)), (.05, .16, .18, .10, .01), (40, 34, 46)
    BLUSH, FRINGE = ((240, 146, 140), .24), 112.9
    MOUTH = ((1.25, 103.92), (.50, 103.46), (-.50, 103.40), (-1.15, 103.62))

    def marks(self, c):
        red, dark = (192, 36, 44), (112, 18, 30)
        holes = [c.mask(np.stack((s * (2.70 + 1.80 * np.cos(a := np.linspace(0, 2 * np.pi, 60))), 107.35 + 1.16 * np.sin(a) + .40 * np.cos(a)), 1)) for s in (1, -1)]
        for s, hole in zip((1, -1), holes):                     # wide as wings at the temples, and no gold anywhere: it is a working mask
            outline = np.array(((.0, 108.5), (.7, 108.9), (1.7, 109.9), (3.4, 110.5), (5.2, 110.8), (6.6, 111.8), (6.5, 109.2), (5.5, 107.0), (4.3, 105.9), (2.7, 105.5), (1.4, 105.9), (.75, 106.6), (.0, 106.9))) * (s, 1)
            c.fill(outline, red, .01, 1., 1 - hole)
            c.stroke(outline[1:-1], (.06, .10, .10, .12, .12, .10, .12, .12, .10, .10, .06), dark)
            c.stroke(np.array(((1.9, 109.2), (3.4, 109.7), (5.0, 109.9), (6.2, 110.9))) * (s, 1), (.02, .14, .14, .02), (232, 104, 96), .8)
        lips = np.array(((1.1, 103.84), (.45, 103.92), (0, 103.72), (-.45, 103.92), (-1.05, 103.60), (-.45, 103.02), (0, 102.94), (.45, 103.02)))
        c.fill(lips, (190, 44, 58), .05, .85)
        c.fill(oval(2.05, 102.75, .09, .09, 16), (72, 34, 42), .005, .9)

    def make_hair(self):
        hair = self.start_hair(227)
        knot = np.array((-5.6, 116.6, 0.))
        self.comb(hair, knot, (-.7, .9, 0.))
        self.knot(hair, knot, .95)
        for s in (1, -1):
            self.sidelock(hair, s, 101.6 if s > 0 else 102.6, .42, 6.5, 2.4, 70)
        return hair

    def dress(self, body):
        robe, gold = (52, 60, 98), (222, 180, 92)
        self.robe(body, robe)
        self.collar(body, (250, 242, 232), (192, 44, 50), robe)
        for z, y, size, turn in ((-5.6, 92.4, 1.5, .3), (-7.0, 87.6, 1.2, -.4), (5.4, 90.6, 1.45, -.2), (-4.6, 83.0, 1.5, .1), (6.6, 85.0, 1.2, .5)):      # little open fans, scattered
            at = self.on_trunk(z, y, .28)
            a, r = np.linspace(-1.05, 1.05, 15) + turn, np.linspace(.25, 1, 5)[:, None]
            zz, yy = np.broadcast_arrays(at[2] + size * r * np.sin(a), at[1] + size * r * np.cos(a))
            x = np.array([[self.on_trunk(u, v, .28)[0] for u, v in zip(row, high)] for row, high in zip(zz, yy)])
            body.sheet(np.stack((x, yy, zz), -1), gold if size > 1.3 else (232, 220, 204), at - (4, 0, 0))
        for i, (up, out) in enumerate(((2.6, 3.2), (1.6, 4.2), (.4, 4.6))):      # pins through the knot, one of which is not a pin
            for s in (1, -1):
                at = np.array((-5.6, 118.0, 0.))
                body.rod([at, at + (.4, up, s * out)], .14, gold, 7)
                body.rod([at + (.4, up, s * out), at + (.45, up * 1.12, s * out * 1.1)], .36, (206, 60, 58), 9)
        self.charm(body, 91.2)


class Tamotsu(Person):
    """A trader of forty-one who would rather sell you peace: a great black beard with the first grey in it, a grin that fills the rest, and lines from ten thousand earlier ones."""
    SKIN, SHADE = np.array((214., 164., 124.)), np.array((160., 102., 76.))
    SKULL = jaw(.36, .05, .16)
    FORM = {**nose(.06, .30, .22), "chin": .16, "brow": .16}
    NECK = (1.0, 3.3, 3.4, .24, 0.)
    SHOULDERS = tuple((y, side * (1.0 + .20 * min(1, (98 - y) / 3)), front * 1.14, back * 1.1) for y, side, front, back in Person.SHOULDERS)
    SCALP, INK = (36, 32, 34), (32, 24, 26)
    HAIR = tones((92, 86, 86), (48, 44, 47), (39, 35, 38), (28, 25, 28), (20, 18, 20))
    HAIR_INK, SHINE = (11, 9, 11), {"light": ((176, 170, 172), .4)}
    HAIRLINE = WORN
    EYES = (58, 36, 20), (134, 90, 48), (78, 50, 28), (220, 172, 104)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = .98, .68, -.04, .80, .40
    BROW, BROW_WIDE, BROW_COLOR, UNEVEN = ((1.0, 109.6), (2.2, 110.4), (3.8, 110.5), (5.3, 109.6)), (.28, .60, .60, .38, .05), (42, 36, 40), .25
    BLUSH, FRINGE = ((214, 112, 86), .34), 112.2
    MOUTH = ((1.75, 104.18), (.75, 103.5), (-.75, 103.5), (-1.75, 104.18))
    CREASES = ((((1.85, 105.5), (2.45, 104.95), (2.65, 104.3)), (.02, .10, .02)), (((4.7, 107.5), (5.15, 107.4), (5.5, 107.1)), (.07, .05, .01)), (((4.65, 107.1), (5.1, 106.85), (5.4, 106.5)), (.07, .04, .01)), (((1.8, 105.75), (2.7, 105.6), (3.6, 105.9)), (.01, .06, .01)))

    def marks(self, c):
        top = bezier(((1.75, 104.22), (.7, 103.62), (-.7, 103.62), (-1.75, 104.22)), 40)
        low = bezier(((-1.75, 104.22), (-1.0, 102.3), (1.0, 102.3), (1.75, 104.22)), 40)
        smile = np.concatenate((top, low))
        for s in (1, -1):                                       # the ground the beard grows from
            c.fill(np.array(((0, 104.9), (1.2, 104.85), (2.2, 104.4), (3.4, 104.3), (4.9, 105.0), (5.6, 105.3), (6.2, 105.0), (6.2, 104.0), (4.9, 101.8), (3.0, 100.0), (0, 99.6))) * (s, 1), (44, 38, 41), .12, .97)
        c.fill(smile, (142, 52, 50), .01)
        c.fill(np.concatenate((top, top[::-1] - (0, .46))), (255, 252, 244), .005, 1., c.mask(smile))
        c.fill(oval(0, 102.72, .7, .28), (206, 104, 96), .02, 1., c.mask(smile))
        c.stroke(low, (.02, .10, .02), (96, 36, 36))

    def make_hair(self):
        hair, dice = self.start_hair(239), np.random.default_rng(8)
        knot = np.array((-5.2, 117.0, 0.))
        self.comb(hair, knot, (-.5, 1., 0.))
        self.knot(hair, knot, .55)
        for row, (drop, long, out) in enumerate(((0., 3.6, .7), (1.3, 2.9, .55), (2.5, 2.3, .4))):      # the beard, in three falls from the jaw
            for z in np.linspace(-5.4 + .3 * row, 5.4 - .3 * row, 13 - row):
                k = abs(z) / 5.6
                y = 101.3 + 3.9 * k ** 2.2 + drop * (.9 - .2 * k)
                if abs(z) < 2.2 and y > 102.3:
                    continue
                a = self.skin_at(z, max(y, 100.95), .1)
                fall = long * (1.05 - .45 * k) * dice.uniform(.85, 1.1)
                away = np.array((out * (1.2 - k), 0, .18 * z * out))
                hair.lock([a, a + away + (.25, -fall * .3, 0), a + away * 1.3 + (.1, -fall * .7, 0), a + away * .7 + (-.5, -fall, -.12 * z)], .95, .42, "light" if dice.random() < .2 else "plain", rows=24, body=np.array((2., 102., 0.)), taper=1.1, waist=.5, root=.75, shine=False)
        for s in (1, -1):
            self.sidelock(hair, s, 104.4, .95, 6.5, 1.6, 78)
            self.sidelock(hair, s, 104.0, .8, 6.3, 2.6, 72)
        for s in (1, -1):                                       # and a moustache that is part of the smile
            for i in range(3):
                a = self.skin_at(s * (.25 + .5 * i), 104.75 - .05 * i, .12)
                b, d = self.skin_at(s * (1.5 + .55 * i), 104.75 - .12 * i, .40), self.skin_at(s * (2.7 + .45 * i), 104.0 - .1 * i, .25)
                hair.lock([a, (a + b) / 2 + (.25, .15, 0), b, d], .62, .34, "plain", rows=22, body=np.array((2., 103., 0.)), taper=1.0, waist=.4, root=.7, shine=False)
        return hair

    def dress(self, body):
        robe, vest = (176, 92, 58), (62, 98, 100)
        self.robe(body, robe)
        self.collar(body, (244, 232, 212), (224, 180, 86), robe)
        for s in (1, -1):                                       # a striped waistcoat from five markets ago
            turn, y = np.radians(np.linspace(40, 96, 30)), np.linspace(96.4, 78.4, 40)
            body.sheet(self.trunk(s * turn[None], y[:, None], .55), vest, (0, 90, 0))
            for i, deg in enumerate((46, 58, 70, 82, 94)):
                body.sheet(self.trunk(s * np.radians(np.linspace(deg - 1.7, deg + 1.7, 4))[None], y[:, None], .64), (228, 196, 120) if i % 2 == 0 else (150, 62, 50), (0, 90, 0))
            body.rod(self.trunk(s * np.radians(np.full(40, 40.)), y, .62), .2, (44, 66, 70), 8)
        for s in (1, -1):
            self.band(body, ((s * 4.6, 96.6, .95), (s * 5.6, 91.0, 1.1), (s * 6.4, 84.0, 1.1)), .8, .22, (92, 62, 44))      # the straps of the pack
        for i in range(5):                                      # coins on a cord, from places that have no coins any more
            at = self.on_trunk(-2.4 + 1.2 * i, 86.6 - .5 * (2 - abs(i - 2)), .85)
            t = np.linspace(0, 2 * np.pi, 25)
            body.sheet(np.stack((np.stack((at[0] + 0 * t, at[1] + .62 * np.cos(t), at[2] + .62 * np.sin(t)), 1), np.stack((at[0] + .12 + 0 * t, at[1] + .17 * np.cos(t), at[2] + .17 * np.sin(t)), 1))), (226, 184, 92) if i % 2 else (196, 142, 92), at - (3, 0, 0))
        self.charm(body, 90.2)


class Sayo(Person):
    """A herbalist of thirty, born on a rice barge: long brown hair with a full fringe, freckles, and the look of somebody who has already noticed your cough. (Kanae's id in the game is `sayo`. This one's is `barge_sayo`.)"""
    SKIN, SHADE = np.array((240., 200., 168.)), np.array((194., 130., 104.))
    SKULL = jaw(.02, .02, .05)
    FORM = nose(.02, -.04, .0)
    SCALP, INK = (66, 44, 34), (40, 26, 24)
    HAIR = tones((124, 86, 62), (100, 68, 50), (83, 55, 41), (60, 39, 30), (45, 29, 23))
    HAIR_INK, SHINE = (30, 18, 15), {"light": ((220, 176, 138), .55)}
    HAIRLINE = PLAIN_LINE
    EYES = (34, 62, 66), (84, 142, 142), (48, 88, 92), (176, 222, 214)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = 1.14, .90, -.06, .92, .58
    BROW, BROW_WIDE, BROW_COLOR, UNEVEN = ((1.05, 109.15), (2.2, 109.85), (3.6, 110.05), (4.85, 109.4)), (.10, .26, .26, .16, .02), (78, 52, 40), .25
    BLUSH, FRINGE = ((238, 142, 118), .38), 110.3
    MOUTH = ((1.15, 103.82), (.50, 103.44), (-.50, 103.42), (-1.15, 103.72))

    def marks(self, c):
        dice = np.random.default_rng(21)
        for _ in range(64):
            z, y = dice.normal(0, 2.2), 105.55 + dice.normal(0, .36)
            if .45 < abs(z) < 4.5:
                c.fill(oval(z, y, *dice.uniform(.05, .09, 2), 14), (190, 122, 88), .008, .75)

    def make_hair(self):
        on, hair = self.lie.on, self.start_hair(251)
        for i, turn in enumerate(np.arange(62, 300, 13)):       # down her back, loose
            hair.fall(on(turn, 99.5, 1.0), .78, 2.0, .60, off=.46 + .12 * (i % 2), tone="light" if i % 2 else "plain", strands=0, root=.6, taper=.8, waist=.95)
        for s in (1, -1):
            for turn, low, x in ((58, 92.5, 3.6), (70, 91.0, 2.0), (84, 90.5, .2), (102, 90.0, -2.2)):
                hair.sweep(((s * 10, 117.2, .1), (s * turn * .7, 115.4, .46), (s * turn, 111.0, .62), (s * turn, 105.0, .70), (s * turn, 99.5, .9)), 1.7, .5, "light" if turn % 4 else "plain", rows=46, root=.35, taper=.9, waist=.9, end=(x, low, s * 7.4))
        for s in (1, -1):                                       # and forward over both shoulders, tied loosely near the ends
            self.tail(hair, np.array((.6, 103.5, s * 6.6)), ((0, 0, 0), (3.4, -4.6, s * .7), (6.4, -9.0, s * .1), (7.6, -14.0, -s * .7), (7.2, -19.5, -s * 1.2)), .95, 12, 1.25, 31 + s)
        part = on(-3, 116.6, .2)
        self.fringe(hair, part, tuple((turn, 109.3 + .35 * (i % 3) - .012 * abs(turn), 1.3, .34 + .13 * (i % 2), .03 * (-1) ** i) for i, turn in enumerate(range(-44, 50, 11))), .5)
        return hair

    def dress(self, body):
        robe, apron = (212, 194, 152), (70, 94, 128)
        self.robe(body, robe)
        self.collar(body, (250, 246, 236), apron, robe)
        z, y = np.linspace(-5.0, 5.0, 31), np.linspace(91.6, 78.6, 24)
        body.sheet(np.array([[self.on_trunk(u, h, 1.2) for u in z] for h in y]), apron, (0, 86, 0))
        for s in (1, -1):
            self.band(body, ((s * 3.6, 96.8, 1.1), (s * 4.4, 94.0, 1.2), (s * 4.7, 91.2, 1.25)), .9, .2, apron)
        top = [self.on_trunk(u, 91.6, 1.3) for u in z]
        body.rod(top, .2, (238, 228, 206), 8)
        dice = np.random.default_rng(12)
        for i in range(15):                                     # cuttings in the top of her apron
            a = self.on_trunk(-3.9 + .15 * i, 90.8, 1.5)
            b = a + np.array((.25, dice.uniform(2.0, 3.4), dice.uniform(-.7, .7)))
            green = ((96, 142, 74), (124, 164, 84), (74, 120, 78))[i % 3]
            body.rod([a, (a + b) / 2 + (.15, 0, 0), b], .10, green, 6)
            if i % 2:
                body.rod([b - (0, .55, 0), b + (.05, .35, 0)], .30, ((214, 196, 236), (250, 236, 180))[i % 4 // 2], 8)
            else:
                body.rod([(a + b) / 2, (a + b) / 2 + (.1, .7, .6 * (-1) ** (i // 2))], .22, green, 7)
        self.charm(body, 93.4)


class Yosai(Person):
    """A monk of no age that anyone will swear to: shaven, grinning, one eyebrow always a little ahead of him, and over his skin the marks that founders strike into bells."""
    SKIN, SHADE = np.array((224., 178., 138.)), np.array((170., 110., 84.))
    SKULL = jaw(.08, .30, .02)
    FORM = {**nose(.12, .18, .10), "chin": .16, "brow": .16}
    NECK = (.6, 3.0, 3.1, .18, .1)
    SHOULDERS = tuple((y, side * (1.0 + .08 * min(1, (98 - y) / 3)), front * 1.04, back * 1.04) for y, side, front, back in Person.SHOULDERS)
    SCALP, INK = (206, 162, 126), (42, 28, 28)
    HAIR = tones((60, 54, 54), (48, 43, 44), (38, 34, 36), (28, 25, 27), (20, 18, 20))
    HAIRLINE = ((0, 125.), (180, 125.))
    EYES = (70, 46, 16), (176, 126, 44), (104, 70, 26), (248, 212, 120)
    EYE_SIZE, EYE_HIGH, EYE_TILT, LASH, WING = 1.08, .82, .06, .86, .5
    BROW, BROW_WIDE, BROW_COLOR, UNEVEN = ((.95, 109.1), (2.1, 110.0), (3.7, 110.35), (5.1, 109.5)), (.22, .48, .48, .28, .03), (54, 42, 40), .85
    BLUSH, FRINGE = ((222, 126, 98), .30), 121.
    MOUTH = ((1.65, 104.15), (.70, 103.5), (-.70, 103.42), (-1.45, 103.85))
    CREASES = ((((1.80, 105.1), (2.20, 104.6), (2.3, 104.0)), (.01, .07, .01)),)

    def marks(self, c):
        green = (48, 92, 88)
        for turn in np.arange(0, 2 * np.pi, np.pi / 4):         # the flower where the beam strikes, on his brow
            z, y = 1.02 * np.sin(turn), 112.5 + 1.02 * np.cos(turn)
            c.fill(oval(z, y, .44, .44, 24), green, .015, .92)
            c.fill(oval(z, y, .20, .20, 20), (196, 152, 118), .015, .9)
        c.fill(oval(0, 112.5, .46, .46, 24), green, .015, .95)
        ring = oval(0, 112.5, 1.9, 1.9, 70)
        c.stroke(np.concatenate((ring, ring[:2])), (.11, .11, .11), green, .92)
        for s in (1, -1):
            for i in range(3):                                  # rows of studs at the temples
                for j in range(2):
                    c.fill(oval(s * (3.3 + .85 * i), 111.55 + .42 * j - .16 * i, .22, .13, 20), green, .015, .9)
            for off in (0., .5):                                # and the double line that runs round the lip, along the jaw
                c.stroke(np.array(((6.0, 106.0 - off), (5.5, 104.5 - off), (4.5, 103.2 - off), (3.2, 102.3 - off))) * (s, 1), (.03, .13, .13, .03), green, .9)
        top = bezier(((1.65, 104.18), (.6, 103.62), (-.6, 103.56), (-1.45, 103.88)), 40)
        low = bezier(((-1.45, 103.88), (-.8, 102.55), (.9, 102.45), (1.65, 104.18)), 40)
        grin = np.concatenate((top, low))
        c.fill(grin, (150, 58, 52), .01)
        c.fill(np.concatenate((top, top[::-1] - (0, .40))), (255, 252, 244), .005, 1., c.mask(grin))
        c.stroke(low, (.02, .09, .02), (110, 46, 40))

    def make_hair(self):
        from head_model import Hair
        hair = Hair(self.lie, (-.5, 117.3, 0.), self.TONES, seed=5)     # none to see: one lock, kept inside the head, because the picture needs one
        a = self.lie.middle + (2., 0., .5)
        hair.lock([a, a + (.1, .5, .1), a + (.1, 1.0, .2), a + (0, 1.5, .3)], .1, .1, "plain", rows=8, shine=False)
        return hair

    def dress(self, body):
        robe, sash = (92, 84, 96), (210, 124, 58)
        self.robe(body, robe)
        self.collar(body, (232, 222, 202), sash, robe)
        for z, y, w, h, color in ((-5.9, 91.6, 1.7, 1.5, (124, 112, 92)), (6.0, 86.0, 1.9, 1.6, (72, 92, 104)), (-4.9, 83.8, 1.5, 1.7, (150, 92, 62))):      # patches, each from another robe
            zz, yy = np.meshgrid(np.linspace(z - w, z + w, 9), np.linspace(y + h, y - h, 9))
            body.sheet(np.array([[self.on_trunk(u, v, .24) for u, v in zip(r, q)] for r, q in zip(zz, yy)]), color, (0, 88, 0))
            for k in np.linspace(-.8, .8, 5):
                for s in (1, -1):
                    body.rod([self.on_trunk(z + w * k, y + s * (h - .25), .36), self.on_trunk(z + w * k, y + s * (h + .3), .36)], .07, (236, 224, 200), 6)
        cord = [self.on_trunk(z, y, 1.15) for z, y in ((-5.4, 95.6), (-3.2, 91.2), (-.4, 87.2), (2.4, 83.2), (4.0, 79.4))]
        body.rod(cord, .16, (214, 190, 140), 7)                 # a knot for each attempt on his life. This is only the newest cord
        for i, k in enumerate(np.linspace(.02, .98, 27)):
            j = k * (len(cord) - 1)
            n = min(int(j), len(cord) - 2)
            at = cord[n] + (cord[n + 1] - cord[n]) * (j - n)
            d = (cord[n + 1] - cord[n]) / np.linalg.norm(cord[n + 1] - cord[n])
            body.rod([at - d * .17, at + d * .17], .36, (188, 66, 52) if i % 10 == 9 else (196, 168, 116), 9)
        self.charm(body, 92.6)
