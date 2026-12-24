@shape('ReverbHi')
def reverb_hi(w, cls, at, depth):
    """Delay lines longer than their reach, all three buffers of samples, and gains that keep the sound small."""
    r = w.r
    for name in ('mAllPass', 'mComb'):
        for i in range(9):
            size = 4 * r.randrange(1, 300)
            line = w.alloc(size)
            w.put(line, '>%df' % (size // 4), *[r.uniform(-3000, 3000) for _ in range(size // 4)])
            w.put(at + w.field(cls, name) + 0x14 * i, '>4If', 4 * r.randrange(size // 4), 4 * r.randrange(size // 4), size,
                  line, r.uniform(-3000, 3000))
    w.put(at + w.field(cls, 'mAllPassGain'), '>f', r.uniform(-0.9, 0.9))
    w.put(at + w.field(cls, 'mCombGain'), '>9f', *[r.uniform(-0.9, 0.9) for _ in range(9)])
    w.put(at + w.field(cls, 'mLowPass'), '>5f', *[r.uniform(-3000, 3000) for _ in range(3)], r.random(), r.random())
    delay = r.choice([0, 0, 1, 2, r.randrange(1, 400)])
    w.put(at + w.field(cls, 'mPreDelaySize'), '>If', delay, r.choice([0, 1, r.random()]))
    for i in range(3):
        line = w.alloc(max(4 * delay, 0x1BC))       # the original writes at +0x1B8 of it, however short it is
        w.put(line, '>100f', *[r.uniform(-3000, 3000) for _ in range(100)]) if delay > 110 else None
        w.put(at + w.field(cls, 'mPreDelayLine') + 4 * i, '>I', line)
        w.put(at + w.field(cls, 'mPreDelayAt') + 4 * i, '>I', line + 4 * r.randrange(max(delay, 1)))
    if not hasattr(w, 'reverb_samples'):
        w.reverb_samples = []
        for _ in range(3):
            one = w.alloc(640)
            w.put(one, '>160i', *[r.randrange(-60000, 60000) for _ in range(160)])
            w.reverb_samples.append(one)
        w.objects['int'] = w.reverb_samples
