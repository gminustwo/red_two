USED, PREVIOUS_USED = 2, 4


@shape('Heap')
def heap(w, cls, at, depth):
    """Behind the head: blocks one after the other, none free next to a free one, and the free ones in a ring."""
    r = w.r
    heap = w.alloc(0x1000)
    ring, blocks, at_block, free = [], [], heap + 0x18, False
    while at_block < heap + 0xC00:
        size = r.choice([0x60, 0x60, 0x70, 0xA0, 0x100, 0x200])
        was, free = free, not free and r.random() < 0.6
        blocks.append((at_block, size, free, was))
        if free:
            ring.append(at_block)
        at_block += size
    blocks.append((at_block, 0x60, False, free))
    size = (at_block + 0x80 - at) & ~15             # the last word is the ring's
    r.shuffle(ring)
    for block, length, is_free, was_free in blocks:
        flags = (0 if is_free else USED) | (0 if was_free else PREVIOUS_USED)
        w.put(block, '>2I', length | flags, at | 1)
        if is_free:
            i = ring.index(block)
            w.put(block + 8, '>2I', ring[i - 1], ring[(i + 1) % len(ring)])
            w.put(block + length - 4, '>I', length)
    largest = max([b[1] for b in blocks if b[2]] or [0])
    w.put(at, '>6I', at, at, 0, 0, largest, size | 3)
    w.put(at + size - 4, '>I', ring[0] if ring else 0)
    w.objects['Block'] = [b[0] for b in blocks]
