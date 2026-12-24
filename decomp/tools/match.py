"""Compile units with the game's own compiler and compare the instructions with the game's.

  match.py                    all units: how many functions come out exactly the same
  match.py Stats              one unit, function by function
  match.py Stats --diff Tick,StatsReset    both versions side by side (stays on this PC)
  match.py Stats --src build/scratch/me/Stats.cpp    a variant of the unit's file, with the unit's settings
  match.py Stats --off        only what doesn't match

A match proves more than check.py: the types, the order of statements and the inlining are the original's as well. A few
differing words often name the mistake (cmpwi / cmplwi: signedness; lbz + extsb: a signed byte; other registers: order of
declarations or statements).
"""
import argparse
import concurrent.futures as cf
import difflib
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys

from check import SRC, listing, unit_list
from dol import ROOT, Game

MWCC = os.path.abspath(os.environ.get('MWCC', os.path.join(ROOT, 'toolchains', 'mwcc', 'GC', '1.2.5', 'mwcceppc.exe')))
FLAGS = ('-c -proc gekko -nodefaults -Cpp_exceptions off -RTTI off -fp hard -enum int -lang=c++ -bool on '
         '-O4,p -maxerrors 3 -once').split()
OUT = os.path.join(ROOT, 'build', 'match')
G = None
DATA = {}        # {variable: how its contents differ from the game's}
ODD = {}         # {address: float constants that the game's function doesn't load}


def game():
    global G
    G = G or Game()
    return G


def plain(sym):
    """Class::Method or Name from CodeWarrior's Method__5ClassFv, Name__Fv."""
    m = re.match(r'(.+?)__(?=Q?\d|C?F)(?:Q\d)?(.*)$', sym)
    if not m:
        return sym
    cls, rest = [], m[2]
    while rest and rest[0].isdigit():
        n = re.match(r'\d+', rest)[0]
        cls.append(rest[len(n):len(n) + int(n)])
        rest = rest[len(n) + int(n):]
    return '::'.join([*cls, m[1]])


def read(path):
    """{function: [words, {offset: (type, symbol, addend, bytes of a local constant, what those bytes point at)}]}. For a
    section's own symbol the last part has the names and offsets of what is in the section."""
    d = open(path, 'rb').read()
    sh, = struct.unpack_from('>I', d, 0x20)
    n, = struct.unpack_from('>H', d, 0x30)
    sec = [struct.unpack_from('>10I', d, sh + 40 * i) for i in range(n)]
    text = lambda o: d[o:d.index(b'\0', o)].decode('latin1')
    sym = []
    for s in sec:
        if s[1] == 2:
            for o in range(s[4], s[4] + s[5], 16):
                name, v, size, info, _, shn = struct.unpack_from('>IIIBBH', d, o)
                sym.append((text(sec[s[6]][4] + name), v, size, info, shn))
    rel, points = {}, {}
    for s in sec:
        if s[1] == 4:
            points[s[7]] = [(o, sym[i >> 8][0], a) for o, i, a in struct.iter_unpack('>IIi', d[s[4]:s[4] + s[5]]) if i & 255 == 1]
    for s in sec:
        if s[1] == 4:
            for o, i, a in struct.iter_unpack('>IIi', d[s[4]:s[4] + s[5]]):
                name, v, size, info, shn = sym[i >> 8]
                more = [(x - v - a, n, b) for x, n, b in points.get(shn, ()) if v + a <= x < v + size]
                if name.startswith('...'):
                    more = [(n, w) for n, w, _, _, h in sym if h == shn and not n.startswith(('...', '@', '.'))]
                raw = d[sec[shn][4] + v + a:sec[shn][4] + v + size] if 0 < shn < 0xFF00 and sec[shn][1] == 1 and not sec[shn][2] & 4 else b''
                rel[s[7], o & ~3] = i & 255, name, a, raw, more
    out = {}
    for name, v, size, info, shn in sym:
        if info & 15 == 2 and size and 0 < shn < 0xFF00:
            raw = d[sec[shn][4] + v:sec[shn][4] + v + size]
            out[name] = [w for w, in struct.iter_unpack('>I', raw)], {o - v: r for (s, o), r in rel.items() if s == shn and v <= o < v + size}
    return out


