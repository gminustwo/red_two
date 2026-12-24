#include "Engine/MeshDraw.hpp"

// The original is paired-single assembly.

// The chip's memory from `address` on; the numbers follow.
static inline void SendTo(u16 address, u16 count) {
    gGxFifo.mU8 = 0x10;
    gGxFifo.mU16 = count - 1;
    gGxFifo.mU16 = address;
}

// The original stores two at a time; the chip takes the numbers anywhere in these 32 bytes.
static inline void SendPair(f32 a, f32 b) {
    volatile f32* const fifo = &gGxFifo.mF32;
    fifo[0] = a;
    fifo[1] = b;
}

static inline void SendPlace(const Mtx34* m) {
    SendTo(0, 12);
    for (int i = 0; i < 3; i++) {
        SendPair(m->m[i][0], m->m[i][1]);
        SendPair(m->m[i][2], m->m[i][3]);
    }
}

// The same without the translation, for coordinates made from the normals
static inline void SendTexture(const Mtx34* m) {
    SendTo(0x78, 12);
    for (int i = 0; i < 3; i++) {
        SendPair(m->m[i][0], m->m[i][1]);
        gGxFifo.mF32 = m->m[i][2];
        gGxFifo.mF32 = 0.0f;
    }
}

void MatrixQueueAdd(u32 size) {
    ModelScratch* const scratch = MODEL_SCRATCH;
    s32 left = scratch->mLeft - 1;
    u8* out = scratch->mNext;
    if (left < 0) {
        left = scratch->mPerBuffer;
        const u32 full = reinterpret_cast<u32>(scratch->mBuffers[scratch->mSecond ? 1 : 0]);
        const u32 length = reinterpret_cast<u32>(out) - full;
        const u32 blocks = length >> 5;
        out = scratch->mBuffers[scratch->mSecond ? 0 : 1];
        LockedCacheSend(scratch->mTo | (blocks >> 2 & 0x1F), full | 2 | (blocks & 3) << 2);
        scratch->mTo += length;
        scratch->mSecond ^= 1;
    }
    scratch->mNext = out + size;
    scratch->mLeft = left;

    const Mtx34* const m = &scratch->mMatrix;
    const f32 scale = ScaleOf(m);
    BoneMatrices* const bone = reinterpret_cast<BoneMatrices*>(out);
    for (int i = 0; i < 3; i++) {
        for (int k = 0; k < 4; k++) bone->mPlace.m[i][k] = m->m[i][k];
        for (int k = 0; k < 3; k++) {
            bone->mTexture.m[i][k] = m->m[i][k];
            bone->mNormals[i][k] = m->m[i][k] * scale;
        }
        bone->mTexture.m[i][3] = 0.0f;
    }
}

void MatrixSendScaledNormals(const f32 (*m)[3], u32 matrix, f32 scale) {
    // The original first drops the lines from the cache: main memory has the new matrix, see MatrixQueueAdd
    MatrixSendNormals(m, matrix, scale);
}

void MatrixSendNormals(const f32 (*m)[3], u32 matrix, f32 scale) {
    SendTo(0x400 + matrix * 3, 9);
    const f32* const v = m[0];
    for (int i = 0; i < 8; i += 2) SendPair(v[i] * scale, v[i + 1] * scale);
    gGxFifo.mF32 = v[8] * scale;
}

void MatrixSendModel(const Mtx34* m, f32 (*normals)[3]) {
    SendPlace(m);
    SendTexture(m);
    const f32 scale = ScaleOf(m);
    SendTo(0x400, 9);
    for (int i = 0; i < 3; i++) {
        for (int k = 0; k < 3; k++) normals[i][k] = m->m[i][k] * scale;
        SendPair(normals[i][0], normals[i][1]);
        gGxFifo.mF32 = normals[i][2];
    }
}

void MatrixSendModelScaled(const Mtx34* m, f32 scale) {
    SendPlace(m);
    SendTexture(m);
    f32 size = ScaleOf(m);
    if (scale != 0.0f) size *= scale;
    SendTo(0x400, 9);
    for (int i = 0; i < 3; i++) {
        SendPair(m->m[i][0] * size, m->m[i][1] * size);
        gGxFifo.mF32 = m->m[i][2] * size;
    }
}
