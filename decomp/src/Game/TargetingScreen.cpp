#include "Game/TargetingScreen.hpp"

#include "Engine/DrawFifo.hpp"
#include "Engine/PointLights.hpp"
#include "Engine/ScreenFade.hpp"
#include "Engine/TevColors.hpp"
#include "Engine/TextureCache.hpp"
#include "Engine/Camera.hpp"
#include "Engine/Geometry.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Vec.hpp"
#include "Engine/Video.hpp"
#include "Game/Bomb.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/MissionTables.hpp"
#include "Game/Stats.hpp"
#include "Sdk/GX.hpp"
#include "System/Heap.hpp"
#include "System/Runtime.hpp"


GXColor kTargetingColor0 = {0xFF, 0xFF, 0xFF, 0xFF};
GXColor kTargetingColor1 = {0xE9, 0xA4, 0x20, 0x80};
GXColor kTargetingColor3 = {0xA9, 0x00, 0x59, 0x80};
GXColor kTargetingColor2 = {0xFF, 0xFF, 0xB4, 0xFF};
GXColor kTargetingColor = {0xB4, 0x45, 0x10, 0x5A};
GXColor kTargetingCraftColor = {0x45, 0xB4, 0x10, 0x5A};
GXColor kTargetingBombColor = {0xFF, 0xFF, 0xFF, 0xC8};
f32 kTargetingAhead = 0.24f;
f32 kTargetingScale = 0.99f;
f32 kTargetingRight = 0.167f;
f32 kTargetingUp = 0.03f;

TargetingScreen gTargetingScreen;

static inline void SetKonst(s32 reg, const GXColor* color) { fn_7FD2CBA4(reg, reinterpret_cast<const Color*>(color)); }

void TargetingOpen() {
    gTargetingScreen.mPictureWidth = gGame.mWidth / 2;
    gTargetingScreen.mPictureHeight = gGame.mHeight / 2;
    gTargetingScreen.mColors = static_cast<u16*>(HeapAlloc(TargetingScreen::kNumColors * sizeof(u16), 0));
    gTargetingScreen.mPixels = nullptr;
    u16* const to = gTargetingScreen.mColors;
    for (int i = 0; i < TargetingScreen::kNumColors; i++) to[i] = i == 0 ? 0 : 0xFFFF;
    fn_800352D8(&gTargetingScreen.mPalette, gTargetingScreen.mColors, 2, TargetingScreen::kNumColors);
    gTargetingScreen.mModel = 0;
    gTargetingScreen.mOn = false;
    gTargetingScreen.mBombView = false;
    gTargetingScreen.mInTie = false;
    gTargetingScreen.mInTurret = false;
    gTargetingScreen.mOutside = false;
    gTargetingScreen.mHasBuffers = false;
    gTargetingScreen.mBlurX = 0.002f;
    gTargetingScreen.mBlurY = 0.002f;
}

void TargetingClose() {
    HeapFree(gTargetingScreen.mColors);
    if (gTargetingScreen.mPixels) {
        fn_7FD2BB6C(gTargetingScreen.mPixels);
        gTargetingScreen.mPixels = nullptr;
        gTargetingScreen.mHasBuffers = false;
    }
    if (gTargetingScreen.mModel) ModelDelete(gTargetingScreen.mModel);
}

static inline void BoneCorner(Vec3* out, Mtx34& m, s32 bone) {
    ModelBoneUnscaled(&m, gTargetingScreen.mModel, &gTargetingScreen.mMatrix, bone);
    out->x = m.m[0][3];
    out->y = m.m[1][3];
    out->z = m.m[2][3];
}

