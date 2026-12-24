@shape('FrontEnd')
def front_end(w, cls, at, depth):
    """The pointer to this page's texts leads to the page's own row of them."""
    page = w.r.randrange(2)
    w.put(at + w.field(cls, 'mPage'), '>B', page)
    texts = at + w.field(cls, 'mTextBoxes') + page * 70 * w.cxx.size('TextBox')
    w.put(at + w.field(cls, 'mTexts'), '>I', texts)
    # The renderer has a material, and the graphics library its function for texture memory (GXDefaultTexRegion).
    w.put(0x80096208, '>I', w.alloc(0x80))
    w.put(int.from_bytes(w.b.e.get(w.b.g.find('gGx'), 4), 'big') + 0x410, '>I', 0x8003000C)
