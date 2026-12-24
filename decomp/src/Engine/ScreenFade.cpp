#include "Engine/ScreenFade.hpp"

#include "Engine/MaterialStages.hpp"
#include "Engine/Renderer.hpp"
#include "Game/MissionTables.hpp"

Mtx44 lbl_7FE0C3D8;                 // the lens

void ScreenDarken(s32 brightness) {
    if (brightness == 255) return;
    Color color;
    color.r = color.g = color.b = 0;
    color.a = 255 - brightness;
    ScreenFill(&color);
}

void ScreenFill(const Color* color) {
    Mtx44 flat;
    fn_7FD33BDC(lbl_80096200);
    fn_8003785C(60);
    fn_8002FF74(&flat, 1.0f, -1.0f, -1.0f, 1.0f, 0.0f, 1.0f);
    fn_8003761C(&flat, 1);
    fn_80032AA4(0);
    fn_800360B4(0);
    fn_80036C8C(1);
    fn_8003477C(1);
    fn_800347C8(4, false, 0, 0, 0, 0, 2);
    fn_800366EC(1, *reinterpret_cast<const GXColor*>(color));
    fn_80036AEC(0, kNoCoord, kNoMap, 4);
    fn_80036468(0, kColorZero, kColorZero, kColorZero, kColor0);
    fn_8003656C(0, kTevAdd, kNoBias, kTimes1, true, kToPrev);
    fn_800364E8(0, kAZero, kAZero, kAZero, kA0);
    fn_8003662C(0, kTevAdd, kNoBias, kTimes1, true, kToPrev);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(false, 7, false);
    fn_800333A4(0);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    GXPosition3f32(-1.01f, 1.01f, -0.5f);
    GXPosition3f32(1.01f, 1.01f, -0.5f);
    GXPosition3f32(1.01f, -1.01f, -0.5f);
    GXPosition3f32(-1.01f, -1.01f, -0.5f);
    fn_8003761C(&lbl_7FE0C3D8, 0);
}

void SetLens(f32 fovY, f32 aspect, f32 nearZ, f32 farZ) {
    MTXPerspective(&lbl_7FE0C3D8, fovY, aspect, nearZ, farZ);
    fn_8003761C(&lbl_7FE0C3D8, 0);
}

void RestoreLens() { fn_8003761C(&lbl_7FE0C3D8, 0); }
