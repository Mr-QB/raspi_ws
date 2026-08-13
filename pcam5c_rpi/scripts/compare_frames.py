#!/usr/bin/env python3
import sys
from PIL import Image

if len(sys.argv) != 3:
    sys.exit("usage: compare_frames.py FRAME_A FRAME_B")
with Image.open(sys.argv[1]) as a, Image.open(sys.argv[2]) as b:
    a = a.convert("L"); b = b.convert("L")
    if a.size != b.size: sys.exit("WARNING: frames have different resolutions")
    mad = sum(abs(x-y) for x, y in zip(a.getdata(), b.getdata())) / (a.width*a.height)
print(f"mean_absolute_difference: {mad:.3f}")
if mad < .1: print("WARNING: camera stream may be frozen.")
