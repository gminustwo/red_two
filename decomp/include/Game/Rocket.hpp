#pragma once

#include "Game/CraftParts.hpp"
#include "Game/Ai.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The missiles in flight. The game's own names for these classes begin with WPN: WPNRocket, WPNProtonTorpedo,
// WPNHomingProtonTorpedo, WPNConcussionMissile, WPNHomingConcussionMissile, WPNClusterMissile and WPNHomingClusterMissile.
struct Rocket;
struct RocketTable {
    u8 x00_[8];
    Rocket* (*Delete)(Rocket*, s16 how);            // +0x08: the destructor; how > 0 frees the memory too
    u8 x0c_[0x44];
    void (*Destroy)(Rocket*);                       // +0x50
    void (*Start)(Rocket*);                         // +0x54: once it has its place
    void (*Steer)(Rocket*);                         // +0x58: before it moves
    void (*UpdateTrail)(Rocket*);                   // +0x5C
    void (*Hit)(Rocket*);                           // +0x60: it hit something; nothing here
    bool (*Split)(Rocket*);                         // +0x64: its time is over; false for no more than that
    void (*Release)(Rocket*, const Placement* place, const MissileTarget* target);      // +0x68: one of a cluster's
    const MissileTarget* (*FindTargets)(Rocket*);   // +0x6C: for all of them; may be null
};
CHECK_OFFSETOF(RocketTable, FindTargets, 0x6C);

// Begins like every WObject.
struct Rocket {
    u32 mFlags;
    u32 mFrame;
    s32 mSide;              // +0x08: the shooter's
    u32 mSlot;
    u32 mNode;
    ObjectId mId;           // +0x14
    u32 mNodes[12];
    s32 mKinds[12];
    u8 mPriority;
    u8 mNumLists;
    s16 mPaused;
    s16 x7c_;
    RocketTable* mTable;    // +0x80
    Placement mPlace;       // +0x84
    u32 mModel;
    f32 mDistance;          // +0xCC: from the camera
    Vec3 mToCamera;
    bool xdc_;
    s32 mDamage;            // +0xE0
    ObjectId mOwner;        // +0xE4: who fired it
    bool mHeld;             // +0xE8: it stands still, a guess: all it does is move its trail
    f32 mSplitTime;         // +0xEC: seconds until it splits, or is gone
    f32 mWarnTime;          // +0xF0: until the player is warned again
    f32 mPuffTime;          // +0xF4: since the last puff of smoke
    f32 mTimeLeft;          // +0xF8

    f32 GetSpeed() const { return mPlace.x3c_; }
    Rocket* Delete(s16 how) { return mTable->Delete(this, how); }
    void Start() { mTable->Start(this); }
    void Steer() { mTable->Steer(this); }
    void UpdateTrail() { mTable->UpdateTrail(this); }
    void Hit() { mTable->Hit(this); }
    bool Split() { return mTable->Split(this); }
    void Release(const Placement* place, const MissileTarget* target) { mTable->Release(this, place, target); }
    const MissileTarget* FindTargets() { return mTable->FindTargets(this); }
};
CHECK_OFFSETOF(Rocket, mTable, 0x80);
CHECK_OFFSETOF(Rocket, mDamage, 0xE0);
CHECK_SIZEOF(Rocket, 0xFC);

// What steers a missile to its target.
struct Homing : AiSeeker {
    f32 mTurnRate;          // +0x84: degrees a second
};
CHECK_SIZEOF(Homing, 0x88);

struct HomingTorpedo : Rocket {
    Homing mHoming;         // +0xFC
};
CHECK_SIZEOF(HomingTorpedo, 0x184);

struct Missile : Rocket {
    ObjectId mTrail;        // +0xFC
};
CHECK_SIZEOF(Missile, 0x100);

struct HomingMissile : Missile {
    Homing mHoming;         // +0x100
};
CHECK_SIZEOF(HomingMissile, 0x188);

struct Cluster : Missile {
    u8 mCount;              // +0x100: how many it becomes
};
CHECK_SIZEOF(Cluster, 0x104);

struct HomingCluster : Cluster {
    enum { kMax = 6 };

