#!/usr/bin/env python3
"""Create a small, opaque RGB icon0.png without external dependencies."""
import struct
import sys
import zlib

W = H = 512
BG = (17, 24, 39)
BLUE = (35, 115, 240)
WHITE = (245, 248, 255)
FONT = {
    "G": ["01110","10000","10000","10111","10001","10001","01110"],
    "T": ["11111","00100","00100","00100","00100","00100","00100"],
    "M": ["10001","11011","10101","10101","10001","10001","10001"],
}
pixels = bytearray()
for y in range(H):
    for x in range(W):
        if y < 22 or y >= H - 22:
            c = BLUE
        elif 28 < y < 484 and 28 < x < 484:
            c = BG
        else:
            c = BLUE
        pixels.extend(c)

scale = 28
word = "GTMM"
glyph_w = 5 * scale
gap = scale
total = len(word) * glyph_w + (len(word) - 1) * gap
start_x = (W - total) // 2
start_y = (H - 7 * scale) // 2
for n, letter in enumerate(word):
    for gy, row in enumerate(FONT[letter]):
        for gx, bit in enumerate(row):
            if bit == "1":
                x0 = start_x + n * (glyph_w + gap) + gx * scale
                y0 = start_y + gy * scale
                for yy in range(y0, y0 + scale):
                    for xx in range(x0, x0 + scale):
                        p = (yy * W + xx) * 3
                        pixels[p:p+3] = bytes(WHITE)

def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xffffffff)

raw = b"".join(b"\x00" + pixels[y * W * 3:(y + 1) * W * 3] for y in range(H))
png = b"\x89PNG\r\n\x1a\n"
png += chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0))
png += chunk(b"IDAT", zlib.compress(raw, 9))
png += chunk(b"IEND", b"")
out = sys.argv[1] if len(sys.argv) > 1 else "sce_sys/icon0.png"
with open(out, "wb") as f:
    f.write(png)
