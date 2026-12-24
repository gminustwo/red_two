#include "Game/Picture.hpp"

#include "Engine/Renderer.hpp"
#include "Engine/Vec.hpp"
#include "Game/Packages.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/ResourceRead.hpp"
#include "System/Str.hpp"

// The original's file goes on with the HUD (Game/Hud.cpp), where the data that both use is defined. The game reaches it from the
// start of that file's data, which is what the two structs for its compiler are for.

struct HudPanelSteps {
    Vec3 mOrigin;                   // a point of the cockpit's panel, from the camera
    Vec3 mRight;                    // a pixel's steps on it
    Vec3 mDown;
};

#ifdef __MWERKS__
struct HudTables {
    u8 x000_[0xA60];
    HudArea mArea;
};
struct HudState {
    u8 x000_[0xBBC];
    HudPanelSteps mPanel;
};
extern HudTables gShieldArea;
extern HudState lbl_7FDF6310;
#define GET_AREA const HudTables* const tables = &gShieldArea;
#define AREA tables->mArea
#define PANEL_ORIGIN lbl_7FDF6310.mPanel.mOrigin
#define PANEL_RIGHT lbl_7FDF6310.mPanel.mRight
#define PANEL_DOWN lbl_7FDF6310.mPanel.mDown
#else
extern HudArea lbl_7FDCC060;
extern Vec3 lbl_7FDF6ECC;
extern Vec3 lbl_7FDF6ED8;
extern Vec3 lbl_7FDF6EE4;
#define GET_AREA
#define AREA lbl_7FDCC060
#define PANEL_ORIGIN lbl_7FDF6ECC
#define PANEL_RIGHT lbl_7FDF6ED8
#define PANEL_DOWN lbl_7FDF6EE4
#endif

extern bool lbl_80095FEC;           // the pictures go onto the panel

// The low byte of PictureFile::mFormat: the kind of pixels, and what the graphics library calls it.
enum PictureFormat {
    kI4, kIa4, kI8, kIa8, kC4, kC8, kC14, kRgb5a3, kRgb565, kRgb5a3Too, kRgba8, kRgba8Too, kCmpr
};
enum { kGxI4, kGxI8, kGxIa4, kGxIa8, kGxRgb565, kGxRgb5a3, kGxRgba8, kGxC4 = 8, kGxC8, kGxC14, kGxCmpr = 14 };

// align: what of the picture is at the place given, and whether it is flipped
enum { kFlipX = 1, kFlipY = 2, kCenter = 4, kFromRight = 8, kFromBottom = 0x10 };

void fn_7FCC9840(GXTexObj* texture, GXTlutObj* palette, const PictureFile* file, const void* pixels, bool r7) {
    u16 format;
    s32 colors;
    switch (u8(file->mFormat)) {
    case kI4: format = kGxI4; colors = 0; break;
    case kIa4: format = kGxIa4; colors = 0; break;
    case kI8: format = kGxI8; colors = 0; break;
    case kIa8: format = kGxIa8; colors = 0; break;
    case kC4: format = kGxC4; colors = 0x10; break;
    case kC8: format = kGxC8; colors = 0x100; break;
    case kC14: format = kGxC14; colors = 0; break;
    case kRgb5a3: format = kGxRgb5a3; colors = 0; break;
    case kRgb565: format = kGxRgb565; colors = 0; break;
    case kRgb5a3Too: format = kGxRgb5a3; colors = 0; break;
    case kRgba8: format = kGxRgba8; colors = 0; break;
    case kRgba8Too: format = kGxRgba8; colors = 0; break;
    case kCmpr: format = kGxCmpr; colors = 0; break;
    }
    if (format == kGxC4 || format == kGxC8 || format == kGxC14) {
        fn_800352D8(palette, const_cast<void*>(pixels), 2, colors);
        fn_80034E88(texture, static_cast<u8*>(const_cast<void*>(pixels)) + colors * 2, file->mWidth, file->mHeight, format,
                    r7 ? 0 : 1, r7 ? 0 : 1, file->mMipmap & 1 ? true : false, 0);
    } else {
        fn_80034C34(texture, const_cast<void*>(pixels), file->mWidth, file->mHeight, format, r7 ? 0 : 1, r7 ? 0 : 1,
                    file->mMipmap & 1 ? true : false);
    }
    if (file->mMipmap & 1) fn_80034ED0(texture, 1, 1, 0.0f, file->mMaxLod, 0.0f, 1, 1, 0);
}

