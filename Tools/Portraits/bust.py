"""Shoulders and clothes for a head from head_model.py, and the files that render.py turns into a picture. Scripts/MakePortraits.ps1 runs it."""
import importlib
import shutil
import sys
from pathlib import Path

import cv2
import numpy as np

import guides

from head_model import AXIS, Canvas, Head, Part, grid_faces, outward, spline


class Body:
    """Plainly coloured pieces: one colour for each point."""

    def __init__(self):
        self.p, self.f, self.c, self.count = [], [], [], 0

    def add(self, p, f, color):
        p = np.asarray(p, float).reshape(-1, 3)
        self.p.append(p)
        self.f.append(np.asarray(f) + self.count)
        self.c.append(np.broadcast_to(np.asarray(color, float), (len(p), 3)))
        self.count += len(p)

    def sheet(self, grid, color, away):
        """A cloth from a grid of points, its outside away from a place."""
        rows, columns = grid.shape[:2]
        self.add(grid, outward(grid.reshape(-1, 3), grid_faces(rows, columns), np.asarray(away, float)), color)

    def rod(self, path, radius, color, sides=12):
        path = np.asarray(path, float)
        path = spline(path, max(24, 2 * len(path))) if len(path) > 2 else np.linspace(path[0], path[1], 12)
        ahead = np.gradient(path, axis=0)
        ahead /= np.linalg.norm(ahead, axis=1, keepdims=True)
        a = np.cross(ahead, (0., 1., 0.) if abs(ahead[0, 1]) < .8 else (1., 0., 0.))
        a /= np.linalg.norm(a, axis=1, keepdims=True)
        b = np.cross(a, ahead)
        t = np.linspace(0, 2 * np.pi, sides + 1)[None, :, None]
        self.add(path[:, None] + radius * (np.cos(t) * a[:, None] + np.sin(t) * b[:, None]), grid_faces(len(path), sides + 1, True), color)

    def bell(self, at, size, color):
        """A small bell that hangs from a place."""
        out = np.array(((.0, .0), (.35, .02), (.62, .18), (.72, .5), (.78, 1.1), (.92, 1.6), (1.1, 1.85), (1.0, 1.95), (.0, 1.8)))
        t = np.linspace(0, 2 * np.pi, 29)
        r, down = out[:, :1] * size, out[:, 1:] * size
        p = np.stack(np.broadcast_arrays(at[0] + r * np.cos(t), at[1] - down, at[2] + r * np.sin(t)), -1)
        self.sheet(p, color, (at[0], at[1] - size, at[2]))


