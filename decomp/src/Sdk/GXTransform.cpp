#include "Sdk/GXCommand.hpp"

// Matrices, projection and viewport: the first stage of the chip.

// Where the transform unit keeps them, in words
enum { kNormalMatrices = 0x400, kTexMatrices = 0x500, kFirstTexMatrix = 64 };
// What an index sent instead of a matrix belongs to
enum { kLoadPositionIndexed = 0x20, kLoadNormalIndexed = 0x28, kLoadTexIndexed = 0x30 };

const f32 kOrigin = 340.0f;             // of the picture in the rasterizer, whose numbers can't be negative
const f32 kDepthRange = 16777215.0f;

void fn_8003761C(Mtx44* m, s32 type) {
    gGx->mProjectionType = type;
    gGx->mProjection[0] = m->m[0][0];
    gGx->mProjection[2] = m->m[1][1];
    gGx->mProjection[4] = m->m[2][2];
    gGx->mProjection[5] = m->m[2][3];
    if (type == 1) {                    // without perspective
        gGx->mProjection[1] = m->m[0][3];
        gGx->mProjection[3] = m->m[1][3];
    } else {
        gGx->mProjection[1] = m->m[0][2];
        gGx->mProjection[3] = m->m[1][2];
    }
    Put8(kLoadXf);
    Put32(0x61020);
    gGxFifo.mF32 = gGx->mProjection[0];
    gGxFifo.mF32 = gGx->mProjection[1];
    gGxFifo.mF32 = gGx->mProjection[2];
    gGxFifo.mF32 = gGx->mProjection[3];
    gGxFifo.mF32 = gGx->mProjection[4];
    gGxFifo.mF32 = gGx->mProjection[5];
    Put32(gGx->mProjectionType);
    gGx->mNoFlush = 0;
}

// Assembly in the game, which sends two numbers at a time
#ifdef __MWERKS__
asm void GXSendMatrix4x3(const Mtx34* m, volatile void* to) {
    nofralloc
    psq_l f0, 0(r3), 0, 0
    psq_l f1, 8(r3), 0, 0
    psq_l f2, 16(r3), 0, 0
    psq_l f3, 24(r3), 0, 0
    psq_l f4, 32(r3), 0, 0
    psq_l f5, 40(r3), 0, 0
    psq_st f0, 0(r4), 0, 0
    psq_st f1, 0(r4), 0, 0
    psq_st f2, 0(r4), 0, 0
    psq_st f3, 0(r4), 0, 0
    psq_st f4, 0(r4), 0, 0
    psq_st f5, 0(r4), 0, 0
    blr
}
asm void GXSendMatrix3x3(const Mtx34* m, volatile void* to) {
    nofralloc
    psq_l f0, 0(r3), 0, 0
    lfs f1, 8(r3)
    psq_l f2, 16(r3), 0, 0
    lfs f3, 24(r3)
    psq_l f4, 32(r3), 0, 0
    lfs f5, 40(r3)
    psq_st f0, 0(r4), 0, 0
    stfs f1, 0(r4)
    psq_st f2, 0(r4), 0, 0
    stfs f3, 0(r4)
    psq_st f4, 0(r4), 0, 0
    stfs f5, 0(r4)
    blr
}
asm void GXSendMatrix4x2(const Mtx34* m, volatile void* to) {
    nofralloc
    psq_l f0, 0(r3), 0, 0
    psq_l f1, 8(r3), 0, 0
    psq_l f2, 16(r3), 0, 0
    psq_l f3, 24(r3), 0, 0
    psq_st f0, 0(r4), 0, 0
    psq_st f1, 0(r4), 0, 0
    psq_st f2, 0(r4), 0, 0
    psq_st f3, 0(r4), 0, 0
    blr
}
#else
static inline void SendRows(const Mtx34* m, s32 rows, s32 columns, volatile f32* to) {
    for (s32 row = 0; row < rows; row++) {
        for (s32 column = 0; column < columns; column++) *to = m->m[row][column];
    }
}
void GXSendMatrix4x3(const Mtx34* m, volatile void* to) { SendRows(m, 3, 4, static_cast<volatile f32*>(to)); }
void GXSendMatrix3x3(const Mtx34* m, volatile void* to) { SendRows(m, 3, 3, static_cast<volatile f32*>(to)); }
void GXSendMatrix4x2(const Mtx34* m, volatile void* to) { SendRows(m, 2, 4, static_cast<volatile f32*>(to)); }
#endif

void fn_8003777C(const Mtx34* m, u32 matrix) {
    Put8(kLoadXf);
    Put32(matrix * 4 | 11 << 16);
    GXSendMatrix4x3(m, &gGxFifo);
}

#define SendIndexed(command, index, place, words)                       \
    do {                                                                \
        u32 word = 0;                                                   \
        SetBits(word, 0xFFF, place);                                    \
        SetBits(word, 0xF000, ((words) - 1) << 12);                     \
        SetBits(word, 0xFFFF0000, (index) << 16);                       \
        Put8(command);                                                  \
        Put32(word);                                                    \
    } while (0)

