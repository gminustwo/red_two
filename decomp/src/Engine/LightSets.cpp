#include "Engine/LightSets.hpp"

#include "Engine/Material.hpp"
#include "Engine/TextureCache.hpp"
#include "Engine/Math.hpp"
#include "Engine/PointLights.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/SpecularMap.hpp"
#include "System/Memory.hpp"

enum { kMaxLightSets = 8 };


LevelLights* LightSetFind(u32 id);

LevelLights gLightSets[kMaxLightSets];
Vec3 gDefaultSunWay;                                    // of the sun, while a set has none
u32 gNumLightSets;
u32 lbl_8009619C;
LevelLights* lbl_800961A0;

void fn_7FD2DC14() {
    gNumLightSets = 0;
    lbl_8009619C = 0;
    lbl_800961A0 = nullptr;
    MemClear(gLightSets, sizeof(gLightSets));
    gDefaultSunWay.x = 0.0f;
    gDefaultSunWay.y = -1.0f;
    gDefaultSunWay.z = 0.0f;
}

u32 fn_7FD2DC70(const char* name, const GXColor* ambient, u32 flags, u8 keepTexture) {
    if (gNumLightSets == kMaxLightSets) return 0;
    const u32 n = gNumLightSets++;
    const u32 id = 1 << n;
    LevelLights* set = &gLightSets[n];
    set->mAmbient = *ambient;
    set->mAmbient.a = 255;
    set->mName = name;
    set->mId = id;
    set->mFlags = flags;
    set->mToSun = gDefaultSunWay;
    set->x1c_ = set->mToSun;
    if (flags & LevelLights::kSpecular) {
        set->mSpecular = fn_7FD2E030(fn_7FD33C38(lbl_80096200), fn_7FD33C30(lbl_80096200), fn_7FD33C28(lbl_80096200));
        if (keepTexture) {
#ifdef __MWERKS__
            fn_7FD40634(fn_7FD33AC4(lbl_80096200), fn_7FD2DFC4());
#else
            GXTexObj* const texture = fn_7FD2DFC4();       // first, as the game's compiler does
            fn_7FD40634(fn_7FD33AC4(lbl_80096200), texture);
#endif
            fn_7FD406C8(fn_7FD33AC4(lbl_80096200));
        }
    } else {
        set->mSpecular = nullptr;
    }
    return id;
}

void fn_7FD2DD94(Renderer*) {
    u32 i, count;
    const PointLight* lights = fn_7FD2E90C(&count);
    for (i = 0; i < gNumLightSets; i++) {
        LevelLights* set = &gLightSets[i];
        const Vec3* way = &gDefaultSunWay;
        const PointLight* light = lights;
        for (u32 n = 0; n < count; n++, light++) {
            if (light->mKind == PointLight::kDirectional && (light->mSets & set->mId) && (light->mFlags & PointLight::kSun)) {
                way = &light->mWay;
                break;
            }
        }
        set->mToSun = *way;
        fn_7FC8FBEC(&set->x1c_, fn_7FD33C40(lbl_80096200), way);
        fn_7FC90D50(&set->x1c_);
        fn_7FC90D50(&set->mToSun);
        if (set->mSpecular && fn_7FD34A38(0)) {
            Vec3 ways[8];
            GXColor colors[8];
            const u32 found = fn_7FD2F0E4(set->mId, ways, colors, 8);
            fn_7FD2E308(set->mSpecular, found, colors, ways);
            fn_7FD40914(&set->mSpecular->mTexture);
        }
    }
}

void fn_7FD2DED4(u32 lights) {
    LevelLights* set = LightSetFind(lights);
    if (set) {
        if (lights != lbl_8009619C) fn_7FD34BFC();
        lbl_800961A0 = set;
        lbl_8009619C = set->mId;
    }
}

void fn_7FD2DF2C(u32 lights, const GXColor* ambient) {
    LevelLights* set = LightSetFind(lights);
    if (set) {
        set->mAmbient = *ambient;
        set->mAmbient.a = 255;
    }
}

void* fn_7FD2DF70(u8* isFirst) {
    if (lbl_800961A0 != gLightSets && lbl_800961A0->mSpecular) {
        *isFirst = false;
        return &lbl_800961A0->mSpecular->mTexture;
    }
    *isFirst = true;
    return &gLightSets[0].mSpecular->mTexture;
}

GXTexObj* fn_7FD2DFC4() { return &gLightSets[0].mSpecular->mTexture; }

LevelLights* LightSetFind(u32 id) {
    u32 i;
    for (i = 0; i < gNumLightSets; i++) {
        if (id == gLightSets[i].mId) break;
    }
    return i != gNumLightSets ? &gLightSets[i] : nullptr;
}
