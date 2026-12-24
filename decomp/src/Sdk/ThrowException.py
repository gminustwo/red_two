import struct

FRAGMENTS = 0x80092998
DTOR, DELETE = 'void *(*)(void *, short)', 'void (*)(void *)'


def action_bytes(w, kind, last):
    """One action, its places within the frame or among the registers."""
    r = w.r
    dtor = w.pointer(DTOR, 0, field='mDtor')
    memory = w.pointer(DELETE, 0, field='mDelete')
    flags = r.randrange(4) << 6
    place = lambda: 4 * r.randrange(2, 8)           # good for both
    names = [w.text(r.choice([b'i', b'Pc', b'!xwing!', b'*!a!!b!', b'!bad_exception!!'])) for _ in range(3)]
    k = kind | (0x80 if last else 0)
    if kind == 2:
        return struct.pack('>BBhI', k, 0, place(), dtor)
    if kind == 3:
        return struct.pack('>BBhhHI', k, flags, place(), place(), 0, dtor)
    if kind == 4:
        return struct.pack('>BBhI', k, flags, place(), dtor)
    if kind == 5:
        return struct.pack('>BBhHHI', k, 0, place(), r.randrange(4), r.choice([4, 12, 40]), dtor)
    if kind in (6, 7):
        return struct.pack('>BBhII', k, flags, place(), r.randrange(0, 64, 4), dtor)
    if kind == 8:
        return struct.pack('>BBhhHII', k, flags, place(), place(), 0, r.randrange(0, 64, 4), dtor)
    if kind == 9:
        return struct.pack('>BBhIIII', k, flags, place(), r.randrange(0, 64, 4), r.randrange(4), r.choice([4, 12, 40]), dtor)
    if kind == 10:
        return struct.pack('>BBhI', k, flags, place(), memory)
    if kind == 11:
        return struct.pack('>BBhhHI', k, flags, place(), place(), 0, memory)
    if kind == 12:
        return struct.pack('>B3xIHh', k, names[0], r.randrange(0, 0x100, 4), place())
    if kind == 13:
        return struct.pack('>BBh', k, 0, place())
    if kind == 15:
        n = r.randrange(4)
        return struct.pack('>BBHIi', k, 0, n, r.randrange(0, 0x100, 4), place()) + struct.pack(f'>{n}I', *names[:n])
    return struct.pack('>B3xIIi', k, names[0], r.randrange(0, 0x100, 4), place())


