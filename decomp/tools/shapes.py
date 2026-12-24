"""How to build data whose fields must agree with each other (lists, counted arrays, handles...).

After an object is filled with made-up values, the builder registered for its class puts it in order. Builders get the
World, the class's full name, the address and the nesting depth:
  w.r                         the random source: use nothing else, so both versions get the same world
  w.field(cls, 'mName')       a field's offset
  w.alloc(size)               room for more data;  w.fill(type, address, depth + 1)  made-up values for a type
  w.put(address, '>If', ...)  write numbers (big-endian)
Add one here when functions come out "untested" or fail alike because of such data.
"""
import functools

SHAPES = {}


@functools.lru_cache(None)
def template(cls):
    """A class's own name: no scope, no arguments."""
    return cls.split('<')[0].split('::')[-1]


def shape(*names):
    def add(fn):
        for n in names:
            SHAPES[n] = fn
        return fn
    return add


@shape('Progress')
def progress(w, cls, at, depth):
    """The current pilot is often in the high scores already."""
    pilot = w.b.e.get(at + w.field(cls, 'mPilot'), 1)[0]
    if pilot < 5 and w.r.random() < 0.6:
        record = w.b.e.get(at + w.field(cls, 'mPilots') + 0x120 * pilot, 7)
        w.b.put(at + w.field(cls, 'mScores') + 0x10 * w.r.randrange(10), record)


@shape('HeapState')
def heap_state(w, cls, at, depth):
    """Memory that HeapAlloc could have returned: a header in front that names one of the two heaps."""
    have = w.objects.setdefault('void', [])
    for _ in range(4):
        a = w.alloc(0x60)
        heap = at + w.field(cls, w.r.choice(['mMain', 'mPaged']))
        w.put(a, '>8I', 0, 0, 0x60, 0, w.r.randrange(0x3000), w.r.choice([0, 8, 0x100]), heap, 0)
        have.append(a + 32)


@shape('BlockPool')
def block_pool(w, cls, at, depth):
    """Blocks in runs, used or free; the free ones in a list by address. Every used run can be the 'void*' to free."""
    r = w.r
    size, total = r.choice([4, 16, 24]), r.randrange(1, 13)
    start = 8 * total + 15 & ~15
    mem = w.alloc(start + size * total)
    runs, i = [], 0
    while i < total:
        n = min(total - i, r.randrange(1, 4))
        used = r.random() < 0.55 or bool(runs) and not runs[-1][2]      # free neighbors would have been joined
        runs.append((i, n, used))
        i += n
    if all(not x[2] for x in runs):
        runs[0] = (*runs[0][:2], True)
    free = [x for x in runs if not x[2]]
    for i, n, _ in runs:
        w.put(mem + 8 * i, '>4H', r.randrange(12), r.randrange(12), n, 0)
    for k, (i, n, _) in enumerate(free):
        w.put(mem + 8 * i, '>2H', free[k + 1][0] if k + 1 < len(free) else 0xFFFF, free[k - 1][0] if k else 0xFFFF)
    w.put(at, '>3I3H', mem, size, start, total, free[0][0] if free else 0xFFFF, sum(x[1] for x in free))
    used = [mem + start + size * x[0] for x in runs if x[2]]
    if not hasattr(w, 'pool'):     # the first pool is the one the function gets
        w.pool = at
        w.objects['void'] = used * 4


