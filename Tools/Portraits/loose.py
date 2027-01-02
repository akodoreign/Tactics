"""Makes the sheets for hair that moves, and checks that at rest they add up to the picture.

    python loose.py WHOLE.png FOLDER OUT      reads FOLDER/loose.png, bare.png, front.png and back.png, writes OUT_loose.png and so on
"""
import sys

import cv2
import numpy as np

whole, folder, out = sys.argv[1:4]
read = lambda f: cv2.imread(f, cv2.IMREAD_UNCHANGED).astype(np.float32) / 255
picture, free, bare, front, back = read(whole), read(f"{folder}/loose.png")[..., :3], *(read(f"{folder}/{n}.png") for n in ("bare", "front", "back"))
free = cv2.resize(free, picture.shape[1::-1], interpolation=cv2.INTER_LINEAR)
step = np.clip((free.max(2) - .05) / .13, 0, 1)             # near its root the hair belongs to the head
step = step * step * (3 - 2 * step)
for sheet in (front, back):
    sheet[..., 3] *= step


def over(top, under):
    a, b = top[..., 3:], under[..., 3:]
    alpha = a + b * (1 - a)
    return np.concatenate(((top[..., :3] * a + under[..., :3] * b * (1 - a)) / np.maximum(alpha, 1e-5), alpha), 2)


rest = over(front, over(bare, back))
far = np.abs(rest[..., :3] * rest[..., 3:] - picture[..., :3] * picture[..., 3:]).max(2)
off = (far > .12).mean()
print(f"SHEETS {off * 100:.2f}% of the picture differs at rest, {far.max():.2f} at most")
if off > .012:
    sys.exit("the sheets do not add up to the picture")
# Hair may move to where it was not, so the map of how it moves is widened.
wide = cv2.resize(free, (free.shape[1] // 4, free.shape[0] // 4), interpolation=cv2.INTER_AREA)
wide = cv2.GaussianBlur(cv2.dilate(wide, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (15, 15))), (9, 9), 0)
cv2.imwrite(f"{out}_loose.png", np.round(wide * 255).astype(np.uint8), (cv2.IMWRITE_PNG_COMPRESSION, 9))
for name, sheet in (("bare", bare), ("front", front), ("back", back)):
    sheet = np.round(sheet * 255).astype(np.uint8)
    hair = name != "bare"
    if hair:                                                # the colour goes on past the edge, or the edge would pick up black
        solid = (sheet[..., 3] > 0).astype(np.uint8)
        sheet[..., :3] = np.where(solid[..., None] > 0, sheet[..., :3], cv2.dilate(sheet[..., :3] * solid[..., None], np.ones((5, 5), np.uint8)))
    cv2.imwrite(f"{out}_{name}.png", sheet, (cv2.IMWRITE_PNG_COMPRESSION, 9))