    MissileOrder mOrder;    // +0x104: for each of them
    s32 mKinds[3];          // +0x128: what they may fly to; ends with kNumObjectKinds
    MissileTarget mTargets[kMax];   // +0x134
};
CHECK_OFFSETOF(HomingCluster, mKinds, 0x128);
CHECK_OFFSETOF(HomingCluster, mTargets, 0x134);
CHECK_SIZEOF(HomingCluster, 0x164);

// src/Game/Homing.cpp
void fn_7FC6CBD0(Homing* homing, WObject* object, s32 bone, const LevelObject* record);
bool fn_7FC6CC08(Homing* homing);                               // turns the missile; false without a target

// speed: units a second. nsf: for the light of the start.
bool RocketInit(Rocket* rocket, const Placement* muzzle, f32 speed, s32 damage, ObjectId owner);
void RocketStart(Rocket* rocket);
void RocketUpdate(Rocket* rocket);
void RocketHit(Rocket* rocket);
void RocketUpdateTrail(Rocket* rocket);
void RocketSteer(Rocket* rocket);
bool RocketSplit(Rocket* rocket);
void RocketSetHeld(Rocket* rocket, bool held);
Rocket* RocketDelete(Rocket* rocket, s16 how);

void TorpedoDestroy(Rocket* torpedo);
Rocket* TorpedoDelete(Rocket* torpedo, s16 how);
Rocket* TorpedoFire(const Placement* muzzle, f32 speed, s32 damage, ObjectId owner, bool nsf);
void TorpedoModelLoad();
void TorpedoModelUnload();
void TorpedoUpdate(Rocket* torpedo);
void TorpedoDraw(Rocket* torpedo, s32 pass);
void TorpedoUpdateTrail(Rocket* torpedo);

void HomingTorpedoDestroy(HomingTorpedo* torpedo);
HomingTorpedo* HomingTorpedoDelete(HomingTorpedo* torpedo, s16 how);
void HomingTorpedoStart(HomingTorpedo* torpedo);
void HomingTorpedoSteer(HomingTorpedo* torpedo);
HomingTorpedo* HomingTorpedoFire(const Placement* muzzle, f32 speed, s32 damage, ObjectId owner,
                                 const MissileOrder* order, bool nsf);

void MissileDestroy(Missile* missile);
Missile* MissileDelete(Missile* missile, s16 how);
Missile* MissileFire(const Placement* muzzle, f32 speed, s32 damage, ObjectId owner);
void MissileModelLoad();
void MissileModelUnload();
void MissileDraw(Missile* missile, s32 pass);
void MissileUpdateTrail(Missile* missile);

void HomingMissileDestroy(HomingMissile* missile);
HomingMissile* HomingMissileDelete(HomingMissile* missile, s16 how);
bool HomingMissileInit(HomingMissile* missile, const Placement* muzzle, f32 speed, s32 damage, ObjectId owner,
                       const MissileOrder* order);
void HomingMissileStart(HomingMissile* missile);
void HomingMissileSteer(HomingMissile* missile);
HomingMissile* HomingMissileFire(const Placement* muzzle, f32 speed, s32 damage, ObjectId owner,
                                 const MissileOrder* order);

void ClusterDestroy(Cluster* cluster);
Cluster* ClusterDelete(Cluster* cluster, s16 how);
bool ClusterSplit(Cluster* cluster);
const MissileTarget* ClusterFindTargets(Cluster* cluster);
void ClusterRelease(Cluster* cluster, const Placement* place, const MissileTarget* target);
Cluster* ClusterFire(const Placement* muzzle, f32 speed, s32 damage, ObjectId owner);

void HomingClusterDestroy(HomingCluster* cluster);
HomingCluster* HomingClusterDelete(HomingCluster* cluster, s16 how);
const MissileTarget* HomingClusterFindTargets(HomingCluster* cluster);
void HomingClusterRelease(HomingCluster* cluster, const Placement* place, const MissileTarget* target);
HomingCluster* HomingClusterFire(const Placement* muzzle, f32 speed, s32 damage, ObjectId owner,
                                 const MissileOrder* order);
