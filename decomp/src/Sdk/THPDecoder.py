exec(open('src/Sdk/THPMacroblocks.py').read())      # its pictures, for the rows of macroblocks


@shape('THPDecoder')
def thp_headers(w, cls, at, depth):
    """The same, but the bytes at mBytes are also a segment with one to three tables of factors."""
    thp_decoder(w, cls, at, depth)
    r = w.r
    count = r.randrange(1, 4)
    tables = b''.join(bytes([r.randrange(4)]) + r.randbytes(64) for _ in range(count))
    start = struct.unpack('>I', w.b.e.get(at, 4))[0]
    w.b.put(start, struct.pack('>H', 2 + 65 * count) + tables)
    w.b.put(at + 4, w.b.e.get(start, 4))
