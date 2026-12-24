@shape('Vec4')
def rotation(w, cls, at, depth):
    """Most are 1 long as the game's rotations are: only then two of them can be blended along the arc."""
    r = w.r
    if r.random() < 0.3: return
    parts = [r.gauss(0, 1) for _ in range(4)]
    length = sum(x * x for x in parts) ** 0.5
    w.put(at, '>4f', *[x / length for x in parts])
