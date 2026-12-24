@shape('Material')
def material(w, cls, at, depth):
    """Most materials are alike but for one small change, so that comparing two gets past the first field."""
    r = w.r
    if not hasattr(w, 'alike'):
        w.alike = (r.randrange(5), r.randrange(4), r.randrange(1 << 32), r.randrange(1 << 32),
                   [r.uniform(-2, 2) for _ in range(4)], r.randrange(5), [r.randrange(1, 1 << 24) * 32 for _ in range(4)],
                   [r.randrange(-1, 4) for _ in range(12)])
    if r.random() < 0.1:
        return
    kind, flags, color, shine, floats, count, pictures, roles = w.alike
    floats, pictures, roles = list(floats), list(pictures), list(roles)
    change = r.randrange(16)
    if change == 0:
        kind += 1
    elif change == 1:
        flags ^= 1
    elif change == 2:
        color ^= 1 << r.randrange(32)
    elif change == 3:
        shine ^= 1 << r.randrange(32)
    elif change in (4, 5):
        floats[r.randrange(4)] += r.choice([0.01, -0.04, 0.07, -0.2])
    elif change == 6:
        count = r.randrange(5)
    elif change == 7:
        pictures[r.randrange(4)] ^= 32
    elif change == 8:
        roles[r.randrange(12)] = 5
    w.put(at + 0x10, '>4I4fI', kind, flags, color, shine, *floats, count)
    for i in range(4):
        w.put(at + 0x48 + i * 0x34 + 12, '>I', pictures[i] >> 5)
    w.put(at + 0x104, '>12b', *roles)