@shape('VMState')
def vm_state(w, cls, at, depth):
    """The pager's variables: lists, slots, frames and page tables that agree, and addresses in pages of every kind."""
    r, base = w.r, 0x7F000000
    pages = [base + 0x1000 * p for p in r.sample(range(4096), 24)]
    table, slot_of = w.alloc(0x10000), w.alloc(0x2000)
    slots = w.alloc(12 * 0x10000)       # room for every number a u16 can be
    w.b.put(slot_of, b'\xff' * 0x2000)
    count = r.randrange(1, 7)
    frames = w.alloc(12 * count)
    lists = {0: [], 4: [], 8: [], 12: []}
    ids = r.sample(range(16), 16)       # arguments are often small numbers
    owned, unused = [], []

    def give(state, page):
        n = ids.pop()
        lists[state].append(n)
        w.put(slots + 12 * n + 8, '>I', page)
        if page:
            w.put(slot_of + (page - base >> 11), '>H', n)

    everything = r.random() < 0.3       # no ARAM left but what can be taken back
    for i in range(count):
        frame, physical = frames + 12 * i, 0x100000 + 0x1000 * i
        page = 0
        if r.random() < 0.7:
            page = pages.pop()
            owned.append(page)
            state = r.choice([0, 8, 8, 12, 12]) if not everything or r.random() < 0.3 else 0
            if state:
                give(state, page)
            w.put(table + (page >> 6 & 0xFFC0) + (page >> 19 & 0x38), '>2I', 0x80000000 | page >> 22 & 0x3F,
                  physical | r.choice([0, 3]) | r.choice([0, 0x80]))
        else:
            unused.append(frame)
        locked = bool(page) and i > 0 and r.random() < 0.25     # one can always go
        w.put(frame, '>3I', 0, page, physical | (0x10000000 if locked else 0))
    for a, b in zip(unused, unused[1:]):
        w.put(a, '>I', b)
    stored = [pages.pop() for _ in range(r.randrange(4))]
    for page in stored:
        give(4, page)
    if not everything:
        for _ in range(r.randrange(4)):
            give(0, 0)
    for state, ns in lists.items():
        r.shuffle(ns)
        for k, n in enumerate(ns):
            w.put(slots + 12 * n, '>3H', ns[k + 1] if k + 1 < len(ns) else 0xFFFF, ns[k - 1] if k else 0xFFFF,
                  state << 12 | r.choice([0, 0, r.randrange(0x1000)]))

    def field(name, fmt, v):
        w.put(at + w.field(cls, name), fmt, v)

    field('mTable', '>I', table)
    field('mSlots', '>I', slots)
    field('mSlotOf', '>I', slot_of)
    field('mFrames', '>I', frames)
    field('mFrameCount', '>I', count)
    field('mFreeFrames', '>I', unused[0] if unused else 0)
    field('mAramBase', '>I', 0xA00000)
    field('mAramSize', '>I', 0x600000)
    for state, name in ((0, 'mFree'), (4, 'mStored'), (8, 'mClean'), (12, 'mDirty')):
        field(name, '>H', lists[state][0] if lists[state] else 0xFFFF)
    for state, name in ((0, 'mFreeCount'), (4, 'mStoredCount'), (12, 'mDirtyCount')):
        field(name, '>H', len(lists[state]))
    w.put(0xCC00500A, '>H', r.randrange(0x10000) & ~0x200)      # no transfer running
    w.put(0xCC003004, '>I', r.randrange(0x4000))

    some = (owned * 2 + stored + pages[:2] + [p + r.randrange(0x1000) for p in owned + pages[:2]]) or pages
    if len(some) < 4:
        some = some * 4
    w.objects['void'] = list(some)
    w.objects['unsigned char'] = list(some)
    full = [frames + 12 * i for i in range(count) if frames + 12 * i not in unused]
    if full:
        w.objects['VMFrame'] = full * 4


@shape('VoiceManager')
def voice_manager(w, cls, at, depth):
    """The disc's callbacks get the file inside a stream, marked with the stream's id."""
    files = w.objects.setdefault('DVDFileInfo', [])
    streams, size = at + w.field(cls, 'mStreams'), w.cxx.size('VoiceStream')
    for s in (streams, streams + size):
        file = s + w.field('VoiceStream', 'mFile')
        if w.r.random() < 0.8:
            w.b.put(file + w.field('DVDFileInfo', 'mUserData'), w.b.e.get(s + w.field('VoiceStream', 'mId'), 4))
        files.append(file)
        if w.r.random() < 0.6:
            w.put(file + w.field('DVDFileInfo', 'mStatus'), '>I', 0)
        w.put(s + w.field('VoiceStream', 'mVoice'), '>H', w.r.randrange(8))


@shape('VoiceDir')
def voice_dir(w, cls, at, depth):
    """Entries for every line that voice_manager's streams play."""
    size = w.cxx.size('VoiceEntry')
    entries = w.alloc(8 * size)
    for i in range(8):
        w.fill('VoiceEntry', entries + i * size, depth + 1)
    w.put(at + w.field(cls, 'mTables'), '>I', entries)


@shape('Scene')
def scene(w, cls, at, depth):
    """The level's list of scenes among its objects, with the names as offsets like in the file."""
    for level in w.objects.get('LevelData', []):
        table = w.alloc(16)
        for i in range(3):
            scenes = w.alloc(w.cxx.size('SceneList'))
            w.fill('SceneList', scenes, depth + 1)
            w.put(scenes, '>H', w.r.choice([0xA6, 0xA6, 3]))
            names = scenes + w.field('SceneList', 'mScenes')
            for k in range(20):
                text = w.alloc(8)
                w.b.put(text, w.r.choice([b'\0', b'cut\0']))
                w.put(names + k * w.cxx.size('SceneScripts'), '>I', text - scenes)
            w.put(table + 4 * i, '>I', scenes)
        w.put(level + 0x50, '>I', 3)
        w.put(level + w.field('LevelData', 'mObjects'), '>I', table)


@shape('ScriptLevel')
def script_level(w, cls, at, depth):
    """A level's objects by number: every small number has one, of the classes and the kind the scripts ask for."""
    objects = []
    for _ in range(6):
        one = w.alloc(w.cxx.size('LevelObject'))
        w.fill('LevelObject', one, depth + 1)
        w.put(one, '>HB', w.r.choice([10, 10, 10, w.r.randrange(6, 163)]), w.r.choice([0, 0, 3]))
        w.put(one + w.field('LevelObject', 'mScript'), '>I', w.r.choice([0, 0xFFFF, 0x10002, w.r.randrange(1, 300)]))
        objects.append(one)
    table = w.alloc(4 * 320)
    w.put(table, '>320I', *w.r.choices(objects, k=320))
    w.put(at + w.field(cls, 'mObjects'), '>I', table)