def target(g, at, w):
    """The address the game's instruction points at, when it can tell alone."""
    from dol import R13, R2
    op, reg = w >> 26, w >> 16 & 31
    if op == 18:
        off = w & 0x3FFFFFC
        return (at + off - (off >> 25 << 26)) & 0xFFFFFFFF
    if reg in (2, 13) and op in (14, *range(32, 56)):
        return (R2 if reg == 2 else R13) + (w & 0xFFFF) - ((w & 0x8000) << 1)
    return None


def address(g, sym):
    return g.find(plain(sym)) if not sym.startswith(('@', '...')) else None


# the functions the compiler calls by itself: names of its own, so a wrong one (an unsigned division) must be told by address
HELPERS = {'__construct_array': 0x8004D7E0, '__destroy_arr': 0x8004D768, '__register_global_object': 0x8004D65C,
           '__ptmf_scall': 0x8004DDD0, '__end__catch': 0x8004E294, '__cvt_fp2unsigned': 0x8004F5DC,
           '__cvt_dbl_usll': 0x8004FB70, '__cvt_sll_flt': 0x8004FABC, '__div2i': 0x8004F724, '__div2u': 0x8004F638,
           '__mod2i': 0x8004F940, '__mod2u': 0x8004F85C, '__shl2i': 0x8004FA4C, '__shr2i': 0x8004FA94, '__shr2u': 0x8004FA70}


def same_place(g, t, name, add, raw, more):
    """Whether the game's address t can be what our symbol stands for: the same place if its name is known, the same
    contents if it is ours (strings, jump tables, constant lists)."""
    known = address(g, name)
    if known:
        if t == known + add and any(raw) and not same_contents(g, t, name, raw, more):
            theirs = g.bytes(t, len(raw)) or b''
            k = next((k for k in range(0, len(raw), 4) if theirs[k:k + 4] != raw[k:k + 4] and not any(o == k for o, _, _ in more)), 0)
            DATA[plain(name)] = f'at +{add + k:x}: game {theirs[k:k + 4].hex()}, ours {raw[k:k + 4].hex()}'
        return t == known + add
    if name.startswith('...'):
        bases = {address(g, n) - v for n, v in more if address(g, n)}
        return not bases or t - add in bases
    if not raw:
        return HELPERS.get(plain(name), t) == t
    return same_contents(g, t, name, raw, more)


def same_contents(g, t, name, raw, more):
    theirs, skip = g.bytes(t, len(raw)), set()
    if len(theirs or b'') < len(raw):
        return False
    for o, n, a in more:
        skip.update(range(o, o + 4))
        to = address(g, n)
        if to and int.from_bytes(theirs[o:o + 4], 'big') != to + a:
            return False
    if name.startswith('__vt__'):       # begins with the type's description, which this build leaves out
        skip.update(range(4))
    return all(k in skip or theirs[k] == raw[k] for k in range(len(raw)))


def pairs(g, at, words, rel):
    """{offset: address} for the game's lis + addi (or load) pairs, matched up by our relocations."""
    out, high = {}, {}
    for o in sorted(rel):
        typ, name, add = rel[o][:3]
        if typ == 6:
            high.setdefault((name, add), []).append(o)
    for o in rel:
        typ, name, add = rel[o][:3]
        if typ == 4 and o < g.size[at]:
            his = {(g.word(at + h) & 0xFFFF) << 16 for h in high.get((name, add), ()) if h < g.size[at]}
            if len(his) == 1:
                lo = g.word(at + o) & 0xFFFF
                out[o] = (his.pop() + lo - ((lo & 0x8000) << 1)) & 0xFFFFFFFF
    return out


