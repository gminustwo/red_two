#include "Game/Reticle.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Geometry.hpp"
#include "Engine/Math.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/HudSpriteInit.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Sdk/GX.hpp"
#include "System/Heap.hpp"

extern const char* const lbl_7FDC89D4[Reticle::kNumSprites];        // "hud_cross_l", _s, _ll and _rl
extern const HudColor lbl_80098344[2];                              // green, and a light blue for a target

void ReticleLoad(Reticle* reticle) {
    for (u32 i = 0; i < Reticle::kNumSprites; i++) {
        HudSpriteInit(&reticle->mSprites[i], fn_7FD5A8A4(lbl_7FDC89D4[i], nullptr), true, 0);
        reticle->mSprites[i].mFlags |= HudSprite::kKeepPixels;
    }
    ReticleReset(reticle);
}

void ReticleDrop(Reticle* reticle) {
    for (u32 i = 0; i < Reticle::kNumSprites; i++) HudSpriteDrop(&reticle->mSprites[i]);
}

void ReticleReset(Reticle* reticle) {
    reticle->mFade = 0.0f;
    reticle->x02_ = false;
    reticle->mHidden = 0;
    reticle->x01_ = false;
    reticle->x03_ = false;
    reticle->mWarning = 0.0f;
}

void ReticleUpdate(Reticle* reticle, f32 dt) {
    const f32 now = reticle->mFade;     // not used
    reticle->mFade = fn_7FC690A0(reticle->x02_ && !reticle->mHidden, reticle->mFade, reticle->x01_ ? 0.5f : 0.125f, dt,
                                 reticle->x03_ ? 0.3f : 1.0f);
}

static inline void Mix(HudColor* out, const HudColor* a, const HudColor* b, f32 part) {
    out->r = u8(a->r + part * (f32(b->r) - f32(a->r)));
    out->g = u8(a->g + part * (f32(b->g) - f32(a->g)));
    out->b = u8(a->b + part * (f32(b->b) - f32(a->b)));
    out->a = u8(a->a + part * (f32(b->a) - f32(a->a)));
}

void ReticleDraw(Reticle* reticle) {
    const u8 alpha = u8(255.0f * reticle->mFade);
    if (alpha) {
        HudColor color;
        Vec3 nearSpot, farSpot, up, side;
        Vec4 spot;
        f32 x[2], y[2];
        HudScreenStart();
        if (gCraftManager.GetCraft()->mHealth.GetHealth() > 0.9f) {
            if (1.0f != reticle->mWarning) reticle->mWarning = FAtMost(reticle->mWarning + 2.0f * gObjectDelta, 1.0f);
        } else {
            if (0.0f != reticle->mWarning) reticle->mWarning = FClamp(reticle->mWarning - 3.0f * gObjectDelta, 0.0f, 1.0f);
        }
        Mix(&color, &lbl_80098344[0], &lbl_80098344[1], reticle->mWarning);

        // How far the craft is rolled, as the camera sees it.
        const Placement* aim = gCraftManager.GetCraft()->x108_();
        fn_7FC90D50(fn_7FC8F7C4(&up, &aim->mAxis.y, &gObjectCamera->mPlace.mAxis.z));
        f32 gap, cosine, angle;
        cosine = VecDot(&up, &gObjectCamera->mPlace.mAxis.y);
        angle = fn_7FC8DE10(cosine);
        if (VecDot(fn_7FC8FC40(&side, &up, &gObjectCamera->mPlace.mAxis.y), &gObjectCamera->mPlace.mAxis.z) < 0.0f)
            angle = -angle;

        VecAddScaled(&farSpot, &aim->mPos, &aim->mAxis.z, 320.0f);
        VecAddScaled(&nearSpot, &aim->mPos, &aim->mAxis.z, 70.0f);
        fn_7FC8F9F0(&nearSpot, &gObjectCamera->mWorld, &nearSpot);
        fn_7FC8F9F0(&farSpot, &gObjectCamera->mWorld, &farSpot);
        MtxMulPoint(&spot, &gObjectCamera->xa4_, &nearSpot);
        x[0] = spot.x / spot.w;
        y[0] = spot.y / spot.w;
        MtxMulPoint(&spot, &gObjectCamera->xa4_, &farSpot);
        x[1] = spot.x / spot.w;
        y[1] = spot.y / spot.w;

        if (!InCockpit()) {
            fn_7FC6929C(&reticle->mSprites[Reticle::kNear]);
            reticle->mSprites[Reticle::kNear].SetColor(color.r, color.g, color.b, u32(alpha * color.a) >> 8);
            fn_7FC69634(&reticle->mSprites[Reticle::kNear], true, x[0], y[0], 1.0f, 1.0f, angle);
        }
        fn_7FC6929C(&reticle->mSprites[Reticle::kFar]);
        reticle->mSprites[Reticle::kFar].SetColor(color.r, color.g, color.b, u32(alpha * 110) >> 8);
        fn_7FC69634(&reticle->mSprites[Reticle::kFar], true, x[1], y[1], 1.0f, 1.0f, 1.25f * angle);
        if (!InCockpit()) {
            // The lines keep clear of both rings and get brighter close to them.
            const f32 byX = x[1] - x[0], byY = y[1] - y[0];
            gap = 0.04f + 0.125f * fn_7FC8E954(byX * byX + byY * byY);
            u8 lines = u32(alpha * color.a) >> 8;
            if (gap < 0.059f) {
                const f32 more = FClamp(gap - 0.05f, 0.0f, 0.009f);
                lines += u8(90.0f * (0.009f - more) / 0.009f);
            }
            const f32 down = gap * fn_7FC8E6BC(angle);
            gap = gap * cosine;
            fn_7FC6929C(&reticle->mSprites[Reticle::kLeftLine]);
            reticle->mSprites[Reticle::kLeftLine].SetColor(color.r, color.g, color.b, lines);
            fn_7FC69634(&reticle->mSprites[Reticle::kLeftLine], true, x[0] - gap, y[0] - down, 1.0f, 1.0f, angle);
            fn_7FC6929C(&reticle->mSprites[Reticle::kRightLine]);
            reticle->mSprites[Reticle::kRightLine].SetColor(color.r, color.g, color.b, lines);
            fn_7FC69634(&reticle->mSprites[Reticle::kRightLine], true, x[0] + gap, y[0] + down, 1.0f, 1.0f, angle);
        }
    }
}