def level_objects(w, count, depth):
    """Level objects with the kinds and classes that matter, no pointers of the file's own kind."""
    objects = []
    for _ in range(count):
        one = w.alloc(max(w.cxx.size('LevelObject'), 0x100))
        w.fill('LevelObject', one, depth + 1)
        w.put(one, '>HB', w.r.choice([0x23, 0x25, 0x9B, 10, 0x88]), w.r.choice([0, 0, 0, 3]))
        w.put(one + w.field('LevelObject', 'mFlags'), '>I', w.r.choice([0, 0, 0, 4, 0x800000]))
        objects.append(one)
    return objects


@shape('Level')
def level(w, cls, at, depth):
    """The level's file with its two tables of level objects; every small number has one."""
    data, n = w.alloc(w.cxx.size('LevelData')), w.r.randrange(1, 6)
    w.b.put(data, bytes(w.cxx.size('LevelData')))
    objects = level_objects(w, 6, depth)
    spawns, table = w.alloc(4 * n), w.alloc(4 * 320)
    w.put(spawns, f'>{n}I', *w.r.sample(objects, n))
    w.put(table, '>320I', *w.r.choices(objects, k=320))
    for i in w.r.sample(range(40), w.r.randrange(3)):       # one of a kind that is looked for, under its own number
        w.fill('LevelObject', one := w.alloc(0x100), depth + 1)
        w.put(one, '>H', 0xA5)
        w.put(one + w.field('LevelObject', 'mNumber'), '>H', i + 1)
        w.put(one + 0x30, '>I', w.r.choice([0, 0xFFFF, 1, 2, 0x10003, 0x20, 0x81]))
        w.put(table + 4 * i, '>I', one)
    w.put(data, '>II', n, spawns)
    w.put(data + w.field('LevelData', 'mNumObjects'), '>II', 320, table)
    w.put(at + w.field(cls, 'mData'), '>I', data)


@shape('LevelGroup')
def level_group(w, cls, at, depth):
    """Numbers of level objects, some of them none."""
    for i in range(5):
        ref = w.r.choice([0, 0xFFFF, 0x10002, *[w.r.randrange(1, 300) for _ in range(5)]])
        w.put(at + w.field(cls, 'mObjects') + 4 * i, '>I', ref)
    w.put(at + w.field(cls, 'mCounter'), '>I', w.r.choice([0, 0x40000 + w.r.randrange(100), 0x30002, 0x4FFFF]))


@shape('LevelNodes')
def level_nodes(w, cls, at, depth):
    """Lists from their heads, which are nodes too; the last one of both kinds, the free nodes, is never empty."""
    for kind, field, size in ('AwakeNode', 'mAwake', 0x10), ('AsleepNode', 'mAsleep', 0x1C):
        for i in range(5):
            head = last = at + w.field(cls, field) + i * size
            n = w.r.randrange(1, 4) if i == 4 else w.r.randrange(0, 4)
            w.put(head, '>II', 0, 0)
            for _ in range(n):
                node = w.alloc(size)
                w.fill(kind, node, depth + 1)
                w.put(node, '>II', last, 0)
                w.put(last + 4, '>I', node)
                if kind == 'AsleepNode':
                    w.put(node + 8, '>I', level_objects(w, 1, depth)[0])
                    w.put(node + 0x18, '>f', w.r.uniform(-1e6, 1e6))
                last = node
            w.put(at + w.field(cls, 'mNum' + field[1:]) + 4 * i, '>i', n)
    w.put(at + w.field(cls, 'mRangeSq'), '>f', w.r.uniform(0, 1e6))


@shape('ResourceState')
def resource_state(w, cls, at, depth):
    """Archives with a small tree of entries: directories hold the next few, the names are those the checker passes."""
    r = w.r
    size, one = w.cxx.size('ResourceFile'), w.cxx.size('ResourceEntry')
    names = [b'', b'a', b'abc', b'Name', b'level', b'x_1']
    names += [s.split(b'/')[k] for s in strings() for k in range(min(2, len(s.split(b'/'))))]
    files, found = [], []
    for i in range(16):
        file = at + w.field(cls, 'mFiles') + i * size
        count = r.randrange(1, 9)
        entries = w.alloc(one * count)
        w.b.put(file, bytes(size))
        for k in range(count):
            folder = r.random() < 0.6
            flags = r.choice([0x80, 0x81]) if folder else r.choice([0, 0x40])
            length, packed = r.randrange(600), r.choice([-1, -1, r.randrange(300)])
            inside = one * r.randrange(1, count - k + 1) if folder else 0
            w.put(entries + k * one, '>QQqB3xI', r.randrange(0x4000), length, packed, flags, inside)
            w.b.put(entries + k * one + w.field('ResourceEntry', 'mName'), r.choice(names)[:31].ljust(32, b'\0'))
            found.append((file, entries + k * one))
        w.put(file, '>IIIIIIIB', w.pointer('File*', depth + 1, maybe_null=False), 0x8000, 0x4000, one * count, count, entries,
              r.randrange(3), r.random() < 0.7)
        files.append(file)
    w.objects['ResourceFile'] = files * 2
    handles = w.objects.setdefault('Resource', [])
    for _ in range(6):
        file, entry = r.choice(found)
        handle = w.alloc(w.cxx.size('Resource'))
        w.put(handle, '>4I', file, entry, 0, 0)
        handles.append(handle)
    w.put(at + w.field(cls, 'mNextJob'), '>bb', r.randrange(16), r.choice([0, 3, 15, 16]))
    w.put(at + w.field(cls, 'mNumAliases'), '>h', r.randrange(1, 6))