def differs(g, at, words, rel):
    """Indexes of the words that aren't the game's. A wrong callee, variable or constant counts."""
    bad, far = [], pairs(g, at, words, rel)
    for k in range(max(g.size[at] // 4, len(words))):
        if k >= len(words) or 4 * k >= g.size[at]:
            bad.append(k)
            continue
        theirs, ours, r = g.word(at + 4 * k), words[k], rel.get(4 * k)
        if r is None:
            same = theirs == ours
        else:
            typ, name, add, raw, more = r
            mask = 0xFC000003 if typ == 10 else 0xFFE00000 if typ == 109 else 0xFFFF0000
            same = theirs & mask == ours & mask
            t = far.get(4 * k) or target(g, at + 4 * k, theirs)
            if same and t:
                same = same_place(g, t, name, add, raw, more)
        if not same:
            bad.append(k)
    return bad


def virtuals(text):
    """Tables of functions as this compiler needs to see them: real virtual functions. The headers have them as structs
    (XTable, and a field XTable* mTable in X), because clang's tables look different."""
    for m in list(re.finditer(r'struct (\w+)Table \{\n(.*?)\n\};\n', text, re.S)):
        cls, out, at = m[1], [], 0
        for ln in m[2].split('\n'):
            ln = ln.split('//')[0].strip()
            f = re.match(r'(.+?)\s*\(\*(\w+)\)\(%s\*(?:\s*\w+)?(?:, *)?(.*)\);$' % cls, ln)
            pad = re.match(r'u8 \w+\[(\w+)\];$', ln)
            if f:
                out.append(f'    virtual {f[1]} {f[2]}({f[3]});')
                at += 4
            elif pad:
                for _ in range(int(pad[1], 0) // 4):
                    if at >= 8:
                        out.append(f'    virtual void pad{at:x}_();')
                    at += 4
            elif at < 8 and re.match(r'(const TypeInfo\*|s32) \w+;$', ln):
                at += 4
            elif ln:
                break
        else:
            body = re.search(r'struct %s( : \w+)? \{\n((?:(?!\n\};).)*?)[ ]*%sTable\* mTable;[^\n]*\n(.*?)\n?\};\n' % (cls, cls), text, re.S)
            if not body or not out:
                continue
            rest = re.sub(r'[^\n{};]*\([^{};]*\)(?: const)?\s*\{\s*(?:return )?mTable->\w+\(this[^;]*\);\s*\}\n?', '', body[3] + '\n')
            new = (f'struct {cls}Front{body[1] or ""} {{\n{body[2]}}};\nstruct {cls} : {cls}Front {{\n' + '\n'.join(out) +
                   f'\n{rest}}};\n')
            text = text.replace(body[0], new).replace(m[0], '')
    return re.sub(r'((?:\w+(?:\(\))?(?:->|\.))*\w+(?:\(\))?)->mTable->(\w+)\(\1(?:, *)?', r'\1->\2(', text)


def headers():
    """A copy of the headers with real virtual functions. Each state of them has a folder of its own, since others may be
    compiling with an older one."""
    top, text = os.path.join(ROOT, 'include'), {}
    for d, _, files in os.walk(top):
        for f in files:
            with open(os.path.join(d, f), encoding='utf-8') as x:
                text[os.path.relpath(os.path.join(d, f), top)] = virtuals(x.read())
    to = os.path.join(OUT, 'include-' + hashlib.sha1(repr(sorted(text.items())).encode()).hexdigest()[:12])
    if not os.path.exists(to):
        tmp = f'{to}.{os.getpid()}'
        for f, t in text.items():
            os.makedirs(os.path.dirname(os.path.join(tmp, f)), exist_ok=True)
            with open(os.path.join(tmp, f), 'w', encoding='utf-8') as x:
                x.write(t)
        try:
            os.rename(tmp, to)
        except OSError:         # another process was faster
            shutil.rmtree(tmp, ignore_errors=True)
    return to


def side_by_side(g, at, words, rel, bad):
    a = [x[1:3] for x in listing(g.bytes(at, g.size[at]), at, g.name)]
    b = [x[1:3] for x in listing(b''.join(w.to_bytes(4, 'big') for w in words), at, lambda t: '')]
    key = lambda rows, off: [(m, '' if (o.endswith(('(r2)', '(r13)', '(0)')) or m == 'bl') else re.sub(r'\.[+-]0x\w+', '', o)) for m, o in rows]
    out = ''
    for op, i, j, k, n in difflib.SequenceMatcher(None, key(a, 0), key(b, 0), autojunk=False).get_opcodes():
        for q in range(max(j - i, n - k)):
            x = a[i + q] if i + q < j else ('', '')
            y = b[k + q] if k + q < n else ('', '')
            r = rel.get(4 * (k + q)) if k + q < n else None
            mark = '*' if op != 'equal' else '.' if len(a) == len(b) and k + q in bad else ' '
            out += f'{4 * (i + q) if i + q < j else 0:5x} {mark} {x[0]:8}{x[1]:30} | {y[0]:8}{y[1]:30}{" ; " + r[1] if r else ""}\n'
    return out


def odd_constants(g, at, words, rel):
    """Float constants of ours that the game's function doesn't load: one wrong bit looks like rounding in a run."""
    theirs = set()
    for k in range(0, g.size[at], 4):
        w = g.word(at + k)
        n = {48: 4, 50: 8}.get(w >> 26)
        t = n and target(g, at + k, w)
        if t:
            theirs.add(g.bytes(t, n))
    mine = {r[3][:n] for k, r in rel.items() if k // 4 < len(words) and r[1].startswith('@') and r[3]
            for n in [{48: 4, 50: 8}.get(words[k // 4] >> 26)] if n}
    return sorted(x.hex() for x in mine - theirs)


def paired(g, at):
    return any(g.word(at + k) >> 26 in (4, 56, 57, 60, 61) for k in range(0, g.size[at], 4))


def unit(name, conf, diff='', src=''):
    g, src = game(), src or os.path.join(SRC, name)
    obj = os.path.join(OUT, name[:-4] + f'.{os.getpid()}.o')
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    cpp = obj[:-2] + '.cpp'
    with open(src, encoding='utf-8') as f, open(cpp, 'w', encoding='utf-8') as t:
        t.write(virtuals(f.read()))
    mwcc = os.path.join(os.path.dirname(os.path.dirname(MWCC)), conf['compiler'], 'mwcceppc.exe') if 'compiler' in conf else MWCC
    p = subprocess.run([mwcc, *FLAGS, *conf.get('mwcc', []), '-i', headers(), cpp, '-o', obj],
                       capture_output=True, text=True, cwd=OUT)
    os.remove(cpp)
    if p.returncode or not os.path.exists(obj):
        return None, re.sub(r'#?\s*\n[#\s]*', ' ', p.stdout + p.stderr).strip()[:500]
    rows, extra = [], ''
    try:
        found = read(obj)
    finally:
        os.remove(obj)
    for sym, (words, rel) in found.items():
        full = plain(sym)
        at = g.find(full)
        if sym.startswith('__sinit_') and 'sinit' in conf:       # it is named after our file
            full, at = '__sinit', int(conf['sinit'], 16)
        if at not in g.size:
            continue
        bad = differs(g, at, words, rel)
        rows.append((at, full, g.size[at], len(words) * 4, len(bad)))
        if bad:
            ODD[at] = odd_constants(g, at, words, rel)
        if full in diff.split(','):
            extra += f'{full}: the game | ours\n' + side_by_side(g, at, words, rel, bad)
    return sorted(rows), extra


def with_odd(*args):
    ODD.clear()
    DATA.clear()
    return unit(*args), dict(ODD), dict(DATA)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('only', nargs='?', default='')
    ap.add_argument('--diff', default='')
    ap.add_argument('--src', default='')
    ap.add_argument('--off', action='store_true')
    ap.add_argument('--jobs', type=int, default=4)
    a = ap.parse_args()
    todo = unit_list(a.only)
    if a.src and len(todo) != 1:
        sys.exit('--src goes with one unit')
    os.makedirs(OUT, exist_ok=True)
    fn = fb = tn = tb = 0
    broken = []
    with cf.ProcessPoolExecutor(a.jobs) as ex:
        jobs = {u: ex.submit(with_odd, u, c, a.diff, a.src and os.path.abspath(a.src)) for u, c in todo.items()}
        for u, j in jobs.items():
            (rows, text), odd, data = j.result()
            if rows is None:
                broken.append(u)
                print(f'{u}: does not compile: {text}')
                continue
            good = [r for r in rows if not r[4]]
            fn, fb, tn, tb = fn + len(good), fb + sum(r[2] for r in good), tn + len(rows), tb + sum(r[2] for r in rows)
            print(f'{u}: {len(good)} of {len(rows)} functions match')
            if len(todo) == 1:
                for at, name, size, ours, bad in rows:
                    if not bad and a.off:
                        continue
                    print(f'  {"match" if not bad else f"{bad} words":10} {at:08X} {name}' + (f'  size {size:#x}, ours {ours:#x}' if size != ours else '') +
                          ('  has paired-single code' if bad and paired(game(), at) else '') +
                          (f'  constants the game does not load: {" ".join(odd[at])}' if odd.get(at) else ''))
            for n, why in data.items():
                print(f'  WRONG DATA {n} {why}')
            if text:
                print(text)
    if broken:
        print(f'{len(broken)} UNITS DO NOT COMPILE and are not in the total: {" ".join(broken)}')
    print(f'{fn} of {tn} functions match, {fb} of {tb} bytes')
    return 1 if broken else 0


if __name__ == '__main__':
    sys.exit(main())
