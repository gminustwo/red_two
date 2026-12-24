#include "System/ZlibInflate.hpp"

// inffast.c of zlib 1.1.3, altered. The license is in ZlibInflate.hpp.

#define GRABBITS(j) { while (k < (j)) { b |= ((u32)NEXTBYTE) << k; k += 8; } }
#define UNGRAB { c = z->mInLeft - n; c = (k >> 3) < c ? k >> 3 : c; n += c; p -= c; k -= c << 3; }

// The decoder for as long as there are 258 bytes of room and 10 of input: it needs no checks in between.
int inflate_fast(u32 bl, u32 bd, inflate_huft* tl, inflate_huft* td, inflate_blocks_state* s, ZStream* z) {
    inflate_huft* t;
    u32 e;
    u32 b;
    u32 k;
    const u8* p;
    u32 n;
    u8* q;
    u32 m;
    u32 ml;
    u32 md;
    u32 c;
    u32 d;
    u8* r;

    LOAD

    ml = inflate_mask[bl];
    md = inflate_mask[bd];

    do {
        GRABBITS(20)
        if ((e = (t = tl + ((u32)b & ml))->exop) == 0) {
            DUMPBITS(t->bits)
            *q++ = (u8)t->base;
            m--;
            continue;
        }
        do {
            DUMPBITS(t->bits)
            if (e & 16) {
                // A length
                e &= 15;
                c = t->base + ((u32)b & inflate_mask[e]);
                DUMPBITS(e)

                // and its distance
                GRABBITS(15);
                e = (t = td + ((u32)b & md))->exop;
                do {
                    DUMPBITS(t->bits)
                    if (e & 16) {
                        e &= 15;
                        GRABBITS(e)
                        d = t->base + ((u32)b & inflate_mask[e]);
                        DUMPBITS(e)

                        m -= c;
                        if ((u32)(q - s->window) >= d) {
                            r = q - d;
                            *q++ = *r++; c--;
                            *q++ = *r++; c--;
                        } else {
                            e = d - (u32)(q - s->window);
                            r = s->end - e;
                            if (c > e) {
                                c -= e;
                                do {
                                    *q++ = *r++;
                                } while (--e);
                                r = s->window;
                            }
                        }
                        do {
                            *q++ = *r++;
                        } while (--c);
                        break;
                    } else if ((e & 64) == 0) {
                        t += t->base;
                        e = (t += ((u32)b & inflate_mask[e]))->exop;
                    } else {
                        z->mMessage = "invalid distance code";
                        UNGRAB
                        UPDATE
                        return Z_DATA_ERROR;
                    }
                } while (1);
                break;
            }
            if ((e & 64) == 0) {
                t += t->base;
                if ((e = (t += ((u32)b & inflate_mask[e]))->exop) == 0) {
                    DUMPBITS(t->bits)
                    *q++ = (u8)t->base;
                    m--;
                    break;
                }
            } else if (e & 32) {
                UNGRAB
                UPDATE
                return Z_STREAM_END;
            } else {
                z->mMessage = "invalid literal/length code";
                UNGRAB
                UPDATE
                return Z_DATA_ERROR;
            }
        } while (1);
    } while (m >= 258 && n >= 10);

    UNGRAB
    UPDATE
    return Z_OK;
}