def particles(w):
    """How many particles this world has."""
    if not hasattr(w, 'particles'):
        w.particles = w.r.randrange(1, 6)
    return w.particles


@shape('LargeVector')
def large_vector(w, cls, at, depth):
    """As long as every other one, but now and then."""
    n = particles(w) if w.r.random() < 0.95 else w.r.randrange(1, 6)
    data = w.alloc(12 * 8)
    w.put(data, '>24f', *[w.r.choice([0, 0, 1, w.r.uniform(-50, 50)]) for _ in range(24)])
    w.put(at + w.field(cls, 'mData'), '>II', data, n)


@shape('SymmetricMatrix')
def symmetric_matrix(w, cls, at, depth):
    n = particles(w) if w.r.random() < 0.95 else w.r.randrange(1, 6)
    count = n * (n + 1) // 2
    data = w.alloc(4 * 40)
    w.put(data, '>40f', *[w.r.choice([0, 1, w.r.uniform(-5, 5)]) for _ in range(40)])
    w.put(at + w.field(cls, 'mSize'), '>III', n, count, data)


@shape('SpringForce')
def spring_force(w, cls, at, depth):
    """Its ends are among the particles."""
    w.put(at + w.field(cls, 'mA'), '>II', w.r.randrange(particles(w)), w.r.randrange(particles(w)))
    w.put(at + w.field(cls, 'x08_'), '>I', w.r.randrange(4))


@shape('ParticleSystem')
def particle_system(w, cls, at, depth):
    r = w.r
    w.put(at + w.field(cls, 'mMethod'), '>III', r.choice([0, 1, 1, 2]), r.randrange(4), particles(w))
    w.put(at + w.field(cls, 'mConstrainHow'), '>I', r.choice([0, 0, 1]))
    for field, kind in (('mForces', 'PhysicsForce'), ('mColliders', 'PhysicsCollider')):
        n = r.randrange(4)
        table = w.alloc(16)
        for i in range(4):
            w.put(table + 4 * i, '>I', w.pointer(kind + '*', depth + 1, maybe_null=False))
        w.put(at + w.field(cls, field), '>III', table, n, 4)
    w.put(at + w.field(cls, 'mContacts'), '>I', w.alloc(8 * w.cxx.size('PhysicsContact')))


@shape('Cloth')
def cloth(w, cls, at, depth):
    """A small net."""
    system = at + w.field(cls, 'mSystem')
    particle_system(w, 'ParticleSystem', system, depth)
    w.put(system + w.field('ParticleSystem', 'mForces') + 12, '>I', 16)     # how many more the list gets at a time
    for vector in (system + w.field('ParticleSystem', 'mPos'), at + w.field(cls, 'mStart')):
        large_vector(w, 'LargeVector', vector, depth)
    columns, rows = w.r.choice([(1, 1), (2, 1), (1, 3), (2, 2), (3, 2), (2, 3), (4, 2), (2, 4)])
    w.put(at + w.field(cls, 'mStretch') - 12, '>fff', columns, rows, 0)      # 'mSize' finds one inside mSystem


@shape('ClothPair')
def cloth_pair(w, cls, at, depth):
    w.put(at, '>II', w.r.randrange(8), w.r.randrange(8))


@shape('VoxArray')
def vox_array(w, cls, at, depth):
    """A growing array of voice lines, or of the kinds of lines asked for."""
    r = w.r
    lines = 'VoxLine' in cls
    n = r.choice([r.randrange(1, 7), r.randrange(9, 16)])
    data = w.alloc((0x14 if lines else 4) * 16)
    for i in range(16):
        if lines:
            w.put(data + 0x14 * i, '>HHIfff', r.randrange(8), r.randrange(5), r.randrange(3947), r.choice([0, r.uniform(0, 60), 10000]),
                  r.choice([0, 20, 30]), r.choice([0, 0.1, 0.3, 1]))
        else:
            w.put(data + 4 * i, '>I', r.randrange(5))
    w.put(at + w.field(cls, 'mData'), '>IIII', data, r.choice([n, r.randrange(n + 1)]), n, r.choice([1, 2, 16]))