void TargetingRect() {
    Vec3 corners[4];
    Vec3 seen;
    Vec4 flat;
    Mtx34 bone;
    int i;
    gTargetingScreen.mOutside = false;
    gTargetingScreen.mCorners[0].z = gTargetingScreen.mCorners[1].z = gTargetingScreen.mCorners[2].z =
        gTargetingScreen.mCorners[3].z = 0.0f;
    gTargetingScreen.mLeft = 0;
    gTargetingScreen.mWidth = gGame.mWidth;
    gTargetingScreen.mTop = 0;
    gTargetingScreen.mHeight = gGame.mHeight;
    const Camera* camera = &CameraNow()->mCamera;
    if (gTargetingScreen.mInTie || gTargetingScreen.mInTurret) {
        s32 bones[4];
        switch (gCraftManager.mCraft->mClass) {
        case kCraftTie:
        case kCraftVader:
            bones[0] = 14;
            bones[1] = 15;
            bones[2] = 17;
            bones[3] = 16;
            break;
        case kCraftFalconGun:
            bones[0] = 3;
            bones[1] = 4;
            bones[2] = 6;
            bones[3] = 5;
            break;
        default:
            return;
        }
        const Cockpit* cockpit = gCraftManager.mCraft->mCockpit;
        const u32 model = cockpit->mModel;
        const Placement* place = &cockpit->mPlace;
        for (i = 0; i < 4; i++) {
            ModelBonePos(&corners[i], model, place, bones[i]);
            VecSub(&corners[i], &corners[i], &camera->mPlace.mPos);
        }
    } else {
        gTargetingScreen.mPlace = camera->mPlace;
        gTargetingScreen.mPos.x = 0.0f;
        gTargetingScreen.mPos.y = 0.0f;
        gTargetingScreen.mPos.z = 0.0f;
        if (gTargetingScreen.mShown < 1.0f) {
            PlacementRotateAxis(&gTargetingScreen.mPlace, kAxisY,
                                30.0f * fn_7FC8E6BC(1.5707964f * (1.0f - gTargetingScreen.mShown)));
            VecAddScaled(&gTargetingScreen.mPlace.mPos, &gTargetingScreen.mPlace.mPos, &gTargetingScreen.mPlace.mAxis.x,
                         0.2f * fn_7FC8E6BC(1.5707964f * (1.0f - gTargetingScreen.mShown)));
            VecAddScaled(&gTargetingScreen.mPos, &gTargetingScreen.mPos, &gTargetingScreen.mPlace.mAxis.x,
                         0.2f * fn_7FC8E6BC(1.5707964f * (1.0f - gTargetingScreen.mShown)));
        }
        VecAddScaled(&gTargetingScreen.mPlace.mPos, &gTargetingScreen.mPlace.mPos, &gTargetingScreen.mPlace.mAxis.z,
                     kTargetingAhead);
        VecAddScaled(&gTargetingScreen.mPlace.mPos, &gTargetingScreen.mPlace.mPos, &gTargetingScreen.mPlace.mAxis.x,
                     kTargetingRight);
        VecAddScaled(&gTargetingScreen.mPlace.mPos, &gTargetingScreen.mPlace.mPos, &gTargetingScreen.mPlace.mAxis.y,
                     kTargetingUp);
        VecAddScaled(&gTargetingScreen.mPos, &gTargetingScreen.mPos, &gTargetingScreen.mPlace.mAxis.z, kTargetingAhead);
        VecAddScaled(&gTargetingScreen.mPos, &gTargetingScreen.mPos, &gTargetingScreen.mPlace.mAxis.x, kTargetingRight);
        VecAddScaled(&gTargetingScreen.mPos, &gTargetingScreen.mPos, &gTargetingScreen.mPlace.mAxis.y, kTargetingUp);
        gTargetingScreen.mPlace.mPos = gTargetingScreen.mPos;
        PlacementMatrixScaled(&gTargetingScreen.mPlace, &gTargetingScreen.mMatrix, kTargetingScale);
        BoneCorner(&corners[0], bone, 3);
        BoneCorner(&corners[1], bone, 4);
        BoneCorner(&corners[2], bone, 5);
        BoneCorner(&corners[3], bone, 6);
    }

    for (i = 0; i < 4; i++) {
        fn_7FC8FBEC(&seen, &camera->mWorld, &corners[i]);
        MtxMulPoint(&flat, &camera->xa4_, &seen);
        if (0.0f != flat.w) {
            const f32 part = 1.0f / flat.w;
            gTargetingScreen.mCorners[i].x = 0.5f * gGame.mWidth + 0.5f * (gGame.mWidth * (flat.x * part));
            gTargetingScreen.mCorners[i].y = 0.5f * gGame.mHeight + 0.5f * (gGame.mHeight * (-flat.y * part));
        }
    }
    if (gTargetingScreen.mCorners[0].x > gGame.mWidth || gTargetingScreen.mCorners[1].x < 0.0f)
        gTargetingScreen.mOutside = true;
}

