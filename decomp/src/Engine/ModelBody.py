def table(w, count, size, kind=None):
    at = w.alloc(count * size)
    for i in range(count):
        if kind:
            w.fill(kind, at + i * size, 3)
    return at


@shape('ModelBody')
def body(w, cls, at, depth):
    """Six bones, a geometry with skins and ranges, and textures with materials."""
    r = w.r
    ranges = table(w, 3, 0x14, 'ModelRange')
    for i in range(3):
        w.put(ranges + i * 0x14 + 2, '>H', r.randrange(7))
        distances = sorted(r.uniform(0, 3000) for _ in range(4))
        at_ = w.alloc(16)
        w.put(at_, '>4f', *distances)
        w.put(ranges + i * 0x14 + 0x10, '>I', at_)

    def chain(kind, count, more):
        next_ = 0
        for _ in range(count):
            new = w.alloc(w.cxx.size(kind))
            w.fill(kind, new, 3)
            w.put(new, '>I', next_)
            more(new)
            next_ = new
        return next_

    def ref(new):
        mesh = w.alloc(w.cxx.size('ModelMesh'))
        w.fill('ModelMesh', mesh, 3)
        w.put(mesh + 2, '>H', r.choice([0xFFFF, 0, 1, 2]))
        w.put(mesh + 7, '>2B', r.randrange(3), r.choice([0xFF, 3, 4]))
        w.put(new + 4, '>I', mesh)
        w.put(new + 8, '>2H', r.randrange(6), r.randrange(7))

    def piece(new):
        w.put(new + 4, '>H', r.randrange(3))
        w.put(new + 8, '>I', chain('ModelMeshRef', r.randrange(1, 5), ref))

    def batch(new):
        w.put(new + 4, '>I', chain('ModelPiece', r.randrange(1, 3), piece))

    def skin(new):
        w.put(new + 4, '>2H', r.randrange(7), r.choice([0xFFFF, 0, 1, 2]))
        w.put(new + 0xA, '>H', 0)

    geometry = w.alloc(0x80)
    w.fill('ModelGeometry', geometry, 3)
    skins = chain('ModelSkin', r.randrange(3), skin)
    w.put(geometry, '>3I', table(w, 3, 0x30, 'Mtx34'), *[chain('ModelBatch', r.choice([0, 1, 1, 2]), batch) for _ in range(2)])
    w.put(geometry + 0x1C, '>IH', ranges, r.choice([0, 3, 3]))
    w.put(geometry + 0x22, '>H', r.randrange(1, 8))
    w.put(geometry + 0x26, '>H', r.choice([0, 1, 1, 1]))
    w.put(geometry + 0x28, '>I', skins)
    w.put(geometry + 0x28 + 4, '>2H', r.randrange(7), r.choice([0xFFFF, 0, 1, 2]))
    w.put(geometry + 0x28 + 0xA, '>H', 0)
    handle = w.alloc(4)
    w.put(handle, '>I', geometry)
    w.put(at + w.field(cls, 'mGeometry'), '>I', handle)
    w.put(at + w.field(cls, 'mBones'), '>I', table(w, 6, 0x30, 'Mtx34'))
    w.put(at + w.field(cls, 'mMatrixSize'), '>H', 0xA0)
