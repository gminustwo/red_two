@shape('Vec3')
def vec3(w, cls, at, depth):
    """Mostly points close together, so rays and edges meet as often as they miss."""
    r = w.r
    if r.random() < 0.8:
        k = r.choice([1, 2, 4])
        w.put(at, '>3f', *[r.randrange(-3 * k, 3 * k + 1) / k for _ in range(3)])


def box_axes(w, at):
    """Three axes at right angles, for a box that a ray can meet."""
    w.put(at, '>9f', *w.r.choice([(1, 0, 0, 0, 1, 0, 0, 0, 1), (0, 1, 0, -1, 0, 0, 0, 0, 1), (.6, 0, .8, 0, 1, 0, -.8, 0, .6)]))


@shape('Placement')
def placement(w, cls, at, depth):
    if w.r.random() < 0.7:
        box_axes(w, at)
        w.put(at + 0x30, '>3f', *[w.r.randrange(1, 5) for _ in range(3)])


@shape('ModelShapeList')
def shape_list(w, cls, at, depth):
    """Boxes and spheres one after another, each as long as its kind."""
    r = w.r
    count = r.randrange(4)
    first = to = w.alloc(0x40 * 4)
    for _ in range(count):
        near = [r.randrange(-6, 7) / 2 for _ in range(3)]
        if r.random() < 0.5:
            w.put(to, '>4B6f', 0, 0, 0, 0, *[r.randrange(1, 5) for _ in range(3)], *near)
            box_axes(w, to + 0x1C)
            to += 0x40
        else:
            w.put(to, '>4B4f', 0, 2, 0, 0, *near, r.randrange(1, 9) / 2)
            to += 0x14
    if r.random() < 0.1:
        w.put(to, '>4B', 0, 1, 0, 0)
        count += 1
    w.put(at + w.field(cls, 'mCount'), '>H', count)
    w.put(at + w.field(cls, 'mFirst'), '>I', first)
