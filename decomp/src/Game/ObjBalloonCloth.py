@shape('ObjBalloonCloth')
def obj_balloon_cloth(w, cls, at, depth):
    """operator new works: the heaps are ready, so gMemNew is MemNewDefault. Often there is no model to take bones from."""
    w.put(0x80092DA0, '>I', 0x80006C08)
    if w.r.random() < 0.7:
        w.put(at + w.field('WObject', 'mModel'), '>I', 0)
