#include "Engine/DebugText.hpp"
#include "Sdk/OS.hpp"
#include "Sdk/MTX.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Geometry.hpp"
#include "Engine/Math.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Video.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/Game.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Str.hpp"


extern const u8 kDebugFont[];

DebugText gDebugText;

void fn_7FD48000() {
    GXColor black = {0, 0, 0, 0};
    fn_80037A9C(0.0f, 0.0f, gDebugText.mWidth, gDebugText.mHeight, 0.0f, 3.0f);
    fn_80037AC0(0, 0, gDebugText.mWidth, gDebugText.mHeight);
    Mtx44 projection;
    fn_8002FF74(&projection, 0.0f, gDebugText.mHeight, 0.0f, gDebugText.mWidth, 0.0f, 2.0f);
    fn_8003761C(&projection, 1);
    Mtx34 identity;
    MTXIdentity(&identity);
    fn_8003777C(&identity, 0);
    fn_8003785C(0);
    fn_800333A4(0);
    fn_800333F4(0);
    fn_80037078(1);
    fn_800372C0(0);
    fn_800370F8(0, 7, 0);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036CC0(0, 0.0f, 0.0f, 0.0f, 0.0f, black);
    fn_80036E74(0, 0, nullptr);
    fn_80035284(&gDebugText.mTexture, 0);
    fn_80036AEC(0, 0, 0, 255);
    fn_800327D4(0, 1, 12, 60, 0, 125);
    fn_80032AA4(1);
    fn_8003477C(0);
    fn_800368B4(0, 0);
    fn_80036848(0, 0);
    fn_80036468(0, 15, 14, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 6, 4, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036C8C(1);
    if (gDebugText.mOpaque) {
        fn_80036F74(0, 4, 5, 0);
    } else {
        fn_80036F74(1, 4, 5, 0);
    }
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 3, 14);
}

void DebugTextPrint(const char* text, s32 length, f32 x, f32 y, f32 scale) {
    char c;
    if (length <= 0) length = StrLength(text);
    const f32 width = gDebugText.mCharWidth * scale;
    const f32 height = gDebugText.mCharHeight * scale;
    const s32 texWidth = (gDebugText.mCharWidth << 10) / gDebugText.mCellWidth;
    const s32 texel = 0x4000 / (gDebugText.mCellHeight * 8);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, length * 4);
    for (s32 i = 0; i < length; i++) {
        c = *text++;
        const s32 column = c & 15;
        const s32 row = c >> 4;
        const s32 s = column * 0x400;
        const s32 t = row * 0x800;
        GXPosition3f32(x, y, -1.0f);
        GXTexCoord2s16(s, t);
        GXPosition3f32(x + width, y, -1.0f);
        GXTexCoord2s16(s + texWidth, t);
        GXPosition3f32(x + width, y + height, -1.0f);
        GXTexCoord2s16(s + texWidth, t + 0x800 - texel);
        GXPosition3f32(x, y + height, -1.0f);
        GXTexCoord2s16(s, t + 0x800 - texel);
        x += width;
    }
}

f32 _camProject(Vec3* out, const Vec3* pos, bool inView) {
    const Camera* camera = &CameraNow()->mCamera;
    Vec3 view;
    if (inView) {
        view = *pos;
    } else {
        fn_7FC8F9F0(&view, &camera->mWorld, pos);
    }
    Vec4 point;
    point.x = view.x;
    point.y = view.y;
    point.z = view.z;
    point.w = 1.0f;
    Vec4 seen;
    MtxMulVec4(&seen, &camera->xa4_, &point);
    if (seen.w == 0.0f) {
        DebugPrint("_camProject(): Cannot project!");
        out->x = out->y = out->z = 0.0f;
        return 0.0f;
    }
    const f32 part = 1.0f / seen.w;
    out->x = seen.x * part;
    out->y = seen.y * part;
    out->z = seen.z * part;
    return view.z;
}