@shape('ObjectRegistry')
def object_registry(w, cls, at, depth):
    """Objects with ids, slots and nodes that agree, in the lists of their priority and kinds; walks and lists of kinds and ids
    to go with them."""
    r = w.r
    size, link = w.cxx.size('WObject'), lambda n: w.field('WObject', n)
    many, slots = 64, 24
    nodes, counts = w.alloc(8 * many), w.alloc(0x20000)
    links, table, slot_counts = w.alloc(4 * slots), w.alloc(4 * 0x4000), w.alloc(2 * 0x4000)
    grown = [r.choice([0, 0, 0, 1, 2]) for _ in range(many)]
    w.put(counts, f'>{many}H', *grown)
    reused = [r.choice([0, 0, 0, 1, 2]) for _ in range(slots)]
    w.put(slot_counts, f'>{slots}H', *reused)
    # small numbers, which arguments often are, name nodes of all sorts
    free_nodes, free_slots = r.sample(range(many), many), r.sample(range(slots), slots)
    none = 0xFFFF

    def handle(n):
        return grown[n] << 16 | n

    def write(where, members, empty):
        for k, (n, data) in enumerate(members):
            w.put(nodes + 8 * n, '>2HI', members[k + 1][0] if k + 1 < len(members) else none, members[k - 1][0] if k else none, data)
        w.put(where, '>2HI', members[0][0] if members else none, members[-1][0] if members else none, empty)

    objects, ids = [], []
    everything, kinds, new = [[] for _ in range(16)], [[] for _ in range(59)], []
    for _ in range(r.randrange(0, 7)):
        one = w.alloc(size)
        w.fill('WObject', one, depth + 1)
        slot, node, own = free_slots.pop(), free_nodes.pop(), free_nodes.pop()
        priority = r.choice([0, 1, 1, 7, 15])
        w.put(table + 4 * slot, '>I', one)
        w.put(nodes + 8 * own, '>2HI', none, none, reused[slot] << 14 | slot)
        everything[priority].append((node, one))
        mine = []
        for kind in r.sample([0, 1, 2, 3, 4, 58], r.randrange(4)):
            n = free_nodes.pop()
            kinds[kind].append((n, r.choice([handle(own)] * 5 + [0xFFFFFFFF])))
            mine.append((handle(n), kind))
        if r.random() < 0.3:
            new.append((free_nodes.pop(), handle(own)))
        w.put(one, '>I', r.choice([0, 0, 0, 1, 2, 4, 0x10, 0x20, 0x21, r.randrange(0x40)]))
        w.put(one + link('mSlot'), '>3I', reused[slot] << 14 | slot, handle(node), handle(own))
        for k, (n, kind) in enumerate(mine):
            w.put(one + link('mNodes') + 4 * k, '>I', n)
            w.put(one + link('mKinds') + 4 * k, '>i', kind)
        w.put(one + link('mPriority'), '>2B', priority, len(mine) if r.random() < 0.9 else 12)
        w.put(one + link('mPaused'), '>2h', r.choice([0, 0, 0, 1]), r.choice([0, 0, 0, 1]))
        objects.append(one)
        ids.append(handle(own))
    for i, members in enumerate(everything):
        write(at + w.field(cls, 'mAll') + 8 * i, members, 0)
    for i, members in enumerate(kinds):
        write(at + w.field(cls, 'mKinds') + 8 * i, members, 0xFFFFFFFF)
    write(at + w.field(cls, 'mNew'), new, 0xFFFFFFFF)
    for k, s in enumerate(free_slots):
        w.put(links + 4 * s, '>2H', free_slots[(k + 1) % len(free_slots)], free_slots[k - 1])
    w.put(at + w.field(cls, 'mSlots'), '>2I2HI', links, table, free_slots[0], r.choice([len(free_slots), 1]), slot_counts)
    left = free_nodes[:r.choice([0, 1, 2, 8, 8])]
    for k, n in enumerate(left):
        w.put(nodes + 8 * n, '>2HI', left[k + 1] if k + 1 < len(left) else none, left[k - 1] if k else none, 0)
    w.put(at + w.field(cls, 'mNodes'), '>2I2H', nodes, counts, left[0] if left else none, left[-1] if left else none)

    if objects:
        w.objects['WObject'] = objects * 4
    w.objects['ObjectList'] = [at + w.field(cls, 'mAll') + 8 * r.choice([0, 1, 1, 7, 15]) for _ in range(2)] + [
        at + w.field(cls, 'mKinds') + 8 * k for k in range(5)]
    listed = [n for members in kinds for n, _ in members]
    in_all = [(i, n) for i, members in enumerate(everything) for n, _ in members]
    for _ in range(4):
        walk = w.alloc(w.cxx.size('KindWalk'))
        w.put(walk, '>H', r.choice(listed + [none]))
        w.objects.setdefault('KindWalk', []).append(walk)
        walk = w.alloc(w.cxx.size('ObjectWalk'))
        i, n = r.choice(in_all + [(0, free_nodes[0])])
        w.put(walk, '>bBH', i, r.random() < 0.2, n)
        w.objects.setdefault('ObjectWalk', []).append(walk)
        some = w.alloc(64)
        w.put(some, '>4i', *r.sample([0, 1, 2, 3, 4, 58], 3), 59)
        w.objects.setdefault('int', []).append(some)
        some = w.alloc(64)
        chosen = [r.choice(ids + [0x50003]) for _ in range(r.randrange(8))]
        w.put(some, f'>{len(chosen) + 1}I', *chosen, 0xFFFFFFFF)
        w.objects.setdefault('unsigned int', []).append(some)


