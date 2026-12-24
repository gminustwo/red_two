#include "Engine/MainLight.hpp"

#include "Engine/LightSets.hpp"
#include "Engine/Math.hpp"
#include "Engine/PointLights.hpp"
#include "Engine/Renderer.hpp"
#include "Game/Game.hpp"
#include "System/Memory.hpp"

enum { kMainLight = 7 };                                    // its number among the chip's lights

static f32 sAhead = 30.0f;                                  // the lights are taken for this much further away
static f32 sHoldTime = 0.07f;                               // seconds after new lights before it leaves the sun's place
static f32 sFaster = 1.05f;                                 // each frame on its way back to the sun
static f32 sNear = 165.0f;                                  // lights this near, with a bit more than that, count fully
Vec3 gMainLightPos;                                           // as the camera sees it
Vec3 gMainLightSunPos;                                        // where it was when there were no lights
f32 gMainLightSpeed;
f32 gMainLightHold;
bool gMainLightReset;
u8 gMainLightOn;

void fn_7FD2D79C(u8 on) {
    gMainLightOn = on;
    gMainLightSpeed = 1.0f;
    gMainLightHold = 0.2f;
    gMainLightReset = true;
}

static inline f32 Weight(f32 distance) { return 1.0f - FClamp(distance - sNear, 0.0f, 300.0f) / 300.0f; }

void fn_7FD2D7BC() {
    if (gMainLightReset) {
        const Vec3* toSun = &lbl_800961A0->x1c_;
        VecScale(&gMainLightPos, toSun, -100000.0f);
        VecScale(&gMainLightSunPos, toSun, -100000.0f);
        gMainLightReset = false;
    }
    if (!gMainLightOn) return;
    u32 count;
    Vec3 middle, way, pos, at;
    f32 sum = 0.0f;
    middle.x = sum;
    middle.y = sum;
    middle.z = sum;
    u32 i;
    const PointLight* light = fn_7FD2E90C(&count);
    for (i = 0; i < count; i++, light++) {
        if (light->mKind == PointLight::kPoint && (light->mFlags & PointLight::kMainPart)) {
            fn_7FC8F9F0(&pos, fn_7FD33C40(lbl_80096200), &light->mPos);
            const f32 distance = fn_7FC90A9C(&pos);
            if (!(distance < 35.0f)) {
                const f32 weight = Weight(distance);
                at = pos;
                at.z -= sAhead;
                sum += weight;
                VecAddScaled(&middle, &middle, &at, weight);
            }
        }
    }
    if (sum > 0.0f) {
        VecScale(&middle, &middle, 1.0f / sum);
        if (0.0f == gMainLightHold) {
            VecSub(&way, &middle, &gMainLightPos);
            const f32 distance = fn_7FC90D50(&way);
            f32 step = 10.0f;                               // the most in a 60th of a second, then how far it goes
            step = gGame.mDelta * (59.94f * FClamp(distance, 0.0f, step));
            VecAddScaled(&gMainLightPos, &gMainLightPos, &way, step);
        } else {
            if ((gMainLightHold -= gGame.mDelta) < 0.0f) gMainLightHold = 0.0f;
            const f32 part = 10.0f * gMainLightHold;
            gMainLightPos.x = gMainLightSunPos.x * part + (1.0f - part) * middle.x;
            gMainLightPos.y = gMainLightSunPos.y * part + (1.0f - part) * middle.y;
            gMainLightPos.z = gMainLightSunPos.z * part + (1.0f - part) * middle.z;
        }
        gMainLightSpeed = 1.0f;
    } else {
        if (fn_7FC90A9C(&gMainLightPos) < 100000.0f) {
            VecSubScaled(&gMainLightPos, &gMainLightPos, &lbl_800961A0->x1c_, gGame.mDelta * (59.94f * gMainLightSpeed));
            gMainLightSpeed *= sFaster;
        } else {
            VecScale(&gMainLightPos, &lbl_800961A0->x1c_, -110000.0f);
            gMainLightSpeed = 1.0f;
        }
        gMainLightSunPos = gMainLightPos;
        gMainLightHold = sHoldTime;
    }
}

s32 fn_7FD2DB6C() {
    bool on = false;
    if (gMainLightOn && lbl_8009619C == 1) on = true;
    if (on) return kMainLight;
    return lbl_800961B0;
}

u8 fn_7FD2DBA4() { return gMainLightOn; }

void fn_7FD2DBAC() {
    GXLightObj light;
    MemClear(&light, sizeof(light));
    fn_80034164(&light, gMainLightPos.x, gMainLightPos.y, gMainLightPos.z);
    fn_8003428C(&light, 1 << kMainLight);
    fn_7FD343FC(lbl_80096200, kMainLight, false);
}
