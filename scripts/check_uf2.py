# SPDX-License-Identifier: MIT
"""Validate the release archive against Adafruit nRF52 UF2 0.6.0 (S140 6.1.1)."""
from pathlib import Path
from struct import unpack_from
import sys

START, END = 0x26000, 0xAD000
NAMES = {f"silakka-mod-{name}.uf2" for name in ("left-full", "right-full", "settings-reset")}


def check(path):
    data = path.read_bytes()
    if not data or len(data) % 512:
        raise ValueError(f"{path}: incomplete UF2")
    blocks = len(data) // 512
    for i in range(blocks):
        magic, magic2, flags, addr, size, num, total, family = unpack_from("<8I", data, 512*i)
        if (magic, magic2, unpack_from("<I", data, 512*i+508)[0]) != (
                0x0A324655, 0x9E5D5157, 0x0AB16F30):
            raise ValueError(f"{path}: bad magic at block {i}")
        if flags != 0x2000 or family != 0xADA52840 or total != blocks or num != i:
            raise ValueError(f"{path}: invalid family, flags or numbering at block {i}")
        if size != 256 or addr != START + i * 256 or addr + size > END:
            raise ValueError(f"{path}: block {i} at {addr:#x}, payload {size}, limit {END:#x}")
    last = START + blocks * 256
    print(f"PASS {path.name}: {blocks} blocks, [{START:#x}, {last:#x}), {END-last} bytes spare")


if __name__ == "__main__":
    files = [p for p in Path(sys.argv[1]).rglob("*") if p.is_file()]
    if len(files) != 3 or {p.name for p in files} != NAMES:
        raise ValueError(f"Unexpected archive contents: {files}")
    for image in sorted(files):
        check(image)
