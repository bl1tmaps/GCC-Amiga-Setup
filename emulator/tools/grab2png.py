#!/usr/bin/env python3
"""grab2png.py IN OUT : turn a scrgrab dump into PNG (hires pixels doubled in height; every source pixel 2x2 or 2x4)"""
import sys, struct, zlib
d = open(sys.argv[1], 'rb').read(); w, h, dep, bpr = struct.unpack_from('>4I', d)
n = 1 << dep; pal = [bytes(x >> 24 for x in struct.unpack_from('>3I', d, 16 + 12*i)) for i in range(n)]; o = 16 + 12*n
sy = 4 if h < 300 else 2; rows = b''
for y in range(h):
    ln = b''.join(pal[sum(((d[o + (p*h + y)*bpr + x//8] >> (7 - x % 8)) & 1) << p for p in range(dep))] * 2 for x in range(w))
    rows += (b'\0' + ln) * sy
c = lambda t, b: struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b))
open(sys.argv[2], 'wb').write(b'\x89PNG\r\n\x1a\n' + c(b'IHDR', struct.pack('>2I5B', w*2, h*sy, 8, 2, 0, 0, 0)) + c(b'IDAT', zlib.compress(rows)) + c(b'IEND', b''))
