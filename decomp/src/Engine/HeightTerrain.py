@shape('HeightTerrains')
def height_terrains(w, cls, at, depth):
    """Tables for the waves, and what the functions for corners and rows get: four corners in the middle of their data, their
    shades, and as many numbers, which serve as the sizes of the rows and as what is left of them."""
    r = w.r
    waves = w.alloc(0x1000)
    places = w.alloc(0x600) + 0x1FF & ~0x1FF        # the assembly puts the index into the address
    blocks = places + 0x200
    w.b.put(waves, r.randbytes(0x1000))
    w.put(places, '>512H', *(2 * r.randrange(0x200) for _ in range(512)))
    for field, table in (('mWaves', waves), ('mWavePlaces', places), ('mWaveBlocks', blocks)):
        w.put(at + w.field(cls, field), '>I', table)
    level, ends = r.randrange(4), [0.0]
    for _ in range(5):
        ends.append(ends[-1] + r.uniform(2e4, 1.5e6))
    w.put(at + w.field(cls, 'mLastLevel'), '>i', level)
    w.put(at + w.field(cls, 'mLevelEnds'), '>5f', *ends[:5])
    w.put(at + w.field(cls, 'mMorphStarts'), '>f', ends[5])         # read behind the last level
    corners, shades, numbers = [], [], []
    for _ in range(4):
        data = [w.alloc(0x400) for _ in range(8)]
        for a in data:
            w.b.put(a, r.randbytes(0x400))
        table = w.alloc(0x60)
        w.put(table, '>12I', *(a + 0x200 - 0x200 % 7 for a in data[:4]), *(a + 0x100 for a in data[4:]),
              *(r.randrange(1, 13) for _ in range(4)))
        corners.append(table)
        shades.append(table + 16)
        numbers.append(table + 32)
    w.objects['HeightCorner*'] = corners
    w.objects['u8*'] = shades
    w.objects['int'] = numbers


@shape('HeightWater')
def height_water(w, cls, at, depth):
    """The rows' spans, in order and apart, also for rows beyond the map."""
    r = w.r
    table = w.alloc(0x1000)
    middle, count = table + 2 * 96, 100             # rows -96 to 96, then the spans
    for row in range(-96, 97):
        w.put(middle + 2 * row, '>H', count)
        column = r.randrange(-12, 12)
        for _ in range(r.choice([0, 1, 1, 2, 3])):
            if row not in range(-12, 48):
                break
            last = column + r.randrange(5)
            w.put(middle + 4 * count, '>2h', column, last)
            column, count = last + r.randrange(2, 6), count + 1
    w.put(at + w.field(cls, 'mRows'), '>I', middle)
    low = r.uniform(-30, 30)
    w.put(at + w.field(cls, 'mLow'), '>2f', low, low + r.uniform(0, 20))


@shape('HeightTerrain')
def height_terrain(w, cls, at, depth):
    """A small map: the lowest and highest point of each block."""
    r = w.r
    columns, rows = r.randrange(4, 25), r.randrange(4, 25)
    blocks = w.alloc(2 * columns * rows + 0x100) + 0x80
    for i in range(columns * rows):
        low = r.randrange(-60, 50)
        w.put(blocks + 2 * i, '>2b', low, low + r.randrange(-2, 40))
    w.put(at + w.field(cls, 'mColumns'), '>2H', columns, rows)
    w.put(at + w.field(cls, 'mBlocks'), '>I', blocks)


@shape('HeightWalk')
def height_walk(w, cls, at, depth):
    """The camera's block, a few rows of blocks in sight around it, planes that see a part of them, and room for the runs."""
    r = w.r
    field = lambda name: at + w.field(cls, name)
    column, row = r.randrange(-4, 28), r.randrange(-4, 28)
    count = r.randrange(1, 9)
    camera = r.randrange(count)
    spans = w.alloc(4 * count + 8)
    for i in range(count):
        first = column + r.randrange(-12, 6)
        w.put(spans + 4 * i, '>2h', first, first + r.randrange(0, 16))
    w.put(field('mColumn'), '>2i', column, row)
    w.put(field('mCameraSpan'), '>3i', camera, 0, count - 1)
    w.put(field('mSpans'), '>I', spans)
    outside = w.alloc(0x200)
    w.b.put(outside, bytes([0x7F, 0x80]) * 0x100)   # never in sight
    w.put(field('mNoBlocks'), '>2I', outside, outside + 0x180)
    for i in range(4):
        for k in range(2):
            w.put(field('mPairs') + 8 * i + 4 * k, '>f', r.uniform(-40, 15))
            w.put(field('mPairSlopes') + 16 * i + 8 * k, '>2f', r.uniform(-4, 4), r.uniform(-4, 4))
        w.put(field('mFirstRows') + 4 * i, '>I', w.alloc(0x56 * 24))
    w.put(field('mEye'), '>3f', 128.0 * column + r.uniform(0, 128), 0.0, 128.0 * row + r.uniform(0, 128))
