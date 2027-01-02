"""Which hair hangs where: fringe, both sides, and what falls behind. Used for the guide curves that the game moves and for the map of loose hair."""
import json

import numpy as np


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def places(p):
    """For points (x forward, y up, z to one side): how much each belongs to the fringe, the side with z > 0, the other side, and the back."""
    x, y, z = p.T
    fringe = smooth(3, 5.5, x) * smooth(5.8, 4.2, np.abs(z)) * smooth(102, 104, y)
    side = (1 - fringe) * smooth(-4.5, -2, x)
    one = smooth(-1.5, 1.5, z)
    return np.stack((fringe, side * one, side * (1 - one), 1 - fringe - side), 1)


def choose(locks, each=3):
    """A few locks for each place, the longer ones, as 24 points from root to tip."""
    out = {}
    for name in ("fringe", "right", "left", "back"):
        out[name] = []
    for path in locks:
        long = np.linalg.norm(np.diff(path, axis=0), axis=1).sum()
        if long < 2.5:
            continue
        at = places(path[-1:])[0]
        k = np.linspace(0, len(path) - 1, 24)
        curve = np.stack([np.interp(k, np.arange(len(path)), path[:, i]) for i in range(3)], 1)
        out[("fringe", "right", "left", "back")[int(at.argmax())]].append((long, curve))
    for name, found in out.items():
        found.sort(key=lambda a: -a[0])
        pick = found[:: max(1, len(found) // (2 * each))][:each]
        out[name] = [[[round(float(v), 2) for v in q] for q in curve] for _, curve in pick]
    return out


def save(locks, file):
    file.write_text(json.dumps(choose(locks), separators=(",", ":")), encoding="utf-8")
