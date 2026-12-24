#include "Game/LevelLight.hpp"

#include "Engine/Math.hpp"
#include "Engine/Renderer.hpp"
#include "Game/Game.hpp"
#include "Game/Level.hpp"
#include "Game/LevelPlace.hpp"
#include "Sdk/GX.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"

enum { kLightKind = 0x9A };          // of level object
const f32 kModelRange = 4500.0f;    // farther away the model isn't drawn
RgbColor gModelColor = {3, 0, 0};

LevelLight* gLevelLights;
s32 gNumLevelLights;

// The object with this number, null for one of another class.
static inline const LevelLightObject* LightObject(u32 ref) {
    const u32 number = ref & 0xFFFF;
    if (number == 0 || number == 0xFFFF || (ref >> 16 & 0xFF) != 0) return nullptr;
    return reinterpret_cast<const LevelLightObject*>(gLevel.mData->mObjects[number - 1]);
}

void LevelLightsLoad() { gNumLevelLights = LevelLightsMake(&gLevelLights); }

void LevelLightsFree() {
    if (!gLevelLights) return;
    for (s32 i = 0; i < gNumLevelLights; i++) {
        if (gLevelLights[i].mModel) {
            fn_7FD32484(gLevelLights[i].mModel);
            gLevelLights[i].mModel = nullptr;
        }
    }
    HeapFree(gLevelLights);
    gLevelLights = nullptr;
}

void LevelLightsUpdate(f32) { LevelLightsShow(gLevelLights, gNumLevelLights); }

s32 LevelLightsMake(LevelLight** lights) {
    s32 count = 0;
    *lights = nullptr;
    u32 number;
    for (number = LevelNextOfKind(kLightKind, 0); number != 0xFFFF; number = LevelNextOfKind(kLightKind, number)) count++;
    if (count > 0) {
        *lights = static_cast<LevelLight*>(HeapAlloc(count * sizeof(LevelLight), 0));
        count = 0;
        for (number = LevelNextOfKind(kLightKind, 0); number != 0xFFFF; number = LevelNextOfKind(kLightKind, number)) {
            const LevelLightObject* object = LightObject(number);
            LevelLightInit(&(*lights)[count], object, *lights, count);
            count++;
        }
    }
    return count;
}

void LevelLightsShow(LevelLight* lights, s32 count) {
    s32 i;
    LevelLight* light;
    for (i = 0, light = lights; i < count; i++, light++) {
        GXColor color;
        color.r = light->mColor[0];
        color.g = light->mColor[1];
        color.b = light->mColor[2];
        light->mTurn += gGame.mDelta * light->mTurnSpeed;
        if (color.r + color.g + color.b == 0) continue;
        switch (light->mKind) {
        case LevelLight::kPoint:
            fn_7FD2EC74(lbl_8009611C, 4, &color, &light->mPos, light->mRange);
            if (light->mModel) {
                if (VecDistanceSq(&light->mPos, fn_7FD33C50(lbl_80096200)) < kModelRange * kModelRange) {
                    const f32 high = 300.0f + 80.0f * fn_80053A18(light->mTurn);
                    const f32 wide = 0.8f * light->mRange;
                    Mtx34 m;
                    fn_7FC8FE8C(&m, wide, high, wide);
                    fn_7FC908C0(&m, -gGame.mTime);
                    fn_7FC8FD64(&m, &light->mPos, 3);
                    fn_7FD324C4(light->mModel, 180, &gModelColor, &m);
                }
            }
            break;
        case LevelLight::kSpot:
            fn_7FD2EFC0(lbl_8009611C, 4, &color, &light->mPos, &light->mDirection, light->mRange, light->mAngle);
            break;
        }
    }
}

void LevelLightInit(LevelLight* light, const LevelLightObject* object, const LevelLight* others, s32 count) {
    Placement place;
    fn_7FC22824(&place, reinterpret_cast<const LevelObject*>(object));
    MemClear(light, sizeof(*light));
    for (s32 i = 0; i < count; i++)
        if (fn_7FC90B08(&place.mPos, &others[i].mPos) < others[i].mRange) return;

    light->mKind = object->mKind;
    light->mColor[0] = object->mRed;
    light->mColor[1] = object->mGreen;
    light->mColor[2] = object->mBlue;
    light->mPos = place.mPos;
    light->mDirection = *reinterpret_cast<const Vec3*>(place.mAxes[2]);
    light->mRange = object->mRange;
    light->mAngle = object->mAngle;
    light->x24_ = object->x68_;
    light->x28_ = object->x6c_;
    if (gGame.mMission == 4 && gGame.mMissionPart == 1) {
        light->mModel = fn_7FD32384(3, 4, nullptr, 0, nullptr, 0);
        light->mTurn = 500.0f * RandomFloat();
        light->mTurnSpeed = 0.1f * (0.5f + RandomFloat());
    }
}
