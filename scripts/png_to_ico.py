#!/usr/bin/env python3
"""Embed a PNG inside a Windows Vista-style ICO (single image)."""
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


def png_to_ico(png_path: str, ico_path: str) -> None:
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


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("png")
    parser.add_argument("ico")
    args = parser.parse_args()
    try:
        png_to_ico(args.png, args.ico)
    except OSError as exc:
        print(exc, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
