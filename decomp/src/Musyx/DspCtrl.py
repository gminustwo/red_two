STUDIOS = 0x800847B0
VOICE = 'DspVoice'


def voice(w, studio):
    """A voice that plays, starts or is over, with the buffers it always has."""
    r = w.r
    at = w.alloc(w.cxx.size(VOICE))
    w.fill(VOICE, at, 2)
    block = w.alloc(w.cxx.size('DspVoiceBlock'))
    w.fill('DspVoiceBlock', block, 2)
    w.put(block + w.field('DspVoiceBlock', 'mMixer'), '>H', r.randrange(32))
    w.put(block + w.field('DspVoiceBlock', 'mSrcType'), '>H', r.randrange(3))
    w.put(at + w.field(VOICE, 'mBlock'), '>I', block)
    w.put(at + w.field(VOICE, 'mUpdates'), '>I', w.alloc(0x100))
    w.put(at + w.field(VOICE, 'mItdBuffer'), '>I', w.alloc(0x40))
    w.put(at + w.field(VOICE, 'mSrcType'), '>H', r.randrange(3))
    w.put(at + w.field(VOICE, 'mStart'), '>B', r.choice([0, 0, 0, 1, 2, 4]))
    info = at + w.field(VOICE, 'mInfo')
    length, loop = r.randrange(1, 0x4000), r.randrange(0x4000)
    codec = w.alloc(0x400)
    w.b.put(codec, w.numbers(0x400))
    w.put(info, '>7IB', r.randrange(100), r.randrange(0x100000), codec, r.choice([0, 0, r.randrange(length)]), length, loop,
          r.choice([0, r.randrange(1, 0x4000)]), r.randrange(6))
    w.put(at + w.field(VOICE, 'mStudio'), '>B', studio)
    w.put(at + w.field(VOICE, 'mBreaks'), '>B', r.choice([0, 0, 0, 1]))
    w.put(at + w.field(VOICE, 'mState'), '>B', r.choice([1, 2, 2, 0]))
    w.put(at + w.field(VOICE, 'mVirtual'), '>I', r.choice([0xFFFFFFFF, r.randrange(64)]))
    for name in ('mSetPitch', 'mSetVolumes', 'mSetAuxA', 'mSetAuxB'):
        w.put(at + w.field(VOICE, name), '>B', r.choice([0xFF, 0, 1, 4]))
    return at


@shape('DspStudio')
def studio(w, cls, at, depth):
    """Voices in lists that end, the busses' buffers, and feeds that come from studios there are."""
    r = w.r
    if not hasattr(w, 'list_room'):
        w.list_room = w.alloc(0x4000)
        w.objects['unsigned short'] = [w.list_room]
        w.put(0x800000F8, '>I', r.choice([162000000, 162000000, 40000000]))
    index = (at - STUDIOS) // w.cxx.size(cls) if STUDIOS <= at < STUDIOS + 8 * w.cxx.size(cls) else 0
    voices = [voice(w, index) for _ in range(r.randrange(4))]
    for i, v in enumerate(voices):
        w.put(v + w.field(VOICE, 'mNext'), '>2I', voices[i + 1] if i + 1 < len(voices) else 0, voices[i - 1] if i else 0)
        w.put(v + w.field(VOICE, 'mNextLeft'), '>I', 0)
    w.put(at + w.field(cls, 'mVoices'), '>2I', voices[0] if voices else 0, voice(w, index) if r.random() < 0.3 else 0)
    if at >= STUDIOS and at < STUDIOS + 8 * w.cxx.size(cls):
        w.put(at + w.field(cls, 'mActive'), '>B', r.choice([1, 1, 1, 0]))
    w.put(at + w.field(cls, 'mRamps'), '>I', w.alloc(0x40))
    feeds = at + w.field(cls, 'mFeeds')
    w.put(at + w.field(cls, 'mFeedCount'), '>B', r.randrange(4))
    for i in range(7):
        w.put(feeds + 12 * i, '>B', r.randrange(8))
