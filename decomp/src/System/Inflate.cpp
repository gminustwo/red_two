#include "System/ZlibInflate.hpp"

// inflate.c of zlib 1.1.3, altered. The license is in ZlibInflate.hpp.

enum inflate_mode {
    METHOD,                         // the header's two bytes
    FLAG,
    DICT4,                          // the dictionary's checksum, byte by byte
    DICT3,
    DICT2,
    DICT1,
    DICT0,                          // waits for the dictionary
    BLOCKS,
    CHECK4,                         // the checksum at the end
    CHECK3,
    CHECK2,
    CHECK1,
    DONE,
    BAD
};

struct inflate_state {
    inflate_mode mode;
    union {
        u32 method;
        struct {
            u32 was;              // worked out
            u32 need;             // +0x08: read
        } check;
        u32 marker;                // BAD: for inflateSync
    } sub;                          // +0x04
    int nowrap;                     // +0x0C: no header and no checksum
    u32 wbits;                     // +0x10
    inflate_blocks_state* blocks;   // +0x14
};
CHECK_SIZEOF(inflate_state, 0x18);

#define State(z) static_cast<inflate_state*>((z)->mState)

#define Z_DEFLATED 8
#define PRESET_DICT 0x20
#define MAX_WBITS 15

// Only expanded: the game doesn't have it by itself.
static inline int inflateReset(ZStream* z) {
    if (z == nullptr || State(z) == nullptr) return Z_STREAM_ERROR;
    z->mInTotal = z->mOutTotal = 0;
    z->mMessage = nullptr;
    State(z)->mode = State(z)->nowrap ? BLOCKS : METHOD;
    inflate_blocks_reset(State(z)->blocks, z, nullptr);
    return Z_OK;
}

s32 inflateEnd(ZStream* z) {
    if (z == nullptr || State(z) == nullptr || z->mFree == nullptr) return Z_STREAM_ERROR;
    if (State(z)->blocks != nullptr) inflate_blocks_free(State(z)->blocks, z);
    ZFREE(z, State(z));
    z->mState = nullptr;
    return Z_OK;
}

int inflateInit2_(ZStream* z, int w, const char* version, int stream_size) {
    if (version == nullptr || version[0] != ZLIB_VERSION[0] || stream_size != sizeof(ZStream)) return Z_VERSION_ERROR;

    if (z == nullptr) return Z_STREAM_ERROR;
    z->mMessage = nullptr;
    if (z->mAlloc == nullptr) {
        z->mAlloc = zcalloc;
        z->mUser = nullptr;
    }
    if (z->mFree == nullptr) z->mFree = zcfree;
    if ((z->mState = ZALLOC(z, 1, sizeof(inflate_state))) == nullptr) return Z_MEM_ERROR;
    State(z)->blocks = nullptr;

    // A negative size asks for no header.
    State(z)->nowrap = 0;
    if (w < 0) {
        w = -w;
        State(z)->nowrap = 1;
    }

    if (w < 8 || w > 15) {
        inflateEnd(z);
        return Z_STREAM_ERROR;
    }
    State(z)->wbits = (u32)w;

    if ((State(z)->blocks = inflate_blocks_new(z, State(z)->nowrap ? nullptr : adler32, (u32)1 << w)) == nullptr) {
        inflateEnd(z);
        return Z_MEM_ERROR;
    }

    inflateReset(z);
    return Z_OK;
}

s32 inflateInit_(ZStream* z, const char* version, s32 stream_size) {
    return inflateInit2_(z, MAX_WBITS, version, stream_size);
}

#undef NEEDBYTE
#undef NEXTBYTE
#define NEEDBYTE { if (z->mInLeft == 0) return r; r = f; }
#define NEXTBYTE (z->mInLeft--, z->mInTotal++, *z->mIn++)

s32 inflate(ZStream* z, s32 f) {
    int r;
    u32 b;

    if (z == nullptr || State(z) == nullptr || z->mIn == nullptr) return Z_STREAM_ERROR;
    f = f == Z_FINISH ? Z_BUF_ERROR : Z_OK;
    r = Z_BUF_ERROR;
    while (1) switch (State(z)->mode) {
        case METHOD:
            NEEDBYTE
            if (((State(z)->sub.method = NEXTBYTE) & 0xf) != Z_DEFLATED) {
                State(z)->mode = BAD;
                z->mMessage = "unknown compression method";
                State(z)->sub.marker = 5;
                break;
            }
            if ((State(z)->sub.method >> 4) + 8 > State(z)->wbits) {
                State(z)->mode = BAD;
                z->mMessage = "invalid window size";
                State(z)->sub.marker = 5;
                break;
            }
            State(z)->mode = FLAG;
        case FLAG:
            NEEDBYTE
            b = NEXTBYTE;
            if (((State(z)->sub.method << 8) + b) % 31) {
                State(z)->mode = BAD;
                z->mMessage = "incorrect header check";
                State(z)->sub.marker = 5;
                break;
            }
            if (!(b & PRESET_DICT)) {
                State(z)->mode = BLOCKS;
                break;
            }
            State(z)->mode = DICT4;
        case DICT4:
            NEEDBYTE
            State(z)->sub.check.need = (u32)NEXTBYTE << 24;
            State(z)->mode = DICT3;
        case DICT3:
            NEEDBYTE
            State(z)->sub.check.need += (u32)NEXTBYTE << 16;
            State(z)->mode = DICT2;
        case DICT2:
            NEEDBYTE
            State(z)->sub.check.need += (u32)NEXTBYTE << 8;
            State(z)->mode = DICT1;
        case DICT1:
            NEEDBYTE
            State(z)->sub.check.need += (u32)NEXTBYTE;
            z->mCheck = State(z)->sub.check.need;
            State(z)->mode = DICT0;
            return Z_NEED_DICT;
        case DICT0:
            State(z)->mode = BAD;
            z->mMessage = "need dictionary";
            State(z)->sub.marker = 0;
            return Z_STREAM_ERROR;
        case BLOCKS:
            r = inflate_blocks(State(z)->blocks, z, r);
            if (r == Z_DATA_ERROR) {
                State(z)->mode = BAD;
                State(z)->sub.marker = 0;
                break;
            }
            if (r == Z_OK) r = f;
            if (r != Z_STREAM_END) return r;
            r = f;
            inflate_blocks_reset(State(z)->blocks, z, &State(z)->sub.check.was);
            if (State(z)->nowrap) {
                State(z)->mode = DONE;
                break;
            }
            State(z)->mode = CHECK4;
        case CHECK4:
            NEEDBYTE
            State(z)->sub.check.need = (u32)NEXTBYTE << 24;
            State(z)->mode = CHECK3;
        case CHECK3:
            NEEDBYTE
            State(z)->sub.check.need += (u32)NEXTBYTE << 16;
            State(z)->mode = CHECK2;
        case CHECK2:
            NEEDBYTE
            State(z)->sub.check.need += (u32)NEXTBYTE << 8;
            State(z)->mode = CHECK1;
        case CHECK1:
            NEEDBYTE
            State(z)->sub.check.need += (u32)NEXTBYTE;

            if (State(z)->sub.check.was != State(z)->sub.check.need) {
                State(z)->mode = BAD;
                z->mMessage = "incorrect data check";
                State(z)->sub.marker = 5;
                break;
            }
            State(z)->mode = DONE;
        case DONE:
            return Z_STREAM_END;
        case BAD:
            return Z_DATA_ERROR;
        default:
            return Z_STREAM_ERROR;
    }
}
