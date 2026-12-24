#include "System/Sha1.hpp"

#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/ZlibInflate.hpp"

// After "SHA-1 in C" by Steve Reid, 100% public domain.

union Sha1Block {
    u8 c[64];
    u32 l[16];
};

#define ROL(value, bits) (((value) << (bits)) | ((value) >> (32 - (bits))))
#define BLK0(i) block->l[i]
#define BLK(i) \
    (block->l[i & 15] = ROL(block->l[(i + 13) & 15] ^ block->l[(i + 8) & 15] ^ block->l[(i + 2) & 15] ^ block->l[i & 15], 1))

#define R0(v, w, x, y, z, i) z += ((w & (x ^ y)) ^ y) + BLK0(i) + 0x5A827999 + ROL(v, 5); w = ROL(w, 30);
#define R1(v, w, x, y, z, i) z += ((w & (x ^ y)) ^ y) + BLK(i) + 0x5A827999 + ROL(v, 5); w = ROL(w, 30);
#define R2(v, w, x, y, z, i) z += (w ^ x ^ y) + BLK(i) + 0x6ED9EBA1 + ROL(v, 5); w = ROL(w, 30);
#define R3(v, w, x, y, z, i) z += (((w | x) & y) | (w & x)) + BLK(i) + 0x8F1BBCDC + ROL(v, 5); w = ROL(w, 30);
#define R4(v, w, x, y, z, i) z += (w ^ x ^ y) + BLK(i) + 0xCA62C1D6 + ROL(v, 5); w = ROL(w, 30);

void Sha1Transform(u32* state, const u8* buffer) {
    u32 a, b, c, d, e;
    static u8 workspace[64];
    Sha1Block* block = reinterpret_cast<Sha1Block*>(workspace);
    fn_8000538C(block, buffer, 64);
    a = state[0];
    b = state[1];
    c = state[2];
    d = state[3];
    e = state[4];
    R0(a, b, c, d, e, 0) R0(e, a, b, c, d, 1) R0(d, e, a, b, c, 2) R0(c, d, e, a, b, 3)
    R0(b, c, d, e, a, 4) R0(a, b, c, d, e, 5) R0(e, a, b, c, d, 6) R0(d, e, a, b, c, 7)
    R0(c, d, e, a, b, 8) R0(b, c, d, e, a, 9) R0(a, b, c, d, e, 10) R0(e, a, b, c, d, 11)
    R0(d, e, a, b, c, 12) R0(c, d, e, a, b, 13) R0(b, c, d, e, a, 14) R0(a, b, c, d, e, 15)
    R1(e, a, b, c, d, 16) R1(d, e, a, b, c, 17) R1(c, d, e, a, b, 18) R1(b, c, d, e, a, 19)
    R2(a, b, c, d, e, 20) R2(e, a, b, c, d, 21) R2(d, e, a, b, c, 22) R2(c, d, e, a, b, 23)
    R2(b, c, d, e, a, 24) R2(a, b, c, d, e, 25) R2(e, a, b, c, d, 26) R2(d, e, a, b, c, 27)
    R2(c, d, e, a, b, 28) R2(b, c, d, e, a, 29) R2(a, b, c, d, e, 30) R2(e, a, b, c, d, 31)
    R2(d, e, a, b, c, 32) R2(c, d, e, a, b, 33) R2(b, c, d, e, a, 34) R2(a, b, c, d, e, 35)
    R2(e, a, b, c, d, 36) R2(d, e, a, b, c, 37) R2(c, d, e, a, b, 38) R2(b, c, d, e, a, 39)
    R3(a, b, c, d, e, 40) R3(e, a, b, c, d, 41) R3(d, e, a, b, c, 42) R3(c, d, e, a, b, 43)
    R3(b, c, d, e, a, 44) R3(a, b, c, d, e, 45) R3(e, a, b, c, d, 46) R3(d, e, a, b, c, 47)
    R3(c, d, e, a, b, 48) R3(b, c, d, e, a, 49) R3(a, b, c, d, e, 50) R3(e, a, b, c, d, 51)
    R3(d, e, a, b, c, 52) R3(c, d, e, a, b, 53) R3(b, c, d, e, a, 54) R3(a, b, c, d, e, 55)
    R3(e, a, b, c, d, 56) R3(d, e, a, b, c, 57) R3(c, d, e, a, b, 58) R3(b, c, d, e, a, 59)
    R4(a, b, c, d, e, 60) R4(e, a, b, c, d, 61) R4(d, e, a, b, c, 62) R4(c, d, e, a, b, 63)
    R4(b, c, d, e, a, 64) R4(a, b, c, d, e, 65) R4(e, a, b, c, d, 66) R4(d, e, a, b, c, 67)
    R4(c, d, e, a, b, 68) R4(b, c, d, e, a, 69) R4(a, b, c, d, e, 70) R4(e, a, b, c, d, 71)
    R4(d, e, a, b, c, 72) R4(c, d, e, a, b, 73) R4(b, c, d, e, a, 74) R4(a, b, c, d, e, 75)
    R4(e, a, b, c, d, 76) R4(d, e, a, b, c, 77) R4(c, d, e, a, b, 78) R4(b, c, d, e, a, 79)
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
}

static inline void Sha1Init(Sha1Context* context) {
    context->mState[0] = 0x67452301;
    context->mState[1] = 0xEFCDAB89;
    context->mState[2] = 0x98BADCFE;
    context->mState[3] = 0x10325476;
    context->mState[4] = 0xC3D2E1F0;
    context->mCount[0] = context->mCount[1] = 0;
}

void Sha1Update(Sha1Context* context, const u8* data, u32 size) {
    u32 i, j;
    j = context->mCount[0];
    if ((context->mCount[0] += size << 3) < j) context->mCount[1] += (size >> 29) + 1;
    j = (j >> 3) & 63;
    if ((j + size) > 63) {
        fn_8000538C(&context->mBuffer[j], data, (i = 64 - j));
        Sha1Transform(context->mState, context->mBuffer);
        for (; i + 63 < size; i += 64) Sha1Transform(context->mState, &data[i]);
        j = 0;
    } else {
        i = 0;
    }
    fn_8000538C(&context->mBuffer[j], &data[i], size - i);
}

void Sha1Final(u8* digest, Sha1Context* context) {
    u32 i;
    u8 count[8];
    for (i = 0; i < 8; i++) count[i] = u8((context->mCount[(i >= 4 ? 0 : 1)] >> ((3 - (i & 3)) * 8)) & 255);
    Sha1Update(context, reinterpret_cast<const u8*>("\200"), 1);
    while ((context->mCount[0] & 504) != 448) Sha1Update(context, reinterpret_cast<const u8*>("\0"), 1);
    Sha1Update(context, count, 8);
    if (digest) {
        for (i = 0; i < 20; i++) digest[i] = u8((context->mState[i >> 2] >> ((3 - (i & 3)) * 8)) & 255);
    }
}

const u8* PasscodeHash(const char* code, s32 length) {
    enum { kSize = 1024, kTimes = 1000 };
    static u8 digest[kSha1Size];
    u8* const text = static_cast<u8*>(HeapAlloc(kSize, 0));
    MemClear(text, kSize);
    MemCopy(text, code, length);
    s32 at = length;
    for (s32 n = 0; n < kTimes; n++) {
        Sha1Context context;
        Sha1Init(&context);
        Sha1Update(&context, text, kSize);
        Sha1Final(digest, &context);
        // The result goes behind the code and what is there already
        for (int i = 0; i < kSha1Size; i++, at = (at + 1) % kSize) text[at] = digest[i];
    }
    HeapFree(text);
    return digest;
}
