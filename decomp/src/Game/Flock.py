def member(w):
    """An object that flies and fires, with a table for all that its kind can do and the AiGenericMove that moves it."""
    one, move = w.alloc(w.cxx.size('AiFiringObject')), w.alloc(w.cxx.size('AiGenericMove'))
    state, table = w.alloc(w.cxx.size('AiMoveState')), w.alloc(w.cxx.size('AiMovingFaceTable'))
    w.fill('AiFiringObject', one, 1)
    w.fill('AiGenericMove', move, 1)
    w.fill('AiMovingFaceTable', table, 1)
    w.fill('WObjectTable', table, 1)           # what AiMovingFaceTable leaves out
    w.put(one + w.field('AiMovingFace', 'mTable'), '>I', table)
    w.put(one + w.field('AiMovingObject', 'mMoving') + w.field('AiMove', 'mState'), '>I', state)
    w.put(state + w.field('AiMoveState', 'mMove'), '>I', move)
    return one, move


@shape('ObjFlock')
def flock(w, cls, at, depth):
    """A few members, and as many spots if there are any. All objects can be members, and all moves theirs."""
    both = [member(w) for _ in range(5)]
    w.objects['WObject'] = [one for one, _ in both]
    w.objects['AiGenericMove'] = [move for _, move in both]
    w.objects['void'] = [one for one, _ in both]            # what a cast to a class returns
    count = w.r.randrange(1, 6)
    members = w.alloc(4 * 8)
    w.put(members, '>8I', *[both[k % 5][0] for k in range(8)])
    w.put(at + w.field(cls, 'mCount'), '>2H', count, count)
    w.put(at + w.field(cls, 'mMembers'), '>I', members)
    spots = 0
    if w.r.random() < 0.7:
        size = w.cxx.size('FlockSpot')
        spots = w.alloc(8 * size)
        for k in range(8):
            w.fill('FlockSpot', spots + k * size, 1)
            w.put(spots + k * size + w.field('FlockSpot', 'mHealth'), '>B', w.r.choice([0, 1, 40]))
    w.put(at + w.field(cls, 'mSpots'), '>I', spots)
