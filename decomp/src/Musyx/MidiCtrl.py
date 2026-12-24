@shape('SynthInfo')
def synth_info(w, cls, at, depth):
    """With the game's settings come the controllers: numbers of all kinds, and the parameter that data
    entry changes is mostly 0, the pitch bend's range. Sounds use
    set 0xFF, which reaches past the array."""
    if at != w.b.g.find('gSynthInfo'):
        return
    r = w.r
    controls = w.b.g.find('sControls')
    for midi_set in (0, 1, 4, 7, 0xFF):
        for midi in (0, 1, 7, 15):
            to = controls + (midi_set * 16 + midi) * 134
            w.put(to, '>134s', bytes(r.choice([0, 1, 0x40, 0x7F, r.randrange(128)]) for _ in range(134)))
            w.put(to + 100, '>2B', *r.choice([(0, 0), (0, 0), (0, 0), (1, 0), (0, 1)]))
