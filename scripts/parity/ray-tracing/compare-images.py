#!/usr/bin/env python3
# Compares ray tracing frame dumps (ELPIDA_TEST_RT_DUMP of the out/claude/src-rtimg test build) with a reference:
# tiles rendered in each, and per pixel whether the four floats are bit-identical (over tiles rendered in both).
# Usage: compare-images.py REFERENCE.bin OTHER.bin...
import struct, sys

def load(path):
    b = open(path, 'rb').read()
    assert b[:5] == b'RTIMG', path
    size, per_row, tile = struct.unpack_from('<3I', b, 5)
    interleaved = b[17]
    n = per_row * per_row
    rendered = b[18:18 + n]
    pixels = b[18 + n:]
    assert len(pixels) == size * size * 16, path
    return size, per_row, tile, interleaved, rendered, pixels

def pixels_of_tile(t, size, per_row, tile, interleaved):
    col, row = t % per_row, t // per_row
    for j in range(tile):
        for i in range(tile):
            if interleaved: x, y = col + i * per_row, row + j * per_row
            else: x, y = col * tile + i, row * tile + j
            yield y * size + x

ref = load(sys.argv[1])
size, per_row, tile, il, rref, pref = ref
print(f"reference {sys.argv[1]}: {size}x{size}, {sum(rref)} of {per_row * per_row} tiles rendered")
for path in sys.argv[2:]:
    s2, pr2, t2, il2, r2, p2 = load(path)
    if (s2, pr2, t2, il2) != (size, per_row, tile, il):
        print(f"{path}: different layout"); continue
    both = [t for t in range(per_row * per_row) if rref[t] and r2[t]]
    diff = 0; maxd = 0.0; checked = 0
    for t in both:
        for p in pixels_of_tile(t, size, per_row, tile, il):
            checked += 1
            a = pref[p * 16:p * 16 + 16]; b = p2[p * 16:p * 16 + 16]
            if a != b:
                diff += 1
                fa = struct.unpack('<4f', a); fb = struct.unpack('<4f', b)
                maxd = max(maxd, max(abs(x - y) for x, y in zip(fa, fb)))
    print(f"{path}: {sum(r2)} tiles rendered, {len(both)} compared ({checked} pixels): "
          + ("IDENTICAL" if diff == 0 else f"{diff} pixels differ, max difference {maxd:g}"))
