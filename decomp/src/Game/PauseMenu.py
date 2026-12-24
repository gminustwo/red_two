@shape('PauseRow')
def pause_row(w, cls, at, depth):
    """A page is an array of rows; the one after the last holds item 31. Three are made at a time."""
    last, number = getattr(w, 'pause_row', (0, 0))
    number = number + 1 if at == last + 0x10 and number < 2 else 0
    w.pause_row = at, number
    if number == 2 or w.r.random() < 0.15 * number:
        w.put(at, '>BBxxiii', 0, 0, 31, 0, 0)
        return
    kind = w.r.choice([(3, 4), (7, 8), (9, 10), (11, 12), (13, 14), (15, 16), (17, 18), (23, 24), (26, 27),
                       (1,), (2,), (5,), (19,), (20,), (30,)])
    w.put(at, '>BBxxiii', w.r.random() < 0.7, len(kind) - 1, kind[0], kind[-1], 0)


@shape('PauseMenu')
def pause_menu(w, cls, at, depth):
    """The chosen item is one of the page's."""
    page = struct.unpack('>I', w.b.e.get(at + w.field(cls, 'mPage'), 4))[0]
    if page and w.r.random() < 0.8:
        row = w.r.randrange(2)
        item = struct.unpack('>i', w.b.e.get(page + 0x10 * row + 4, 4))[0]
        if item < 31:
            w.put(at + w.field(cls, 'mRow'), '>ii', row, item)
