@shape('Movie')
def movie(w, cls, at, depth):
    """A ring of blocks that are there, with room in it more often than not, and voices with their own rings."""
    r = w.r

    def field(name, form, value):
        w.put(at + w.field(cls, name), form, value)

    count = r.randrange(2, 9)
    blocks = w.alloc(4 * 8)
    for i in range(8):
        block = w.alloc(0x20 + 64 + 96)
        w.put(block, '>3I', r.randrange(32, 4096), r.randrange(16) * 4, r.randrange(7) * 16)
        w.put(blocks + 4 * i, '>I', block)
    field('mBuffers', '>I', blocks)
    field('mNumBuffers', '>I', count)
    for name in ('mPicture', 'mSound', 'mWrite'):
        field(name, '>I', r.randrange(count))
    for name, chance in (('mReading', 0.2), ('mReadsOn', 0.8), ('mFailed', 0.1), ('mStopping', 0.2)):
        field(name, '>B', r.random() < chance)
    info = w.alloc(w.cxx.size('MovieInfo'))
    w.fill('MovieInfo', info, depth + 1)
    field('mInfo', '>I', info)
    for i in range(2):
        w.put(at + w.field(cls, 'mVoices') + 0x3C * i + 0x38, '>I', w.alloc(0x2000))
