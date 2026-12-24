@shape('ObjHangarPilot')
def obj_hangar_pilot(w, cls, at, depth):
    """operator new works: the heaps are ready, so gMemNew is MemNewDefault. A cape with all its points and bones, and
    the 32 spheres around his."""
    r, points = w.r, 143
    w.put(0x80092DA0, '>I', 0x80006C08)
    if getattr(w, 'capes', 0) == 2:         # enough of them
        return
    w.capes = getattr(w, 'capes', 0) + 1

    def vector(where, values):
        data = w.alloc(12 * points)
        w.put(data, '>%df' % (3 * points), *[r.choice(values) for _ in range(3 * points)])
        w.put(where, '>II', data, points)

    def pointer(name, value):
        w.put(at + w.field(cls, name), '>I', value)

    places = [0, 1] + [r.uniform(-3, 3) for _ in range(30)]
    cape = w.alloc(w.cxx.size('Cloth'))
    w.fill('Cloth', cape, depth + 1)
    system = cape + w.field('Cloth', 'mSystem')
    w.put(system + w.field('ParticleSystem', 'mCount'), '>I', points)
    for name in ('mPos', 'mSpeed', 'mMasses', 'mInvMasses', 'mForce', 'mImplicitForce', 'mNewPos', 'mChange'):
        vector(system + w.field('ParticleSystem', name) + 4, [0, 1] if name == 'mInvMasses' else places)
    w.put(system + w.field('ParticleSystem', 'mContacts'), '>I', w.alloc(points * w.cxx.size('PhysicsContact')))
    bones = w.alloc(4 * points)
    w.put(bones, '>%dI' % points, *[b if r.random() < 0.9 else 0xFFFFFFFF
                                      for b in struct.unpack('>%dI' % points, w.b.e.get(0x8005E788, 4 * points))])
    w.put(cape + w.field('Cloth', 'mBones'), '>I', bones)
    pointer('mCape', cape)
    w.objects.setdefault('void', []).extend([cape] * 4)     # what MemNew returns for VaderCapeOpen, whose constructors are only logged

    held = w.alloc(12)
    w.fill('LargeVector', held, depth + 1)
    vector(held + 4, places)
    pointer('mHeld', held)

    def matrices(name, missing):
        some = [w.alloc(48) for _ in range(12)]
        for one in some:
            w.put(one, '>12f', *[r.choice(places) for _ in range(12)])
        table = w.alloc(4 * points)
        w.put(table, '>%dI' % points, *[0 if r.random() < missing else r.choice(some) for _ in range(points)])
        pointer(name, table)

    matrices('mBones', 0)
    matrices('mBoneParents', 0.2)
    spheres = w.alloc(4 * 32)
    for i in range(32):
        w.put(spheres + 4 * i, '>I', w.pointer('SphereCollider*', depth + 1, maybe_null=False))
    pointer('mSpheres', spheres)
    if r.random() < 0.3:
        pointer(r.choice(['mCape', 'mModel', 'mGround']), 0)
    if r.random() < 0.97:
        model(w, at + w.field(cls, 'mModel'))


def model(w, where):
    """A model with 300 bones that ModelGet finds by the handle: gModels keeps one table of models and one of serials."""
    r, models = w.r, 0x7FDE9AD0
    if not hasattr(w, 'model'):
        one, bones = w.alloc(0x218), w.alloc(48 * 300)
        w.put(bones, '>3600f', *[x for _ in range(300) for row in ((1, 0, 0), (0, 1, 0), (0, 0, 1))
                                 for x in (*row, r.uniform(-2, 2))])
        w.put(one + 0x158, '>I', bones)
        w.put(one + 0x1D8, '>I', bones)
        tables = w.alloc(32)
        w.put(tables, '>8I', 0, one, 0, 0, 0, 5, 0, 0)
        w.put(models + 0x3424, '>II', tables, tables + 16)
        w.model = 5 << 12 | 1
    w.put(where, '>I', w.model)


@shape('LargeVector')
def large_vector(w, cls, at, depth):
    """Room for the points of the first net; VaderCapeOpen writes to local vectors that a logged constructor filled."""
    points = 525
    data = w.alloc(12 * points)
    w.put(data, '>%df' % (3 * points), *[w.r.uniform(-3, 3) for _ in range(3 * points)])
    w.put(at + 4, '>II', data, points)
