"""Gather what is known about a stretch of the game's code: brief.py FIRST LAST  (hexadecimal addresses, LAST included)

Writes build/brief/FIRST/:
  functions.tsv   address, size, grade so far, name, number of callers
  asm.txt         the instructions, with calls, strings, floats and data addresses spelled out
  callers.txt     who calls each function, and pointers to it in data (tables of virtual functions)
  data.txt        the data the stretch uses: address, which functions, contents
These hold game code: they stay in the git-ignored build/ folder.
"""
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from check import listing  # noqa: E402
from dol import ROOT, Game  # noqa: E402


def words(g, t):
    raw = g.bytes(t, 200)
    if not raw:
        return 'bss' if g.is_bss(t) else ''
    s = raw.split(b'\0')[0]
    if len(s) > 2 and all(32 <= c < 127 or c in (9, 10) for c in s):
        return json.dumps(s.decode())
    raw = raw[:16].ljust(16, b'\0')
    out = []
    for f, w in zip(struct.unpack('>4f', raw), struct.unpack('>4I', raw)):
        out.append(g.name(w) if w in g.size else f'{f:.7g}f' if w == 0 or 1e-6 < abs(f) < 1e7 else f'{w:#x}')
    d, = struct.unpack('>d', raw[:8])
    return ' '.join(out) + (f' (double {d:.10g})' if 1e-6 < abs(d) < 1e12 else '')


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    g = Game()
    first, last = int(sys.argv[1], 16), int(sys.argv[2], 16)
    pick = [a for a in g.entries if first <= a <= last]
    out = os.path.join(ROOT, 'build', 'brief', '-'.join(sys.argv[1:3]).replace(' ', ''))
    os.makedirs(out, exist_ok=True)
    grades = {}
    try:
        for rows in json.load(open(os.path.join(ROOT, 'config', 'grades.json'))).values():
            grades.update({r[0]: r[3] for r in rows})
    except OSError:
        pass
    calls, tables, want = {a: set() for a in pick}, {a: [] for a in pick}, set(pick)
    for a, data in g.segments:
        if a == 0x80100000:
            continue
        for i, (w,) in enumerate(struct.iter_unpack('>I', data[:len(data) // 4 * 4])):
            at = a + 4 * i
            if w in want:
                tables[w].append(at)
            if w >> 26 == 18:
                t = (at + (w & 0x3FFFFFC) - ((w & 0x2000000) << 1)) & 0xFFFFFFFF
                if t in want:
                    calls[t].add(g.owner(at) or at)
    used = {}

    def meaning(at):
        def ask(t):
            if t in g.size:
                return g.name(t)
            used.setdefault(t, set()).add(at)
            return f'{g.name(t)} = {words(g, t)}'
        return ask

    with open(os.path.join(out, 'asm.txt'), 'w', encoding='utf-8') as f:
        for a in pick:
            f.write(f'==== {g.name(a)}  {a:08X} size {g.size[a]:#x}\n')
            for k, m, ops, note in listing(g.bytes(a, g.size[a]), a, meaning(a)):
                f.write(f'{k:5x}  {m:9} {ops}' + (f'    ; {note}' if note else '') + '\n')
            f.write('\n')
    with open(os.path.join(out, 'functions.tsv'), 'w') as f:
        for a in pick:
            f.write(f'{a:08X}\t{g.size[a]}\t{grades.get(a, "")}\t{g.name(a)}\t{len(calls[a])}\n')
    with open(os.path.join(out, 'callers.txt'), 'w') as f:
        for a in pick:
            f.write(f'{g.name(a)}: ' + ' '.join(g.name(x) for x in sorted(calls[a])[:16]) +
                    (f' (+{len(calls[a]) - 16})' if len(calls[a]) > 16 else '') +
                    (' | in data at ' + ' '.join(f'{x:08X}' for x in tables[a][:8]) if tables[a] else '') + '\n')
    with open(os.path.join(out, 'data.txt'), 'w', encoding='utf-8') as f:
        for t in sorted(used):
            f.write(f'{t:08X}  {words(g, t)}  <- ' + ' '.join(g.name(x) for x in sorted(used[t])[:8]) + '\n')
    print(f'{len(pick)} functions, {sum(g.size[a] for a in pick)} bytes: {re.sub(re.escape(os.sep), "/", out)}')


if __name__ == '__main__':
    main()
