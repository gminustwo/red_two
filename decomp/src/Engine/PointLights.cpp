#include "Engine/PointLights.hpp"

#include "Engine/Geometry.hpp"
#include "Engine/LightSets.hpp"
#include "Engine/MainLight.hpp"
#include "Engine/Material.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelFrame.hpp"
#include "Engine/Renderer.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

enum { kMaxLights = 256, kMaxChosen = 8 };


PointLight* PointLightNew(u32 lights);
f32 PointLightFade(const Vec3* pos, f32* order, f32 range);
void PointLightSetColor(PointLight* light, const GXColor* color, f32 fade);
void SetRange(GXLightObj* light, f32 range);

GXLightObj* gLightObjects[3];                             // one for each of the renderer's buffers
u16 gLightsSent[kMaxChosen];                               // which light is in the chip, 0xFFFF for another one
PointLight gPointLights[kMaxLights];
u8 gLightOrder[kMaxLights];
u32 gChosenLights;                                         // bits
u32 gChosenPoints;                                   // those with a place
s32 lbl_800961B0;
s32 gMostLights;
volatile s32 gReservedLights;
f32 gLightFadeNear;                                           // lights fade from here
f32 gLightFadeFar;                                            // to here
f32 gLightFadeScale;
u32 gLightBuffer;
u32 gNumLightBuffers;
s32 gNumPointLights;

void fn_7FD2E6F8(f32 range, s32 buffers, s32 reserved) {
    gReservedLights = reserved;
    gLightBuffer = 0;
    gNumLightBuffers = buffers;
    gNumPointLights = 0;
    gMostLights = kMaxChosen - gReservedLights;
    for (u32 i = 0; i < gNumLightBuffers; i++) gLightObjects[i] = static_cast<GXLightObj*>(HeapAlloc(kMaxLights * sizeof(GXLightObj), 0));
    MemClear(gPointLights, sizeof(gPointLights));
    for (int i = 0; i < kMaxLights; i++) gPointLights[i].mIndex = i;
    gLightFadeNear = range;
    gLightFadeFar = 1.3f * range;
    gLightFadeScale = 1.0f / (gLightFadeFar - range);
    for (int i = 0; i < kMaxChosen; i++) gLightsSent[i] = 0xFFFF;
}

void fn_7FD2E900() { gNumPointLights = 0; }

const PointLight* fn_7FD2E90C(u32* count) {
    *count = gNumPointLights;
    return gPointLights;
}

void fn_7FD2E924() {
    s32 i;
    gLightBuffer = (gLightBuffer + 1) % gNumLightBuffers;
    if (gNumPointLights > 0) {
        const Mtx34* view;
        PointLight* light;
        GXLightObj* object = gLightObjects[gLightBuffer];
        light = gPointLights;
        view = fn_7FD33C40(lbl_80096200);
        for (i = 0; i < gNumPointLights; light++, object++, i++) {
            fn_80034264(object, light->mColor);
            switch (light->mKind) {
                case PointLight::kDirectional: {
                    Vec3 pos;
                    fn_7FC8FBEC(&light->mViewWay, view, &light->mWay);
                    VecScale(&pos, &light->mViewWay, -1e10f);
                    fn_80034164(object, pos.x, pos.y, pos.z);
                    fn_80033F14(object, 0.0f, 0);
                    fn_80034094(object, 0.0f, 0.0f, 0);
                    break;
                }
                case PointLight::kPoint:
                    fn_7FC8F9F0(&light->mViewPos, view, &light->mPos);
                    fn_80034164(object, light->mViewPos.x, light->mViewPos.y, light->mViewPos.z);
                    fn_80033F14(object, 0.0f, 0);
                    SetRange(object, light->mRange);
                    break;
                case PointLight::kCone:
                    fn_7FC8F9F0(&light->mViewPos, view, &light->mPos);
                    fn_7FC8FBEC(&light->mViewWay, view, &light->mWay);
                    fn_80034164(object, light->mViewPos.x, light->mViewPos.y, light->mViewPos.z);
                    fn_80034174(object, light->mViewWay.x, light->mViewWay.y, light->mViewWay.z);
                    fn_80033F14(object, light->mAngle, 2);
                    SetRange(object, light->mRange);
                    break;
            }
        }
        DCStoreRange(u32(gLightObjects[gLightBuffer]), gNumPointLights * sizeof(GXLightObj));
    }
    fn_80032738(0x18, gLightObjects[gLightBuffer], sizeof(GXLightObj));
    MemSet(gLightsSent, 0xFF, sizeof(gLightsSent));
    for (i = 0; i < gNumPointLights; i++) gLightOrder[i] = i;
    for (i = 0; i < gNumPointLights; i++) {
        for (s32 k = i + 1; k < gNumPointLights; k++) {
            if (gPointLights[gLightOrder[i]].mOrder > gPointLights[gLightOrder[k]].mOrder) {
                const u8 held = gLightOrder[i];
                gLightOrder[i] = gLightOrder[k];
                gLightOrder[k] = held;
            }
        }
    }
    fn_7FD2D7BC();
}