void fn_7FCC9A64(Picture* picture, const char* name, bool r5) {
    if (name != nullptr) {
        if ((picture->mFile = static_cast<PictureFile*>(fn_7FD5A93C(name, nullptr))) != nullptr) {
            fn_7FCC9A64(picture, nullptr, r5);
            picture->mFlags |= Picture::kLent;
            return;
        }
        char path[0x100];
        if (name[0] == '/') {
            StrCopy(path, name + 1);
        } else {
            StrCopy(path, "overlays/");
            StrAppend(path, name);
        }
        picture->mFile = static_cast<PictureFile*>(ResourceRead(path, 0, 0));
        picture->mAlphaFile = nullptr;
    }
    switch (u8(picture->mFile->mFormat)) {
    case kC4:
    case kC8:
    case kC14: picture->mFlags = Picture::kPalette; break;
    default: picture->mFlags = 0; break;
    }
    picture->mAlpha = 0xFF;
    picture->mBlue = 0xFF;
    picture->mGreen = 0xFF;
    picture->mRed = 0xFF;
    fn_7FCC9840(&picture->mTexture, &picture->mPalette, picture->mFile, picture->mFile->mColors, r5);
    if (r5) picture->mFlags |= Picture::kFlag4;
}

void fn_7FCC9BA8(Picture* picture, void* file, bool r5) {
    picture->mFile = static_cast<PictureFile*>(file);
    fn_7FCC9A64(picture, nullptr, r5);
    picture->mFlags |= Picture::kLent;
}

// Bits for a pixel of each format, and bytes for the palette. The last one counts four times what it takes.
#define SIZES(bits, palette, format) \
    switch (u8(format)) { \
    case kI4: bits = 4; break; \
    case kIa4: bits = 8; break; \
    case kI8: bits = 8; break; \
    case kIa8: bits = 16; break; \
    case kC4: bits = 4; palette = 0x20; break; \
    case kC8: bits = 8; palette = 0x200; break; \
    case kC14: bits = 16; palette = 0x8000; break; \
    case kRgb5a3: bits = 16; break; \
    case kRgb565: bits = 16; break; \
    case kRgb5a3Too: bits = 16; break; \
    case kRgba8: bits = 32; break; \
    case kRgba8Too: bits = 32; break; \
    case kCmpr: bits = 16; break; \
    }

void fn_7FCC9BE8(Picture* picture, u16 width, u16 height, s32 format, u16 r7, bool r8) {
    s32 bits = 0;
    s32 palette = 0;
    SIZES(bits, palette, format)
    s32 size = bits * (width * height) / 8;
    size = u32(size) + palette;
    picture->mFile = static_cast<PictureFile*>(HeapAlloc(size += PictureFile::kHeadSize, 0));
    MemSet(picture->mFile, 0, size);
    picture->mFile->mWidth = width;
    picture->mFile->mHeight = height;
    picture->mFile->mFormat = format;
    picture->mFile->mMipmap = r7;
    picture->mFile->x08_ = 1;
    picture->mFile->mMaxLod = 1;
    picture->mFile->x0c_ = 0;
    picture->mFile->x10_ = 0;
    fn_7FCC9A64(picture, nullptr, r8);
}

u32 fn_7FCC9D5C(u16 width, u16 height, u16 format) {
    s32 bits = 0;
    s32 palette = 0;
    SIZES(bits, palette, format)
    s32 size = bits * (width * height) / 8;
    size = u32(size) + palette;
    size = u32(size) + PictureFile::kHeadSize;
    return size;
}

void fn_7FCC9E20(Picture* picture) {
    fn_7FD34584(lbl_80096200, &picture->mTexture);
    if (picture->mFlags & Picture::kAlphaPicture) fn_7FD34584(lbl_80096200, &picture->mAlphaTexture);
    if (picture->mFile != nullptr && !(picture->mFlags & Picture::kLent)) {
        HeapFree(picture->mFile);
        if (picture->mFlags & Picture::kAlphaPicture) HeapFree(picture->mAlphaFile);
    }
    picture->mAlphaFile = nullptr;
    picture->mFile = nullptr;
}

