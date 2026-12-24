#include "Game/MissileSight.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Geometry.hpp"
#include "Engine/Math.hpp"
#include "Game/Bomb.hpp"
#include "Game/Controls.hpp"
#include "Game/Craft.hpp"
#include "Game/HudSpriteInit.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Sdk/GX.hpp"

extern const char* lbl_800939F8[1];         // "hud_cross_l"
extern bool gBombAimed;
extern const HudColor lbl_8009836C;         // red and half transparent

// Where a missile that flies straight ahead comes down, as far as it is known.

void SightLoad(MissileSight* sight) {
    for (u32 i = 0; i < 1; i++) {
        HudSpriteInit(&sight->mSprites[i], fn_7FD5A8A4(lbl_800939F8[i], nullptr), true, 0);
        sight->mSprites[i].mFlags |= HudSprite::kKeepPixels;
    }
    SightReset(sight);
}

void SightDrop(MissileSight* sight) {
    for (u32 i = 0; i < 1; i++) HudSpriteDrop(&sight->mSprites[i]);
}

void SightReset(MissileSight* sight) {
    sight->mFade = 0.0f;
    sight->mHidden = 1;
    sight->mTurret = false;
    sight->mLocked = false;
    sight->mYaw = 0.0f;
    sight->mPitch = 0.0f;
    gBombAimed = false;
}

void SightStart(MissileSight* sight) {
    sight->mTurret = true;
    sight->mNextSample = 0;
    sight->mNumSamples = 0;
}

void SightStop(MissileSight* sight) { sight->mTurret = false; }

void SightAngles(const MissileSight* sight, f32* pitch, f32* yaw) {
    *pitch = sight->mPitch;
    *yaw = sight->mYaw;
}

void SightUpdate(MissileSight* sight, f32 dt) {
    sight->mFade = fn_7FC690A0(sight->mLocked && !sight->mHidden, sight->mFade, 0.5f, dt, 1.0f);
    if (sight->mTurret) {
        f32 x, y;
        ControlsAxisValue(&x, kAxisCStickX);
        ControlsAxisValue(&y, kAxisCStickY);
        sight->mStickX[sight->mNextSample] = x;
        sight->mStickY[sight->mNextSample] = y;
        sight->mNextSample = (sight->mNextSample + 1) % MissileSight::kNumSamples;
        if (sight->mNumSamples < MissileSight::kNumSamples) sight->mNumSamples++;
        x = y = 0.0f;
        for (u8 i = 0; i < sight->mNumSamples; i++) {
            x += sight->mStickX[i];
            y += sight->mStickY[i];
        }
        x /= sight->mNumSamples;
        y /= sight->mNumSamples;
        const f32 yaw = -90.0f * x;
        sight->mYaw = yaw;
        sight->mPitch = 90.0f * y;
    } else {
        sight->mYaw = sight->mPitch = 0.0f;
    }
}

void SightDraw(MissileSight* sight, bool turret, f32 x, f32 y) {
    if (sight->mTurret == turret) {
        const u8 alpha = u8(255.0f * sight->mFade);
        if (alpha) {
            fn_8003785C(60);
            Vec3 spot;
            Vec4 on;
            f32 xs[2], ys[2];
            Mtx44 projection;
            fn_8002FF74(&projection, 1.0f, -1.0f, -1.0f, 1.0f, 0.0f, 1.0f);
            fn_8003761C(&projection, 1);
            if (!turret) {
                if (BombTrace(&spot, &sight->mMuzzle, sight->mSpeed, gCraftManager.GetCraft()->GetId(), true)) {
                    fn_7FC8F9F0(&spot, &gObjectCamera->mWorld, &spot);
                    MtxMulPoint(&on, &gObjectCamera->xa4_, &spot);
                    const f32 px = on.x / on.w;
                    const f32 py = on.y / on.w;
                    fn_7FC6929C(&sight->mSprites[0]);
                    sight->mSprites[0].SetColor(lbl_8009836C.r, lbl_8009836C.g, lbl_8009836C.b, u32(alpha * lbl_8009836C.a) >> 8);
                    fn_7FC69634(&sight->mSprites[0], true, px, py, 1.0f, 1.0f, 0.0f);
                }
            } else {
                fn_7FC6929C(&sight->mSprites[0]);
                sight->mSprites[0].SetColor(lbl_8009836C.r, lbl_8009836C.g, lbl_8009836C.b, u32(alpha * lbl_8009836C.a) >> 8);
                fn_7FC69634(&sight->mSprites[0], true, x, y, 1.0f, 1.0f, 0.0f);
                BombTrace(&spot, &sight->mMuzzle, sight->mSpeed, gCraftManager.GetCraft()->GetId(), true);
            }
        }
    }
}
