#pragma once

#include "Game/HudSprite.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The sparks that run over what an ion cannon hit: an object of its own (the game's name for it: OBJfxIonSparks) draws the
// target's model once more, a little larger. The beams with the same look are here too.

enum IonLook {
    kIonBlue,                       // "weapons/ionSpark", a guess
    kIonGreen,                      // "weapons/ionSparkGrn"
    kIonTie,                        // "weapons/tieExploSpark"
    kNumIonLooks
};

struct IonSparks : WObject {
    enum { kKind = 0x39, kNumLayers = 5 };

    ObjectId mTarget;               // +0xE0
    u32 mLook;                      // +0xE4: an IonLook
    bool mUntilDead;                // +0xE8: they end when the target is destroyed, not only when it is gone
    Vec3 mAngles[kNumLayers];       // +0xEC: how each layer of the texture is turned; z isn't used
    Vec3 mSpeeds[kNumLayers];       // +0x128
    f32 mScaleX;                    // +0x164: of the texture; both flicker
    f32 mScaleY;
};
CHECK_OFFSETOF(IonSparks, mSpeeds, 0x128);
CHECK_SIZEOF(IonSparks, 0x16C);

struct IonBeam {
    Vec3 mFrom;
    Vec3 mTo;
    u8 mAlpha;                      // +0x18: 255 for the most it can have
};
CHECK_SIZEOF(IonBeam, 0x1C);

ObjectId IonSparksAdd(ObjectId target, u32 look, bool untilDead);
IonSparks* IonSparksNew();
void IonSparksDestroy(WObject* object);
WObject* IonSparksDelete(WObject* object, s16 how);
bool IonSparksInit(IonSparks* sparks, ObjectId target, u32 look, bool untilDead);
void IonSparksUpdate(IonSparks* sparks);
void IonSparksLoad();
void IonSparksUnload();
void IonSparksSetUpDraw(const Vec3* angles, f32 scaleX, f32 scaleY, u32 look);
void IonSparksDraw(IonSparks* sparks, s32 pass);
void IonBeamAdd(const Vec3* from, const Vec3* to, u8 alpha);    // for this frame
void IonBeamsDraw();
