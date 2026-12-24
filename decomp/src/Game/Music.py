def order(w, player):
    """The tracks of one player: numbered, one of them heard, each with a few requests at most."""
    now = w.r.randrange(7)
    size = w.cxx.size('MusicTrack')
    at = lambda name, i: player + i * size + w.field('MusicTrack', name)
    w.put(player + w.field('MusicPlayer', 'mCurrent'), '>B', now)
    w.put(player + w.field('MusicPlayer', 'mLowest'), '>B', w.r.choice([0, 0, 0, w.r.randrange(now + 1)]))
    for i in range(7):
        w.put(at('mPlayer', i), '>I', player)
        w.put(at('mNumber', i), '>B', i)
        w.put(at('mHeard', i), '>B', i == now or w.r.random() < 0.1)
        w.put(at('mNumRequests', i), '>B', w.r.choice([0, 0, 1, 2, 3, 4]))
        if w.r.random() < 0.4:
            w.put(at('mSeq', i), '>I', 0xFFFFFFFF)
        w.put(at('mNextSong', i), '>H', w.r.choice([0xFFFF, 0xFFFF, 0xFFFE, 3]))
        for n in range(4):
            w.put(at('mRequests', i) + n * w.cxx.size('MusicRequest'), '>I', w.r.randrange(4))


@shape('MusicPlayer')
def music_player(w, cls, at, depth):
    order(w, at)


@shape('MusicTrack')
def music_track(w, cls, at, depth):
    """A track by itself gets a player of its own."""
    player = w.alloc(w.cxx.size('MusicPlayer'))
    order(w, player)
    w.put(at + w.field(cls, 'mPlayer'), '>I', player)
    w.put(at + w.field(cls, 'mNumber'), '>B', w.r.randrange(7))
    w.put(at + w.field(cls, 'mNumRequests'), '>B', w.r.choice([0, 1, 2, 3, 4]))
    w.put(at + w.field(cls, 'mHeard'), '>B', w.r.random() < 0.5)
    if w.r.random() < 0.3:
        w.put(at + w.field(cls, 'mSeq'), '>I', 0xFFFFFFFF)
    w.put(at + w.field(cls, 'mNextSong'), '>H', w.r.choice([0xFFFF, 0xFFFF, 0xFFFE, 3]))
    for n in range(4):
        w.put(at + w.field(cls, 'mRequests') + n * w.cxx.size('MusicRequest'), '>I', w.r.randrange(4))
