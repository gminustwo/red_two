@shape('Level')
def level(w, cls, at, depth):
    """Level objects under their own numbers, the tunnel's first pieces among them; some share a model."""
    r, count = w.r, 8
    data, table = w.alloc(w.cxx.size('LevelData')), w.alloc(4 * 8)
    w.b.put(data, bytes(w.cxx.size('LevelData')))
    names = []
    for text in (b'pipe', b'wall', b'end'):
        names.append(w.alloc(16))
        w.b.put(names[-1], text + b'\0')
    for i in range(8):
        w.fill('LevelObject', one := w.alloc(0x100), depth + 1)
        w.put(one, '>HBBH', 0x8B, 0, 0, i + 1)
        w.put(one + 0x4C, '>Ii', r.choice(names), r.choice([0, 1, 2, 3]))
        w.put(table + 4 * i, '>I', one)
    w.put(data + w.field('LevelData', 'mNumObjects'), '>II', count, table)
    w.put(at + w.field(cls, 'mData'), '>I', data)
