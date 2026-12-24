#include "System/ZlibInflate.hpp"

// infblock.c of zlib 1.1.3, altered. The license is in ZlibInflate.hpp.

const u32 border[] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

void inflate_blocks_reset(inflate_blocks_state* s, ZStream* z, u32* c) {
    if (c != nullptr) *c = s->check;
    if (s->mode == BTREE || s->mode == DTREE) ZFREE(z, s->sub.trees.blens);
    if (s->mode == CODES) inflate_codes_free(s->sub.decode.codes, z);
    s->mode = TYPE;
    s->bitk = 0;
    s->bitb = 0;
    s->read = s->write = s->window;
    if (s->checkfn != nullptr) z->mCheck = s->check = (*s->checkfn)(0L, nullptr, 0);
}

inflate_blocks_state* inflate_blocks_new(ZStream* z, check_func c, u32 w) {
    inflate_blocks_state* s;

    if ((s = (inflate_blocks_state*)ZALLOC(z, 1, sizeof(inflate_blocks_state))) == nullptr) return s;
    if ((s->hufts = (inflate_huft*)ZALLOC(z, sizeof(inflate_huft), MANY)) == nullptr) {
        ZFREE(z, s);
        return nullptr;
    }
    if ((s->window = (u8*)ZALLOC(z, 1, w)) == nullptr) {
        ZFREE(z, s->hufts);
        ZFREE(z, s);
        return nullptr;
    }
    s->end = s->window + w;
    s->checkfn = c;
    s->mode = TYPE;
    inflate_blocks_reset(s, z, nullptr);
    return s;
}