void fn_7FCC9EA8(Picture* picture) {
    fn_7FD33BDC(lbl_80096200);
    fn_800327D4(0, 1, 4, 0x3C, 0, 0x7D);
    fn_80036A18(7, 0, 0, 7, 0);
    if (picture->mFlags & Picture::kGlow) {
        fn_80036F74(1, 4, 1, 0);
    } else {
        fn_80036F74(1, 4, 5, 0);
    }
    fn_800370F8(0, 7, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_80036AEC(0, 0, 0, 0xFF);
    fn_80036468(0, 15, 2, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 1, 4, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_8003477C(0);
    fn_80032AA4(1);
    if (picture->mFlags & Picture::kAlphaPicture) {             // the alpha times the other picture's
        fn_80036C8C(2);
        fn_80036AEC(1, 0, 1, 0xFF);
        fn_80036468(1, 15, 15, 15, 0);
        fn_8003656C(1, 0, 0, 0, 1, 0);
        fn_800364E8(1, 7, 0, 4, 7);
        fn_8003662C(1, 0, 0, 0, 1, 0);
        fn_80035284(&picture->mAlphaTexture, 1);
    } else {
        fn_80036C8C(1);
    }
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    if (lbl_80095FEC) {
        fn_80032340(0, 9, 1, 4, 0);
    } else {
        fn_80032340(0, 9, 0, 4, 0);
    }
    fn_80032340(0, 13, 1, 4, 0);
    if (picture->mFlags & Picture::kPalette) fn_80035320(&picture->mPalette, 0);
    fn_80035284(&picture->mTexture, 0);
}

static inline void OnPanel(Vec3* out, f32 x, f32 y) {
    VecAddScaled(out, &PANEL_ORIGIN, &PANEL_RIGHT, x);
    VecAddScaled(out, out, &PANEL_DOWN, y);
}

void fn_7FCCA130(Picture* picture, f32 left, f32 right, f32 top, f32 bottom, f32 s0, f32 s1, f32 t0, f32 t1) {
    Vec3 corners[4];
    OnPanel(&corners[0], left, top);
    OnPanel(&corners[1], right, top);
    OnPanel(&corners[2], right, bottom);
    OnPanel(&corners[3], left, bottom);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    GXPosition3f32(corners[0].x, corners[0].y, corners[0].z);
    GXPosition2f32(s0, t0);                                     // the place in the texture
    GXPosition3f32(corners[1].x, corners[1].y, corners[1].z);
    GXPosition2f32(s1, t0);
    GXPosition3f32(corners[2].x, corners[2].y, corners[2].z);
    GXPosition2f32(s1, t1);
    GXPosition3f32(corners[3].x, corners[3].y, corners[3].z);
    GXPosition2f32(s0, t1);
}

void fn_7FCCA348(Picture* picture, f32 x, f32 y, s32 number, s32 columns, s32 rows, f32 scale, s32 align) {
    GET_AREA
    if (picture->mAlpha == 0) return;
    if (x < 0.0f) {
        align |= kFromRight;
        x = AREA.mWidth + x;
    }
    if (y < 0.0f) {
        align |= kFromBottom;
        y = AREA.mHeight + y;
    }
    const f32 width = scale * picture->mFile->mWidth / columns;
    const f32 height = scale * picture->mFile->mHeight / rows;
    if (align & kFromRight) x -= width;
    if (align & kFromBottom) y -= height;
    if (align & kCenter) {
        x -= 0.5f * width;
        y -= 0.5f * height;
    }
    x += AREA.mX;
    y += AREA.mY;
    f32 right;
    f32 bottom;
    if (align & kFlipX) {
        right = x;
        x += width;
    } else {
        right = x + width;
    }
    if (align & kFlipY) {
        bottom = y;
        y += height;
    } else {
        bottom = y + height;
    }
    f32 s0, s1, t0, t1;
    s0 = f32(number % columns) / f32(columns);
    t0 = f32(number / columns) / f32(rows);
    s1 = s0 + 1.0f / f32(columns);
    t1 = t0 + 1.0f / f32(rows);
    fn_800366EC(1, *reinterpret_cast<const GXColor*>(&picture->mRed));
    if (lbl_80095FEC) {
        fn_7FCCA130(picture, x, right, y, bottom, s0, s1, t0, t1);
    } else {
        fn_80037BB4(0);
        fn_80033130(0x80, 0, 4);
        GXPosition2f32(x, y);
        GXPosition2f32(s0, t0);
        GXPosition2f32(right, y);
        GXPosition2f32(s1, t0);
        GXPosition2f32(right, bottom);
        GXPosition2f32(s1, t1);
        GXPosition2f32(x, bottom);
        GXPosition2f32(s0, t1);
    }
}

void fn_7FCCA630(Picture* picture, f32 x, f32 y, f32 scale, s32 align) {
    GET_AREA
    if (picture->mAlpha == 0) return;
    if (x < 0.0f) {
        align |= kFromRight;
        x = AREA.mWidth + x;
    }
    if (y < 0.0f) {
        align |= kFromBottom;
        y = AREA.mHeight + y;
    }
    const f32 width = scale * picture->mFile->mWidth;
    const f32 height = scale * picture->mFile->mHeight;
    if (align & kFromRight) x -= width;
    if (align & kFromBottom) y -= height;
    if (align & kCenter) {
        x -= 0.5f * width;
        y -= 0.5f * height;
    }
    x += AREA.mX;
    y += AREA.mY;
    f32 right;
    f32 bottom;
    if (align & kFlipX) {
        right = x;
        x += width;
    } else {
        right = x + width;
    }
    if (align & kFlipY) {
        bottom = y;
        y += height;
    } else {
        bottom = y + height;
    }
    fn_800366EC(1, *reinterpret_cast<const GXColor*>(&picture->mRed));
    if (lbl_80095FEC) {
        fn_7FCCA130(picture, x, right, y, bottom, 0.0f, 1.0f, 0.0f, 1.0f);
    } else {
        fn_80037BB4(0);
        fn_80033130(0x80, 0, 4);
        GXPosition2f32(x, y);
        GXPosition2f32(0.0f, 0.0f);
        GXPosition2f32(right, y);
        GXPosition2f32(1.0f, 0.0f);
        GXPosition2f32(right, bottom);
        GXPosition2f32(1.0f, 1.0f);
        GXPosition2f32(x, bottom);
        GXPosition2f32(0.0f, 1.0f);
    }
}
