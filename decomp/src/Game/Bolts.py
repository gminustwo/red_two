@shape('Bolt')
def bolt(w, cls, at, depth):
    """BoltsBuild writes 84 bytes for each bolt: room for that wherever it is told to put them."""
    have = w.objects.setdefault('unsigned char', [])
    while len(have) < 4:
        have.append(w.alloc(0x200))
