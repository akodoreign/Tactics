"""Keeps what a picture with closed eyes changes, and nothing else.   python blink.py OPEN.png SHUT.png OUT.png"""
import sys

import cv2
import numpy as np

a, b = (cv2.imread(f, cv2.IMREAD_UNCHANGED).astype(np.float32) for f in sys.argv[1:3])
far = np.abs(a - b).max(2)
mask = cv2.dilate((far > 10).astype(np.uint8), np.ones((5, 5), np.uint8)).astype(np.float32)
mask = cv2.GaussianBlur(mask, (5, 5), 0) * (b[..., 3] / 255)
out = b.copy()
out[mask == 0] = 0
out[..., 3] = mask * 255
if not .0005 < (mask > .5).mean() < .2:
    sys.exit(f"a blink should change the eyes only, not {(mask > .5).mean():.4f} of the picture")
cv2.imwrite(sys.argv[3], np.round(out).astype(np.uint8), (cv2.IMWRITE_PNG_COMPRESSION, 9))
