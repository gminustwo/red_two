def aligned(w, size, to=32):
    return w.alloc(size + to) + to - 1 & -to


def huffman(w, at, symbols):
    """A complete code for the symbols, as JPEG's tables give it: the quick table of five bits and the long way."""
    r = w.r
    while True:
        lengths = [0]
        while len(lengths) < len(symbols):
            k = r.randrange(len(lengths))
            if lengths[k] < 16:
                n = lengths.pop(k) + 1
                lengths += [n, n]
        if lengths[0]:
            break
    lengths.sort()
    r.shuffle(symbols)
    values = w.alloc(len(symbols))
    w.b.put(values, bytes(symbols))
    quick, sizes = [0xFF] * 32, [0] * 32
    highest, offset = [-1] * 17 + [0xFFFFF], [0] * 18
    code, last = 0, lengths[0]
    for i, (n, symbol) in enumerate(zip(lengths, symbols)):
        code <<= n - last
        last = n
        if highest[n] < 0:
            offset[n] = i - code
        highest[n] = code
        if n <= 5:
            for k in range(code << 5 - n, code + 1 << 5 - n):
                quick[k], sizes[k] = symbol, n
        code += 1
    w.b.put(at, bytes(quick + sizes))
    w.put(at + 0x40, '>I18i18i', values, *highest, *offset)


@shape('THPDecoder')
def thp_decoder(w, cls, at, depth):
    """A picture somewhere in its bits, with tables that cover every code, few macroblocks in a row and room for their lines."""
    r = w.r
    words = w.alloc(4 * 4000)
    w.b.put(words, r.randbytes(4 * 4000))
    w.put(at, '>3I', words, struct.unpack('>I', w.b.e.get(words, 4))[0], r.choice([1, 28, 29, 30, 31, 32, 33, r.randrange(1, 34)]))
    for i in range(6):
        block = aligned(w, 128)
        w.b.put(block, r.randbytes(128))
        w.put(at + w.field(cls, 'mBlocks') + 4 * i, '>I', block)
    for i in range(6):          # where the .json lets gThpDcY to gThpAcV point: free memory above the program
        table = 0x81700000 + 0x100 * i
        if i < 3:
            huffman(w, table, list(range(r.randrange(2, 13))))
        else:
            some = [run << 4 | size for run in range(16) for size in range(1, 11)]
            r.shuffle(some)
            few = [s for s in some if s >> 4 < 3]
            some = r.choice([some, few])[:r.randrange(2, 100)]
            huffman(w, table, some + [0] * r.choice([1, 1, 2, 5]) + r.choice([[], [0xF0]]) + r.choice([[], [0x30]]))
    for i in range(3):
        w.put(at + w.field(cls, 'mComponents') + 0x2C * i + 3, '>B', r.randrange(4))
        w.put(at + w.field(cls, 'mComponents') + 0x2C * i + 6, '>h', r.randrange(-1000, 1000))
        w.put(at + w.field(cls, 'mPlanes') + 4 * i, '>I', aligned(w, 0x3000))
    small = r.choice([0.02, 0.2, 1.0, 1.0, 4.0])
    w.put(at + w.field(cls, 'mQuantizers'), '>256f', *[r.uniform(0.1, 8) * small for _ in range(256)])
    w.put(at + w.field(cls, 'mMacroblocksPerRow'), '>H', r.randrange(4))
    w.put(at + w.field(cls, 'mRestartInterval'), '>2H', r.randrange(1, 5), r.choice([1, 1, 2, 3, 0]))
    w.put(at + w.field(cls, 'mRestarts'), '>B', r.choice([0, 1]))
