@shape('Scene')
def scene(w, cls, at, depth):
    """A scene with a few tracks of a few cues each, some of them due."""
    count = w.r.randrange(4)
    track, time, cue = w.cxx.size('SceneTrack'), w.cxx.size('SceneTime'), w.cxx.size('SceneTrackDef')
    tracks, cues = w.alloc(4 * track), w.alloc(4 * cue)
    frame = w.r.choice([0.0, 10.0, 48.5])
    w.put(at + w.field(cls, 'mFrame'), '>f', frame)
    w.put(at + w.field(cls, 'mActive'), '>B', w.r.random() < 0.8)
    w.put(at + w.field(cls, 'mOver'), '>B', w.r.random() < 0.2)
    w.put(at + w.field(cls, 'mTracks'), '>I', tracks)
    w.put(at + w.field(cls, 'mCues') + w.field('SceneTrackTable', 'mCount'), '>i', count)
    w.put(at + w.field(cls, 'mCues') + w.field('SceneTrackTable', 'mTracks'), '>I', cues)
    w.put(at + w.field(cls, 'mCues') + w.field('SceneTrackTable', 'mBase'), '>I', w.alloc(64))
    for i in range(4):
        mine = tracks + i * track
        times, states = w.alloc(3 * time), w.alloc(12)
        if w.r.random() < 0.5:
            w.put(mine + w.field('SceneTrack', 'mObject'), '>I', 0xFFFFFFFF)
        w.put(mine + w.field('SceneTrack', 'mCount'), '>h', w.r.randrange(4))
        w.put(mine + w.field('SceneTrack', 'mDone'), '>B', w.r.random() < 0.2)
        w.put(mine + w.field('SceneTrack', 'mTimes'), '>I', times)
        w.put(mine + w.field('SceneTrack', 'mStates'), '>I', states)
        for j in range(3):
            start = frame + w.r.choice([-20.0, -5.0, -1.0, 0.0, 3.0])
            w.put(times + j * time, '>ff', start, start + w.r.choice([1.0, 5.0, 30.0]))
            w.put(states + 4 * j, '>i', w.r.choice([-1, 0, 1, 1, 2, 2, 3, 4]))
        w.put(cues + i * cue + w.field('SceneTrackDef', 'mData'), '>I', w.alloc(32))
        w.put(cues + i * cue + w.field('SceneTrackDef', 'mOffset'), '>I', 4 * w.r.randrange(8))
