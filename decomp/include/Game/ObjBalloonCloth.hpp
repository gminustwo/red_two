#pragma once

#include "Engine/Cloth.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The hull of a balloon at Cloud City once it was shot (the game's OBJballoonCloth): it falls, bounces once with an
// explosion, burns and lies there as a piece of cloth until its time is over. src/Game/ObjBalloonCloth.cpp.
struct ObjBalloonCloth : WObject {
    u32 xe0_;
    u32 xe4_;
    Cloth* mCloth;                  // +0xE8
    GameCollider* mGround;          // +0xEC: what it falls on; the cloth owns both
    CylinderCollider* mPole;        // +0xF0: stands in the middle, as wide as the cloth
    SphereForce* mBlast;            // +0xF4: blows the cloth up when it hits the ground
    f32 mBlastTime;                 // +0xF8: seconds left
    f32 mLife;                      // +0xFC
    Vec3 mBottom;                   // +0x100: from its middle
    bool mHit;                      // +0x10C: it was on the ground
    Vec3 mTop;                      // +0x110
    Mtx34** mBones;                 // +0x11C: of the model, for the particles
    Mtx34** mParents;               // +0x120: the bone that points at each of them; null for none
    ObjectId* mFires;               // +0x124
    u32 mNumFires;                  // +0x128
    u32* mPose;                     // +0x12C: a BonePose
};
CHECK_OFFSETOF(ObjBalloonCloth, mBottom, 0x100);
CHECK_OFFSETOF(ObjBalloonCloth, mPose, 0x12C);
CHECK_SIZEOF(ObjBalloonCloth, 0x130);

// The functions its table has where WObjectTable has others.
struct ObjBalloonClothFace;
struct ObjBalloonClothFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0x4C];
    bool (*Init)(ObjBalloonClothFace*);                         // +0x54: true
    void (*Close)(ObjBalloonClothFace*);                        // +0x58: what it owns
    void (*ToCraft)(ObjBalloonClothFace*);                      // +0x5C: starts again where the player is; for tests, a guess
    void (*Start)(ObjBalloonClothFace*, const Placement* place);    // +0x60
};
CHECK_OFFSETOF(ObjBalloonClothFaceTable, Start, 0x60);
struct ObjBalloonClothFace {
    u8 x00_[0x80];
    ObjBalloonClothFaceTable* mTable;
    u8 x84_[0xAC];

    bool Init() { return mTable->Init(this); }
    void Close() { mTable->Close(this); }
    void Start(const Placement* place) { mTable->Start(this, place); }
};
CHECK_SIZEOF(ObjBalloonClothFace, sizeof(ObjBalloonCloth));
inline ObjBalloonClothFace* ClothFace(ObjBalloonCloth* cloth) { return reinterpret_cast<ObjBalloonClothFace*>(cloth); }

ObjBalloonCloth* ObjBalloonClothDelete(ObjBalloonCloth* cloth, s16 how);
ObjBalloonCloth* ObjBalloonClothNew();
void ObjBalloonClothDestroy(ObjBalloonCloth* cloth);
bool ObjBalloonClothInit(ObjBalloonCloth* cloth);
void ObjBalloonClothLoad(ObjBalloonCloth* cloth);           // the model
void ObjBalloonClothStart(ObjBalloonCloth* cloth, const Placement* place);
void ObjBalloonClothClose(ObjBalloonCloth* cloth);
void ObjBalloonClothToCraft(ObjBalloonCloth* cloth);
void ObjBalloonClothUpdate(ObjBalloonCloth* cloth);
void ObjBalloonClothDraw(ObjBalloonCloth* cloth, s32 pass);
s32 ObjBalloonClothDamage(ObjBalloonCloth* cloth, HitInfo* hit);    // -1
void ObjBalloonClothMake(ObjBalloonCloth* cloth);           // the particles: three rows of five and one in the middle
void ObjBalloonClothFindBones(ObjBalloonCloth* cloth);      // and puts the particles there
void ObjBalloonClothHold(ObjBalloonCloth* cloth);           // the held particles follow the model
void ObjBalloonClothPose(ObjBalloonCloth* cloth);           // and the model follows the others
void ObjBalloonClothFire(ObjBalloonCloth* cloth);           // starts the fires
void ObjBalloonClothMoveFires(ObjBalloonCloth* cloth);
void ObjBalloonClothStopFires(ObjBalloonCloth* cloth);