void DebugTextInit(s32 width, s32 height) {
    MemSet(&gDebugText, 0, sizeof(gDebugText));
    gDebugText.mWidth = width;
    gDebugText.mHeight = height;
    gDebugText.mAspect = f32(width) / f32(height);
    gDebugText.mScale = 1.5f;
    gDebugText.mCharWidth = 8;
    gDebugText.mCharHeight = 12;
    gDebugText.mCellWidth = 10;
    gDebugText.mCellHeight = 13;
    gDebugText.mLeft = 4;
    gDebugText.mTop = 16;
    if (gGame.mMode == 3) gDebugText.mTop += 240;
    gDebugText.mX = gDebugText.mLeft;
    gDebugText.mY = gDebugText.mTop;
    gDebugText.mFarScale = gDebugText.mNearScale = gDebugText.mScale;
    gDebugText.mNear = gDebugText.mFar = gDebugText.mFarthest = 100000.0f;
    gDebugText.mNewest = 0;
    for (int i = 0; i < DebugText::kNumLines; i++) gDebugText.mLines[i].mTime = -1.0f;
    gDebugText.mFont = static_cast<u8*>(HeapAlloc(DebugText::kFontSize, 0));
    MemCopy(gDebugText.mFont, kDebugFont, DebugText::kFontSize);
    DCFlushRange(gDebugText.mFont, DebugText::kFontSize);
    if (gDebugText.mFont) {
        fn_80034C34(&gDebugText.mTexture, gDebugText.mFont + 0x20, gDebugText.mCellWidth * 16,
                    gDebugText.mCellHeight * 8, 0, 0, 0, 0);
    }
}

void DebugTextSetOpaque(u8 on) { gDebugText.mOpaque = on; }

void DebugTextSetDistances(f32 nearScale, f32 farScale, f32 near, f32 far, f32 farthest) {
    gDebugText.mFarScale = farScale;
    gDebugText.mNearScale = nearScale;
    gDebugText.mNear = near;
    gDebugText.mFar = far;
    gDebugText.mFarthest = farthest;
}

s32 DebugPrint(const char* format, ...) { return 0; }

void DebugTextDraw() {
    fn_7FD33BDC(lbl_80096200);
    fn_7FD48000();
    s32 i;
    for (i = 0; i < gDebugText.mCount; i++) {
        const DebugLabel* label = &gDebugText.mLabels[i];
        f32 x = label->mX;
        f32 y = label->mY;
        f32 scale = gDebugText.mScale;
        if (label->mFlags & DebugLabel::kInWorld) {
            Vec3 at;
            at.z = -_camProject(&at, &label->mPos, label->mFlags & DebugLabel::kInView ? true : false);
            if (at.z < 0.0f || at.z > gDebugText.mFarthest) continue;
            x = gDebugText.mWidth / 2 + at.x * gDebugText.mWidth / 2.0f;
            y = gDebugText.mHeight / 2 + at.y * -gDebugText.mHeight / 2.0f + (gDebugText.mCharHeight + 3) * label->mY;
            if (at.z < gDebugText.mNear) {
                scale = gDebugText.mNearScale;
            } else if (at.z > gDebugText.mFar) {
                scale = gDebugText.mFarScale;
            } else {
                scale = gDebugText.mFarScale + (gDebugText.mNearScale - gDebugText.mFarScale) * (gDebugText.mFar - at.z) /
                                                   (gDebugText.mFar - gDebugText.mNear);
            }
        }
        if (label->mFlags & DebugLabel::kCentered) {
            x -= 0.5f * (scale * (label->mLength * gDebugText.mCharWidth));
            y -= 0.5f * (gDebugText.mCharHeight * scale);
        }
        DebugTextPrint(label->mText, label->mLength, x, y, scale);
    }

    f32 scale, x, y;
    x = gDebugText.mLeft;
    y = gDebugText.mHeight - gDebugText.mCharHeight - gDebugText.mTop - 10;
    scale = gDebugText.mScale;
    for (i = (gDebugText.mNewest + DebugText::kNumLines - 1) % DebugText::kNumLines; i != gDebugText.mNewest;
         i = (i + DebugText::kNumLines - 1) % DebugText::kNumLines) {
        DebugLine* line = &gDebugText.mLines[i];
        if (line->mTime < 0.0f || (line->mTime += 1.0f / 60.0f) > 20.0f) break;
        DebugTextPrint(line->mText, line->mLength, x, y, scale);
        y -= gDebugText.mCharHeight + 2;
        if (y < gDebugText.mHeight / 2.0f) break;
    }

    gDebugText.mCount = 0;
    gDebugText.mUsed = 0;
    gDebugText.mX = gDebugText.mLeft;
    gDebugText.mY = gDebugText.mTop;
    fn_80032B44();
    VideoSetPart();
}
