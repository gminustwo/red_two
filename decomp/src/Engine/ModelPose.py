@shape('ModelBody')
def body(w, cls, at, depth):
    """A skeleton of a few bones, and tracks for all of them."""
    r = w.r
    kinds = [w.cxx.size('BoneTrack'), w.cxx.size('JointTrack')]

    def tracks(name, size, stride, orders):
        out = w.alloc(6 * stride)
        for i in range(6):
            w.fill(name, out + i * stride, 3)
            if orders:
                w.put(out + i * stride + size, '>I', r.randrange(6))
        return out

    steps, made = [], 0
    for _ in range(r.randrange(1, 6)):
        if r.random() < 0.6:
            steps.append(0x8000 | r.randrange(made + 1))
        steps.append(r.choice([0, 0x4000]) | r.randrange(6))
        made += 1
    skeleton = w.alloc(w.cxx.size('ModelSkeleton'))
    w.fill('ModelSkeleton', skeleton, 3)
    list_ = w.alloc(2 * len(steps) + 2)
    w.put(list_, f'>{len(steps) + 1}H', *steps, 0xFFFF)
    w.put(skeleton, '>I', list_)
    w.put(skeleton + 0x30, '>I', tracks('BoneTrack', kinds[0], 0x68, True))
    w.put(skeleton + 0x38, '>I', tracks('JointTrack', kinds[1], 0x54, True))
    handle = w.alloc(4)
    w.put(handle, '>I', skeleton)
    w.put(at + w.field(cls, 'mSkeleton'), '>I', handle)
    w.put(at + w.field(cls, 'mBones'), '>I', w.alloc(0x30 * 8))

    order = 0
    if r.random() < 0.5:
        order = w.alloc(8)
        w.put(order, '>8B', *r.sample(range(8), 8))
    w.put(at + w.field(cls, 'x140_'), '>I', order)
    w.put(at + w.field(cls, 'mActiveSlots'), '>B', r.choice([0, 1, 4, 3, 0x81, 0x46, 0xFF]))
    for i in range(8):
        slot = at + w.field(cls, 'mSlots') + i * 0x28
        w.put(slot, '>2I', tracks('BoneTrack', kinds[0], kinds[0], False), tracks('JointTrack', kinds[1], kinds[1], False))
        weights = [0, 0]
        for k in range(2):
            if r.random() < 0.5:
                weights[k] = w.alloc(24)
                w.put(weights[k], '>6f', *[r.random() for _ in range(6)])
        w.put(slot + 0x18, '>2I', *weights)
        w.put(slot + 0x24, '>f', r.choice([0.0, 1.0, r.random(), r.random()]))
