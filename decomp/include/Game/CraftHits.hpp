#pragma once

#include "Game/CraftMove.hpp"
#include "types.h"

// What the base craft hits and what hits it: its collision spheres, the damage, and the way along what is in the way.
// Nearly all of it is in the table of virtual functions.

// The damage of each level of a hit, from the hardest one's: 0, 1/20, 3/20, 3/10, 1/2, 3/4 and all of it.
enum { kNumHitLevels = 7 };

// What the craft ran into so far in this frame.
struct CraftHitList {
    enum { kMax = 4 };

    u32 mCount;
    CraftHit mHits[kMax];

    u32 GetCount() const { return mCount; }
};
CHECK_SIZEOF(CraftHitList, 0x184);

f32 fn_7FC3B1A0(Craft* craft, u32 level);                   // the damage of that level; the craft is not used
s32 fn_7FC3B1B8(Craft* craft, f32 damage);                  // the highest level it reaches
void CraftSetHitDamages(Craft* craft);
void CraftSetEngines(Craft* craft);
f32 CraftEnginePos(Craft* craft, Vec3* out, u32 engine, const Placement* place, const Mtx34* m);
void CraftNoteEngines(Craft* craft, const Placement* place);
f32 CraftCrashShare(Craft* craft, const RayHit* hit);
f32 CraftCrashDamage(Craft* craft, const RayHit* hit);
f32 CraftDamageToOther(Craft* craft, const RayHit* hit);
bool CraftIsImmune(Craft* craft, const HitInfo* hit);
void CraftHitSparks(Craft* craft, const HitInfo* hit);
void CraftHitSound(const HitInfo* hit);
void CraftRumbleHit(Craft* craft, const HitInfo* hit);      // Game/CraftRumble.cpp
void CraftRumbleSetUp();
s32 CraftTakeHit(Craft* craft, const HitInfo* hit);
bool CraftTurnBy(Craft* craft, CraftForce* force, const Vec3* axis, f32 degrees);
void CraftFaceMove(Craft* craft, Vec4* unused, f32 most);
bool CraftCrash(Craft* craft, const RayHit* hit, bool hard);
bool CraftSweepLevel(Craft* craft, const Vec3* from, const Vec3* move, CraftHit* hit, f32 more);
bool CraftSweepOthers(Craft* craft, const Vec3* from, const Vec3* move, CraftHit* hit, f32 more);
bool CraftSweepSphere(Craft* craft, const Vec3* from, const Vec3* move, CraftHit* hit, f32 radius);
bool CraftSweep(Craft* craft, const Vec3* from, const Vec3* move, CraftHit* hit);
bool CraftSweepTurn(Craft* craft);
bool CraftSlide(Craft* craft);
Vec3 HitListVelocity(const CraftHitList* list, u32 index);  // of what that one is about; 0 for the ground
