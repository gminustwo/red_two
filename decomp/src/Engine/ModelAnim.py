KINDS = (0, 4, 1, 8, 5, 12, 0, 4, 2)       # KeyTrack::mKind, the same for all of a run
LAST = 24.0


def size(kind):
    values = 8 if kind & 8 else 5 if kind & 4 else 4
    return values + (2 if kind & 9 else 1)


@shape('KeyTrack')
def key_track(w, cls, at, depth):
    r = w.r
    w.put(at, '>2BH2f2H', KINDS[w.turn % len(KINDS)], 0, r.randrange(1, 20), r.choice([1.0, -2.5, r.random()]), LAST, 0, 0)


@shape('KeyCursor')
def key_cursor(w, cls, at, depth):
    """Keys whose times go up, and a place among them that fits the time."""
    r, kind = w.r, KINDS[w.turn % len(KINDS)]
    count, step = r.randrange(2, 9), 2 * size(kind)
    keys = w.alloc(step * (count + 1))
    times = [0.0] + sorted(r.randrange(1, int(LAST) * 128) / 128 for _ in range(count))
    for i, t in enumerate(times):
        key = keys + step * i
        if kind & 9:
            w.put(key, '>f', t)
            key += 4
        else:
            w.put(key, '>H', int(t * 128))
            key += 2
        if kind & 8:
            w.put(key, '>4f', *[r.uniform(-4, 4) for _ in range(4)])
        else:
            w.put(key, '>h', r.randrange(-0x4000, 0x4000))
            for k in (2, 5):
                w.b.put(key + k, struct.pack('>f', r.uniform(-1, 1))[:3])
            if kind & 4:
                w.put(key + 8, '>h', r.randrange(-0x4000, 0x4000))
    i = r.randrange(count)
    w.put(at, '>f2If', 0.0, keys + step * i, keys + step * count, r.uniform(times[i], times[i + 1]))


@shape('ModelBody')
def body(w, cls, at, depth):
    """A skeleton with a few of everything, and room for all of it in each slot."""
    r = w.r
    skeleton = w.alloc(w.cxx.size('ModelSkeleton'))
    w.fill('ModelSkeleton', skeleton, 3)
    f = lambda name: skeleton + w.field('ModelSkeleton', name)
    rooms = {}
    for number, rest, size_, room in (('mNumTracks', 'mTracks', 0x68, 0x64), ('mNumJoints', 'mJoints', 0x54, 0x50),
                                      ('mNumCameras', 'mCameras', 0x20, 0x1C), ('mNumLights', 'mLights', 0x1C, 0x18)):
        w.put(f(number), '>I', r.randrange(4))
        there = w.alloc(size_ * 4)
        w.b.put(there, w.numbers(size_ * 4))
        if number in ('mNumCameras', 'mNumLights'):
            for i in range(4):
                w.put(there + size_ * i + room, '>H', r.randrange(6))
        w.put(f(rest), '>I', there)
    w.put(f('mNumCurves'), '>I', 0)
    w.put(f('mValuesSize'), '>I', r.choice([0, 0x20]))
    w.put(f('mValues'), '>I', w.alloc(0x40))
    handle = w.alloc(4)
    w.put(handle, '>I', skeleton)
    w.put(at + w.field(cls, 'mSkeleton'), '>I', handle)
    for i in range(8):
        w.put(at + 0x28 * i, '>6I', *[w.alloc(0x64 * 4) for _ in range(6)])
    w.put(at + w.field(cls, 'mActiveSlots'), '>B', r.choice([0, 1, 3, 0x42, 0xFF]))