int inflate_blocks(inflate_blocks_state* s, ZStream* z, int r) {
    u32 t;
    u32 b;
    u32 k;
    const u8* p;
    u32 n;
    u8* q;
    u32 m;

    LOAD

    while (1) switch (s->mode) {
        case TYPE:
            NEEDBITS(3)
            t = (u32)b & 7;
            s->last = t & 1;
            switch (t >> 1) {
                case 0:             // stored
                    DUMPBITS(3)
                    t = k & 7;      // up to the next byte
                    DUMPBITS(t)
                    s->mode = LENS;
                    break;
                case 1:             // the fixed codes
                    {
                        u32 bl, bd;
                        inflate_huft *tl, *td;

                        inflate_trees_fixed(&bl, &bd, &tl, &td, z);
                        s->sub.decode.codes = inflate_codes_new(bl, bd, tl, td, z);
                        if (s->sub.decode.codes == nullptr) {
                            r = Z_MEM_ERROR;
                            LEAVE
                        }
                    }
                    DUMPBITS(3)
                    s->mode = CODES;
                    break;
                case 2:             // codes of its own
                    DUMPBITS(3)
                    s->mode = TABLE;
                    break;
                case 3:
                    DUMPBITS(3)
                    s->mode = BADB;
                    z->mMessage = "invalid block type";
                    r = Z_DATA_ERROR;
                    LEAVE
            }
            break;
        case LENS:
            NEEDBITS(32)
            if ((((~b) >> 16) & 0xffff) != (b & 0xffff)) {
                s->mode = BADB;
                z->mMessage = "invalid stored block lengths";
                r = Z_DATA_ERROR;
                LEAVE
            }
            s->sub.left = (u32)b & 0xffff;
            b = k = 0;
            s->mode = s->sub.left ? STORED : (s->last ? DRY : TYPE);
            break;
        case STORED:
            if (n == 0) LEAVE
            NEEDOUT
            t = s->sub.left;
            if (t > n) t = n;
            if (t > m) t = m;
            fn_8000538C(q, p, t);
            p += t;
            n -= t;
            q += t;
            m -= t;
            if ((s->sub.left -= t) != 0) break;
            s->mode = s->last ? DRY : TYPE;
            break;
        case TABLE:
            NEEDBITS(14)
            s->sub.trees.table = t = (u32)b & 0x3fff;
            if ((t & 0x1f) > 29 || ((t >> 5) & 0x1f) > 29) {
                s->mode = BADB;
                z->mMessage = "too many length or distance symbols";
                r = Z_DATA_ERROR;
                LEAVE
            }
            t = 258 + (t & 0x1f) + ((t >> 5) & 0x1f);
            if ((s->sub.trees.blens = (u32*)ZALLOC(z, t, sizeof(u32))) == nullptr) {
                r = Z_MEM_ERROR;
                LEAVE
            }
            DUMPBITS(14)
            s->sub.trees.index = 0;
            s->mode = BTREE;
        case BTREE:
            while (s->sub.trees.index < 4 + (s->sub.trees.table >> 10)) {
                NEEDBITS(3)
                s->sub.trees.blens[border[s->sub.trees.index++]] = (u32)b & 7;
                DUMPBITS(3)
            }
            while (s->sub.trees.index < 19) s->sub.trees.blens[border[s->sub.trees.index++]] = 0;
            s->sub.trees.bb = 7;
            t = inflate_trees_bits(s->sub.trees.blens, &s->sub.trees.bb, &s->sub.trees.tb, s->hufts, z);
            if (t != Z_OK) {
                ZFREE(z, s->sub.trees.blens);
                r = t;
                if (r == Z_DATA_ERROR) s->mode = BADB;
                LEAVE
            }
            s->sub.trees.index = 0;
            s->mode = DTREE;
        case DTREE:
            while (t = s->sub.trees.table, s->sub.trees.index < 258 + (t & 0x1f) + ((t >> 5) & 0x1f)) {
                inflate_huft* h;
                u32 i, j, c;

                t = s->sub.trees.bb;
                NEEDBITS(t)
                h = s->sub.trees.tb + ((u32)b & inflate_mask[t]);
                t = h->bits;
                c = h->base;
                if (c < 16) {
                    DUMPBITS(t)
                    s->sub.trees.blens[s->sub.trees.index++] = c;
                } else {
                    // 16 repeats the last length, 17 and 18 a zero.
                    i = c == 18 ? 7 : c - 14;
                    j = c == 18 ? 11 : 3;
                    NEEDBITS(t + i)
                    DUMPBITS(t)
                    j += (u32)b & inflate_mask[i];
                    DUMPBITS(i)
                    i = s->sub.trees.index;
                    t = s->sub.trees.table;
                    if (i + j > 258 + (t & 0x1f) + ((t >> 5) & 0x1f) || (c == 16 && i < 1)) {
                        ZFREE(z, s->sub.trees.blens);
                        s->mode = BADB;
                        z->mMessage = "invalid bit length repeat";
                        r = Z_DATA_ERROR;
                        LEAVE
                    }
                    c = c == 16 ? s->sub.trees.blens[i - 1] : 0;
                    do {
                        s->sub.trees.blens[i++] = c;
                    } while (--j);
                    s->sub.trees.index = i;
                }
            }
            s->sub.trees.tb = nullptr;
            {
                u32 bl, bd;
                inflate_huft *tl, *td;
                inflate_codes_state* c;

                bl = 9;
                bd = 6;
                t = s->sub.trees.table;
                t = inflate_trees_dynamic(257 + (t & 0x1f), 1 + ((t >> 5) & 0x1f), s->sub.trees.blens, &bl, &bd, &tl,
                                          &td, s->hufts, z);
                ZFREE(z, s->sub.trees.blens);
                if (t != Z_OK) {
                    if (t == (u32)Z_DATA_ERROR) s->mode = BADB;
                    r = t;
                    LEAVE
                }
                if ((c = inflate_codes_new(bl, bd, tl, td, z)) == nullptr) {
                    r = Z_MEM_ERROR;
                    LEAVE
                }
                s->sub.decode.codes = c;
            }
            s->mode = CODES;
        case CODES:
            UPDATE
            if ((r = inflate_codes(s, z, r)) != Z_STREAM_END) return inflate_flush(s, z, r);
            r = Z_OK;
            inflate_codes_free(s->sub.decode.codes, z);
            LOAD
            if (!s->last) {
                s->mode = TYPE;
                break;
            }
            s->mode = DRY;
        case DRY:
            FLUSH
            if (s->read != s->write) LEAVE
            s->mode = DONEB;
        case DONEB:
            r = Z_STREAM_END;
            LEAVE
        case BADB:
            r = Z_DATA_ERROR;
            LEAVE
        default:
            r = Z_STREAM_ERROR;
            LEAVE
    }
}

int inflate_blocks_free(inflate_blocks_state* s, ZStream* z) {
    inflate_blocks_reset(s, z, nullptr);
    ZFREE(z, s->window);
    ZFREE(z, s->hufts);
    ZFREE(z, s);
    return Z_OK;
}
