COUNT = 8


def note_list(w, count, index):
    """Notes in a list that ends."""
    r = w.r
    notes = [w.alloc(0x14) for _ in range(count)]
    for i, at in enumerate(notes):
        w.put(at, '>3Ii4B', notes[i + 1] if i + 1 < count else 0, notes[i - 1] if i else 0, r.randrange(0x10000),
              r.randrange(0x4000), r.randrange(16), r.randrange(2), index, 0)
    w.objects.setdefault('SeqNote', []).extend(notes)
    return notes[0] if notes else 0


def stream(w):
    """Pairs of a time and a change, as SeqReadStream reads them."""
    at = w.alloc(64)
    w.b.put(at, bytes(w.r.choice([0, 1, 5, 0x7F]) for _ in range(40)) + b'\x80\0' * 12)
    return at


def pages(w):
    at = w.alloc(6 * 12)
    r = w.r
    count = r.randrange(0, 10)
    for i in range(count):
        w.put(at + 6 * i, '>H4B', r.choice([0xFFFF, r.randrange(0x4000)]), r.randrange(256), r.randrange(1, 17), r.randrange(128), 0)
    w.put(at + 6 * count, '>H4B', 0xFFFF, 0, 0, 0xFF, 0)
    return at


def song(w):
    """A small song: tracks of a few lines, patterns with notes, programs and controllers."""
    r = w.r
    at = w.alloc(0x1000)
    end = 0x400
    patterns = []
    for _ in range(3):
        here = end
        end += 12
        w.put(at + here, '>3I', 12, 0, 0)
        for _ in range(r.randrange(1, 9)):
            if r.random() < 0.6:
                w.put(at + end, '>H2BH', r.randrange(200), r.randrange(128), r.randrange(1, 128), r.randrange(1, 300))
                end += 6
            else:
                w.put(at + end, '>H2B', r.randrange(200), 0x80 | r.randrange(128), 0x80 | r.randrange(128))
                end += 4
        w.put(at + end, '>H2B', r.randrange(200), 0xFF, 0xFF)
        end = end + 4 + 3 & ~3
        patterns.append(here)
    lines = []
    for _ in range(3):
        here = end
        time = 0
        for _ in range(r.randrange(1, 4)):
            w.put(at + end, '>I4BH2b', time, r.choice([0xFF, r.randrange(128)]), r.choice([0xFF, r.randrange(128)]), 0, 0,
                  r.randrange(3), r.randrange(-12, 12), r.randrange(-20, 20))
            time += r.randrange(1, 900)
            end += 12
        w.put(at + end, '>I4B2H', time, 0xFF, 0xFF, 0, 0, r.choice([0xFFFF, 0xFFFE]), 0)
        end += 12
        lines.append(here)
    w.put(at + 0x100, '>64I', *[r.choice([0, 0] + lines) for _ in range(64)])
    w.put(at + 0x200, '>3I', *patterns)
    w.b.put(at + 0x240, bytes(r.randrange(16) for _ in range(64)))
    w.b.put(at + 0x280, bytes(r.randrange(16) for _ in range(64)))
    for i in range(4):
        w.put(at + 0x2C0 + 8 * i, '>2I', 0xFFFFFFFF if i == 3 else 300 * i, r.randrange(60, 200) << 10)
    w.put(at, '>5I', 0x100, 0x200, 0x240, r.choice([0, 0x2C0]), r.choice([0, 0x40000000, 0x80000000]) | r.randrange(60, 200))
    w.put(at + 0x14, '>16I', *[r.choice([0, 500]) for _ in range(16)])
    w.put(at + 0x54, '>I', 0x280)
    return at, lines, patterns


