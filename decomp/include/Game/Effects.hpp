#pragma once

#include "Engine/Camera.hpp"
#include "Engine/Glide.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Vec.hpp"
#include "Game/MissionTables.hpp"
#include "Game/WObject.hpp"
#include "System/IndexList.hpp"
#include "types.h"

// What the effects share: opening, updating and drawing all of them, short lights, a flash over the whole screen, random
// directions, and the effects that stand in a level.

struct EffectLight {
    enum { kNone, kPoint, k2 };

    u32 mLights;            // the set of lights it is in, see LevelLights
    s32 x04_;
    Color mColor;           // +0x08
    Vec3 mPos;              // +0x0C
    f32 mRange;             // +0x18
    f32 mLeft;              // +0x1C: seconds
    f32 mHold;              // +0x20: it starts to fade when so much is left
    f32 mFade;              // +0x24: how long that takes
    Glide mStrength;        // +0x28
    u8 mKind;               // +0x48: only kPoint does anything
};
CHECK_SIZEOF(EffectLight, 0x4C);

struct Effects {
    enum { kNumLights = 64 };

    IndexList* mUsed;
    EffectLight* mLights;
    f32 mFlash;             // +0x08: seconds the flash stays
    Color mFlashColor;      // +0x0C
    u8 mBrightness;         // +0x10: of the picture, 255 for as it is
};
CHECK_SIZEOF(Effects, 0x14);

extern Effects gEffects;

void EffectsOpen();                                         // for the level
void EffectsResetWake();
void EffectsClose();
void EffectsAddLight(u32 lights, s32 r4, const Color* color, const Vec3* pos, f32 range, f32 hold, f32 fade);
void EffectsUpdateLights(f32 dt);
void EffectsClear();
void EffectsUpdate(f32 dt);
void EffectsDrawShadows(const Camera* camera);
void EffectsDraw(const Camera* camera);
void EffectsDarken();
void EffectsFlash(u8 r, u8 g, u8 b, f32 seconds);           // the whole screen in that color
void EffectsSetBrightness(u8 brightness);

void PlacementAlong(Placement* out, const Vec3* z, const Placement* from);     // z points there; from may be null
Placement* PlacementOnHit(Placement* out, const HitInfo* hit, bool spin);      // y away from what was hit
Vec3* RandomDirection(Vec3* out);                                       // 1 long
Vec3* RandomDirectionNear(Vec3* out, const Vec3* dir, f32 degrees);     // at most that far from dir, about each of two axes
Color* ColorBlend(Color* out, const Color* a, const Color* b, f32 part);  // between the two
Color* ColorBlendList(Color* out, const Color* colors, s32 count, bool around, s32 index, f32 part);     // from colors[index] on
StaticModel* EffectModelLoad(const char* name, bool changeMaterials, bool x400, bool x800);     // loads its files

struct EffectObject;
void EffectObjectAttach(EffectObject* effect, LevelObject* to);         // its place becomes one in that object's space
void EffectObjectsAttach();                                 // all of the level
void EffectObjectStart(const EffectObject* effect);         // smoke or fire on the object it belongs to
void ObjectBlowUp(WObject* object);                         // everything a large thing leaves: blast, fireballs, debris, a mark
