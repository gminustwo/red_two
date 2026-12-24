#pragma once

#include "Engine/Physics.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"           // Placement
#include "Game/WObject.hpp"
#include "types.h"

// The cable of the snowspeeder that trips the walkers (OBJtowCable), and the one of the others that do so in the background
// (OBJminiTowCable). It is a cloth of one thread: a row of particles, each tied to the next by a spring. One after another
// comes out of the gun as the craft flies away from the last. The first is tied to one of the walker's eight points, 0 to 3
// around it at its feet and 4 to 7 above them; three times around its legs in one direction and it falls.

struct Cloth;
struct TowCable;
struct TowCableTable {
    const TypeInfo* mType;
    s32 mOffset;
    TowCable* (*Delete)(TowCable*, s16 how);        // +0x08
    void (*Update)(TowCable*);
    void (*UpdateAsleep)(TowCable*);
    void (*Draw)(TowCable*, s32 pass);              // +0x14
    u8 x18_[0x2C];
    bool (*Hide)(TowCable*, bool hide);             // +0x44: true
    u8 x48_[8];
    void (*Destroy)(TowCable*);                     // +0x50
    bool (*Init)(TowCable*);                        // +0x54: from here on only cables have them; true
    void (*Close)(TowCable*);
    void (*Reset)(TowCable*);                       // +0x5C: it is in again
    void (*Make)(TowCable*);                        // +0x60: the particles, springs and what they hit
    ObjectId (*FindTarget)(TowCable*);              // +0x64: the nearest walker, or kNoObject
    void (*Tie)(TowCable*, u32 particle, s32 point);        // +0x68: to a point of the walker
    void (*MoveTied)(TowCable*);                    // +0x6C: with the walker
    void (*Start)(TowCable*, ObjectId target, s32 point);   // +0x70
    void (*End)(TowCable*, bool tripped);           // +0x74
    bool (*WantsMore)(TowCable*);                   // +0x78: the last particle is far enough from the gun for the next one
    void (*AddParticle)(TowCable*);                 // +0x7C: lets the next one out
    void (*MoveColliders)(TowCable*);               // +0x80: with the walker
    void (*GetAngles)(TowCable*, Vec3* degrees);    // +0x84: for the gun it hangs on; z is 0
    void (*LoadTexture)(TowCable*);                 // +0x88
    u32 (*GetMost)(TowCable*);                      // +0x8C: the most particles
    u32 (*GetCount)(TowCable*);                     // +0x90: the ones that are out
    f32 (*GetLength)(TowCable*);                    // +0x94: from one to the next
    u32 (*GetNumSprings)(TowCable*);                // +0x98
    Placement* (*GetPlace)(TowCable*);              // +0x9C: the gun's
    Placement* (*GetLastPlace)(TowCable*);          // +0xA0: a frame ago
    bool (*IsLow)(TowCable*);                       // +0xA4: the gun is below the walker's body
    bool (*IsGoingRound)(TowCable*);                // +0xA8: false if it left the walker or turned back; counts the rounds
    void (*Step)(TowCable*);                        // +0xAC
    void (*StartView)(TowCable*);                   // +0xB0
    void (*UpdateView)(TowCable*);                  // +0xB4
    void (*EndView)(TowCable*, bool atOnce);        // +0xB8
    bool (*IsLettingGo)(TowCable*);                 // +0xBC: the walker falls
    void (*Trip)(TowCable*);                        // +0xC0: the camera looks at the falling walker
    void (*LettingGo)(TowCable*);                   // +0xC4: a frame of that
    void (*LetGoEnd)(TowCable*);                    // +0xC8: back to the craft
    void (*Tow)(TowCable*, ObjectId target, s32 point);     // +0xCC: Start, and the first particles up to the gun
};
CHECK_OFFSETOF(TowCableTable, Hide, 0x44);
CHECK_OFFSETOF(TowCableTable, Destroy, 0x50);
CHECK_OFFSETOF(TowCableTable, Tow, 0xCC);

