#include "Sdk/GXCommand.hpp"

#ifdef __MWERKS__
#pragma bool off                         // it was C
#endif

// What the vertices consist of, and where the chip finds their parts.

// The parts of a vertex, in the order in which they are sent
enum {
    kMatrixPosition = 0,
    kMatrixTex0 = 1,                    // to 8
    kPosition = 9,
    kNormal = 10,
    kColor0 = 11,
    kColor1 = 12,
    kTex0 = 13,                         // to 20
    kNormals = 25                       // the normal and two more across it
};

// How a part is sent: 0 not at all, 1 itself, 2 and 3 as an index of one or two bytes
static u8 sColorSizes[4] = {0, 4, 1, 2};
static u8 sTexCoordSizes[4] = {0, 8, 1, 2};
static u8 sPositionSizes[4] = {0, 12, 1, 2};

// Tells the transform unit how many colors, normals and texture coordinates come in
void GXSendVertexSpecs() {
    u32 colors = gGx->mVertexLow >> 13 & 3 ? 1 : 0;
    colors += gGx->mVertexLow >> 15 & 3 ? 1 : 0;
    const u32 normals = gGx->mHasNormals ? 2 : gGx->mHasNormal ? 1 : 0;
    u32 texCoords = gGx->mVertexHigh & 3 ? 1 : 0;
    texCoords += gGx->mVertexHigh >> 2 & 3 ? 1 : 0;
    texCoords += gGx->mVertexHigh >> 4 & 3 ? 1 : 0;
    texCoords += gGx->mVertexHigh >> 6 & 3 ? 1 : 0;
    texCoords += gGx->mVertexHigh >> 8 & 3 ? 1 : 0;
    texCoords += gGx->mVertexHigh >> 10 & 3 ? 1 : 0;
    texCoords += gGx->mVertexHigh >> 12 & 3 ? 1 : 0;
    texCoords += gGx->mVertexHigh >> 14 & 3 ? 1 : 0;
    SendXf(0x1008, colors | normals << 2 | texCoords << 4);
    gGx->mNoFlush = 0;
}

void fn_80031E54(s32 attribute, s32 type) {
    switch (attribute) {
    case kMatrixPosition: SetBits(gGx->mVertexLow, 1, type); break;
    case kMatrixTex0: SetBits(gGx->mVertexLow, 2, type << 1); break;
    case kMatrixTex0 + 1: SetBits(gGx->mVertexLow, 4, type << 2); break;
    case kMatrixTex0 + 2: SetBits(gGx->mVertexLow, 8, type << 3); break;
    case kMatrixTex0 + 3: SetBits(gGx->mVertexLow, 0x10, type << 4); break;
    case kMatrixTex0 + 4: SetBits(gGx->mVertexLow, 0x20, type << 5); break;
    case kMatrixTex0 + 5: SetBits(gGx->mVertexLow, 0x40, type << 6); break;
    case kMatrixTex0 + 6: SetBits(gGx->mVertexLow, 0x80, type << 7); break;
    case kMatrixTex0 + 7: SetBits(gGx->mVertexLow, 0x100, type << 8); break;
    case kPosition: SetBits(gGx->mVertexLow, 0x600, type << 9); break;
    case kNormal:
        gGx->mHasNormal = type != 0;
        if (type != 0) gGx->mNormalType = type;
        break;
    case kNormals:
        gGx->mHasNormals = type != 0;
        if (type != 0) gGx->mNormalType = type;
        break;
    case kColor0: SetBits(gGx->mVertexLow, 0x6000, type << 13); break;
    case kColor1: SetBits(gGx->mVertexLow, 0x18000, type << 15); break;
    case kTex0: SetBits(gGx->mVertexHigh, 3, type); break;
    case kTex0 + 1: SetBits(gGx->mVertexHigh, 0xC, type << 2); break;
    case kTex0 + 2: SetBits(gGx->mVertexHigh, 0x30, type << 4); break;
    case kTex0 + 3: SetBits(gGx->mVertexHigh, 0xC0, type << 6); break;
    case kTex0 + 4: SetBits(gGx->mVertexHigh, 0x300, type << 8); break;
    case kTex0 + 5: SetBits(gGx->mVertexHigh, 0xC00, type << 10); break;
    case kTex0 + 6: SetBits(gGx->mVertexHigh, 0x3000, type << 12); break;
    case kTex0 + 7: SetBits(gGx->mVertexHigh, 0xC000, type << 14); break;
    }
    if (gGx->mHasNormal || gGx->mHasNormals) SetBits(gGx->mVertexLow, 0x1800, gGx->mNormalType << 11);
    else SetBits(gGx->mVertexLow, 0x1800, 0);
    gGx->mDirty |= 8;
}

