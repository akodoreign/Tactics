"""Widens and softens a drawing of loose hair, so that hair may also move to where it was not.   python loose.py IN.png OUT.png"""
import sys

import cv2
import numpy as np

a = cv2.imread(sys.argv[1], cv2.IMREAD_GRAYSCALE)
cv2.imwrite(sys.argv[2], cv2.GaussianBlur(cv2.dilate(a, np.ones((5, 5), np.uint8)), (5, 5), 0), (cv2.IMWRITE_PNG_COMPRESSION, 9))
