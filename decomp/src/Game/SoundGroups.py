END = 0xFFFF        # kNoSoundGroup


def numbers(w, values):
    at = w.alloc(2 * len(values) + 2)
    w.put(at, '>%dH' % (len(values) + 1), *values, END)
    return at


@shape('SoundDirectory')
def sound_directory(w, cls, at, depth):
    """A loaded file: a few groups of sounds, and the sets that name them."""
    r = w.r
    count = r.randrange(1, 7)
    groups = []
    for _ in range(count):
        parts = w.alloc(w.cxx.size('SoundGroupParts'))
        for k in range(5):
            w.put(parts + 8 * k, '>2I', r.randrange(0x10000), r.choice([0, 0x40, 0x100]))
        size, songs = w.cxx.size('SoundSongPart'), r.randrange(4)
        there = w.alloc(size * 4)
        for k in range(songs):
            w.put(there + size * k, '>2I2H', r.randrange(0x10000), 0x40, r.randrange(12), r.randrange(12))
        w.put(parts + w.field('SoundGroupParts', 'mNumSongs'), '>I', songs)
        w.put(parts + w.field('SoundGroupParts', 'mSongs'), '>I', there)
        w.put(parts + w.field('SoundGroupParts', 'mNumbers'), '>I', numbers(w, r.sample(range(12), r.randrange(4))))
        groups.append(parts)
    group_list = w.alloc(4 + 4 * count)
    w.put(group_list, '>%dI' % (count + 1), count, *groups)
    sets = []
    for _ in range(40):
        one = w.alloc(8)
        w.put(one, '>2I', numbers(w, r.sample(range(12), r.randrange(5))), numbers(w, [r.randrange(count) for _ in range(r.randrange(4))]))
        sets.append(one)
    set_list = w.alloc(4 + 4 * 40)
    w.put(set_list, '>41I', 40, *sets)
    w.put(at + w.field(cls, 'mGroups'), '>I', group_list)
    w.put(at + w.field(cls, 'mSets'), '>I', set_list)


@shape('LoadedSoundGroups')
def loaded_sound_groups(w, cls, at, depth):
    w.put(at + w.field(cls, 'mCount'), '>B', w.r.randrange(8))