void GXSendVertexParts() {
    SendCp(0x50, gGx->mVertexLow);
    SendCp(0x60, gGx->mVertexHigh);
    GXSendVertexSpecs();
    if (gGx->mFlushVertices != 0) {
        const u32 low = gGx->mVertexLow;
        u32 size = low & 1;
        const u32 high = gGx->mVertexHigh;
        for (u32 i = 1; i < 9; i++) size += low >> i & 1;       // the matrices
        size += sPositionSizes[low >> 9 & 3];
        size += sPositionSizes[low >> 11 & 3] * (gGx->mHasNormals * 2 + 1);
        size += sColorSizes[low >> 13 & 3];
        size += sColorSizes[low >> 15 & 3];
        size += sTexCoordSizes[high & 3];
        size += sTexCoordSizes[high >> 2 & 3];
        size += sTexCoordSizes[high >> 4 & 3];
        size += sTexCoordSizes[high >> 6 & 3];
        size += sTexCoordSizes[high >> 8 & 3];
        size += sTexCoordSizes[high >> 10 & 3];
        size += sTexCoordSizes[high >> 12 & 3];
        size += sTexCoordSizes[high >> 14 & 3];
        gGx->mVertexSize = size;
    }
}

void fn_800322F4() {
    gGx->mVertexLow = 0;
    SetBits(gGx->mVertexLow, 0x600, 1 << 9);
    gGx->mVertexHigh = 0;
    gGx->mHasNormal = 0;
    gGx->mHasNormals = 0;
    gGx->mDirty |= 8;
}

void fn_80032340(s32 format, s32 attribute, s32 count, s32 type, u8 fraction) {
    u32* a = &gGx->mVatA[format];
    u32* b = &gGx->mVatB[format];
    u32* c = &gGx->mVatC[format];
    switch (attribute) {
    case kPosition:
        SetBits(*a, 1, count);
        SetBits(*a, 0xE, type << 1);
        SetBits(*a, 0x1F0, fraction << 4);
        break;
    case kNormal:
    case kNormals:
        SetBits(*a, 0x1C00, type << 10);
        if (count == 2) {               // three normals with an index each
            SetBits(*a, 0x200, 1 << 9);
            SetBits(*a, 0x80000000, 0x80000000);
        } else {
            SetBits(*a, 0x200, count << 9);
            SetBits(*a, 0x80000000, 0);
        }
        break;
    case kColor0:
        SetBits(*a, 0x2000, count << 13);
        SetBits(*a, 0x1C000, type << 14);
        break;
    case kColor1:
        SetBits(*a, 0x20000, count << 17);
        SetBits(*a, 0x1C0000, type << 18);
        break;
    case kTex0:
        SetBits(*a, 0x200000, count << 21);
        SetBits(*a, 0x1C00000, type << 22);
        SetBits(*a, 0x3E000000, fraction << 25);
        break;
    case kTex0 + 1:
        SetBits(*b, 1, count);
        SetBits(*b, 0xE, type << 1);
        SetBits(*b, 0x1F0, fraction << 4);
        break;
    case kTex0 + 2:
        SetBits(*b, 0x200, count << 9);
        SetBits(*b, 0x1C00, type << 10);
        SetBits(*b, 0x3E000, fraction << 13);
        break;
    case kTex0 + 3:
        SetBits(*b, 0x40000, count << 18);
        SetBits(*b, 0x380000, type << 19);
        SetBits(*b, 0x7C00000, fraction << 22);
        break;
    case kTex0 + 4:
        SetBits(*b, 0x8000000, count << 27);
        SetBits(*b, 0x70000000, type << 28);
        SetBits(*c, 0x1F, fraction);
        break;
    case kTex0 + 5:
        SetBits(*c, 0x20, count << 5);
        SetBits(*c, 0x1C0, type << 6);
        SetBits(*c, 0x3E00, fraction << 9);
        break;
    case kTex0 + 6:
        SetBits(*c, 0x4000, count << 14);
        SetBits(*c, 0x38000, type << 15);
        SetBits(*c, 0x7C0000, fraction << 18);
        break;
    case kTex0 + 7:
        SetBits(*c, 0x800000, count << 23);
        SetBits(*c, 0x7000000, type << 24);
        SetBits(*c, 0xF8000000, fraction << 27);
        break;
    }
    gGx->mDirty |= 0x10;
    gGx->mVatDirty |= u8(1 << u8(format));
}

