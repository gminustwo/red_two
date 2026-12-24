def batches(w):
    """A list of batches with their pieces and meshes; 0 for none."""
    def chain(kind, count, more):
        at = 0
        for _ in range(count):
            new = w.alloc(w.cxx.size(kind))
            w.fill(kind, new, 3)
            w.put(new, '>I', at)
            more(new)
            w.objects.setdefault(kind, []).append(new)
            at = new
        return at

    def ref(at):
        mesh = w.alloc(w.cxx.size('ModelMesh'))
        w.fill('ModelMesh', mesh, 3)
        w.put(mesh + 4, '>H', w.r.choice([0xD00F, 0xC003, 0xF00F, 0x8009]))
        w.put(mesh + 0x24, '>I', w.pointer('unsigned char*', 3, maybe_null=False))
        w.put(at + 4, '>I', mesh)

    def piece(at):
        w.put(at + 4, '>H', w.r.randrange(2))
        w.put(at + 8, '>I', chain('ModelMeshRef', w.r.randrange(1, 4), ref))

    def batch(at):
        w.put(at + 0xB, '>B', w.r.randrange(1, 3))
        w.put(at + 4, '>I', chain('ModelPiece', w.r.randrange(1, 3), piece))

    return chain('ModelBatch', w.r.choice([0, 1, 1, 2]), batch)


@shape('ModelGeometry')
def geometry(w, cls, at, depth):
    """What is drawn, solid and see-through."""
    w.put(at + 4, '>2I', batches(w), batches(w))
    sphere = w.alloc(16)
    w.fill('ObjectSphere', sphere, 3)
    w.put(at + 0x10, '>I', sphere)
    w.put(at + 0x26, '>H', w.r.choice([0, 1, 1, 2]))


@shape('TilePart')
def part(w, cls, at, depth):
    """A batch and one of its pieces."""
    geometry_ = w.alloc(w.cxx.size('ModelGeometry'))
    w.fill('ModelGeometry', geometry_, 3)
    batch = w.b.e.get(geometry_ + 4, 4)
    if any(batch):
        w.put(at + 4, '>4s4s', batch, w.b.e.get(int.from_bytes(batch, 'big') + 4, 4))
