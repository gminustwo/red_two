#include "Engine/ModelBody.hpp"

#include "Engine/Math.hpp"
#include "Engine/MeshDraw.hpp"

// The original is assembly, most of it paired-single.

// The Gekko still has orders to move blocks out of the locked cache.
void fn_7FD268F0() {
#ifdef __MWERKS__
    asm {
    wait:
        mfspr r3, 920
        andis. r3, r3, 0x0F00
        bne wait
    }
#else
    while (__builtin_ppc_mfspr(920) & 0x0F000000) {}
#endif
}

void MatrixQueueBegin(void* to, s32 perBuffer) {
#ifdef __MWERKS__
    asm {
    wait:
        mfspr r6, 920
        andis. r6, r6, 0x0F00
        bne wait
    }
#else
    while (__builtin_ppc_mfspr(920) & 0x0F000000) {}
#endif
    ModelScratch* const scratch = MODEL_SCRATCH;
    scratch->mTo = reinterpret_cast<u32>(to) & 0x0FFFFFFF;
    scratch->mNext = scratch->mBuffers[0];
    scratch->mLeft = perBuffer;
    scratch->mPerBuffer = perBuffer - 1;
    scratch->mSecond = 0;
}

void MatrixQueueEnd() {
    ModelScratch* const scratch = MODEL_SCRATCH;
    const u32 full = reinterpret_cast<u32>(scratch->mBuffers[scratch->mSecond ? 1 : 0]);
    const u32 length = reinterpret_cast<u32>(scratch->mNext) - full;
    if (length == 0) return;
    const u32 blocks = length >> 5;
    // The original waits only while there are 15 orders
    LockedCacheSend(scratch->mTo & ~0x1F | (blocks >> 2 & 0x1F), full | 2 | (blocks & 3) << 2);
}

static inline void Multiply(Mtx34* out, const Mtx34* a, const Mtx34* b) {
    for (int i = 0; i < 3; i++) {
        const f32* const row = a->m[i];
        for (int k = 0; k < 4; k++)
            out->m[i][k] = MulAdd(b->m[2][k], row[2], MulAdd(b->m[1][k], row[1], b->m[0][k] * row[0]));
        out->m[i][2] = MulAdd(0.0f, row[3], out->m[i][2]);     // as the original: no negative zeros here
        out->m[i][3] += row[3];
    }
}

// Room for one more. When the buffer is full it goes to main memory, and the other one is next.
static inline BoneMatrices* NextMatrices(ModelScratch* scratch, u32 size) {
    if (--scratch->mLeft < 0) {
        const u32 full = reinterpret_cast<u32>(scratch->mBuffers[scratch->mSecond ? 1 : 0]);
        const u32 length = reinterpret_cast<u32>(scratch->mNext) - full;
        const u32 blocks = length >> 5;
        LockedCacheSend(scratch->mTo | (blocks >> 2 & 0x1F), full | 2 | (blocks & 3) << 2);
        scratch->mTo += length;
        scratch->mSecond ^= 1;
        scratch->mNext = scratch->mBuffers[scratch->mSecond ? 1 : 0];
        scratch->mLeft = scratch->mPerBuffer;
    }
    BoneMatrices* const out = reinterpret_cast<BoneMatrices*>(scratch->mNext);
    scratch->mNext += size;
    return out;
}

void MatrixQueueSkin(const ModelSkinBone* bones, u32 count, const Mtx34* boneMatrices, const Mtx34* binds, u32 size) {
    ModelScratch* const scratch = MODEL_SCRATCH;
    do {
        BoneMatrices* const out = NextMatrices(scratch, size);
        const ModelWeight* weight = bones->mWeights;
        Mtx34 m;
        if (bones->mNumWeights == 0) {
            m = scratch->mMatrix;
        } else {
            Mtx34 mixed;
            Multiply(&mixed, &boneMatrices[weight->mBone - 1], &binds[weight->mBind]);
            if (bones->mNumWeights > 1) {
                for (int i = 0; i < 3; i++) {
                    for (int k = 0; k < 4; k++) mixed.m[i][k] *= weight->mWeight;
                }
                for (u32 n = bones->mNumWeights - 1; n != 0; n--) {
                    weight++;
                    Mtx34 part;
                    Multiply(&part, &boneMatrices[weight->mBone - 1], &binds[weight->mBind]);
                    for (int i = 0; i < 3; i++) {
                        for (int k = 0; k < 4; k++) mixed.m[i][k] = MulAdd(part.m[i][k], weight->mWeight, mixed.m[i][k]);
                    }
                }
            }
            Multiply(&m, &scratch->x30_, &mixed);
        }
        const f32 scale = ScaleOf(&m);
        for (int i = 0; i < 3; i++) {
            for (int k = 0; k < 4; k++) out->mPlace.m[i][k] = m.m[i][k];
            for (int k = 0; k < 3; k++) {
                out->mTexture.m[i][k] = m.m[i][k];
                out->mNormals[i][k] = m.m[i][k] * scale;
            }
            out->mTexture.m[i][3] = 0.0f;
        }
        bones++;
    } while (--count != 0);
}
