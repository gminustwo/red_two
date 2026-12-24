#include "Game/GlowLights.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Renderer.hpp"
#include "Game/Flares.hpp"
#include "Game/HudSprite.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Sdk/GX.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"

struct Glow {
    Vec3 mPos;
    f32 mBrightness;
    f32 mSize;                      // +0x10: half
};
CHECK_SIZEOF(Glow, 0x14);

struct GlowBeam {
    Vec3 mPos;
    Vec3 mDir;
    f32 mLength;                    // +0x18
    f32 mSize;
    f32 mSpread;                    // +0x20
    f32 mBrightness;
};
CHECK_SIZEOF(GlowBeam, 0x28);

enum { kMostGlows = 200, kMostGlowBeams = 32 };

HudSprite gGlowSprites[kNumGlowColors];
HudSprite gGlowBeamSprite;
u16* gGlowLists[kNumGlowColors];
u16 gGlowListCounts[kNumGlowColors];

Glow* gGlows;
u16 gNumGlows;
u16 gNumGlowBeams;
GlowBeam* gGlowBeams;

static const char* kGlowNames[kNumGlowColors] = {"glw/blgWhite", "glw/blgBlue", "glw/blgGreen", "glw/blgRed", "glw/blgYellow"};
GXColor gGlowBeamColor = {255, 255, 255, 255};

void GlowLightsOpen(GlowLights* lights) {
    if (lights->mReady) return;
    u32 count;
    u32 alike;
    const GlowGroup* groups = lights->GetGroups(&count);
    for (u32 i = 0; i < count; i++) {
        bool isOn;
        lights->mStates[i] = static_cast<GlowState*>(MemNewArray(groups[i].mCount * sizeof(GlowState)));
        switch (groups[i].mMode) {
        case kGlowBlinkOn:
            for (u32 n = 0; n < groups[i].mCount; n++) {
                lights->mStates[i][n].mPhase = kGlowOn;
                lights->mStates[i][n].mLevel = 1.0f;
                lights->mStates[i][n].mTime = groups[i].mOnTime - groups[i].mStart;
            }
            break;
        case kGlowBlinkOff:
            for (u32 n = 0; n < groups[i].mCount; n++) {
                lights->mStates[i][n].mPhase = kGlowOff;
                lights->mStates[i][n].mLevel = 0.0f;
                lights->mStates[i][n].mTime = groups[i].mOffTime - groups[i].mStart;
            }
            break;
        case kGlowBlinkRandom:
            alike = 1;
        random:
            for (u32 n = 0; n < groups[i].mCount; n++) {
                if (n % alike == 0) isOn = s32(Random() & 0xFFFF) < 0x8000;
                if (isOn) {
                    lights->mStates[i][n].mPhase = kGlowOn;
                    lights->mStates[i][n].mLevel = 1.0f;
                    lights->mStates[i][n].mTime = groups[i].mOnTime - groups[i].mStart;
                } else {
                    lights->mStates[i][n].mPhase = kGlowOff;
                    lights->mStates[i][n].mLevel = 0.0f;
                    lights->mStates[i][n].mTime = groups[i].mOffTime - groups[i].mStart;
                }
            }
            break;
        case kGlowBlinkPairs:
            alike = 2;
            goto random;
        case kGlowSteady:
        case kGlowBeam:
            for (u32 n = 0; n < groups[i].mCount; n++) lights->mStates[i][n].mLevel = 1.0f;
            break;
        }
    }
    lights->mBeamLength = 40.0f;
    lights->mBeamSpread = 0.2f;
    lights->mReady = true;
}

void GlowLightsClose(GlowLights* lights) {
    if (!lights->mReady) return;
    u32 count;
    lights->GetGroups(&count);
    for (u32 i = 0; i < count; i++) MemDeleteArray(lights->mStates[i]);
    lights->mReady = false;
}

static inline void Blink(GlowState* state, const GlowGroup* group) {
    switch (state->mPhase) {
    case kGlowOff:
        state->mTime -= gObjectDelta;
        if (state->mTime <= 0.0f) {
            state->mTime += group->mFadeInTime;
            state->mPhase = kGlowFadeIn;
        }
        break;
    case kGlowFadeIn:
        state->mTime -= gObjectDelta;
        if (state->mTime <= 0.0f) {
            state->mTime += group->mOnTime;
            state->mLevel = 1.0f;
            state->mPhase = kGlowOn;
        } else {
            state->mLevel = 1.0f - state->mTime / group->mFadeInTime;
        }
        break;
    case kGlowOn:
        state->mTime -= gObjectDelta;
        if (state->mTime <= 0.0f) {
            state->mTime += group->mFadeOutTime;
            state->mPhase = kGlowFadeOut;
        }
        break;
    case kGlowFadeOut:
        state->mTime -= gObjectDelta;
        if (state->mTime <= 0.0f) {
            state->mTime += group->mOffTime;
            state->mLevel = 0.0f;
            state->mPhase = kGlowOff;
        } else {
            state->mLevel = state->mTime / group->mFadeOutTime;
        }
        break;
    }
}

