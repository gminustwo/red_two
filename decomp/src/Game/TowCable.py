@shape('TowCable')
def tow_cable(w, cls, at, depth):
    """operator new works: the heaps are ready, so gMemNew is MemNewDefault."""
    w.put(0x80092DA0, '>I', 0x80006C08)
