#pragma once

#include "Sdk/Mem.hpp"
#include "System/Zlib.hpp"

// What the files of zlib's inflate share among themselves: infblock.h, infcodes.h, inffast.h, inftrees.h, infutil.h and
// zutil.h of zlib 1.1.3. The game's code is the library's own; here it is written down once more in the library's names, so
// this and the sources with it are an altered version.
//
//   Copyright (C) 1995-1998 Jean-loup Gailly and Mark Adler
//
//   This software is provided 'as-is', without any express or implied warranty. In no event will the authors be held
//   liable for any damages arising from the use of this software.
//
//   Permission is granted to anyone to use this software for any purpose, including commercial applications, and to
//   alter it and redistribute it freely, subject to the following restrictions:
//
//   1. The origin of this software must not be misrepresented; you must not claim that you wrote the original
//      software. If you use this software in a product, an acknowledgment in the product documentation would be
//      appreciated but is not required.
//   2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original
//      software.
//   3. This notice may not be removed or altered from any source distribution.

#define ZLIB_VERSION "1.1.3"

#define Z_FINISH 4                  // for inflate: all of the input is there

#define Z_OK 0
#define Z_STREAM_END 1
#define Z_NEED_DICT 2
#define Z_STREAM_ERROR (-2)
#define Z_DATA_ERROR (-3)
#define Z_MEM_ERROR (-4)
#define Z_BUF_ERROR (-5)
#define Z_VERSION_ERROR (-6)

typedef u32 (*check_func)(u32 check, const void* buf, u32 len);

// An entry of a Huffman table.
struct inflate_huft {
    u8 exop;                      // how many extra bits, or a kind of operation
    u8 bits;                      // the length of this code
    u8 pad[2];
    u32 base;                      // +0x04: a literal, the base of a length or a distance, or the way to the next table
};
CHECK_SIZEOF(inflate_huft, 8);

enum { MANY = 1440 };               // the most entries that all tables together can take

struct inflate_codes_state;

enum inflate_block_mode {
    TYPE,                           // the block's three first bits
    LENS,                           // the length of a stored one
    STORED,
    TABLE,                          // the sizes of the tables
    BTREE,                          // the lengths of the codes for the lengths
    DTREE,                          // the lengths of the codes
    CODES,
    DRY,                            // the window's last bytes go out
    DONEB,
    BADB
};

struct inflate_blocks_state {
    inflate_block_mode mode;
    union {
        u32 left;                  // STORED: bytes to copy
        struct {
            u32 table;             // the sizes, 14 bits
            u32 index;             // +0x08
            u32* blens;            // +0x0C
            u32 bb;                // +0x10
            inflate_huft* tb;       // +0x14
        } trees;                    // BTREE, DTREE
        struct {
            inflate_codes_state* codes;
        } decode;                   // CODES
    } sub;                          // +0x04
    u32 last;                      // +0x18: this is the last block

    u32 bitk;                      // +0x1C: bits in bitb
    u32 bitb;                     // +0x20
    inflate_huft* hufts;            // +0x24: room for MANY
    u8* window;                   // +0x28: a ring of the last bytes
    u8* end;                      // +0x2C
    u8* read;                     // +0x30
    u8* write;                    // +0x34
    check_func checkfn;             // +0x38: may be null
    u32 check;                    // +0x3C
};
CHECK_SIZEOF(inflate_blocks_state, 0x40);

void inflate_blocks_reset(inflate_blocks_state* s, ZStream* z, u32* c);
inflate_blocks_state* inflate_blocks_new(ZStream* z, check_func c, u32 w);
int inflate_blocks(inflate_blocks_state* s, ZStream* z, int r);
int inflate_blocks_free(inflate_blocks_state* s, ZStream* z);

inflate_codes_state* inflate_codes_new(u32 bl, u32 bd, inflate_huft* tl, inflate_huft* td, ZStream* z);
int inflate_codes(inflate_blocks_state* s, ZStream* z, int r);
void inflate_codes_free(inflate_codes_state* c, ZStream* z);

int inflate_fast(u32 bl, u32 bd, inflate_huft* tl, inflate_huft* td, inflate_blocks_state* s, ZStream* z);

int inflate_trees_bits(u32* c, u32* bb, inflate_huft** tb, inflate_huft* hp, ZStream* z);
int inflate_trees_dynamic(u32 nl, u32 nd, u32* c, u32* bl, u32* bd, inflate_huft** tl, inflate_huft** td,
                          inflate_huft* hp, ZStream* z);
int inflate_trees_fixed(u32* bl, u32* bd, inflate_huft** tl, inflate_huft** td, ZStream* z);

extern u32 inflate_mask[17];       // n ones
int inflate_flush(inflate_blocks_state* s, ZStream* z, int r);     // hands out what it can of the window

void* zcalloc(void* opaque, u32 items, u32 size);
void zcfree(void* opaque, void* ptr);

#define ZALLOC(z, items, size) (*((z)->mAlloc))((z)->mUser, (items), (size))
#define ZFREE(z, addr) (*((z)->mFree))((z)->mUser, (void*)(addr))

// The decoders work on copies of the state in local variables, all with the same names: p and n are the input and what is
// left of it, b and k the bits and their number, q and m the place in the window and the room there, r the result.
#define UPDBITS { s->bitb = b; s->bitk = k; }
#define UPDIN { z->mInLeft = n; z->mInTotal += p - z->mIn; z->mIn = p; }
#define UPDOUT { s->write = q; }
#define UPDATE { UPDBITS UPDIN UPDOUT }
#define LEAVE { UPDATE return inflate_flush(s, z, r); }
#define LOADIN { p = z->mIn; n = z->mInLeft; b = s->bitb; k = s->bitk; }
#define NEEDBYTE { if (n) r = Z_OK; else LEAVE }
#define NEXTBYTE (n--, *p++)
#define NEEDBITS(j) { while (k < (j)) { NEEDBYTE; b |= ((u32)NEXTBYTE) << k; k += 8; } }
#define DUMPBITS(j) { b >>= (j); k -= (j); }
#define WAVAIL (u32)(q < s->read ? s->read - q - 1 : s->end - q)
#define LOADOUT { q = s->write; m = (u32)WAVAIL; }
#define WRAP { if (q == s->end && s->read != s->window) { q = s->window; m = (u32)WAVAIL; } }
#define FLUSH { UPDOUT r = inflate_flush(s, z, r); LOADOUT }
#define NEEDOUT { if (m == 0) { WRAP if (m == 0) { FLUSH WRAP if (m == 0) LEAVE } } r = Z_OK; }
#define OUTBYTE(a) { *q++ = (u8)(a); m--; }
#define LOAD { LOADIN LOADOUT }
