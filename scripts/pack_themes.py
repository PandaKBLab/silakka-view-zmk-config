# SPDX-License-Identifier: MIT
"""Pack Color View gh-pages 60-frame sprite sheets into 3-bit RLE rows.
Input: directory containing panda, orbit, analog, eyes, quest PNG sheets (1280x1152).
Output: one C include per hand and scene, with hashes for tests.
"""
from pathlib import Path
import sys
from PIL import Image
src, dest = map(Path, sys.argv[1:3])
for theme in ("orbit", "analog", "eyes", "quest"):
    image = Image.open(src / (theme + ".png")).convert("RGB")
    assert image.size == (1280, 1152)
    for side, side_offset in (("left",0),("right",128)):
        runs, offsets, hashes, dictionary = [], [], [], {}
        for frame in range(60):
            image_frame = image.crop((frame%5*256+side_offset,frame//5*96,frame%5*256+side_offset+128,frame//5*96+96))
            data = []
            for r,g,b in image_frame.getdata():
                assert all(c in (0,255) for c in (r,g,b)), "not an eight-color sheet"
                data.append((r//255)|(g//255)<<1|(b//255)<<2)
            data = tuple(data)
            h = 2166136261
            for y in range(96):
                row = data[y*128:(y+1)*128]
                for pixel in row:
                    h = ((h ^ pixel) * 16777619) & 0xffffffff
                if row not in dictionary:
                    dictionary[row] = len(runs)
                    x = 0
                    while x < 128:
                        end = x + 1
                        while end < 128 and end-x < 32 and row[end] == row[x]:
                            end += 1
                        runs.append((end-x-1)<<3 | row[x])
                        x = end
                offsets.append(dictionary[row])
            hashes.append(h)
        typ = "uint16_t" if len(runs) <= 65535 else "uint32_t"
        def array(ctype, name, vals, n):
            return f"static const {ctype} {theme}_{name}[] = {{\n" + "\n".join(
                "    "+",".join(str(v) + ("u" if ctype == "uint32_t" else "") for v in vals[i:i+n])+","
                for i in range(0,len(vals),n)) + "\n};\n"
        # Use uint32 offsets only when required.
        output = "/* Generated from the Color View gh-pages paired theme sheet. */\n"
        output += array(typ,"offsets",offsets,16)
        output += array("uint8_t","runs",runs,24)
        output += "#ifdef SV_VERIFY_FRAMES\n" + array("uint32_t","hashes",hashes,6) + "#endif\n"
        name = f"{theme}_{side}.inc"
        (dest/name).write_text(output,encoding="utf8",newline="\n")
        print(name,len(runs),len(offsets)*(2 if typ=="uint16_t" else 4),len(output))
