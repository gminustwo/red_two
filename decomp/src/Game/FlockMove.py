def member(w):
    """An object that flies and fires, with its own AiMoveState and AiGenericMove."""
    one, move = w.alloc(w.cxx.size('AiFiringObject')), w.alloc(w.cxx.size('AiGenericMove'))
    state, table = w.alloc(w.cxx.size('AiMoveState')), w.alloc(w.cxx.size('AiMovingFaceTable'))
    w.fill('AiFiringObject', one, 1)
    w.fill('AiGenericMove', move, 1)
    w.fill('AiMovingFaceTable', table, 1)
    w.fill('WObjectTable', table, 1)           # what AiMovingFaceTable leaves out
    w.put(one + w.field('AiMovingFace', 'mTable'), '>I', table)
    # all of them within some tens of units of each other
    w.put(one + 0xA8, '>3f', *[w.r.uniform(-40, 40) for _ in range(3)])
    part = one + w.field('AiMovingObject', 'mMoving')
    w.put(part, '>I', one)
    w.put(part + w.field('AiMove', 'mState'), '>I', state)
    w.put(state + w.field('AiMoveState', 'mMove'), '>I', move)
    return one, move, part


@shape('ObjFlock')
def flock(w, cls, at, depth):
    """Up to 8 members, some gone, sometimes with their order by x or z."""
    all_ = [member(w) for _ in range(8)]
    w.objects['WObject'] = w.objects['AiMovingObject'] = [x[0] for x in all_]
    w.objects['AiGenericMove'] = [x[1] for x in all_]
    w.objects['AiMove'] = w.objects['void'] = [x[2] for x in all_]      # what a cast to AIMOVE returns
    count = w.r.randrange(1, 9)
    members = w.alloc(4 * 0x110) + 4 * 8        # FlockLeaderOf's made-up results reach past the last one
    for k in range(-8, 0x108): w.put(members + 4 * k, '>I', all_[k % 8][0])
    here = [x[0] if k == 0 or w.r.random() < 0.85 else 0 for k, x in enumerate(all_)]
    w.put(members, '>8I', *here)
    w.put(at + w.field(cls, 'mCount'), '>2H', count, count)
    w.put(at + w.field(cls, 'mMembers'), '>I', members)
    w.put(at + w.field(cls, 'mSpacing'), '>2f', *[w.r.uniform(5, 60) for _ in range(2)])
    order = ranks = 0
    if w.r.random() < 0.5:
        order, ranks = w.alloc(8), w.alloc(8)
        turn = list(range(count))
        w.r.shuffle(turn)
        for k, m in enumerate(turn):
            w.put(order + k, '>B', m)
            w.put(ranks + m, '>B', k)
    w.put(at + w.field(cls, 'mOrder'), '>2I', order, ranks)
    spots = 0
    if w.r.random() < 0.5:
        size = w.cxx.size('FlockSpot')
        spots = w.alloc(8 * size)
        for k in range(8): w.fill('FlockSpot', spots + k * size, 1)
    w.put(at + w.field(cls, 'mSpots'), '>I', spots)
