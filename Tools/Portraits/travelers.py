"""The Travelers: optional recruits, more than ten years on the road since anyone wrote about them. Drawn anew, all of them."""
import numpy as np

from head_model import oval
from joined import PLAIN_LINE, tones
from person import Person, jaw, nose


class Natsuko(Person):
    """A wrestler past forty who has stopped counting: weathered, broad, cropped black hair, a nose broken twice and a grin that was not."""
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
    CREASES = ((((1.42, 104.85), (1.85, 104.35), (1.95, 103.85)), (.01, .08, .01)), (((4.65, 107.15), (5.05, 106.85), (5.35, 106.4)), (.07, .05, .01)), (((4.7, 107.5), (5.15, 107.3), (5.5, 107.0)), (.05, .04, .01)))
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
