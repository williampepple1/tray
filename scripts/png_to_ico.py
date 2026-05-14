#!/usr/bin/env python3
"""Build a Windows .ico from a PNG.

Prefers Pillow so the ICO contains classic BMP-encoded frames (works with NSIS MUI).
Falls back to a Vista-style PNG-in-ICO container if Pillow is missing (Explorer/Qt OK;
some NSIS builds reject it).
"""
from __future__ import annotations

import argparse
import struct
import sys


def png_dimensions(data: bytes) -> tuple[int, int]:
    if len(data) < 28 or data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("Not a PNG file")
    width = int.from_bytes(data[16:20], "big")
    height = int.from_bytes(data[20:24], "big")
    return width, height


def png_to_ico_vista_embed(png_path: str, ico_path: str) -> None:
    with open(png_path, "rb") as f:
        png = f.read()

    width, height = png_dimensions(png)
    entry_w = 0 if width >= 256 else width
    entry_h = 0 if height >= 256 else height

    header = struct.pack("<HHH", 0, 1, 1)
    offset = 6 + 16
    entry = struct.pack("<BBBBHHII", entry_w, entry_h, 0, 0, 1, 32, len(png), offset)

    with open(ico_path, "wb") as f:
        f.write(header)
        f.write(entry)
        f.write(png)


def png_to_ico_pillow(png_path: str, ico_path: str) -> None:
    from PIL import Image

    with Image.open(png_path) as im:
        rgba = im.convert("RGBA")
        sizes = [(256, 256), (128, 128), (64, 64), (48, 48), (32, 32), (24, 24), (16, 16)]
        rgba.save(ico_path, format="ICO", sizes=sizes)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("png")
    parser.add_argument("ico")
    args = parser.parse_args()

    try:
        try:
            png_to_ico_pillow(args.png, args.ico)
        except ImportError:
            print(
                "Pillow not installed; writing PNG-in-ICO (may break NSIS MUI). "
                "Install with: python -m pip install Pillow",
                file=sys.stderr,
            )
            png_to_ico_vista_embed(args.png, args.ico)
    except OSError as exc:
        print(exc, file=sys.stderr)
        return 1
    except ValueError as exc:
        print(exc, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
