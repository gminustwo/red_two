def wingman(w, depth):
    """An object that flies and fires, with a table for all that its kind can do and the AiWingmanMove that moves it."""
    one, move = w.alloc(w.cxx.size('AiFiringObject')), w.alloc(w.cxx.size('AiWingmanMove'))
    state, table = w.alloc(w.cxx.size('AiMoveState')), w.alloc(w.cxx.size('AiMovingFaceTable'))
    w.fill('AiFiringObject', one, 1)
    w.fill('AiWingmanMove', move, 1)
    w.fill('AiMovingFaceTable', table, 1)
    w.fill('WObjectTable', table, 1)           # what AiMovingFaceTable leaves out
    w.put(one + w.field('AiMovingFace', 'mTable'), '>I', table)
    w.put(one + w.field('AiMovingObject', 'mMoving') + w.field('AiMove', 'mState'), '>I', state)
    w.put(state + w.field('AiMoveState', 'mMove'), '>I', move)
    w.put(move + w.field('AiGenericMove', 'mObject'), '>I', one)
    w.put(move + w.field('AiWingmanMove', 'mState'), '>B', w.r.randrange(7))
    w.put(move + w.field('AiGenericMove', 'mMode'), '>B', w.r.choice([1, 1, 1, 2, 3, 4]))
    return one, move


@shape('Wingmen')
def wingmen(w, cls, at, depth):
    """All objects are wingmen, and all moves theirs."""
    both = [wingman(w, depth) for _ in range(4)]
    w.objects['WObject'] = [one for one, _ in both]
    w.objects['AiGenericMove'] = [move for _, move in both]
    w.put(at + w.field(cls, 'mCount'), '>B', w.r.choice([0, 1, 2, 2, 2]))


@shape('CraftManager')
def craft_manager(w, cls, at, depth):
    """There is a craft, and it has its controls."""
    craft, table = w.alloc(w.cxx.size('Craft')), w.alloc(w.cxx.size('CraftTable'))
    controls = w.alloc(w.cxx.size('CraftInput'))
    w.fill('Craft', craft, depth + 1)
    w.fill('CraftTable', table, depth + 1)
    w.fill('CraftInput', controls, depth + 1)
    axes = [w.r.choice([0, 1, 2, 3, 0xFFFF]) for _ in range(8)]
    w.put(controls + w.field('CraftInput', 'x114_'), '>8I', *axes)
    w.put(craft + w.field('Craft', 'mTable'), '>I', table)
    w.put(craft + w.field('Craft', 'mInput'), '>I', controls)
    w.put(at + w.field(cls, 'mCraft'), '>I', craft)


@shape('Game')
def game(w, cls, at, depth):
    """The Maw's second part is the one where the wingmen have something of their own to do."""
    if w.r.random() < 0.4:
        w.put(at + w.field(cls, 'mMission'), '>2i', 4, 1)
