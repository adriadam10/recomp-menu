#!/usr/bin/env python3
"""Rewrite the pictures the tests compare with, and pack them: the test programs write PNG without compression.

Usage: python3 tests/update_golden.py BUILD [kit|menu]...   then look at the changed pictures before committing them."""

import os
import struct
import subprocess
import sys
import zlib
from pathlib import Path

TESTS = Path(__file__).resolve().parent


def pack(png: Path) -> None:
    data, at, idat, head, tail = png.read_bytes(), 8, b"", b"", b""
    while at < len(data):
        size = struct.unpack(">I", data[at : at + 4])[0]
        chunk = data[at : at + 12 + size]
        at += 12 + size
        if chunk[4:8] == b"IDAT":
            idat += chunk[8:-4]
        elif idat:
            tail += chunk
        else:
            head += chunk
    body = b"IDAT" + zlib.compress(zlib.decompress(idat), 9)
    packed = data[:8] + head + struct.pack(">I", len(body) - 4) + body + struct.pack(">I", zlib.crc32(body)) + tail
    if len(packed) < len(data):
        png.write_bytes(packed)


def main() -> None:
    build = Path(sys.argv[1]).resolve() / "tests"
    for name in sys.argv[2:] or ["kit", "menu"]:
        golden = TESTS / name / "golden"
        (build / "out").mkdir(exist_ok=True)
        subprocess.run([build / f"test_{name}", golden, build / "out"], env={**os.environ, "UPDATE_GOLDEN": "1"}, check=True)
        for png in golden.glob("*.png"):
            pack(png)


if __name__ == "__main__":
    main()