@shape('CraftForce')
def craft_force(w, cls, at, depth):
    """A force that does one or two things, mostly not over yet."""
    r = w.r
    flags = r.choice([2, 4, 0x80, 0x100, 0x200, 0x200, 0x200, 0x400, 0x400, 0x400, 0x800, 0x800]) | r.choice([0, 0, 2, 0x400])
    w.put(at + w.field(cls, 'mFlags'), '>I', flags | r.choice([1, 1, 0]) | r.choice([0, 8, 0x10, 0x20, 0x38]) | r.choice([0, 0x40]))
    w.put(at + w.field(cls, 'mDuration'), '>ff', r.choice([1, 10, 1000]), r.choice([0, 0.5, 5, 2000]))


@shape('CraftMissiles')
def craft_missiles(w, cls, at, depth):
    """No fewer than no missiles wait in the queue."""
    w.put(at + w.field(cls, 'mQueued'), '>i', w.r.choice([0, 1, 2, 3, 6, 31, 32]))


@shape('AnimState', 'AnimTrack')
def anim_state(w, cls, at, depth):
    """Commands that make sense, and a place among them; times near those of the animation."""
    r = w.r
    sizes = {1: 12, 2: 4, 3: 4, 4: 4, 5: 4, 6: 4, 7: 4, 8: 4, 9: 8, 10: 4, 11: 6, 12: 4, 13: 8, 14: 16, 0: 4}
    kinds = [r.choice([1, 2, 3, 4, 7, 7, 8, 9, 9, 10, 11, 12, 13, 13, 14, 15, 15]) for _ in range(9)] + [0, 7]
    data = [r.randrange(3) for _ in kinds]
    offsets, end = [], 0
    for k, n in zip(kinds, data):
        offsets.append(end)
        end += 8 + 4 * n if k == 15 else sizes[k]
    script = w.alloc(end + 16)
    time = lambda: r.choice([-1.0, -2.0, 0.0, 1.0, 5.0, 20.0, r.uniform(0, 30)])
    for i, (k, n, o) in enumerate(zip(kinds, data, offsets)):
        arg = n if k == 15 else r.randrange(6) if k == 13 else r.randrange(2)
        value = offsets[r.randrange(min(i + 1, len(offsets) - 1), len(offsets))] if k in (4, 12, 13) else r.randrange(-3, 9)
        w.put(script + o, '>BBh', k, arg, value)
        if k == 11:
            w.put(script + o + 4, '>H', offsets[r.randrange(min(i + 1, len(offsets) - 1), len(offsets))])
        elif k in (1, 9, 13, 14, 15):
            for j in range(4, 16 if k in (1, 14) else 8, 4):
                if o + j < end:
                    w.put(script + o + j, '>f', time())
    base = 'AnimState'
    w.put(at + w.field(base, 'mScript'), '>I', script)
    w.put(at + w.field(base, 'mNext'), '>H', r.choice(offsets))
    start = r.choice([0.0, 0.0, 3.0])
    w.put(at + w.field(base, 'mStart'), '>2f', start, start + r.uniform(1, 30))
    w.put(at + w.field(base, 'mFirst'), '>3f', start, start + r.uniform(1, 20), r.choice([1.0, 5.0, r.uniform(0, 30)]))


@shape('TerrainPatch')
def terrain_patch(w, cls, at, depth):
    """A grid of tiles that lies nowhere else, so that a write to a tile doesn't change the patch itself."""
    r = w.r
    columns, rows = r.choice([(1, 1), (8, 8), (40, 24), (r.randrange(1, 41), r.randrange(1, 25))])
    tiles = w.alloc(columns * rows)
    kinds = [0x1F, 0, 1, 2, 3, r.randrange(0x1F)]
    w.b.e.put(tiles, bytes(r.choice(kinds) | r.randrange(8) << 5 for _ in range(columns * rows)))
    w.put(at + w.field(cls, 'mColumns'), '>II', columns, rows)
    w.put(at + w.field(cls, 'mTiles'), '>I', tiles)


@shape('ModelCollision')
def model_collision(w, cls, at, depth):
    """Points and normals, and one to three trees of shapes and polygons that use them."""
    r = w.r
    points, normals = w.alloc(12 * 32), w.alloc(12 * 8)
    w.put(points, '>96f', *[r.choice([-10, -1, 0, 1, 10, r.uniform(-20, 20)]) for _ in range(96)])
    for i in range(8):
        w.put(normals + 12 * i, '>3f', *r.choice([(1, 0, 0), (0, 1, 0), (0, 0, 1), (-1, 0, 0), (0, -1, 0), (0, 0, -1), (0.6, 0.8, 0)]))
    w.put(at, '>II', points, normals)
    w.put(at + w.field(cls, 'mVersion'), '>I', r.choice([0, 1, 1, 2, 3, 4]))
    for field in ('mParts', 'x24_', 'x28_', 'mHitParts'):
        count = r.randrange(3)
        parts = w.alloc(4 + 8 * 2)
        w.put(parts, '>I', count)
        for i in range(2):
            tree = w.alloc(w.cxx.size('ModelHitTree'))
            size = r.choice([1, 10, 30])
            w.put(tree, '>6f', -size, -size, -size, size, size, size)
            model_shape_node(w, 'ModelShapeNode', tree + 0x18, depth)
            w.put(parts + 4 + 8 * i, '>HHI', r.choice([0, 0, 1, 2]), 0, tree)
        w.put(at + w.field(cls, field), '>I', parts)