struct TowCable {
    enum { kNumLegs = 4 };
    enum { kOut = 1, kFlag2 = 2 };                  // mState

    u8 x00_[0x14];
    ObjectId mId;                   // +0x14
    u8 x18_[0x68];
    TowCableTable* mTable;          // +0x80
    Placement mPlace;               // +0x84: the craft's
    u32 mModel;                     // +0xC8: 0
    u8 xcc_[0x14];
    u32 xe0_;                       // 0
    bool mHidden;                   // +0xE4
    u32 mState;                     // +0xE8
    Cloth* mCloth;
    GameCollider* mGround;          // +0xF0
    CylinderCollider* mBody;        // +0xF4: the walker's, but nothing makes it
    CylinderCollider* mLegs[kNumLegs];      // +0xF8
    f32 mTime;                      // +0x108: seconds it is out
    u32 mMost;                      // +0x10C
    u32 mCount;                     // +0x110
    f32 mLength;                    // +0x114: from one particle to the next
    f32 mRange;                     // +0x118: from the walker's points to where the craft has to be
    ObjectId mTarget;               // +0x11C
    s32* mTied;                     // +0x120: the point each particle is tied to, -1 for none
    SpringForce** mSprings;         // +0x124: the first is between the first two particles
    u32 mNumSprings;                // +0x128
    struct TowCableUser {
        u8 x00_[8];
        ObjectId mTarget;           // +0x08: the same as the cable's
    } *x12c_;                       // nothing sets it
    Vec3 mLast;                     // +0x130: where the last particle came out
    Placement mLastPlace;           // +0x13C: the gun's
    u32 mRounds;                    // +0x180
    s32 mDirection;                 // +0x184: 1 or -1; 0 until it is clear
    s32 mPoint;                     // +0x188: the walker's that it was at last, 0 to 3
    s32 mFirstPoint;                // +0x18C
    f32 mLetGoTime;                 // +0x190: seconds left

    ObjectId GetId() const { return mId; }

    void Draw(s32 pass) { mTable->Draw(this, pass); }
    bool Init() { return mTable->Init(this); }
    void Close() { mTable->Close(this); }
    void Reset() { mTable->Reset(this); }
    void Make() { mTable->Make(this); }
    ObjectId FindTarget() { return mTable->FindTarget(this); }
    void Tie(u32 particle, s32 point) { mTable->Tie(this, particle, point); }
    void MoveTied() { mTable->MoveTied(this); }
    void Start(ObjectId target, s32 point) { mTable->Start(this, target, point); }
    void End(bool tripped) { mTable->End(this, tripped); }
    bool WantsMore() { return mTable->WantsMore(this); }
    void AddParticle() { mTable->AddParticle(this); }
    void MoveColliders() { mTable->MoveColliders(this); }
    void GetAngles(Vec3* degrees) { mTable->GetAngles(this, degrees); }
    void LoadTexture() { mTable->LoadTexture(this); }
    u32 GetMost() { return mTable->GetMost(this); }
    u32 GetCount() { return mTable->GetCount(this); }
    f32 GetLength() { return mTable->GetLength(this); }
    u32 GetNumSprings() { return mTable->GetNumSprings(this); }
    Placement* GetPlace() { return mTable->GetPlace(this); }
    bool IsLow() { return mTable->IsLow(this); }
    bool IsGoingRound() { return mTable->IsGoingRound(this); }
    void Step() { mTable->Step(this); }
    void StartView() { mTable->StartView(this); }
    void UpdateView() { mTable->UpdateView(this); }
    void EndView(bool atOnce) { mTable->EndView(this, atOnce); }
    bool IsLettingGo() { return mTable->IsLettingGo(this); }
    void Trip() { mTable->Trip(this); }
    void LettingGo() { mTable->LettingGo(this); }
    void LetGoEnd() { mTable->LetGoEnd(this); }
    void Tow(ObjectId target, s32 point) { mTable->Tow(this, target, point); }
};
CHECK_OFFSETOF(TowCable, mTable, 0x80);
CHECK_OFFSETOF(TowCable, mPlace, 0x84);
CHECK_OFFSETOF(TowCable, mHidden, 0xE4);
CHECK_OFFSETOF(TowCable, mState, 0xE8);
CHECK_OFFSETOF(TowCable, mTime, 0x108);
CHECK_OFFSETOF(TowCable, mTarget, 0x11C);
CHECK_OFFSETOF(TowCable, mLast, 0x130);
CHECK_OFFSETOF(TowCable, mRounds, 0x180);
CHECK_SIZEOF(TowCable, 0x194);

