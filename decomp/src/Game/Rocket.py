@shape('MissileTarget')
def missile_target(w, cls, at, depth):
    """Now and then a target without an object."""
    if w.r.random() < 0.3:
        w.put(at, '>I', 0xFFFFFFFF)
