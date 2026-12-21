#!/usr/bin/env python3
"""Extract an AmigaDOS OFS/FFS floppy image to a directory (read-only on the image)."""
import sys, os, struct
src, dst = sys.argv[1:3]
d = open(src, 'rb').read()
assert d[:3] == b'DOS' and len(d) == 901120
ffs = d[3] & 1
B = lambda n: d[n*512:n*512+512]
L = lambda b, o: struct.unpack_from('>I', b, o)[0]
SL = lambda b, o: struct.unpack_from('>i', b, o)[0]
def name(b): return b[433:433+b[432]].decode('latin-1')
count = 0
def data(h):
    size = L(h, 324); out = bytearray(); b = h
    while True:
        for i in range(L(b, 8)):
            k = B(L(b, 308 - 4*i))
            out += k if ffs else k[24:24+L(k, 12)]
        e = L(b, 504)
        if not e: break
        b = B(e)
    assert len(out) >= size, name(h)
    return bytes(out[:size])
def walk(b, path):
    global count
    os.makedirs(path, exist_ok=True)
    for i in range(72):
        n = L(b, 24 + 4*i)
        while n:
            h = B(n); t = SL(h, 508); nm = name(h)
            assert '/' not in nm and nm not in ('.', '..')
            p = os.path.join(path, nm)
            if t == 2: walk(h, p)
            elif t == -3:
                open(p, 'wb').write(data(h)); count += 1
            else: print('skipped type', t, p)
            n = L(h, 496)
walk(B(880), dst)
print(name(B(880)), 'FFS' if ffs else 'OFS', count, 'files ->', dst)