// The same between any object and a walker, without a camera.
struct MiniTowCable : TowCable {
    ObjectId mOwner;                // +0x194
    u32 mBone;                      // +0x198: of the owner, where the gun is
    bool mLettingGo;                // +0x19C
};
CHECK_SIZEOF(MiniTowCable, 0x1A0);

Placement* TowCableGetPlace(TowCable* cable);
TowCable* TowCableDelete(TowCable* cable, s16 how);
bool TowCableInit(TowCable* cable);
void TowCableClose(TowCable* cable);
void TowCableReset(TowCable* cable);
u32 TowCableGetNumSprings(TowCable* cable);
u32 TowCableGetMost(TowCable* cable);
void TowCableMake(TowCable* cable);
f32 TowCableGetLength(TowCable* cable);
void TowCableLoadTexture(TowCable* cable);
TowCable* TowCableNew();
void TowCableDestroy(TowCable* cable);
void TowCableMoveColliders(TowCable* cable);
ObjectId TowCableFindTarget(TowCable* cable);
void TowCableTow(TowCable* cable, ObjectId target, s32 point);
u32 TowCableGetCount(TowCable* cable);
void TowCableTie(TowCable* cable, u32 particle, s32 point);
void TowCableMoveTied(TowCable* cable);
void TowCableStart(TowCable* cable, ObjectId target, s32 point);
void TowCableEnd(TowCable* cable, bool tripped);
bool TowCableIsLow(TowCable* cable);
bool TowCableIsGoingRound(TowCable* cable);
bool TowCableWantsMore(TowCable* cable);
void TowCableAddParticle(TowCable* cable);
void TowCableTrip(TowCable* cable);
void TowCableLettingGo(TowCable* cable);
void TowCableLetGoEnd(TowCable* cable);
void TowCableStep(TowCable* cable);
void TowCableUpdate(TowCable* cable);
bool TowCableIsLettingGo(TowCable* cable);
void TowCableGetAngles(TowCable* cable, Vec3* degrees);
void TowCableDraw(TowCable* cable, s32 pass);
void TowCableStartView(TowCable* cable);
void TowCableUpdateView(TowCable* cable);
void TowCableEndView(TowCable* cable, bool atOnce);
void TowCableDrawStart(TowCable* cable);
void TowCableDrawEnd(TowCable* cable);                      // nothing
void TowCableDrawLines(TowCable* cable);
Placement* TowCableGetLastPlace(TowCable* cable);
bool TowCableHide(TowCable* cable, bool hide);

Placement* MiniTowCableGetPlace(MiniTowCable* cable);
MiniTowCable* MiniTowCableDelete(MiniTowCable* cable, s16 how);
MiniTowCable* MiniTowCableNew();
void MiniTowCableDestroy(MiniTowCable* cable);
void MiniTowCableReset(MiniTowCable* cable);
void MiniTowCableStart(MiniTowCable* cable, ObjectId target, s32 point);
void MiniTowCableEnd(MiniTowCable* cable, bool tripped);
void MiniTowCableUpdate(MiniTowCable* cable);
// bone: -1 for the usual one; target: kNoObject for the nearest walker; point: -1 for its nearest point
void MiniTowCableTow(MiniTowCable* cable, ObjectId owner, ObjectId target, u32 bone, s32 point);
bool MiniTowCableHide(MiniTowCable* cable, bool hide);
bool MiniTowCableIsLettingGo(MiniTowCable* cable);
