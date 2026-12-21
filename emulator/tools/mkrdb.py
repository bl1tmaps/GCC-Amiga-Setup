#!/usr/bin/env python3
"""mkrdb.py FILE MB : new sparse hard-disk image with a Rigid Disk Block and one bootable FFS (DOS\\1) partition HD0"""
import sys, struct
f, mb = sys.argv[1], int(sys.argv[2])
H, S = 16, 63; cyl = mb * 2048 // (H * S); NO = 0xffffffff
def fin(w):
    w += [0] * (64 - len(w)); w[2] = 0; w[2] = -sum(w) & NO
    return struct.pack('>64I', *w).ljust(512, b'\0')
s = lambda t, n: list(struct.unpack(f'>{n}I', t.ljust(4 * n, b'\0')))
r = [0x5244534B, 64, 0, 7, 512, 0x17, NO, 1, NO, NO] + [NO] * 6 + [cyl, S, H, 1, cyl, 0, 0, 0, cyl, cyl, 3, 0, 0, 0, 0, 0]
r += [0, 2 * H * S - 1, 2, cyl - 1, H * S, 0, 1, 0] + s(b'UAE', 2) + s(b'GCCTEST', 4) + s(b'1', 1)
name = b'\x03HD0'
p = [0x50415254, 64, 0, 7, NO, 1, 0, 0, 0] + s(name, 8) + [0] * 15
p += [16, 128, 0, H, 1, S, 2, 0, 0, 2, cyl - 1, 100, 0, 0x7fffffff, 0x7ffffffe, 0, 0x444F5301]
with open(f, 'wb') as o:
    o.write(fin(r)); o.write(fin(p)); o.truncate(cyl * H * S * 512)
