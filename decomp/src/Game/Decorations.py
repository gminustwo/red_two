@shape('Level')
def level(w, cls, at, depth):
    """A few level objects under their own numbers: trees with places of their own or that name a model, and areas for more."""
    r, count = w.r, w.r.randrange(1, 9)
    data, table = w.alloc(w.cxx.size('LevelData')), w.alloc(4 * 8)
    w.b.put(data, bytes(w.cxx.size('LevelData')))
    names = []
    for text in (b'tree_a', b'tree_b', b'bush'):
        names.append(w.alloc(16))
        w.b.put(names[-1], text + b'\0')
    for i in range(8):
        w.fill('LevelObject', one := w.alloc(0x100), depth + 1)
        w.put(one, '>HBBH', r.choice([0x91, 0x91, 0x91, 0x93, 0xA5]), 0, 0, i + 1)
        w.put(one + 0x10, '>6f', *[r.uniform(-300, 300) for _ in range(6)])
        w.put(one + 0x28, '>3f', *[r.uniform(0, 60) for _ in range(3)])        # an area's size
        w.put(one + 0x4C, '>4I', r.choice(names), r.choice([0, 0, 1]), 0, r.randrange(2))
        w.put(table + 4 * i, '>I', one)
    w.put(data + w.field('LevelData', 'mNumObjects'), '>II', count, table)
    w.put(at + w.field(cls, 'mData'), '>I', data)
    packages(w)


def packages(w):
    """The model packages in use, ModelState.mUsed: the trees' models, one of them with two more levels of detail."""
    last = 0
    for name in (b'tree_a', b'tree_a_1', b'tree_a_2', b'tree_b', b'bush', b'bush_1'):
        one, files, sphere = w.alloc(0x68), w.alloc(0x100), w.alloc(0x20)
        w.b.put(files, bytes(0x100))
        w.put(sphere, '>4f', *[w.r.uniform(-9, 9) for _ in range(3)], w.r.uniform(1, 40))
        w.put(files + 0x10, '>I', sphere)        # ModelGeometry.mSphere
        w.b.put(one, name + bytes(0x68 - len(name)))
        w.put(one + 0x20, '>I', last)
        w.put(one + 0x2C, '>4I', *[files] * 4)
        w.put(one + 0x44, '>2I', files, files)
        last = one
    w.put(w.b.g.find('gModels') + 0x3400, '>I', last)
