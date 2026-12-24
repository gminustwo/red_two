#pragma once

#include "Engine/AnimHandler.hpp"
#include "Engine/ModelPackage.hpp"
#include "Game/AiMoving.hpp"
#include "Game/AiObjects.hpp"
#include "Game/NewObject.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

struct FlockSpot;

// Soldiers and what moves like them; the game calls them blokes. The class names are the game's: OBJbloke is the part they all
// have, the others are in Game/ObjRebelTroopers.hpp and Game/ObjImperialTroopers.hpp.
//
// Only a few of them, near the camera, have a model. All others are flat pictures that turn to the camera, collected in lists
// and drawn at the end; members of a flock that have no object are drawn and shoot here too.

enum BlokeLook {
    kLookRebelSnow,
    kLookImperialSnow,
    kLookOfficer,
    kLookStorm,
    kLookRebelAssault,
    kLookRebelPilot,
    kLookTiePilot,
    kLookWomprat,
    kLookDancer,
    kNumLooks
};

// What GetAnims' list has, and the pictures
enum BlokeAnim {
    kBlokeWalks,
    kBlokeStands,
    kBlokeShoots,
    kNumBlokeAnims                  // before the first one
};

enum BlokeState {
    kBlokeMoving,
    kBlokeShooting,
    kNoBlokeState                   // ObjBloke::mNextState: none
};

struct ObjBloke : AiFiringObject {
    AnimHandler* mAnims;            // +0x1DC: null without a model
    AnimTrack* mTrack;
    AnimId mAnimId;                 // +0x1E4
    u8 mLook;                       // +0x1E8: a BlokeLook
    u8 mState;                      // +0x1E9
    u8 mNextState;                  // +0x1EA: once mStateWait is over
    Vec3 mLastFoot;                 // +0x1EC: where the last footprint was
    u8 mAnim;                       // +0x1F8: a BlokeAnim
    f32 mStateTime;                 // +0x1FC: seconds that he has been shooting
    f32 mFrame;                     // +0x200: of the animation, 0 to 16 for the pictures
    f32 mStateWait;                 // +0x204: seconds until mState may change
};
CHECK_OFFSETOF(ObjBloke, mLastFoot, 0x1EC);
CHECK_OFFSETOF(ObjBloke, mStateTime, 0x1FC);
CHECK_SIZEOF(ObjBloke, 0x208);

// The functions its table has after AiMovingFaceTable's.
struct BlokeFace;
struct BlokeFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0x94];
    s32 (*AnimEvent_)(BlokeFace*, AnimTrack* track, AnimEvent* event);     // +0x9C
    void (*GetMuzzle)(BlokeFace*, Vec3* out);   // +0xA0: in his own space; none here
    const AnimId* (*GetAnims)(BlokeFace*);      // +0xA4: BlokeAnims
    void (*PlayAnim)(BlokeFace*, s32 anim);     // +0xA8
    const char* (*GetModelName)(BlokeFace*);    // +0xAC: none here
    void (*Shoot)(BlokeFace*);                  // +0xB0
    void (*ShootSound)(BlokeFace*);
};
CHECK_OFFSETOF(BlokeFaceTable, AnimEvent_, 0x9C);
CHECK_SIZEOF(BlokeFaceTable, 0xB8);
struct BlokeFace {
    u8 x00_[0x80];
    BlokeFaceTable* mTable;
    u8 x84_[0x184];

    s32 AnimEvent_(AnimTrack* track, AnimEvent* event) { return mTable->AnimEvent_(this, track, event); }
    void GetMuzzle(Vec3* out) { mTable->GetMuzzle(this, out); }
    const AnimId* GetAnims() { return mTable->GetAnims(this); }
    void PlayAnim(s32 anim) { mTable->PlayAnim(this, anim); }
    const char* GetModelName() { return mTable->GetModelName(this); }
    void Shoot() { mTable->Shoot(this); }
    void ShootSound() { mTable->ShootSound(this); }
};
CHECK_SIZEOF(BlokeFace, sizeof(ObjBloke));

