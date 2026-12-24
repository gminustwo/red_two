#include "System/ZlibInflate.hpp"

// infutil.c of zlib 1.1.3, altered. The license is in ZlibInflate.hpp.

u32 inflate_mask[17] = {0x0000, 0x0001, 0x0003, 0x0007, 0x000f, 0x001f, 0x003f, 0x007f, 0x00ff,
                         0x01ff, 0x03ff, 0x07ff, 0x0fff, 0x1fff, 0x3fff, 0x7fff, 0xffff};

int inflate_flush(inflate_blocks_state* s, ZStream* z, int r) {
    u32 n;
    u8* p;
    u8* q;

    p = z->mOut;
    q = s->read;

    n = (u32)((q <= s->write ? s->write : s->end) - q);
    if (n > z->mOutLeft) n = z->mOutLeft;
    if (n && r == Z_BUF_ERROR) r = Z_OK;

    z->mOutLeft -= n;
    z->mOutTotal += n;

    if (s->checkfn != nullptr) z->mCheck = s->check = (*s->checkfn)(s->check, q, n);

    fn_8000538C(p, q, n);
    p += n;
    q += n;

    // Once more from the window's start.
    if (q == s->end) {
        q = s->window;
        if (s->write == s->end) s->write = s->window;

        n = (u32)(s->write - q);
        if (n > z->mOutLeft) n = z->mOutLeft;
        if (n && r == Z_BUF_ERROR) r = Z_OK;

        z->mOutLeft -= n;
        z->mOutTotal += n;

        if (s->checkfn != nullptr) z->mCheck = s->check = (*s->checkfn)(s->check, q, n);

        fn_8000538C(p, q, n);
        p += n;
        q += n;
    }

    z->mOut = p;
    s->read = q;
    return r;
}