void fn_7FD2EBDC(s32 most) { gMostLights = most; }

void fn_7FD2EBE4(u32 lights, s32 flags, const GXColor* color, const Vec3* direction) {
    PointLight* light = PointLightNew(lights);
    if (light) {
        light->mKind = PointLight::kDirectional;
        light->mFlags = flags;
        light->mSets = lights;
        light->mOrder = 0.0f;
        light->mColor = *color;
        light->mWay = *direction;
    }
}

void fn_7FD2EC74(u32 lights, u32 flags, const GXColor* color, const Vec3* pos, f32 range) {
    f32 order;
    const f32 fade = PointLightFade(pos, &order, range);
    if (fade <= 0.0f) return;
    Vec3 middle;
    fn_7FC8F9F0(&middle, fn_7FD33C40(lbl_80096200), pos);
    if (!fn_7FD27E54(&middle, range)) return;
    if (!(flags & PointLight::kFirst)) {
        // One light for two that are close together.
        for (u32 i = 0; i < gNumPointLights; i++) {
            PointLight* other = &gPointLights[i];
            if (s32(flags) == other->mFlags && lights == other->mSets) {
                const f32 reach = other->mRange + range;
                if (!(VecDistanceSq(&other->mPos, pos) > reach * reach)) {
                    if (SphereOverlap(&other->mPos, pos, other->mRange, range) > 0.45f) {
                        const f32 sum = other->mRange + range;
                        const f32 part = range / sum;
                        const f32 rest = other->mRange / sum;
                        other->mColor.r = u8(fade * (color->r * part) + other->mColor.r * rest);
                        other->mColor.g = u8(fade * (color->g * part) + other->mColor.g * rest);
                        other->mColor.b = u8(fade * (color->b * part) + other->mColor.b * rest);
                        Vec3 between;
                        fn_7FC90B50(&between, &other->mPos, pos, rest);
                        const f32 toOther = fn_7FC90B08(&between, &other->mPos);
                        const f32 toThis = fn_7FC90B08(&between, pos);
                        if (toOther > toThis) {
                            other->mRange = toOther + other->mRange;
                        } else {
                            other->mRange = toThis + range;
                        }
                        other->mPos = between;
                        fn_7FD34378(lbl_80096200, &between, 3.5f * other->mRange);
                        return;
                    }
                }
            }
        }
    }
    PointLight* light = PointLightNew(lights);
    if (light) {
        light->mKind = PointLight::kPoint;
        light->mFlags = flags;
        light->mSets = lights;
        light->mOrder = order;
        light->mRange = range;
        light->mPos = *pos;
        PointLightSetColor(light, color, fade);
        if (light->mFlags & PointLight::kFirst) {
            if ((light->mOrder -= 500.0f) <= 0.0001f) light->mOrder = 0.0001f;
        }
        fn_7FD34378(lbl_80096200, pos, 3.5f * range);
    }
}

void fn_7FD2EFC0(u32 lights, u32 flags, const GXColor* color, const Vec3* pos, const Vec3* direction, f32 range, f32 angle) {
    f32 order;
    const f32 fade = PointLightFade(pos, &order, range);
    if (fade <= 0.0f) return;
    Vec3 middle;
    fn_7FC8F9F0(&middle, fn_7FD33C40(lbl_80096200), pos);
    if (!fn_7FD27E54(&middle, range)) return;
    PointLight* light = PointLightNew(lights);
    if (light) {
        light->mKind = PointLight::kCone;
        light->mFlags = flags;
        light->mSets = lights;
        light->mOrder = order;
        light->mRange = range;
        light->mAngle = angle;
        light->mPos = *pos;
        light->mWay = *direction;
        PointLightSetColor(light, color, fade);
        fn_7FD34378(lbl_80096200, pos, 3.5f * range);
    }
}

s32 fn_7FD2F0E4(s32 lights, Vec3* ways, GXColor* colors, u32 most) {
    s32 i;
    u32 found = 0;
    for (i = 0; i < gNumPointLights; i++) {
        const PointLight* light = &gPointLights[i];
        if (light->mKind == PointLight::kDirectional && (light->mSets & lights)) {
            *ways++ = light->mViewWay;
            *colors++ = light->mColor;
            if (++found == most) break;
        }
    }
    return found;
}

static inline bool Has(u32 flags, u32 which) { return flags & which; }