class Bust(Head):
    NECK = (.2, 2.75, 2.95, .14, .40)
    LIFT = 1.7                                              # how far the shoulders are raised toward the chin
    #            height, half the width, front, back: from the throat to below the breast
    SHOULDERS = ((97.9, 3.0, 2.7, -2.6), (97.2, 3.9, 3.1, -3.2), (96.4, 5.6, 3.5, -3.6), (95.6, 7.6, 3.9, -3.9), (94.6, 9.2, 4.3, -4.1), (93.2, 10.1, 4.9, -4.3),
                 (91.0, 10.6, 5.6, -4.3), (88.0, 10.7, 5.7, -4.2), (84.0, 10.4, 5.0, -4.0), (78.0, 10.2, 4.4, -3.8))

    def trunk_lines(self):
        """SHOULDERS as smooth lines: heights, and half the width, front and back at each."""
        if not hasattr(self, "trunk_table"):
            rows = np.array(self.SHOULDERS, float)[::-1]
            y = np.linspace(rows[0, 0], rows[-1, 0], 800)
            bell = np.exp(-np.linspace(-2.2, 2.2, 61) ** 2)
            smooth = lambda v: np.convolve(np.pad(v, 30, "edge"), bell / bell.sum(), "valid")
            self.trunk_table = y, [smooth(np.interp(y, rows[:, 0], rows[:, i])) for i in (1, 2, 3)]
        return self.trunk_table

    def trunk(self, turn, y, off=0.):
        """The cloth at a turn in radians from the front (+ = their right) and a height."""
        heights, lines = self.trunk_lines()
        side, front, back = (np.interp(y, heights, line) for line in lines)
        c, s = np.cos(turn), np.sin(turn)
        q = 2.35
        r = (np.abs(c / np.where(c > 0, front, -back)) ** q + np.abs(s / side) ** q) ** (-1 / q) + off
        return np.stack(np.broadcast_arrays(r * c, y, r * s), -1)

    def on_trunk(self, z, y, off=0.):
        """The cloth seen from the front at (z, y)."""
        turn = np.linspace(-1.5, 1.5, 601)
        p = self.trunk(turn, y, 0.)
        return p[np.argmin(np.abs(p[:, 2] - z))] + (off, 0, 0)

    def robe(self, body, color):
        turn = np.linspace(-np.pi, np.pi, 181)
        y = np.linspace(97.6, 78.0, 120)
        # Folds run down from the shoulders and out to the sleeves.
        fold = .16 * np.sin(turn[None] * 9 + y[:, None] * .5) * np.clip((96 - y[:, None]) / 6, 0, 1) + .10 * np.sin(turn[None] * 17 - y[:, None] * .8) * np.clip((93 - y[:, None]) / 8, 0, 1)
        fold = fold * np.clip(np.abs(turn[None]) * 1.6 - .35, 0, 1)
        p = self.trunk(turn[None], y[:, None], fold)
        open_neck = (p[..., 0] > 0) & (np.abs(p[..., 2] + .1) < (p[..., 1] - 92.6) * .62)         # skin between the two sides of the collar
        f = outward(p.reshape(-1, 3), grid_faces(len(y), len(turn)), np.array((0., 90., 0.)))
        bare = open_neck.reshape(-1)[f].all(1)
        body.add(p, f[~bare], color)
        body.chest = p.reshape(-1, 3), f[bare]

    def band(self, body, way, wide, thick, color, steps=90):
        """A flat strip along places (z, y, how far off the cloth)."""
        way = spline(np.array(way, float), steps)
        self.strip(body, np.array([self.on_trunk(z, y, off) for z, y, off in way]), wide, thick, color)

    def strip(self, body, p, wide, thick, color):
        """The same along points in space."""
        ahead = np.gradient(p, axis=0)
        ahead /= np.linalg.norm(ahead, axis=1, keepdims=True)
        out = p * (1, 0, 1)
        out /= np.linalg.norm(out, axis=1, keepdims=True)
        side = np.cross(ahead, out)
        side /= np.linalg.norm(side, axis=1, keepdims=True)
        u = np.linspace(-1, 1, 13)
        body.sheet(p[:, None] + side[:, None] * (u * wide / 2)[None, :, None] + out[:, None] * (thick * (1 - np.abs(u) ** 6))[None, :, None], color, (0, 90, 0))

    def collar(self, body, under, trim, robe):
        """Left over right, as the living wear it: a white under-collar, a coloured edge, then the robe's own broad one."""
        for color, lift, wide, off in ((under, .62, .95, .10), (trim, .12, .95, .26), (robe, -.75, 1.75, .42)):
            for s, over in ((1, 0.), (-1, .18)):                            # her right side lies below
                t = np.linspace(np.pi, np.pi * .36, 9)                     # from behind the neck round its side, standing a little away
                far = 3.35 + off - lift * .25
                ring = np.stack((-.1 + far * np.cos(t), 98.0 + lift * .9 - .9 * ((np.pi - t) / 2) ** 2, s * far * 1.04 * np.sin(t)), 1)
                front = ((2.35 - lift * .30, 95.6), (1.25 - lift * .35, 93.9), (-.35 - lift * .35, 91.7), (-2.3 - lift * .3, 88.6), (-4.0, 84.0))
                way = spline(np.vstack((ring, [self.on_trunk(s * z, y + lift, off + over) for z, y in front])), 150)
                self.strip(body, way, wide, .16, color)

    def apron(self, body, color, strap):
        z = np.linspace(-1, 1, 41)
        y = np.linspace(90.2, 78, 50)
        wide = np.interp(y, (78, 86, 90.2), (7.6, 6.4, 4.6))
        p = np.array([[self.on_trunk(u * w, h, 1.35) for u in z] for h, w in zip(y, wide)])
        body.sheet(p, color, (0, 86, 0))
        self.band(body, ((-4.6, 90.0, 1.38), (-2.4, 90.25, 1.38), (0, 90.3, 1.38), (2.4, 90.25, 1.38), (4.6, 90.0, 1.38)), .55, .14, strap)
        for s in (1, -1):
            self.band(body, ((s * 4.1, 89.9, 1.3), (s * 4.6, 92.4, .9), (s * 5.1, 94.6, .55), (s * 5.3, 95.9, .35)), 1.05, .20, strap)
            at = self.on_trunk(s * 4.15, 90.2, 1.65)
            t, rho = np.linspace(0, 2 * np.pi, 25), np.array((0., .25, .42, .5))[:, None]
            stud = np.stack(np.broadcast_arrays(at[0] + .22 * np.cos(rho * np.pi), at[1] + rho * np.sin(t), at[2] + rho * np.cos(t)), -1)
            body.sheet(stud, (222, 172, 74), at - (1, 0, 0))

    def charm(self, body, y):
        """The brass charm every warrior carries, on a red cord."""
        red = (188, 52, 42)
        for s in (1, -1):
            body.rod([self.on_trunk(s * 2.5, 96.6, .75), self.on_trunk(s * 1.9, 94.6, .85), self.on_trunk(s * .9, 92.4, .95), self.on_trunk(0, y + .2, 1.45)], .11, red)
        body.bell(self.on_trunk(0, y + .15, 1.75), .78, (230, 180, 78))

    def lifted(self, p):
        """Shoulders and clothes nearer the chin. What is worn on the head stays where it is."""
        return p + np.stack((0 * p[:, 1], self.LIFT * np.clip((101.6 - p[:, 1]) / 3.2, 0, 1), 0 * p[:, 1]), 1)

    def dress(self, body):
        raise NotImplementedError

    def write(self, folder):
        folder.mkdir(parents=True, exist_ok=True)
        for name, part in zip(("skin", "hair"), self.build()):
            p, uv, n, f, _ = part.join()
            np.savez(folder / f"{name}.npz", p=p, uv=uv, n=n, f=f)
        body = Body()
        self.dress(body)
        p, f, c = (np.concatenate(v) for v in (body.p, body.f, body.c))
        np.savez(folder / "body.npz", p=self.lifted(p) * (1, 1, -1), f=f[:, ::-1], c=c)
        if hasattr(body, "chest"):
            p, f = body.chest
            np.savez(folder / "chest.npz", p=self.lifted(p) * (1, 1, -1), f=f[:, ::-1], c=np.broadcast_to(self.SKIN, p.shape))
        for name, sheet in (("skin", self.paint_skin()), ("hair", self.paint_hair())):
            cv2.imwrite(str(folder / f"{name}.png"), sheet[..., ::-1])
        guides.save(self.guides, folder / "guides.json")
        # The same once more with closed eyes, in a folder of its own.
        shut = folder / "shut"
        shutil.rmtree(shut, ignore_errors=True)
        shut.mkdir()
        for file in (*folder.glob("*.npz"), folder / "hair.png"):
            shutil.copy(file, shut)
        Canvas.closed = True
        cv2.imwrite(str(shut / "skin.png"), self.paint_skin()[..., ::-1])
        Canvas.closed = False


if __name__ == "__main__":                                  # python bust.py kanae Kanae OUT_FOLDER [--draft]
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    getattr(importlib.import_module(sys.argv[1]), sys.argv[2])().write(Path(sys.argv[3]))