@shape('ModelShapeNode')
def model_shape_node(w, cls, at, depth, level=0):
    """Children, or boxes and spheres, or neither; and a polygon."""
    r = w.r
    inner = level < 2 and r.random() < 0.4
    for i in range(8):
        child = 0
        if inner and r.random() < 0.4:
            child = w.alloc(w.cxx.size('ModelShapeNode') + 16)
            model_shape_node(w, 'ModelShapeNode', child, depth, level + 1)
        w.put(at + 4 * i, '>I', child)
    count = 0 if inner else r.randrange(4)
    shapes = w.alloc(0x40 * 3)
    a = shapes
    for _ in range(3):
        middle = [r.choice([0, 1, r.uniform(-10, 10)]) for _ in range(3)]
        if r.random() < 0.5:
            w.put(a, '>4B', 0, 0, 0, 0)
            w.put(a + 4, '>15f', *[r.choice([1, 5, r.uniform(0.1, 10)]) for _ in range(3)], *middle, 1, 0, 0, 0, 1, 0, 0, 0, 1)
            a += 0x40
        else:
            w.put(a, '>4B4f', 0, r.choice([2, 2, 2, 2, 1]), 0, 0, *middle, r.choice([1, 5, r.uniform(0.1, 10)]))
            a += 0x14
    w.put(at + w.field(cls, 'mShapes'), '>HHI', count, 0, shapes)
    kind = r.choice([0, 1, 3])
    w.put(at + w.field(cls, 'mPolygons'), '>I4BI2H', r.choice([0, 1, 1]), kind, 2 if kind else 3, 0, r.randrange(8), 0,
          r.randrange(32), r.randrange(32))


@shape('RockField')
def rock_field(w, cls, at, depth):
    """A few rocks near each other, of kinds and groups that are there; gRocks is mostly the same field."""
    r = w.r
    count, kinds, groups = r.randrange(1, 6), r.randrange(1, 4), r.randrange(1, 4)
    near = lambda size: [r.uniform(-size, size) for _ in range(3)]
    rocks, motions, kind, group = (w.alloc(n) for n in (count * 0x14, count * 0x48, kinds * 0x24, groups * 0x44))
    for i in range(kinds):
        w.put(kind + 0x24 * i, '>5If5B3xf', 0, 0, 0, 0, 0, r.uniform(5, 80), 3, 5, 9, 1, r.randrange(2), r.uniform(1, 90))
    for i in range(groups):
        w.put(group + 0x44 * i, '>6fi6fi2f2B2x', *near(4000), *map(abs, near(900)), count, 5, 40, -2, 3, 0.5, 2,
              r.choice([0, 0, 5, 40, 127, 130]), r.choice([1e4, 1e7, 1e9]), r.uniform(0, 1), r.randrange(2), r.randrange(2))
    turn, middle = r.randrange(64), near(r.choice([50, 5000, 29990]))
    for i in range(count):
        w.put(rocks + 0x14 * i, '>4f4B', *(c + d for c, d in zip(middle, near(60))), r.uniform(0.3, 3),
              r.choice([0, 1, 1, 1, 2]), r.randrange(kinds), r.randrange(2), r.choice([0, 100, 254, 255]))
        w.put(motions + 0x48 * i, '>17f4B', *near(r.choice([0, 1, 60])), 1, 0, 0, 0, 1, 0, 0, 0, 1, *near(0.6),
              r.uniform(-3, 3), r.uniform(0, 60), r.randrange(1, 90), r.randrange(3),
              r.choice([turn, 4 * (turn & 15) + r.randrange(4), r.randrange(64)]), r.randrange(groups))
    w.put(at, '>4I', rocks, motions, group, kind)
    w.put(at + w.field(cls, 'mMineKind'), '>3Bxii3B', r.choice([0x7F, r.randrange(kinds)]), kinds, groups, count, -1, 0, turn, 0)
    w.put(at + w.field(cls, 'mMineRangeSq'), '>f', r.choice([1e4, 1e8]))
    if r.random() < 0.9:
        w.put(0x80095F48, '>I', at)


@shape('HitInfo')
def hit_info(w, cls, at, depth):
    """The hit is on one of the rocks when there are some."""
    field = w.b.e.get(0x80095F48, 4)
    field, where = (int.from_bytes(x, 'big') for x in (field, w.b.e.get(at + w.field(cls, 'mWhere'), 4)))
    if field and where:
        count = int.from_bytes(w.b.e.get(field + 0x20, 4), 'big')
        w.put(where + 0x5C, '>i', w.r.randrange(max(1, min(count, 5))))
        w.put(at + w.field(cls, 'mAmount'), '>i', w.r.choice([1, 20, 90, 500]))


