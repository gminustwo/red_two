#include "System/ZlibInflate.hpp"

// infcodes.c of zlib 1.1.3, altered. The license is in ZlibInflate.hpp.

enum inflate_codes_mode {
    START,
    LEN,                            // a literal or a length
    LENEXT,                         // a length's extra bits
    DIST,
    DISTEXT,
    COPY,
    LIT,                            // a literal waits for room
    WASH,                           // the last block's end: the window goes out
    END,
    BADCODE
};

struct inflate_codes_state {
    inflate_codes_mode mode;
    u32 len;                       // +0x04
    union {
        struct {
            inflate_huft* tree;
            u32 need;              // +0x0C: bits
        } code;                     // LEN, DIST
        u32 lit;
        struct {
            u32 get;               // extra bits
            u32 dist;              // +0x0C
        } copy;                     // LENEXT, DISTEXT, COPY
    } sub;                          // +0x08
    u8 lbits;                     // +0x10
    u8 dbits;
    inflate_huft* ltree;            // +0x14
    inflate_huft* dtree;            // +0x18
};
CHECK_SIZEOF(inflate_codes_state, 0x1C);

inflate_codes_state* inflate_codes_new(u32 bl, u32 bd, inflate_huft* tl, inflate_huft* td, ZStream* z) {
    inflate_codes_state* c;

    if ((c = (inflate_codes_state*)ZALLOC(z, 1, sizeof(inflate_codes_state))) != nullptr) {
        c->mode = START;
        c->lbits = (u8)bl;
        c->dbits = (u8)bd;
        c->ltree = tl;
        c->dtree = td;
    }
    return c;
}

int inflate_codes(inflate_blocks_state* s, ZStream* z, int r) {
    u32 j;
    inflate_huft* t;
    u32 e;
    u32 b;
    u32 k;
    const u8* p;
    u32 n;
    u8* q;
    u32 m;
    u8* f;
    inflate_codes_state* c = s->sub.decode.codes;

    LOAD

    while (1) switch (c->mode) {
        case START:
            if (m >= 258 && n >= 10) {
                UPDATE
                r = inflate_fast(c->lbits, c->dbits, c->ltree, c->dtree, s, z);
                LOAD
                if (r != Z_OK) {
                    c->mode = r == Z_STREAM_END ? WASH : BADCODE;
                    break;
                }
            }
            c->sub.code.need = c->lbits;
            c->sub.code.tree = c->ltree;
            c->mode = LEN;
        case LEN:
            j = c->sub.code.need;
            NEEDBITS(j)
            t = c->sub.code.tree + ((u32)b & inflate_mask[j]);
            DUMPBITS(t->bits)
            e = (u32)(t->exop);
            if (e == 0) {
                c->sub.lit = t->base;
                c->mode = LIT;
                break;
            }
            if (e & 16) {
                c->sub.copy.get = e & 15;
                c->len = t->base;
                c->mode = LENEXT;
                break;
            }
            if ((e & 64) == 0) {
                c->sub.code.need = e;
                c->sub.code.tree = t + t->base;
                break;
            }
            if (e & 32) {
                c->mode = WASH;
                break;
            }
            c->mode = BADCODE;
            z->mMessage = "invalid literal/length code";
            r = Z_DATA_ERROR;
            LEAVE
        case LENEXT:
            j = c->sub.copy.get;
            NEEDBITS(j)
            c->len += (u32)b & inflate_mask[j];
            DUMPBITS(j)
            c->sub.code.need = c->dbits;
            c->sub.code.tree = c->dtree;
            c->mode = DIST;
        case DIST:
            j = c->sub.code.need;
            NEEDBITS(j)
            t = c->sub.code.tree + ((u32)b & inflate_mask[j]);
            DUMPBITS(t->bits)
            e = (u32)(t->exop);
            if (e & 16) {
                c->sub.copy.get = e & 15;
                c->sub.copy.dist = t->base;
                c->mode = DISTEXT;
                break;
            }
            if ((e & 64) == 0) {
                c->sub.code.need = e;
                c->sub.code.tree = t + t->base;
                break;
            }
            c->mode = BADCODE;
            z->mMessage = "invalid distance code";
            r = Z_DATA_ERROR;
            LEAVE
        case DISTEXT:
            j = c->sub.copy.get;
            NEEDBITS(j)
            c->sub.copy.dist += (u32)b & inflate_mask[j];
            DUMPBITS(j)
            c->mode = COPY;
        case COPY:
            f = (u32)(q - s->window) < c->sub.copy.dist ? s->end - (c->sub.copy.dist - (q - s->window))
                                                         : q - c->sub.copy.dist;
            while (c->len) {
                NEEDOUT
                OUTBYTE(*f++)
                if (f == s->end) f = s->window;
                c->len--;
            }
            c->mode = START;
            break;
        case LIT:
            NEEDOUT
            OUTBYTE(c->sub.lit)
            c->mode = START;
            break;
        case WASH:
            if (k > 7) {
                // A whole byte too many was taken.
                k -= 8;
                n++;
                p--;
            }
            FLUSH
            if (s->read != s->write) LEAVE
            c->mode = END;
        case END:
            r = Z_STREAM_END;
            LEAVE
        case BADCODE:
            r = Z_DATA_ERROR;
            LEAVE
        default:
            r = Z_STREAM_ERROR;
            LEAVE
    }
}

void inflate_codes_free(inflate_codes_state* c, ZStream* z) { ZFREE(z, c); }