void GlowLightsUpdate(GlowLights* lights, const WObject* owner) {
    if (owner->mModel && owner->xdc_) {
        u32 count;
        const GlowGroup* groups = lights->GetGroups(&count);
        for (u32 i = 0; i < count; i++) {
            const GlowGroup* group = &groups[i];
            GlowState* state = lights->mStates[i];
            const u32* bones = lights->GetBones(i);
            for (u32 n = 0; n < group->mCount; n++, state++) {
                if (group->mMode != kGlowSteady && group->mMode != kGlowBeam) Blink(state, group);
                f32 brightness;
                Placement place;
                ModelBonePlace(&place, owner->mModel, &owner->mPlace, bones[n]);
                Vec3 toCamera;
                VecSub(&toCamera, &gObjectCamera->mPlace.mPos, &place.mPos);
                const f32 distanceSq = VecLengthSq(&toCamera);
                if (distanceSq <= 5000.0f * 5000.0f) {
                    fn_7FC90D24(&toCamera);
                    if (-1.0f != group->mCone) {
                        const f32 cosine = VecDot(&toCamera, &place.mAxis.z);
                        if (cosine >= group->mCone)
                            brightness = FAtMost(5.0f * (cosine - group->mCone), 1.0f);
                        else
                            brightness = 0.0f;
                    } else {
                        brightness = 1.0f;
                    }
                    if (group->mMode == kGlowBeam && gNumGlowBeams < kMostGlowBeams) {
                        const f32 cosine = VecDot(&toCamera, &place.mAxis.z);
                        if (cosine > 0.92f && distanceSq < 0.75f * (lights->mBeamLength * lights->mBeamLength)) GlareAdd(0.25f);
                        // It fades when it is looked at from the end.
                        const f32 part = 1.0f - FClamp(10.0f * (FAbs(cosine) - 0.9f), 0.0f, 1.0f);
                        if (0.0f != part) {
                            GlowBeam* beam = &gGlowBeams[gNumGlowBeams++];
                            beam->mPos = place.mPos;
                            beam->mDir = place.mAxis.z;
                            beam->mLength = lights->mBeamLength;
                            beam->mSize = 0.18f * group->mSize;
                            beam->mSpread = lights->mBeamSpread;
                            beam->mBrightness = part * (state->mLevel * group->mBrightness);
                        }
                    }
                    if (0.0f != brightness) {
                        brightness *= group->mBrightness * state->mLevel;
                        if (0.0f != brightness && gNumGlows < kMostGlows) {
                            gGlowLists[group->mColor][gGlowListCounts[group->mColor]++] = gNumGlows;
                            Glow* glow = &gGlows[gNumGlows++];
                            VecAddScaled(&glow->mPos, &place.mPos, &toCamera, group->mTowardsCamera);
                            glow->mBrightness = brightness;
                            // The farther the larger
                            const f32 larger = FClamp(0.001f * (fn_7FC8E954(distanceSq) - 100.0f), 0.0f, 4.0f);
                            glow->mSize = 0.5f * group->mSize * (1.0f + larger);
                        }
                    }
                }
            }
        }
    }
}

void GlowsDraw() {
    if (gNumGlows == 0) return;
    fn_7FD33BDC(lbl_80096200);
    fn_80036468(0, 15, 3, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 7, 7, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0, 0, 255);
    fn_800327D4(0, 1, 4, 0x3C, 0, 0x7D);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 1, 1, 0);
    fn_800370F8(1, 3, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80036C8C(1);
    fn_80032AA4(1);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 3, 8);
    fn_8003785C(0x3C);
for (u8 i = 0; i < kNumGlowColors; i++) {
        if (gGlowListCounts[i] == 0) continue;
        HudSprite* sprite = &gGlowSprites[i];
        fn_80035284(&sprite->mTexture, 0);
        for (u8 n = 0; n < gGlowListCounts[i]; n++) {
            const Glow* glow = &gGlows[gGlowLists[i][n]];
            Vec3 pos;
            fn_7FC8F9F0(&pos, &gObjectCamera->mWorld, &glow->mPos);
            GXColor color;
            color.a = u8(255.0f * glow->mBrightness);
            fn_800366EC(1, color);
            fn_80037BB4(0);
            fn_80033130(0x80, 0, 4);
            const f32 size = glow->mSize;
            GXPosition3f32(pos.x - size, pos.y + size, pos.z);
            GXTexCoord2u16(4, 4);
            GXPosition3f32(pos.x + size, pos.y + size, pos.z);
            GXTexCoord2u16(252, 4);
            GXPosition3f32(pos.x + size, pos.y - size, pos.z);
            GXTexCoord2u16(252, 252);
            GXPosition3f32(pos.x - size, pos.y - size, pos.z);
            GXTexCoord2u16(4, 252);
        }
        gGlowListCounts[i] = 0;
    }
    gNumGlows = 0;
}

