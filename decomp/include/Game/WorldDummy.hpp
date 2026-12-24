#pragma once

#include "Engine/Camera.hpp"
#include "Engine/Vec.hpp"
#include "Game/ParticleEmitter.hpp"
#include "Game/Stats.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// OBJWorldDummy: the object that stands for the ground, so that a ray that hits the ground hits an object too. What a hit
// leaves there depends on the mission: sparks, snow, or marks, dust and pieces, and a splash on water.
struct WorldDummy : WObject {
    typedef void (*HitEffect)(const HitInfo* hit, const Camera* camera, const Placement* place);

    HitEffect mHitEffect;           // +0xE0
};
CHECK_SIZEOF(WorldDummy, 0xE4);

struct WorldDummyState {
    ObjectId mId;
    void (*mHandler)(const HitInfo* hit);       // +0x04: gets every hit on the ground too, null for none
    f32 mLastMark;                  // +0x08: gGame.mTime then
    f32 mLastChunk;                 // +0x0C
};
CHECK_SIZEOF(WorldDummyState, 0x10);
extern WorldDummyState gWorldDummy;

bool WorldDummyOpen();                                      // for a level: makes the object
void WorldDummySetHandler(void (*handler)(const HitInfo* hit));     // who gets the hits: the rocks or the flocks
bool WorldDummyInit(WorldDummy* dummy);
void WorldDummyDestroy(WObject* object);
WObject* WorldDummyDelete(WObject* object, s16 how);
s32 WorldDummyDamage(WorldDummy* dummy, HitInfo* hit);      // -1

// Where the effects start: z back to where the shot came from. from: any axes, only to have some.
Placement* GroundHitPlace(Placement* out, const HitInfo* hit, const Camera* camera, const Placement* from);
void GroundHitDust(const HitInfo* hit);                     // a puff of smoke
bool GroundSprayMake(NewParticle* particle, f32 dt);        // makers for the emitters of the next one
void GroundHitSpray(const HitInfo* hit, const Camera* camera, const Placement* place);      // water; only near the camera
bool GroundSnowMake(NewParticle* particle, f32 dt);         // and of GroundHitSnow

// The missions' HitEffects
void GroundHitSparks(const HitInfo* hit, const Camera* camera, const Placement* place);
void GroundHitMetal(const HitInfo* hit, const Camera* camera, const Placement* place);      // a guess: missions 1 and 10
void GroundHitSnow(const HitInfo* hit, const Camera* camera, const Placement* place);
void GroundHitLand(const HitInfo* hit, const Camera* camera, const Placement* place);
