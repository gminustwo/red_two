@shape('ObjCredits')
def credits(w, cls, at, depth):
    """The text is one that either of the two forms would read, and the lines have room for it."""
    r = w.r
    word = lambda: ''.join(r.choice('abcdeORST .') for _ in range(r.randrange(1, 9)))
    if r.random() < 0.5:                                # what rolls up: names, tabs, headlines
        text = ''
        for _ in range(r.randrange(1, 70)):
            text += '\n' + r.choice(['', word(), word() + '\t' + word(), '\t' + word(), '#' + word() if r.random() < 0.3 else ''])
        text = text[:150] + r.choice(['~', '~', '\n' * 90 + '~'])     # a page's line has room for 256
    else:                                               # pages
        text = ''
        for _ in range(r.randrange(1, 3)):
            text += r.choice(['', '#m:0'])
            for _ in range(r.randrange(1, 9)):          # the game has 18 boxes
                text += r.choice(['', '', '#c', '#l', '#r', '#p:%d' % r.randrange(1, 5), '#g:%d#e:1' % r.randrange(1, 4),
                                  '#e:%d' % r.randrange(1, 4), '#d', '#q'])
                text += '#s:%d' % r.randrange(3) + word()
            text += r.choice(['##:%d' % r.randrange(40), '##:7', '#m:1', ''])
        text += r.choice(['', '#m:1\n' + word() + '~'])
    data = text.encode() + b'\0'
    start = w.alloc(len(data) + 16)
    w.b.put(start, data)
    w.put(at + w.field(cls, 'mNext'), '>II', start, start)
    w.put(at + w.field(cls, 'mScroll'), '>f', r.choice([0, r.uniform(-20, 300)]))
    for i in range(16):
        w.put(at + w.field(cls, 'mLines') + 4 * i, '>I', w.alloc(0x2000 if i < 2 else 0x400))
