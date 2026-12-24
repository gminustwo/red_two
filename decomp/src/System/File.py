@shape('FileState')
def file_state(w, cls, at, depth):
    """Places to read to that aren't multiples of 32, some of them odd."""
    have = w.objects.setdefault('void', [])
    for _ in range(4):
        have.append(w.alloc(0x400) + w.r.choice([0, 4, 5, 7, 13, 20, 28]))
