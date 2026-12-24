"""Tidy config/functions.tsv, which came from Red Two's recompiler: functions.py [--write]

The recompiler lists every address something enters at. Here entries inside another function go, a function whose last
instruction (the return) was left out gets it, and code no function covers is added.
"""
import os
import sys

from dol import ROOT, Game

g = Game()
BLR = 0x4E800020


def called():
    """Every address a bl goes to."""
    out = set()
    for a, n in g.size.items():
        for p in range(a, a + n, 4):
            w = g.word(p)
            if w >> 26 == 18 and w & 1:
                off = w & 0x3FFFFFC
                out.add(p + off - (off >> 25 << 26))
    return out


def end(a, stop):
    """Where the function at a ends: the first return or jump away that no earlier branch goes past."""
    far = p = a
    while p < stop:
        w = g.word(p)
        op = w >> 26
        if op == 16:
            far = max(far, p + ((w & 0xFFFC) ^ 0x8000) - 0x8000)
        elif op == 18 and not w & 1:
            off = w & 0x3FFFFFC
            to = p + off - (off >> 25 << 26)
            if a <= to < a + 0x8000 and to > p and to < stop:
                far = max(far, to)
            elif p >= far:
                return p + 4
        elif w == BLR and p >= far or w == 0x4C000064:
            return p + 4
        elif w == 0x4E800420:
            return -1
        p += 4
    return None


def main():
    calls, size = called(), dict(g.size)
    longer, inside, new, odd = [], [], [], []
    for a in sorted(size):
        if a not in size:
            continue
        e = a + size[a]
        for b in sorted(x for x in size if a < x < e) if any(a + k in size for k in range(4, size[a], 4)) else []:
            if b in calls:
                odd.append(b)
            else:
                k = b + size.pop(b)
                if g.word(e - 4) != BLR and g.word(e) != BLR and not any(x in calls for x in range(e, k, 4)):
                    e = max(e, k)
                inside.append(b)
        if g.word(e - 4) not in (BLR, 0x4C000064) and g.word(e) == BLR and (e not in size or size[e] == 4 and e not in calls):
            size.pop(e, None)
            e += 4
            longer.append(a)
        size[a] = e - a
    starts = sorted(size)
    for a, b in zip(starts, starts[1:]):
        p = a + size[a]
        while p < b and b - p < 0x10000:
            while p < b and not g.word(p):
                p += 4
            if p >= b:
                break
            e = end(p, b)
            if e is None or e < 0:
                odd.append(p)
                break
            new.append(p)
            size[p] = e - p
            p = e
    print(f'{len(longer)} lacked their return, {len(inside)} entries were inside others, {len(new)} were missing '
          f'({sum(size[x] for x in new)} bytes), unclear: {" ".join(f"{x:08X}" for x in odd)}')
    print(f'{len(size)} functions, {sum(size.values())} bytes')
    if '--write' in sys.argv:
        with open(os.path.join(ROOT, 'config', 'functions.tsv'), 'w', newline='\n') as f:
            f.writelines(f'{a:08X}\t{n}\n' for a, n in sorted(size.items()))


main()