void GXSendVertexFormats() {
    u8 i;
    for (i = 0; i < 8; i++) {
        if (gGx->mVatDirty & (1 << u8(i))) {
            SendCp(i | 0x70, gGx->mVatA[i]);
            SendCp(i | 0x80, gGx->mVatB[i]);
            SendCp(i | 0x90, gGx->mVatC[i]);
        }
    }
    gGx->mVatDirty = 0;
}

void fn_80032738(s32 attribute, const void* data, u8 stride) {
    if (attribute == kNormals) attribute = kNormal;
    const u32 number = attribute - kPosition;
    const u32 at = reinterpret_cast<u32>(data) & 0x3FFFFFFF;
    SendCp(number | 0xA0, at);
    s32 indexed;
    if ((indexed = number - 12) >= 0 && indexed < 4) gGx->mArrays[indexed] = at;
    const u32 step = stride;
    SendCp(number | 0xB0, step);
    if ((indexed = number - 12) >= 0 && indexed < 4) gGx->mStrides[indexed] = step;
}

void fn_800327C4() { Put8(0x48); }

void fn_800327D4(s32 coord, s32 function, s32 source, u32 matrix, u8 normalize, u32 postMatrix) {
    u32 how, row, threeParts;
    how = 0;
    threeParts = 0;
    row = 5;
    switch (source) {
    case 0: row = 0; threeParts = 1; break;             // position
    case 1: row = 1; threeParts = 1; break;             // normal
    case 2: row = 3; threeParts = 1; break;             // the two others
    case 3: row = 4; threeParts = 1; break;
    case 19: row = 2; break;                            // color
    case 20: row = 2; break;
    case 4: row = 5; break;                             // texture coordinates
    case 5: row = 6; break;
    case 6: row = 7; break;
    case 7: row = 8; break;
    case 8: row = 9; break;
    case 9: row = 10; break;
    case 10: row = 11; break;
    case 11: row = 12; break;
    }
    switch (function) {
    case 1:                                             // two results
        how = 0;
        SetBits(how, 4, threeParts << 2);
        SetBits(how, 0x70, 0);
        SetBits(how, 0xF80, row << 7);
        break;
    case 0:                                             // three
        how = 0;
        SetBits(how, 2, 2);
        SetBits(how, 4, threeParts << 2);
        SetBits(how, 0x70, 0);
        SetBits(how, 0xF80, row << 7);
        break;
    case 2:                                             // bumps by a light
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
        how = 0;
        SetBits(how, 4, threeParts << 2);
        SetBits(how, 0x70, 0x10);
        SetBits(how, 0xF80, row << 7);
        SetBits(how, 0x7000, (source - 12) << 12);
        SetBits(how, 0x38000, (function - 2) << 15);
        break;
    case 10:                                            // from a lit color
        how = 0;
        SetBits(how, 4, threeParts << 2);
        if (source == 19) SetBits(how, 0x70, 0x20);
        else SetBits(how, 0x70, 0x30);
        SetBits(how, 0xF80, 2 << 7);
        break;
    }
    SendXf(coord + 0x1040, how);
    how = 0;
    SetBits(how, 0x3F, postMatrix - 64);
    SetBits(how, 0x100, normalize << 8);
    SendXf(coord + 0x1050, how);
    switch (coord) {
    case 0: SetBits(gGx->mMatrixLow, 0xFC0, matrix << 6); break;
    case 1: SetBits(gGx->mMatrixLow, 0x3F000, matrix << 12); break;
    case 2: SetBits(gGx->mMatrixLow, 0xFC0000, matrix << 18); break;
    case 3: SetBits(gGx->mMatrixLow, 0x3F000000, matrix << 24); break;
    case 4: SetBits(gGx->mMatrixHigh, 0x3F, matrix); break;
    case 5: SetBits(gGx->mMatrixHigh, 0xFC0, matrix << 6); break;
    case 6: SetBits(gGx->mMatrixHigh, 0x3F000, matrix << 12); break;
    default: SetBits(gGx->mMatrixHigh, 0xFC0000, matrix << 18); break;
    }
    fn_80037BDC(coord + 1);
}

void fn_80032AA4(u8 count) {
    const u32 all = count;
    SetBits(gGx->mGenMode, 0xF, all);
    SendXf(0x103F, all);
    gGx->mDirty |= 4;
}
