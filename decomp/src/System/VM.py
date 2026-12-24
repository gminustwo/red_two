@shape('DolHeader')
def dol_header(w, cls, at, depth):
    """A program whose parts lie in the paged memory; some of them don't exist."""
    r, f = w.r, lambda name: w.field(cls, name)
    room = w.alloc(0x8000)
    for offsets, places, sizes, count in (('mTextOffsets', 'mTexts', 'mTextSizes', 7), ('mDataOffsets', 'mDatas', 'mDataSizes', 11)):
        for i in range(count):
            there = r.random() < 0.6
            w.put(at + f(offsets) + 4 * i, '>I', 0x100 * r.randrange(1, 20))
            w.put(at + f(places) + 4 * i, '>I', room + 0x100 * r.randrange(0x40) if there else 0)
            w.put(at + f(sizes) + 4 * i, '>I', r.randrange(1, 0x200) if there else 0)
    w.put(at + f('mBss'), '>2I', room + 0x20 * r.randrange(0x300), r.choice([0, r.randrange(1, 0x400)]))