void fn_800377B8(u16 index, u32 matrix) { SendIndexed(kLoadPositionIndexed, index, matrix * 4, 12); }

void fn_800377E8(const Mtx34* m, u32 matrix) {
    Put8(kLoadXf);
    Put32((matrix * 3 + kNormalMatrices) | 8 << 16);
    GXSendMatrix3x3(m, &gGxFifo);
}

void fn_80037828(u16 index, u32 matrix) { SendIndexed(kLoadNormalIndexed, index, matrix * 3 + kNormalMatrices, 9); }

void fn_8003785C(u32 matrix) {
    SetBits(gGx->mMatrixLow, 0x3F, matrix);
    fn_80037BDC(0);
}

void fn_80037898(const Mtx34* m, u32 matrix, s32 type) {
    u32 place;
    if (matrix >= kFirstTexMatrix) place = (matrix - kFirstTexMatrix) * 4 + kTexMatrices;
    else place = matrix * 4;
    const u32 words = type == 1 ? 8 : 12;
    Put8(kLoadXf);
    Put32(place | (words - 1) << 16);
    if (type == 0) GXSendMatrix4x3(m, &gGxFifo);
    else GXSendMatrix4x2(m, &gGxFifo);
}

void fn_8003791C(u16 index, u32 matrix, s32 type) {
    u32 place;
    if (matrix >= kFirstTexMatrix) place = (matrix - kFirstTexMatrix) * 4 + kTexMatrices;
    else place = matrix * 4;
    const u32 words = type == 1 ? 8 : 12;
    SendIndexed(kLoadTexIndexed, index, place, words);
}

void fn_80037980(u32 field, f32 x, f32 y, f32 width, f32 height, f32 nearZ, f32 farZ) {
    if (field == 0) y -= 0.5f;
    f32 scaleX, scaleY, scaleZ, atX, atY, atZ, front, back;
    scaleX = width / 2.0f;
    scaleY = -height / 2.0f;
    atX = kOrigin + (x + width / 2.0f);
    atY = kOrigin + (y + height / 2.0f);
    front = kDepthRange * nearZ;
    back = kDepthRange * farZ;
    scaleZ = back - front;
    atZ = back;
    gGx->mViewport[0] = x;
    gGx->mViewport[1] = y;
    gGx->mViewport[2] = width;
    gGx->mViewport[3] = height;
    gGx->mViewport[4] = nearZ;
    gGx->mViewport[5] = farZ;
    if (gGx->mFogAdjusted) fn_8003740C(nearZ, gGx->mFogWidth);
    Put8(kLoadXf);
    Put32(0x5101A);
    gGxFifo.mF32 = scaleX;
    gGxFifo.mF32 = scaleY;
    gGxFifo.mF32 = scaleZ;
    gGxFifo.mF32 = atX;
    gGxFifo.mF32 = atY;
    gGxFifo.mF32 = atZ;
    gGx->mNoFlush = 0;
}

void fn_80037A9C(f32 x, f32 y, f32 width, f32 height, f32 nearZ, f32 farZ) {
    fn_80037980(1, x, y, width, height, nearZ, farZ);
}

void fn_80037AC0(u32 x, u32 y, u32 width, u32 height) {
    const u32 left = x + 340;
    const u32 top = y + 340;
    const u32 right = left + width - 1;
    const u32 bottom = top + height - 1;
    SetBits(gGx->mScissorLow, 0x7FF, top);
    SetBits(gGx->mScissorLow, 0x7FF000, left << 12);
    SetBits(gGx->mScissorHigh, 0x7FF, bottom);
    SetBits(gGx->mScissorHigh, 0x7FF000, right << 12);
    Put8(kLoadBp);
    Put32(gGx->mScissorLow);
    Put8(kLoadBp);
    Put32(gGx->mScissorHigh);
    gGx->mNoFlush = 1;
}

void fn_80037B70(s32 x, s32 y) {
    u32 bits = 0;
    SetBits(bits, 0x3FF, u32(x + 340) >> 1);
    SetBits(bits, 0xFFC00, u32(y + 340) >> 1 << 10);
    SetNumber(bits, 0x59);
    SendBp(bits);
    gGx->mNoFlush = 1;
}

void fn_80037BB4(s32 mode) {
    SendXf(0x1005, mode);
    gGx->mNoFlush = 0;
}

void fn_80037BDC(s32 attribute) {
    if (attribute < 5) {
        SendCp(0x30, gGx->mMatrixLow);
        SendXf(0x1018, gGx->mMatrixLow);
    } else {
        SendCp(0x40, gGx->mMatrixHigh);
        SendXf(0x1019, gGx->mMatrixHigh);
    }
    gGx->mNoFlush = 0;
}

void fn_80037C60() {
    SendBp(0x2402C022);
    SendXf(0x1006, 0x31000);
    gGx->mNoFlush = 0;
}