void GlowBeamsDraw() {
    if (gNumGlowBeams == 0) return;
    fn_7FD33BDC(lbl_80096200);
    fn_80036468(0, 15, 8, 10, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 7, 7, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0, 0, 0);
    fn_800327D4(0, 1, 4, 0x3C, 0, 0x7D);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 1, 1, 0);
    fn_800370F8(1, 3, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_80034614(0, gGlowBeamColor);
    fn_800347C8(0, 1, 1, 0, 0, 2, 1);
    fn_8003477C(1);
    fn_80036C8C(1);
    fn_80032AA4(1);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(11, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 11, 0, 0, 0);
    fn_80032340(0, 13, 1, 3, 8);
    fn_8003785C(0x3C);
    fn_80035284(&gGlowBeamSprite.mTexture, 0);
    fn_80037BB4(0);
    const Mtx34* view = &gObjectCamera->mWorld;
    for (u16 i = 0; i < gNumGlowBeams; i++) {
        const GlowBeam* beam = &gGlowBeams[i];
        Vec3 pos, end, side, wide, dir;
        fn_7FC8F9F0(&pos, view, &beam->mPos);
        fn_7FC8FBEC(&dir, view, &beam->mDir);
        VecAddScaled(&end, &pos, &dir, beam->mLength);
        fn_7FC8FC40(&side, &dir, &pos);
        side.z = 0.0f;
        fn_7FC90D24(&side);
        wide.x = (side.x *= beam->mSize) * (1.0f + beam->mLength * beam->mSpread);
        wide.y = (side.y *= beam->mSize) * (1.0f + beam->mLength * beam->mSpread);
        const s32 level = s32(63.0f * beam->mBrightness);
        const u16 color = (level << 10 & 0xF800) | u16(level) << 5 | u16(level) >> 1;
        fn_80033130(0x98, 0, 5);
        GXPosition3f32(end.x - wide.x, end.y - wide.y, end.z);
        GXColor1u16(0);
        GXTexCoord2u16(4, 256);
        GXPosition3f32(pos.x - side.x, pos.y - side.y, pos.z);
        GXColor1u16(color);
        GXTexCoord2u16(4, 0);
        GXPosition3f32(end.x, end.y, end.z);
        GXColor1u16(0);
        GXTexCoord2u16(128, 256);
        GXPosition3f32(pos.x + side.x, pos.y + side.y, pos.z);
        GXColor1u16(color);
        GXTexCoord2u16(252, 0);
        GXPosition3f32(end.x + wide.x, end.y + wide.y, end.z);
        GXColor1u16(0);
        GXTexCoord2u16(252, 256);
    }
    gNumGlowBeams = 0;
}

static inline void KeepPixels(HudSprite* sprite) { sprite->mFlags |= HudSprite::kKeepPixels; }

static inline void LoadColors() {
    for (int i = 0; u8(i) < kNumGlowColors; i++) {
        gGlowLists[i] = static_cast<u16*>(MemNewArray(kMostGlows * sizeof(u16)));
        gGlowListCounts[i] = 0;
        fn_7FC6910C(&gGlowSprites[i], fn_7FD5A8A4(kGlowNames[i], nullptr), true, 0);
        KeepPixels(&gGlowSprites[i]);
    }
}

static inline void FreeColors() {
    for (int i = 0; u8(i) < kNumGlowColors; i++) {
        fn_7FC69254(&gGlowSprites[i]);
        MemDeleteArray(gGlowLists[i]);
    }
}

void GlowFilesLoad() {
    gGlows = static_cast<Glow*>(MemNewArray(kMostGlows * sizeof(Glow)));
    LoadColors();
    gNumGlows = 0;
    gGlowBeams = static_cast<GlowBeam*>(MemNewArray(kMostGlowBeams * sizeof(GlowBeam)));
    gNumGlowBeams = 0;
    fn_7FC6910C(&gGlowBeamSprite, fn_7FD5A8A4("glw/spot", nullptr), true, 0);
    KeepPixels(&gGlowBeamSprite);
}

void GlowFilesFree() {
    MemDeleteArray(gGlows);
    FreeColors();
    fn_7FC69254(&gGlowBeamSprite);
    MemDeleteArray(gGlowBeams);
}

void GlowsAndBeamsDraw() {
    GlowBeamsDraw();
    GlowsDraw();
}