class Unwind:
    """A stack of functions with the linker's table and the compiler's records for them. The code itself is never read, so its
    addresses are the heap's first ones: made-up addresses of code lie there as well."""

    def __init__(self, w):
        r = self.r = w.r
        w.text = lambda s: self.text(w, s)
        self.functions = []                         # start, record, [(first byte, last, action)], all actions
        at = 0x70000000
        entries = b''
        for i in range(24):
            size = r.randrange(0x40, 0x100, 4)
            record, ranges, actions = self.record(w, size, i == 0)
            entries += struct.pack('>3I', at, size, record)
            self.functions.append((at, record, ranges, actions))
            at += size + r.choice([4, 4, 0x20])
        table = w.alloc(len(entries) + 64)
        w.b.put(table, entries + struct.pack('>3I', 0xFFFFFFF0, 0, 0))      # the search may look at the end
        code = w.alloc(48)
        w.put(code, '>12I', table, table, 0x60000000, 0x100, table, table + len(entries), 0x70000000, 0x1000000, 0, 0, 0, 0)
        w.put(FRAGMENTS, '>3I', code, r.randrange(1, 1 << 31), 1)

        # The frames, from the innermost one. Their words are places in them and functions to call
        self.stack = w.alloc(0x2000)
        dtor = w.pointer(DTOR, 0, field='mDtor')
        words = [r.choice([self.stack + r.randrange(0, 0x1000, 4), 0, dtor, self.stack + 0x100 * r.randrange(16)]) for _ in range(0x800)]
        self.chain = [r.choice(self.functions) for _ in range(12)]
        end = self.chain[-1] = self.functions[0]
        self.places = [self.inside(f) for f in self.chain]
        self.places[-1] = end[0] + 8
        for i in range(31):
            words[0x40 * i] = self.stack + 0x100 * (i + 1)
            words[0x40 * i + 0x41] = self.places[min(i + 1, 11)]
            for j in range(20, 64):                 # what may be the caller's r31
                words[0x40 * i + j] = self.stack + 0x100 * (i + 1)
        words[0x7C0] = self.stack
        w.b.put(self.stack, struct.pack('>2048I', *words))
        w.objects['void'] = [a for f in self.chain[:3] + [end] for a in f[3][-1:]] or [self.stack]

    @staticmethod
    def text(w, s):
        a = w.alloc(24)
        w.b.put(a, s + b'\0')
        return a

    def record(self, w, size, outer):
        """The outermost function has one range, with a block that catches everything."""
        r = self.r
        far = r.random() < 0.3
        flags = r.choice([0, 1, 2, 5]) << 11 | r.choice([0, 0, 1, 2]) << 6 | r.randrange(2) << 4 | far << 3
        ranges, lists = [], []
        n = 1 if outer else r.choice([0, 1, 2, 2, 3])
        where = (4 + 8 * n + 4) if far else (2 + 6 * n + 2 + 3 & ~3)
        body, at = b'', 4
        for i in range(n):
            kinds = [r.choice([2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13]) for _ in range(r.randrange(3))] + [r.choice([12, 12, 13, 15, 15, 16, 2])]
            lists.append((where + len(body), kinds[-1] in (12, 15, 16)))
            if outer:
                kinds[-1] = 12
            catches = 0
            for j, kind in enumerate(kinds):
                catches = where + len(body)
                body += action_bytes(w, kind, j == len(kinds) - 1)
            if outer:
                body = body[:-8] + bytes(4) + body[-4:]
            if r.random() < 0.2 and not outer:                    # another list that goes on in this one
                lists[-1] = (where + len(body), False)
                body += struct.pack('>BBH', 1, 0, catches)
            ranges.append([at, size if i == n - 1 else at + r.randrange(4, 24, 4), lists[-1][0], catches])
            at = ranges[-1][1] + 4
        head = struct.pack('>H', flags)
        if far:
            head += b'\0\0' + b''.join(struct.pack('>IHH', a, (b - a) // 4, c) for a, b, c, _ in ranges) + bytes(4)
        else:
            head += b''.join(struct.pack('>3H', a, b, c) for a, b, c, _ in ranges) + bytes(2)
        record = w.alloc(where + len(body) + 16)
        w.b.put(record, head.ljust(where, b'\0') + body)
        return record, [(a, b, record + c) for a, b, c, _ in ranges], [record + d for *_, d in ranges]

    def inside(self, function):
        start, _, ranges, _ = function
        if ranges and self.r.random() < 0.85:
            a, b, _ = self.r.choice(ranges)
            return start + self.r.randrange(a, max(a + 4, b), 4)
        return start + self.r.randrange(0, 0x40, 4)

    def place(self):
        """The innermost function as fn_8004F2F4 describes it: record, function, first action, three bases."""
        start, record, ranges, _ = self.chain[0]
        inside = self.places[0] - start
        action = next((c for a, b, c in ranges if a <= inside <= b), 0)
        return struct.pack('>6I', record, start, action, 0, 0, 0x80068000)


def unwind(w):
    if not hasattr(w, 'unwind'):
        w.unwind = Unwind(w)
    return w.unwind


@shape('ThrowContext')
def throw_context(w, cls, at, depth):
    """The innermost function threw: its frame, and registers that point into the frames."""
    u, r = unwind(w), w.r
    w.put(at + w.field(cls, 'mGpr'), '>32I', *(u.stack + 0x100 * r.randrange(12) + 4 * r.randrange(16) for _ in range(31)), u.stack)
    w.put(at + w.field(cls, 'mStack'), '>4I', u.stack, u.stack, u.stack, u.places[0])
    if r.random() < 0.8:
        w.put(at + w.field(cls, 'mType'), '>2I', w.text(r.choice([b'i', b'*!a!!b!', b'!xwing!'])), u.stack + 0x40)


@shape('CodePlace')
def code_place(w, cls, at, depth):
    w.b.put(at, unwind(w).place())


@shape('ActionWalk')
def action_walk(w, cls, at, depth):
    u = unwind(w)
    w.b.put(at, u.place() + struct.pack('>3I', u.stack, u.stack, u.stack))
