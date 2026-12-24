#include "System/ZlibInflate.hpp"

// inftrees.c of zlib 1.1.3, altered. The license is in ZlibInflate.hpp.

const char inflate_copyright[] = " inflate 1.1.3 Copyright 1995-1998 Mark Adler ";

// The base lengths and extra bits of the codes 257 to 285, and the same for the distance codes.
const u32 cplens[31] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27, 31,
                         35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258, 0,  0};
const u32 cplext[31] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,   2,
                         3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0, 112, 112};     // 112: no such code
const u32 cpdist[30] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
                         193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
const u32 cpdext[30] = {0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
                         6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

enum { BMAX = 15 };                 // the longest code

// The tables for n codes of the lengths b: s of them stand for themselves, the others take a base from d and extra bits
// from e. *m is the size of the first table in bits; hp is the room for all, *hn of it used. v is for work.
int huft_build(u32* b, u32 n, u32 s, const u32* d, const u32* e, inflate_huft** t, u32* m,
               inflate_huft* hp, u32* hn, u32* v) {
    u32 a;                         // codes of the length k
    u32 c[BMAX + 1];               // codes of each length
    u32 f;                         // i repeats every so many entries
    int g;                          // the longest code
    int h;                          // the level of the table
    u32 i;                         // the current code
    u32 j;
    int k;                          // bits in the current code
    int l;                          // bits of a table
    u32 mask;
    u32* p;
    inflate_huft* q;                // the current table
    inflate_huft r;
    inflate_huft* u[BMAX];          // the tables of all levels
    int w;                          // bits before this table
    u32 x[BMAX + 1];               // where the codes of each length start; then the code by levels
    u32* xp;
    int y;                          // codes left over
    u32 z;                         // entries in the current table

    p = c;
#define C0 *p++ = 0;
#define C2 C0 C0 C0 C0
#define C4 C2 C2 C2 C2
    C4
    p = b;
    i = n;
    do {
        c[*p++]++;
    } while (--i);
    if (c[0] == n) {
        *t = nullptr;
        *m = 0;
        return Z_OK;
    }

    l = *m;
    for (j = 1; j <= BMAX; j++)
        if (c[j]) break;
    k = j;
    if ((u32)l < j) l = j;
    for (i = BMAX; i; i--)
        if (c[i]) break;
    g = i;
    if ((u32)l > i) l = i;
    *m = l;

    for (y = 1 << j; j < i; j++, y <<= 1)
        if ((y -= c[j]) < 0) return Z_DATA_ERROR;
    if ((y -= c[i]) < 0) return Z_DATA_ERROR;
    c[i] += y;

    x[1] = j = 0;
    p = c + 1;
    xp = x + 2;
    while (--i) {
        *xp++ = (j += *p++);
    }

    // The codes in the order of their lengths
    p = b;
    i = 0;
    do {
        if ((j = *p++) != 0) v[x[j]++] = i;
    } while (++i < n);
    n = x[g];

    x[0] = i = 0;
    p = v;
    h = -1;
    w = -l;
    u[0] = nullptr;
    q = nullptr;
    z = 0;

    for (; k <= g; k++) {
        a = c[k];
        while (a--) {
            while (k > w + l) {
                // A table for the next level
                h++;
                w += l;

                z = g - w;
                z = z > (u32)l ? l : z;
                if ((f = 1 << (j = k - w)) > a + 1) {
                    f -= a + 1;
                    xp = c + k;
                    if (j < z)
                        while (++j < z) {
                            if ((f <<= 1) <= *++xp) break;
                            f -= *xp;
                        }
                }
                z = 1 << j;

                if (*hn + z > MANY) return Z_MEM_ERROR;
                u[h] = q = hp + *hn;
                *hn += z;

                if (h) {
                    x[h] = i;
                    r.bits = (u8)l;
                    r.exop = (u8)j;
                    j = i >> (w - l);
                    r.base = (u32)(q - u[h - 1] - j);
                    u[h - 1][j] = r;
                } else
                    *t = q;
            }

            r.bits = (u8)(k - w);
            if (p >= v + n)
                r.exop = 128 + 64;
            else if (*p < s) {
                r.exop = (u8)(*p < 256 ? 0 : 32 + 64);
                r.base = *p++;
            } else {
                r.exop = (u8)(e[*p - s] + 16 + 64);
                r.base = d[*p++ - s];
            }

            f = 1 << (k - w);
            for (j = i >> w; j < z; j += f) q[j] = r;

            // The next code, with its bits the other way round
            for (j = 1 << (k - 1); i & j; j >>= 1) i ^= j;
            i ^= j;

            mask = (1 << w) - 1;
            while ((i & mask) != x[h]) {
                h--;
                w -= l;
                mask = (1 << w) - 1;
            }
        }
    }

    return y != 0 && g != 1 ? Z_BUF_ERROR : Z_OK;
}

int inflate_trees_bits(u32* c, u32* bb, inflate_huft** tb, inflate_huft* hp, ZStream* z) {
    int r;
    u32 hn = 0;
    u32* v;

    if ((v = (u32*)ZALLOC(z, 19, sizeof(u32))) == nullptr) return Z_MEM_ERROR;
    r = huft_build(c, 19, 19, nullptr, nullptr, tb, bb, hp, &hn, v);
    if (r == Z_DATA_ERROR)
        z->mMessage = "oversubscribed dynamic bit lengths tree";
    else if (r == Z_BUF_ERROR || *bb == 0) {
        z->mMessage = "incomplete dynamic bit lengths tree";
        r = Z_DATA_ERROR;
    }
    ZFREE(z, v);
    return r;
}

int inflate_trees_dynamic(u32 nl, u32 nd, u32* c, u32* bl, u32* bd, inflate_huft** tl, inflate_huft** td,
                          inflate_huft* hp, ZStream* z) {
    int r;
    u32 hn = 0;
    u32* v;

    if ((v = (u32*)ZALLOC(z, 288, sizeof(u32))) == nullptr) return Z_MEM_ERROR;

    r = huft_build(c, nl, 257, cplens, cplext, tl, bl, hp, &hn, v);
    if (r != Z_OK || *bl == 0) {
        if (r == Z_DATA_ERROR)
            z->mMessage = "oversubscribed literal/length tree";
        else if (r != Z_MEM_ERROR) {
            z->mMessage = "incomplete literal/length tree";
            r = Z_DATA_ERROR;
        }
        ZFREE(z, v);
        return r;
    }

    r = huft_build(c + nl, nd, 0, cpdist, cpdext, td, bd, hp, &hn, v);
    if (r != Z_OK || (*bd == 0 && nl > 257)) {
        if (r == Z_DATA_ERROR)
            z->mMessage = "oversubscribed distance tree";
        else if (r == Z_BUF_ERROR) {
            z->mMessage = "incomplete distance tree";
            r = Z_DATA_ERROR;
        } else if (r != Z_MEM_ERROR) {
            z->mMessage = "empty distance tree with lengths";
            r = Z_DATA_ERROR;
        }
        ZFREE(z, v);
        return r;
    }

    ZFREE(z, v);
    return Z_OK;
}

// The tables for the fixed codes, made beforehand (inffixed.h of zlib; not written out here).
extern u32 fixed_bl;
extern u32 fixed_bd;
extern inflate_huft fixed_tl[512];
extern inflate_huft fixed_td[32];

int inflate_trees_fixed(u32* bl, u32* bd, inflate_huft** tl, inflate_huft** td, ZStream* z) {
    *bl = fixed_bl;
    *bd = fixed_bd;
    *tl = fixed_tl;
    *td = fixed_td;
    return Z_OK;
}