static inline void Vertex(f32 x, f32 y, f32 u, f32 v) {
    GXPosition2f32(x, y);
    GXPosition2f32(u, v);
}

void TargetingPicture() {
    Mtx34 m;
    f32 u[4];
    f32 v[4];
    int i;
    fn_8002FBEC(&m, -gTargetingScreen.mBlurX, -gTargetingScreen.mBlurY, 0.0f);
    fn_80037898(&m, 30, 1);
    fn_8002FBEC(&m, gTargetingScreen.mBlurX, gTargetingScreen.mBlurY, 0.0f);
    fn_80037898(&m, 33, 1);
    SetKonst(0, &kTargetingColor0);
    SetKonst(1, &kTargetingColor1);
    SetKonst(2, &kTargetingColor2);
    SetKonst(3, &kTargetingColor3);
    if (gTargetingScreen.mInTie)
        fn_800366EC(1, kTargetingCraftColor);
    else
        fn_800366EC(1, kTargetingColor);

    // The first picture twice, moved by the blur, less itself; the same for the second one.
    fn_80036AEC(0, 0, 0, 255);
    fn_80036848(0, 12);
    fn_800368B4(0, 28);
    fn_80036468(0, 15, 14, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 6, 4, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_800327D4(0, 1, 4, 30, 0, 125);
    fn_80036AEC(1, 1, 0, 255);
    fn_80036848(1, 12);
    fn_800368B4(1, 28);
    fn_80036468(1, 0, 14, 8, 15);
    fn_8003656C(1, 0, 0, 0, 1, 0);
    fn_800364E8(1, 0, 6, 4, 7);
    fn_8003662C(1, 0, 0, 0, 1, 0);
    fn_800327D4(1, 1, 4, 33, 0, 125);
    fn_80036AEC(2, 2, 0, 255);
    fn_80036848(2, 13);
    fn_800368B4(2, 29);
    fn_80036468(2, 0, 14, 8, 15);
    fn_8003656C(2, 0, 0, 0, 1, 3);
    fn_800364E8(2, 0, 6, 4, 7);
    fn_8003662C(2, 0, 0, 0, 1, 3);
    fn_800327D4(2, 1, 4, 60, 0, 125);
    fn_80036AEC(3, 0, 1, 255);
    fn_80036848(3, 14);
    fn_800368B4(3, 30);
    fn_80036468(3, 2, 14, 8, 15);
    fn_8003656C(3, 0, 0, 0, 1, 0);
    fn_800364E8(3, 1, 6, 4, 7);
    fn_8003662C(3, 0, 0, 0, 1, 0);
    fn_80036AEC(4, 1, 1, 255);
    fn_80036848(4, 14);
    fn_800368B4(4, 30);
    fn_80036468(4, 0, 14, 8, 15);
    fn_8003656C(4, 0, 0, 0, 1, 0);
    fn_800364E8(4, 0, 6, 4, 7);
    fn_8003662C(4, 0, 0, 0, 1, 0);
    fn_80036AEC(5, 2, 1, 255);
    fn_80036848(5, 15);
    fn_800368B4(5, 31);
    fn_80036468(5, 0, 14, 8, 15);
    fn_8003656C(5, 0, 0, 0, 1, 0);
    fn_800364E8(5, 0, 6, 4, 7);
    fn_8003662C(5, 0, 0, 0, 1, 0);
    fn_80036AEC(6, 255, 255, 255);
    fn_80036468(6, 7, 15, 0, 6);
    fn_8003656C(6, 9, 0, 0, 1, 0);
    fn_800364E8(6, 3, 7, 0, 3);
    fn_8003662C(6, 9, 0, 0, 1, 0);

    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(0, 7, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80036C8C(7);
    fn_80032AA4(3);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 0, 4, 0);
    fn_80032340(0, 13, 1, 4, 0);
    fn_80035320(&gTargetingScreen.mPalette, 0);
    fn_80035284(&gTargetingScreen.mTextures[0], 0);
    fn_80035284(&gTargetingScreen.mTextures[1], 1);
    fn_80037BB4(0);

    for (i = 0; i < 4; i++) {
        u[i] = (gTargetingScreen.mCorners[i].x - gTargetingScreen.mLeft) / gTargetingScreen.mWidth;
        v[i] = (gTargetingScreen.mCorners[i].y - gTargetingScreen.mTop) / gTargetingScreen.mHeight;
        if (gTargetingScreen.mInTie || gTargetingScreen.mInTurret) {
            u[i] = (i == 0 || i == 3) ? 0.25f : 0.75f;
            v[i] = (i == 0 || i == 1) ? 0.25f : 0.75f;
        }
    }
    fn_80033130(0x80, 0, 4);
    for (i = 0; i < 4; i++) {
        GXPosition2f32(gTargetingScreen.mCorners[i].x, gTargetingScreen.mCorners[i].y);
        GXPosition2f32(u[i], v[i]);
    }

    fn_800368B4(0, 0);
    fn_800368B4(1, 0);
    fn_800368B4(2, 0);
    fn_800368B4(3, 0);
    fn_800368B4(4, 0);
    fn_800368B4(5, 0);
    fn_800368B4(6, 0);
}

// The original works out where the corner is in what the pictures show, as TargetingPicture does, and then leaves it: the
// bomb's view fills the whole screen of the model.
static inline void CornerOfBombView(const Vec3& corner, f32 u, f32 v) {
    GXPosition2f32(corner.x, corner.y);
    const f32 x = (corner.x - gTargetingScreen.mLeft) / gTargetingScreen.mWidth;
    const f32 y = (corner.y - gTargetingScreen.mTop) / gTargetingScreen.mHeight;
    GXPosition2f32(u, v);
}

void TargetingDraw() {
    fn_800366EC(1, kTargetingColor);
    fn_800366EC(2, kTargetingBombColor);
    fn_800327D4(0, 1, 4, 60, 0, 125);
    fn_80036AEC(0, 0, 0, 255);
    fn_80036920(0, 1, 2);
    fn_80036468(0, 15, 4, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 4, 7, 6, 7);
    fn_8003662C(0, 14, 0, 0, 1, 0);
    fn_80036AEC(1, 255, 255, 255);
    fn_80036468(1, 2, 0, 1, 15);
    fn_8003656C(1, 0, 0, 0, 1, 0);
    fn_800364E8(1, 1, 2, 0, 7);
    fn_8003662C(1, 0, 0, 0, 1, 0);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(0, 7, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80036C8C(2);
    fn_80032AA4(1);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 0, 4, 0);
    fn_80032340(0, 13, 1, 4, 0);
    fn_80035284(&gTargetingScreen.mColorTexture, 0);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    CornerOfBombView(gTargetingScreen.mCorners[0], 0.0f, 0.0f);
    CornerOfBombView(gTargetingScreen.mCorners[1], 1.0f, 0.0f);
    CornerOfBombView(gTargetingScreen.mCorners[2], 1.0f, 1.0f);
    CornerOfBombView(gTargetingScreen.mCorners[3], 0.0f, 1.0f);
    fn_80036920(0, 0, 0);

    const f32 left = FClamp(gTargetingScreen.mCorners[0].x, 0.0f, gGame.mWidth - 1);
    const f32 top = FClamp(gTargetingScreen.mCorners[0].y, 0.0f, gGame.mHeight - 1);
    const f32 width = FClamp(gTargetingScreen.mCorners[2].x, 0.0f, gGame.mWidth - 1) - left;
    const f32 height = FClamp(gTargetingScreen.mCorners[2].y, 0.0f, gGame.mHeight - 1) - top;
    if (width > 0.0f && height > 0.0f) {
        fn_80037AC0(fn_8004F5DC(left), fn_8004F5DC(top), fn_8004F5DC(width), fn_8004F5DC(height));
        gCraftManager.mCraft->mHealth.x4c_(
            0.003125f * (gTargetingScreen.mCorners[0].x +
                         gTargetingScreen.mBombSpot.x * (gTargetingScreen.mCorners[1].x - gTargetingScreen.mCorners[0].x)) - 1.0f,
            1.0f - 0.004166667f * (gTargetingScreen.mCorners[0].y +
                                   gTargetingScreen.mBombSpot.y *
                                       (gTargetingScreen.mCorners[3].y - gTargetingScreen.mCorners[0].y)),
            0, true);
        VideoSetPart();
    }
}

void TargetingFilter() {
    Mtx34 m;
    Mtx44 projection;
    const Camera* camera = &CameraNow()->mCamera;
    fn_8002FF74(&projection, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f);
    fn_8003761C(&projection, 1);
    fn_8003785C(60);
    fn_7FD40914(&gTargetingScreen.mTextures[0]);
    fn_7FD40914(&gTargetingScreen.mTextures[1]);
    fn_8002FBEC(&m, -gTargetingScreen.mBlurX, -gTargetingScreen.mBlurY, 0.0f);
    fn_80037898(&m, 30, 1);
    fn_8002FBEC(&m, gTargetingScreen.mBlurX, gTargetingScreen.mBlurY, 0.0f);
    fn_80037898(&m, 33, 1);
    SetKonst(0, &kTargetingColor0);
    SetKonst(1, &kTargetingColor1);
    SetKonst(2, &kTargetingColor2);
    SetKonst(3, &kTargetingColor3);
    fn_800366EC(1, kTargetingColor);

    fn_80036AEC(0, 0, 0, 255);
    fn_80036848(0, 12);
    fn_800368B4(0, 28);
    fn_80036468(0, 15, 14, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 6, 4, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_800327D4(0, 1, 4, 30, 0, 125);
    fn_80036AEC(1, 1, 0, 255);
    fn_80036848(1, 12);
    fn_800368B4(1, 28);
    fn_80036468(1, 0, 14, 8, 15);
    fn_8003656C(1, 0, 0, 0, 1, 0);
    fn_800364E8(1, 0, 6, 4, 7);
    fn_8003662C(1, 0, 0, 0, 1, 0);
    fn_800327D4(1, 1, 4, 33, 0, 125);
    fn_80036AEC(2, 2, 0, 255);
    fn_80036848(2, 13);
    fn_800368B4(2, 29);
    fn_80036468(2, 0, 14, 8, 15);
    fn_8003656C(2, 0, 0, 0, 1, 3);
    fn_800364E8(2, 0, 6, 4, 7);
    fn_8003662C(2, 0, 0, 0, 1, 3);
    fn_800327D4(2, 1, 4, 60, 0, 125);
    fn_80036AEC(3, 0, 1, 255);
    fn_80036848(3, 14);
    fn_800368B4(3, 30);
    fn_80036468(3, 15, 14, 8, 15);
    fn_8003656C(3, 0, 0, 0, 1, 0);
    fn_800364E8(3, 1, 6, 4, 7);
    fn_8003662C(3, 0, 0, 0, 1, 0);
    fn_80036AEC(4, 1, 1, 255);
    fn_80036848(4, 14);
    fn_800368B4(4, 30);
    fn_80036468(4, 0, 14, 8, 15);
    fn_8003656C(4, 0, 0, 0, 1, 0);
    fn_800364E8(4, 0, 6, 4, 7);
    fn_8003662C(4, 0, 0, 0, 1, 0);
    fn_80036AEC(5, 2, 1, 255);
    fn_80036848(5, 15);
    fn_800368B4(5, 31);
    fn_80036468(5, 0, 14, 8, 15);
    fn_8003656C(5, 0, 0, 0, 1, 0);
    fn_800364E8(5, 0, 6, 4, 7);
    fn_8003662C(5, 0, 0, 0, 1, 0);
    fn_80036AEC(6, 255, 255, 255);
    fn_80036468(6, 7, 15, 0, 6);
    fn_8003656C(6, 9, 0, 0, 1, 0);
    fn_800364E8(6, 3, 7, 0, 3);
    fn_8003662C(6, 9, 0, 0, 1, 0);

    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(0, 7, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80036C8C(7);
    fn_80032AA4(3);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 0, 4, 0);
    fn_80032340(0, 13, 1, 4, 0);
    fn_80035320(&gTargetingScreen.mPalette, 0);
    fn_80035284(&gTargetingScreen.mTextures[0], 0);
    fn_80035284(&gTargetingScreen.mTextures[1], 1);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    Vertex(0.0f, 0.0f, 0.0f, 0.0f);
    Vertex(1.0f, 0.0f, 1.0f, 0.0f);
    Vertex(1.0f, 1.0f, 1.0f, 1.0f);
    Vertex(0.0f, 1.0f, 0.0f, 1.0f);

    fn_800368B4(0, 0);
    fn_800368B4(1, 0);
    fn_800368B4(2, 0);
    fn_800368B4(3, 0);
    fn_800368B4(4, 0);
    fn_800368B4(5, 0);
    fn_800368B4(6, 0);
    fn_800370F8(1, 3, 1);
    fn_8003351C(0, 0, 320, 240);
    fn_80033620(gTargetingScreen.mPictureWidth, gTargetingScreen.mPictureHeight, 4, 0);
    fn_80033D10(gTargetingScreen.mPictures[0], 1);
    SetLens(camera->mFovY, camera->mAspect, camera->mNear, camera->mFar);
}

void TargetingLookAtBomb(Camera* camera) {
    Placement place;
    Vec3 spot;
    PlacementReset(&gTargetingScreen.mBombCamera);
    PlacementReset(&place);
    if (BombGetAim(&gTargetingScreen.mBombAim) && BombAim(&spot)) {
        place.mPos = spot;
        VecSub(&gTargetingScreen.mBombWay, &place.mPos, &gCraftManager.mCraft->mPlace.mPos);
    } else {
        VecAdd(&place.mPos, &gCraftManager.GetCraft()->mPlace.mPos, &gTargetingScreen.mBombWay);
    }
    if (fn_7FC90DE4(&place.mAxis.z, &gTargetingScreen.mBombWay) < 1e-5f)
        place.mAxis.z = gCraftManager.mCraft->mPlace.mAxis.z;
    fn_7FC8F7C4(&place.mAxis.z, &place.mAxis.z, &gGame.x1d4_.mAxis.y);
    place.mAxis.y = gGame.x1d4_.mAxis.y;
    fn_7FC8FC40(&place.mAxis.x, &place.mAxis.y, &place.mAxis.z);

    const Placement* const ground = &place;
    gTargetingScreen.mBombCamera.mPos = place.mPos;
    if (gTargetingScreen.mBombCamera.mPos.y < 500.0f) gTargetingScreen.mBombCamera.mPos.y = 500.0f;
    VecScale(&gTargetingScreen.mBombCamera.mAxis.z, &gGame.x1d4_.mAxis.y, -1.0f);
    fn_7FC8F7C4(&gTargetingScreen.mBombCamera.mAxis.y, &ground->mAxis.z, &gGame.x1d4_.mAxis.y);
    fn_7FC8F7C4(&gTargetingScreen.mBombCamera.mAxis.x, &ground->mAxis.x, &gGame.x1d4_.mAxis.y);
    PlacementSquare(&gTargetingScreen.mBombCamera);
    fn_7FC14C6C(camera, &gTargetingScreen.mBombCamera, 4.0f / 3.0f, 55.0f);
    SetLens(camera->mFovY, camera->mAspect, camera->mNear, camera->mFar);
    VideoSmoothEdges();
    fn_80037A9C(0.0f, 0.0f, 320.0f, 240.0f, 0.0f, 1.0f);
    fn_80037AC0(0, 0, 320, 240);
    fn_7FD2F3D4(&camera->mWorld);

    Vec4 flat;
    VecSub(&spot, &gTargetingScreen.mBombAim, &camera->mPlace.mPos);
    fn_7FC8FBEC(&spot, &camera->mWorld, &spot);
    MtxMulPoint(&flat, &camera->xa4_, &spot);
    if (0.0f != flat.w) {
        const f32 part = 1.0f / flat.w;
        gTargetingScreen.mBombSpot.x = 0.5f + flat.x * part;
        gTargetingScreen.mBombSpot.y = 0.5f + -flat.y * part;
    }
}

static inline bool HasCockpitModel() { return GetCraftCamera()->InCockpit() && gCraftManager.GetCraft()->GetCockpit()->mModel; }

void TargetingUpdate(f32 dt) {
    const s32 kind = gCraftManager.GetCraft()->GetClass();
    const bool inside = HasCockpitModel();
    if (kind == kCraftTie || kind == kCraftVader)
        gTargetingScreen.mInTie = inside;
    else if (kind == kCraftFalconGun)
        gTargetingScreen.mInTurret = true;
    else
        gTargetingScreen.mInTie = false;

    if (!gTargetingScreen.mModel) {
        gTargetingScreen.mModel = ModelNew("tgtComp", 0);
        ModelSetFlags(gTargetingScreen.mModel, 0x10000, 0);
        ModelPose(gTargetingScreen.mModel);
    }
    switch (gTargetingScreen.mState) {
    case TargetingScreen::kOpening:
        if ((gTargetingScreen.mShown += 4.0f * dt) > 1.0f) {
            gTargetingScreen.mShown = 1.0f;
            gTargetingScreen.mState = TargetingScreen::kOpen;
        }
        break;
    case TargetingScreen::kClosing:
        if ((gTargetingScreen.mShown -= 4.0f * dt) <= 0.0f) {
            gTargetingScreen.mShown = 0.0f;
            gTargetingScreen.mOn = false;
        }
        break;
    case TargetingScreen::kOpen:
        if (gTargetingScreen.mOn && !gTargetingScreen.mBombView) gStats.mTargetingTime += gGame.mDelta;
        break;
    }
    TargetingBuffers();
}

void TargetingBuffers() {
    const bool wanted = gTargetingScreen.IsShown();
    if (wanted != gTargetingScreen.mHasBuffers) {
        if (wanted) {
            const u32 size = gTargetingScreen.mPictureWidth * gTargetingScreen.mPictureHeight;
            gTargetingScreen.mPixels = fn_7FD2BAE0(size * 2);
            gTargetingScreen.mPictures[0] = static_cast<u8*>(gTargetingScreen.mPixels);
            gTargetingScreen.mPictures[1] = static_cast<u8*>(gTargetingScreen.mPixels) + size;
            fn_80034E88(&gTargetingScreen.mTextures[0], gTargetingScreen.mPictures[0], gTargetingScreen.mPictureWidth,
                        gTargetingScreen.mPictureHeight, 9, 0, 0, 0, 0);
            fn_80034E88(&gTargetingScreen.mTextures[1], gTargetingScreen.mPictures[1], gTargetingScreen.mPictureWidth,
                        gTargetingScreen.mPictureHeight, 9, 0, 0, 0, 0);
            fn_80034C34(&gTargetingScreen.mColorTexture, gTargetingScreen.mPictures[0], gTargetingScreen.mPictureWidth,
                        gTargetingScreen.mPictureHeight, 4, 0, 0, 0);
        } else {
            fn_7FD2BB6C(gTargetingScreen.mPixels);
            gTargetingScreen.mPixels = nullptr;
        }
        gTargetingScreen.mHasBuffers = wanted;
    }
}

void TargetingPass(s32 pass) {
    fn_7FD33BDC(lbl_80096200);
    if (!gTargetingScreen.mOn && !gTargetingScreen.mInTie && !gTargetingScreen.mInTurret) return;
    switch (pass) {
    case 0:
        TargetingRect();
        if (gTargetingScreen.mOutside) return;
        if (gTargetingScreen.mBombView) {
            fn_8003351C(0, 0, 320, 240);
            fn_80033620(gTargetingScreen.mPictureWidth, gTargetingScreen.mPictureHeight, 0x28, 0);
            fn_80033D10(gTargetingScreen.mPictures[0], 0);
        } else {
            fn_8003351C(gTargetingScreen.mLeft, gTargetingScreen.mTop, gTargetingScreen.mWidth, gTargetingScreen.mHeight);
            fn_80033620(gTargetingScreen.mPictureWidth, gTargetingScreen.mPictureHeight, 0x28, 1);
            fn_80033D10(gTargetingScreen.mPictures[0], 0);
        }
        break;
    case 1:
        if (gTargetingScreen.mOutside) return;
        if (gTargetingScreen.mBombView) {
            fn_8003351C(0, 0, 320, 240);
            fn_80033620(gTargetingScreen.mPictureWidth, gTargetingScreen.mPictureHeight, 0x28, 0);
            fn_80033D10(gTargetingScreen.mPictures[1], 0);
        } else {
            fn_8003351C(gTargetingScreen.mLeft, gTargetingScreen.mTop, gTargetingScreen.mWidth, gTargetingScreen.mHeight);
            fn_80033620(gTargetingScreen.mPictureWidth, gTargetingScreen.mPictureHeight, 0x28, 1);
            fn_80033D10(gTargetingScreen.mPictures[1], 0);
        }
        break;
    case 2:
        if (gTargetingScreen.mOutside) return;
        TargetingFilter();
        break;
    case 3: {
        u32 old;
        const Camera* camera = &CameraNow()->mCamera;
        if (gTargetingScreen.mOutside) return;
        old = fn_7FD2CF18(0);
        Mtx44 projection;
        fn_8002FF74(&projection, 0.0f, gGame.mHeight, 0.0f, gGame.mWidth, 0.0f, 1.0f);
        fn_8003761C(&projection, 1);
        fn_8003785C(60);
        fn_7FD40914(&gTargetingScreen.mTextures[0]);
        fn_7FD40914(&gTargetingScreen.mTextures[1]);
        if (gTargetingScreen.mBombView) {
            fn_7FD40914(&gTargetingScreen.mColorTexture);
            TargetingDraw();
        } else {
            TargetingPicture();
        }
        if (!gTargetingScreen.mInTie && !gTargetingScreen.mInTurret) {
            const f32 left = FClamp(gTargetingScreen.mCorners[0].x, 0.0f, gGame.mWidth - 1);
            const f32 top = FClamp(gTargetingScreen.mCorners[0].y, 0.0f, gGame.mHeight - 1);
            const f32 width = FClamp(gTargetingScreen.mCorners[2].x, 0.0f, gGame.mWidth - 1) - left;
            const f32 height = FClamp(gTargetingScreen.mCorners[2].y, 0.0f, gGame.mHeight - 1) - top;
            if (width > 0.0f && height > 0.0f) {
                fn_80037AC0(fn_8004F5DC(left), fn_8004F5DC(top), fn_8004F5DC(width), fn_8004F5DC(height));
                gCraftManager.mCraft->mHealth.x50_(1);
                VideoSetPart();
            }
            SetLens(camera->mFovY, camera->mAspect, camera->mNear, camera->mFar);
            VideoSetPart();
            ModelDrawAt(gTargetingScreen.mModel, 0, &gTargetingScreen.mMatrix, &gTargetingScreen.mPos, 0);
        }
        fn_7FD2CF18(old);
        break;
    }
    }
}

static inline bool HasOwnScreen(u32 kind) { return kind - kCraftFalconGun <= kCraftVader - kCraftFalconGun; }

void fn_7FCD812C(bool bomb) {
    if (HasOwnScreen(gCraftManager.GetCraft()->GetClass())) return;
    if (gTargetingScreen.mOn) {
        gTargetingScreen.mState = TargetingScreen::kOpening;
        if (bomb) gTargetingScreen.mBombView = true;
        return;
    }
    if (!bomb) gStats.mTargetingUses++;
    gTargetingScreen.mOn = true;
    gTargetingScreen.mBombView = bomb;
    gTargetingScreen.mState = TargetingScreen::kOpening;
    gTargetingScreen.mShown = 0.0f;
    fn_7FD5123C(0x1B9, 0x40);
    TargetingBuffers();
}

void fn_7FCD8304(bool slowly, bool bomb) {
    if (bomb && gTargetingScreen.mBombView) {
        gTargetingScreen.mBombView = false;
        return;
    }
    if (slowly) {
        gTargetingScreen.mState = TargetingScreen::kClosing;
        fn_7FD5123C(0x1BA, 0x40);
    } else {
        gTargetingScreen.mOn = false;
        gTargetingScreen.mBombView = false;
    }
    TargetingBuffers();
}

bool fn_7FCD84A4(bool notBomb) {
    if (notBomb) return gTargetingScreen.mOn && !gTargetingScreen.mBombView;
    return gTargetingScreen.mOn;
}

bool fn_7FCD84E0() { return gTargetingScreen.mOn && gTargetingScreen.mBombView; }

static inline bool IsMoving() {
    return gTargetingScreen.mState == TargetingScreen::kClosing || gTargetingScreen.mState == TargetingScreen::kOpening;
}

bool fn_7FCD850C() { return gTargetingScreen.mOn && IsMoving(); }

bool fn_7FCD8550() { return gTargetingScreen.IsShown() && !gTargetingScreen.mBombView; }
