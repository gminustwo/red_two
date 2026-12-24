@shape('ObjTie')
def obj_tie(w, cls, at, depth):
    """Its table has more than WObject's, and often it has no health left."""
    table = w.alloc(w.cxx.size('AiMovingFaceTable'))
    w.fill('AiMovingFaceTable', table, depth + 1)
    w.fill('WObjectTable', table, depth + 1)   # what AiMovingFaceTable leaves out
    w.put(at + w.field('AiMovingFace', 'mTable'), '>I', table)
    if w.r.random() < 0.8:
        w.put(at + w.field('AiObject', 'mHealth'), '>i', 0)
    if w.r.random() < 0.8:                      # not to be deleted yet
        flags = at + w.field('WObject', 'mFlags')
        w.put(flags, '>I', w.r.getrandbits(32) & ~2)
    if w.r.random() < 0.8:                      # fast enough for more than an explosion
        w.put(at + w.field('WObject', 'mPlace') + 0x3C, '>f', w.r.uniform(1, 40))


@shape('Game')
def game(w, cls, at, depth):
    """The missions, with the parts that make a difference."""
    w.put(at + w.field(cls, 'mMission'), '>2i', w.r.randrange(18), w.r.randrange(2))
