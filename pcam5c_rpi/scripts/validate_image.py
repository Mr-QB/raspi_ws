#!/usr/bin/env python3
"""Decode and reject corrupt, empty, black, white, or near-uniform images."""
import argparse
import math
import sys
from pathlib import Path

try:
    from PIL import Image, UnidentifiedImageError
except ImportError:
    print("RESULT: FAIL\nREASON: Pillow is required (install python3-pil).")
    sys.exit(2)

def fail(reason):
    print(f"RESULT: FAIL\nREASON: {reason}")
    return 1

def inspect(path):
    if not path.is_file(): return fail("file does not exist")
    if path.stat().st_size == 0: return fail("file size is zero")
    try:
        with Image.open(path) as image:
            image.load()
            width, height = image.size
            pixels = list(image.convert("L").getdata())
    except (UnidentifiedImageError, OSError, ValueError) as exc:
        return fail(f"image cannot be decoded: {exc}")
    if width <= 0 or height <= 0 or not pixels: return fail("invalid image dimensions")
    total = len(pixels); low = sum(p <= 5 for p in pixels); high = sum(p >= 250 for p in pixels)
    mean = sum(pixels) / total; variance = sum((p - mean) ** 2 for p in pixels) / total
    std = math.sqrt(variance); minimum, maximum = min(pixels), max(pixels); dynamic = maximum - minimum
    print("IMAGE VALIDATION")
    print(f"file: {path}\nresolution: {width}x{height}\ndecoded: YES")
    print(f"mean: {mean:.2f}\nstd: {std:.2f}\nmin: {minimum}\nmax: {maximum}")
    print(f"near_black_ratio: {low / total:.4%}\nnear_white_ratio: {high / total:.4%}\ndynamic_range: {dynamic}")
    if low / total >= .995 and mean <= 3: return fail("image is effectively black")
    if high / total >= .995 and mean >= 252: return fail("image is effectively white")
    if std < 1.0 or dynamic <= 3: return fail("image is nearly uniform")
    if low / total >= .90 and mean < 15:
        print("WARNING: image is near-dark, but contains measurable structure.")
    print("RESULT: PASS")
    return 0

if __name__ == "__main__":
    parser = argparse.ArgumentParser(); parser.add_argument("image", type=Path)
    sys.exit(inspect(parser.parse_args().image))