static inline void StartChoice() {
    gChosenPoints = 0;
    gChosenLights = 0;
    lbl_800961B0 = -1;
}

void fn_7FD2F168() {
    s32 i, n = 0;
    StartChoice();
    for (i = 0; i < gNumPointLights; i++) {
        const PointLight* light = &gPointLights[gLightOrder[i]];
        if ((light->mSets & lbl_8009619C) && light->mKind == PointLight::kDirectional) {
            if (light->mOrder > 0.0f) break;
            gChosenLights |= 1 << n;
            if (Has(light->mFlags, PointLight::kSun)) lbl_800961B0 = n;
            if (light->mIndex != gLightsSent[n]) {
                fn_800343D0(light->mIndex, 1 << n);
                gLightsSent[n] = light->mIndex;
            }
            if (++n >= gMostLights) break;
        }
    }
    fn_7FD2A4A0();
}

void fn_7FD2F26C(const Vec3* middle, f32 radius) {
    s32 i, n;
    StartChoice();
    n = 0;
    for (i = 0; i < gNumPointLights; i++) {
        const PointLight* light = &gPointLights[gLightOrder[i]];
        if (light->mSets & lbl_8009619C) {
            switch (light->mKind) {
                case PointLight::kPoint:
                case PointLight::kCone: {
                    const f32 distance = VecDistanceSq(middle, &light->mViewPos);
                    const f32 reach = radius + 3.5f * light->mRange;
                    if (distance >= reach * reach) continue;
                    gChosenPoints |= 1 << n;
                }
                case PointLight::kDirectional: {
                    if (Has(light->mFlags, PointLight::kSun)) lbl_800961B0 = n;
                    gChosenLights |= 1 << n;
                    if (light->mIndex != gLightsSent[n]) {
                        fn_800343D0(light->mIndex, 1 << n);
                        gLightsSent[n] = light->mIndex;
                    }
                    break;
                }
                default: continue;
            }
            if (++n >= gMostLights) break;
        }
    }
    fn_7FD2A4A0();
}

void fn_7FD2F3D4(const Mtx34* view) {
    Vec3 way;
    GXLightObj object;
    s32 i, n;
    StartChoice();
    MemClear(&object, sizeof(object));
    n = 0;
    for (i = 0; i < gNumPointLights; i++) {
        const PointLight* light = &gPointLights[gLightOrder[i]];
        if ((light->mSets & lbl_8009619C) && light->mKind == PointLight::kDirectional) {
            if (light->mOrder > 0.0f) break;
            gChosenLights |= 1 << n;
            if (Has(light->mFlags, PointLight::kSun)) lbl_800961B0 = n;
            fn_7FC8FBEC(&way, fn_7FD33C48(lbl_80096200), &light->mViewWay);
            fn_7FC8FBEC(&way, view, &way);
            VecScale(&way, &way, -1e10f);
            fn_80034164(&object, way.x, way.y, way.z);
            fn_80033F14(&object, 0.0f, 0);
            fn_80034094(&object, 0.0f, 0.0f, 0);
            fn_80034264(&object, light->mColor);
            fn_8003428C(&object, 1 << n);
            gLightsSent[n] = 0xFFFF;
            if (++n >= gMostLights) break;
        }
    }
    fn_7FD2A4A0();
}

PointLight* PointLightNew(u32 lights) {
    if (lights == 0) return nullptr;
    if (gNumPointLights == kMaxLights) return nullptr;
    return &gPointLights[gNumPointLights++];
}

// 1 near the camera, 0 far away.
f32 PointLightFade(const Vec3* pos, f32* order, f32 range) {
    const f32 distance = fn_7FC90B08(pos, fn_7FD33C50(lbl_80096200));
    f32 fade;
    if (distance <= gLightFadeNear) {
        fade = 1.0f;
    } else if (distance >= gLightFadeFar) {
        fade = 0.0f;
    } else {
        fade = 1.0f - gLightFadeScale * (distance - gLightFadeNear);
    }
    if ((*order = 1000.0f + distance - range) <= 0.0f) *order = 1e-7f;
    return fade;
}

void PointLightSetColor(PointLight* light, const GXColor* color, f32 fade) {
    if (fade < 1.0f) {
        light->mColor.r = u8(color->r * fade);
        light->mColor.g = u8(color->g * fade);
        light->mColor.b = u8(color->b * fade);
        light->mColor.a = 255;
    } else {
        light->mColor = *color;
    }
}

void SetRange(GXLightObj* light, f32 range) {
    f32 k0 = 0.35f, k1 = 0.0f, k2 = 0.5f / (0.125f * range * range);
    fn_80033F04(light, k0, k1, k2);
}