@shape('Asteroids')
def asteroids(w, cls, at, depth):
    """Balls and boxes with a few rocks in each of the 125 cells; gAsteroids is mostly the same field."""
    r = w.r
    size, kinds, areas = r.randrange(0, 4), r.randrange(1, 4), r.randrange(0, 4)
    near = lambda size: [r.uniform(-size, size) for _ in range(3)]
    rocks, moves, kind, cells, area = (w.alloc(n) for n in (2000 * size + 16, 5500 * size + 44, 12 * kinds, 2000, 60 * areas + 60))
    for i in range(125 * size):
        w.put(rocks + 16 * i, '>3f4B', *near(500), r.randrange(3), r.randrange(kinds), r.randrange(2), 0)
        w.put(moves + 44 * i, '>11f', *near(20), 0, 0, 1, 0, *near(0.6), r.uniform(-3, 3))
    for i in range(kinds):
        w.put(kind + 12 * i, '>If', 0, 0)
        w.put(kind + 12 * i + 8, '>f', r.uniform(1, 20))
    for i in range(125):
        w.put(cells + 16 * i, '>3fh2B', i // 25 * 240 - 480, i // 5 % 5 * 240 - 480, i % 5 * 240 - 480,
              r.randrange(size + 1), r.randrange(2), 0)
    for i in range(areas):
        w.put(area + 60 * i, '>6fi6fIB3x', *near(r.choice([10, 600])), *(r.uniform(200, 900) for _ in range(3)),
              r.choice([3, 50, 1000]), 1, 20, -2, 3, 0.5, 2, 0, r.randrange(2))
    w.put(at, '>5I', rocks, moves, kind, cells, area)
    w.put(at + w.field(cls, 'mNumKinds'), '>4Bh2x3i', kinds, 2, 2, 2, 62, areas, 125 * size, size)
    if r.random() < 0.9:
        w.put(0x80095F68, '>I', at)


@shape('RockNode')
def rock_node(w, cls, at, depth):
    """A cube of the tree of rocks, whole or split once, with 300 rocks to be in it, and what they know of their leaves."""
    r = w.r
    if not getattr(w, 'rock_leaves', 0):
        w.rock_leaves = w.alloc(300 * 0x3C)
        rocks, kinds, field = w.alloc(300 * 0x14), w.alloc(0x48), w.alloc(0x34)
        w.put(kinds + 0x14, '>f', 20)
        w.put(kinds + 0x38, '>f', 400)
        for i in range(300):
            size = r.choice([1, 300, 5000])
            w.put(rocks + 0x14 * i, '>4f4B', *(r.uniform(-size, size) for _ in range(3)), r.uniform(0.3, 3), 1, r.randrange(2), 1, 255)
            w.put(w.rock_leaves + 0x3C * i + 0x20, '>6f', -90, -90, -90, 90, 90, 90)
        w.put(field, '>4I', rocks, 0, 0, kinds)
        w.put(field + 0x20, '>i', 300)
        w.put(0x80095F48, '>I', field)
        w.put(0x80095F50, '>4I', at, w.alloc(0x24 * 12), w.alloc(256), w.rock_leaves)
        w.put(0x80095F60, '>2H', r.choice([0, 3, 0xABE]), 0)

    def leaf(node):
        count = r.choice([0, 1, 3, 4, 4, 4, 5])
        numbers = w.alloc(4 * count + 4)
        for k, n in enumerate(r.sample(range(300), count)):
            w.put(numbers + 4 * k, '>I', n)
            leaves = w.rock_leaves + 0x3C * n
            have = w.b.e.get(leaves + 0x38, 1)[0]
            w.put(leaves + 4 * have, '>I', node)
            w.put(leaves + 0x38, '>B', have + 1)
        w.put(node, '>4xI4fH', numbers, *(r.uniform(-900, 900) for _ in range(3)), r.choice([500, 1024, 4000]), count)

    if r.random() < 0.7:
        leaf(at)
    else:
        w.put(at, '>B', 1)
        for i in range(8):
            child = w.alloc(0x24)
            leaf(child)
            w.put(at + 4 + 4 * i, '>I', child)


@shape('DecorationTree')
def decoration_tree(w, cls, at, depth):
    """A few trees of the first model in an array of their own; the game only writes 0 or 1 to mOn."""
    r = w.r
    count = r.randrange(0, 6)
    items = w.alloc(0x1C * 6)
    for i in range(6):
        size = r.choice([5, 300, 3000])
        w.put(items + 0x1C * i, '>3f9b7B', *(r.uniform(-size, size) for _ in range(3)), *(r.randrange(-127, 128) for _ in range(9)),
              r.randrange(1, 256), 0, r.random() < 0.8, r.randrange(2), *(r.randrange(256) for _ in range(3)))
    w.put(at + w.field(cls, 'mItems'), '>I', items)
    w.put(at + w.field(cls, 'mCount'), '>2h', count, r.randrange(count + 1))


def strings():
    from bench import STRINGS
    return [s for s in STRINGS if len(s) < 31]