// A picture that stands for a soldier in this frame.
struct BlokePicture {
    Vec3 mPos;                      // where he stands
    Vec3 mDir;                      // +0x0C: where he looks
    f32 mWidth;                     // +0x18: of a column of the texture
    u8 mColumn;                     // +0x1C
    u8 mFrame;                      // +0x1D: added to the column
    u8 mAlpha;                      // +0x1E
    u8 mLook;                       // +0x1F: a BlokeLook; 0x80: with a shadow
};
CHECK_SIZEOF(BlokePicture, 0x20);

enum { kNumBlokeTextures = 2 * kNumLooks };     // for each look the one of walking and the one of standing and shooting

// For all kinds of soldiers. Load: names has the files of the animations, anims gets them; the pictures are loaded with every
// kind, their lists only with the first one. All Loads and Inits are true.
bool BlokesLoad(const char* setName, s32 numAnims, s32* set, AnimId* anims, const char* const* names);
void BlokesUnload(s32 set);
bool ObjBlokeInit(ObjBloke* bloke, u32 look, const LevelObject* record, s32 anim);
void ObjBlokeDestroy(ObjBloke* bloke);
ObjBloke* ObjBlokeDelete(ObjBloke* bloke, s16 how);
void ObjBlokeTakeModel(ObjBloke* bloke);                    // if he has none and there may be one more
s32 ObjBlokeOnAnimEvent(AnimTrack* track, AnimEvent* event);
s32 ObjBlokeAnimEvent(ObjBloke* bloke, AnimTrack* track, AnimEvent* event);
const AnimId* ObjBlokeGetAnims(ObjBloke* bloke);            // null
void ObjBlokeUpdate(ObjBloke* bloke);
void ObjBlokeUpdateAsleep(ObjBloke* bloke);
void ObjBlokePlayAnim(ObjBloke* bloke, s32 anim);
void ObjBlokeSetState(ObjBloke* bloke, s32 state);
void ObjBlokeDraw(ObjBloke* bloke, s32 pass);
// The picture of a flock's member without an object; around: added to its place, may be null.
void BlokeAddSpot(const FlockSpot* spot, const Vec3* around);
void BlokeAddPicture(const Vec3* pos, const Vec3* dir, u32 texture, u8 column, u8 frame, s32 alpha, u8 shadow, u8 look, f32 width);
void BlokePicturesDraw();
void BlokePicturesClear();
void ObjBlokeFire(ObjBloke* bloke, AiGun* gun);             // he begins to shoot
void ObjBlokeShoot(ObjBloke* bloke);
void ObjBlokeShootSound(ObjBloke* bloke);                   // nothing here
// A member of a flock without an object fires; gun: where from, in the space of place.
void BlokeSpotShoot(u8 look, const Placement* place, const Vec3* gun);
bool ObjBlokeFindSphere(ObjBloke* bloke, ObjectSphere* out);
const ObjectSphere* ObjBlokeGetSphere(ObjBloke* bloke);     // the last one that was asked for
bool ObjBlokeX2c(ObjBloke* bloke, Placement* out);          // the box around him: x30_ has its half sizes
bool ObjBlokeGetBox(ObjBloke* bloke, ModelCorners* out);    // in the level
void ObjBlokeDeathSound(ObjBloke* bloke);                   // nothing

extern const u32 lbl_7FDD7CE4[];                            // the table of OBJbloke

struct NewBloke : NewFiring {
    TABLE(NewBloke)
    u8 x1dc_[0x2C];

    NewBloke() { SET_TABLE(lbl_7FDD7CE4); }
};
CHECK_SIZEOF(NewBloke, sizeof(ObjBloke));

// What the kinds of soldiers do when they go: back to a plain OBJbloke, then what an AiFiringObject does.
static inline void CloseBloke(ObjectFront* bloke) {
    if (bloke) {
        bloke->mTable = lbl_7FDD7CE4;
        CloseFiringByCall(reinterpret_cast<AiFiringObject*>(bloke));
    }
}
