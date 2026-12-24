"""The game's program: main.dol, plus the second program stored inside it, at the addresses they run at."""
import bisect
import os
import re
import struct

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
R2, R13 = 0x8009EA20, 0x8009ADA0        # small data bases, set at the start of the program
EMBEDDED = 0x80100000                   # the game proper is a program of its own, stored here


class Game:
    def __init__(self):
        d = open(os.environ.get('RS2_DOL', os.path.join(ROOT, 'orig', 'main.dol')), 'rb').read()
        self.segments, self.bss = [], []
        self._load(d, 0)
        self.segments.sort()
        self.starts = [a for a, _ in self.segments]
        self.size, self.names, self.addr = {}, {}, {}
        with open(os.path.join(ROOT, 'config', 'functions.tsv')) as f:
            for ln in f:
                a, n = ln.split()
                self.size[int(a, 16)] = int(n)
        lists = os.path.join(ROOT, 'config', 'names')
        for p in [os.path.join(ROOT, 'config', 'symbols.txt')] + sorted(os.path.join(lists, x) for x in os.listdir(lists)):
            with open(p, encoding='utf-8') as f:
                for ln in f:
                    m = re.match(r'([0-9A-Fa-f]{8})\s+([\w:~]+)', ln)
                    if m and int(m[1], 16) not in self.names:      # the first name given wins, both can be used
                        self.names[int(m[1], 16)] = m[2]
                    if m:
                        self.addr.setdefault(m[2], int(m[1], 16))
        self.entries = sorted(self.size)
        # the compiler's register save and restore helpers: part of their callers, not calls
        self.helpers = set()
        for first in (0x91CBFFB8, 0x81CBFFB8, 0xD9CBFF70, 0xC9CBFF70):
            for a, data in self.segments:
                o = data.find(struct.pack('>I', first))
                if o >= 0 and o % 4 == 0:
                    self.helpers.update(range(a + o, a + o + 4 * 24, 4))

    def _load(self, d, base):
        w = struct.unpack_from('>57I', d, base)
        for off, at, n in zip(w[:18], w[18:36], w[36:54]):
            if n:
                data = d[base + off:base + off + n]
                self.segments.append((at, data))
                if at == EMBEDDED:
                    self._load(d, base + off)
        self.bss.append((w[54], w[55]))

    def bytes(self, at, n):
        i = bisect.bisect_right(self.starts, at) - 1
        if i >= 0:
            a, data = self.segments[i]
            if at < a + len(data):
                return data[at - a:at - a + n]
        return b''

    def word(self, at):
        b = self.bytes(at, 4)
        return struct.unpack('>I', b)[0] if len(b) == 4 else 0

    def is_bss(self, at):
        return not self.bytes(at, 1) and any(a <= at < a + n for a, n in self.bss)

    def find(self, name):
        """The address behind a C++ name: fn_7FC00000, lbl_7FDE8000 or a name in config/symbols.txt."""
        m = re.search(r'(?:^|::)(?:fn|lbl|jtbl)_([0-9A-F]{8})$', name)
        return int(m[1], 16) if m else self.addr.get(name)

    def name(self, at):
        if at in self.names:
            return self.names[at]
        return f'fn_{at:08X}' if at in self.size else f'lbl_{at:08X}'

    def owner(self, at):
        """The function an instruction belongs to."""
        i = bisect.bisect_right(self.entries, at) - 1
        a = self.entries[i] if i >= 0 else 0
        return a if a and at < a + self.size[a] else None