def one(w, cls, at, index):
    r, f = w.r, lambda name: w.field(cls, name)
    data, lines, patterns = song(w)
    w.put(at + f('mIndex'), '>B', index)
    w.put(at + f('mState'), '>B', r.choice([0, 1, 1, 2]))
    w.put(at + f('mId'), '>I', r.choice([index, r.randrange(12)]))
    w.put(at + f('mPages'), '>I', pages(w))
    w.put(at + f('mDrumPages'), '>I', pages(w))
    w.b.put(at + f('mPageOf'), bytes(r.choice([0xFF, 0, 1]) for _ in range(128)))
    w.b.put(at + f('mDrumPageOf'), bytes(r.choice([0xFF, 0, 1]) for _ in range(128)))
    w.put(at + f('mData'), '>I', data)
    w.put(at + f('mNotes'), '>3I', *[note_list(w, r.randrange(4), index) for _ in range(3)])
    w.put(at + f('mReleasedCheck'), '>B', r.randrange(5))
    w.put(at + f('mSectionOf'), '>I', r.choice([0, data + 0x280]))
    for i in range(64):
        line = r.choice(lines)
        w.put(at + f('mTracks') + 8 * i, '>2I', data + line, r.choice([0, data + line]))
        here = at + f('mPatterns') + 0x2C * i
        w.put(here, '>4I', r.randrange(500), r.randrange(500), r.choice([0, data + r.choice(patterns) + 12]), data + line)
        for k in (0x10, 0x1C):
            w.put(here + k, '>IHhI', r.choice([0, stream(w)]), r.randrange(0x4000), r.randrange(-99, 99), r.randrange(900))
        w.b.put(here + 0x28, bytes([r.randrange(16)]))
    events = at + f('mEvents')
    free = list(range(64))
    r.shuffle(free)
    for i in range(16):
        its = at + f('mSections') + 0x38 * i
        mine = [free.pop() for _ in range(r.randrange(4))]
        times = sorted(r.randrange(600) for _ in mine)
        for k, e in enumerate(mine):
            pattern = at + f('mPatterns') + 0x2C * e
            kind = r.randrange(5)
            what = data + (r.choice(patterns) + 12 if kind == 0 else r.choice(lines))
            w.put(events + 0x18 * e, '>5I2B', events + 0x18 * mine[k + 1] if k + 1 < len(mine) else 0,
                  events + 0x18 * mine[k - 1] if k else 0, times[k], what, pattern, kind, e)
        tempo = r.choice([0, data + 0x2C0])
        w.put(its, '>3I', tempo, tempo, r.randrange(60, 200) << 10)
        for k in range(2):
            w.put(its + 0xC + 8 * k, '>Ii', r.randrange(0x10000), r.randrange(30))
            w.put(its + 0x20 + 8 * k, '>Ii', r.randrange(0x10000), r.randrange(600))
        w.put(its + 0x1C, '>I', events + 0x18 * mine[0] if mine else 0)
        w.put(its + 0x30, '>B', r.randrange(2))
        w.put(its + 0x32, '>2HB', r.choice([0x100, 0x80, 0x200]), r.randrange(3), r.randrange(2))


@shape('Seq')
def seq(w, cls, at, depth):
    """Songs whose data, notes and events fit together; the last one of the game's array puts all of them in lists."""
    size, songs = w.cxx.size(cls), w.b.g.find('gSeqs')
    index = (at - songs) // size
    if not 0 <= index < COUNT:
        one(w, cls, at, w.r.randrange(COUNT))
        w.put(at, '>2I', 0, 0)
        return
    one(w, cls, at, index)
    if index < COUNT - 1:
        return
    lists = {0: [], 1: [], 2: []}
    for i in range(COUNT):
        lists[w.b.e.get(songs + size * i + w.field(cls, 'mState'), 1)[0]].append(songs + size * i)
    for of in lists.values():
        for i, a in enumerate(of):
            w.put(a, '>2I', of[i + 1] if i + 1 < len(of) else 0, of[i - 1] if i else 0)
    w.objects[cls] = [songs + size * i for i in range(COUNT)]


@shape('SeqNote')
def seq_note(w, cls, at, depth):
    w.put(at, '>2I', 0, 0)


@shape('SongPage')
def song_page(w, cls, at, depth):
    w.put(at + 4, '>B', 0xFF)
