#pragma once

#include "Game/CameraView.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftForce.hpp"
#include "types.h"

// How the base craft turns and goes each frame, and the forces that work on it.
// What it hit: mPart is how much of the way there is before it, 0 to 1.
struct CraftHit : RayHit {};
CHECK_SIZEOF(CraftHit, 0x60);

void CraftStep(Craft* craft);                                       // one frame along its velocity
void CraftClearTurns(Craft* craft);
void CraftLimitTurn(Craft* craft);                                  // leaves out tiny turns and those over the limits
bool CraftAddForce(Craft* craft, const CraftForce* force);          // copies it; false if there are 5
void CraftDropForce(Craft* craft, u32 index);
void CraftDropForces(Craft* craft);
u32 CraftCountForces(Craft* craft, s32 kind);
bool CraftApplyForces(Craft* craft, Vec3* move, Vec4* rotation);    // false if none did anything
void CraftPitchAxis(Craft* craft, Vec3* out);
void CraftYawAxis(Craft* craft, Vec3* out);
f32 CraftSteepness(Craft* craft);                                   // 0 to 1: how much the nose points up or down
void CraftFly(Craft* craft);                                        // the frame's turn, speed and step
// Goes on for some seconds, speeding up by 'push', until it hits something; returns the part of the time it got through.
// 'hit' may be null and gets where that ended.
f32 CraftLookAhead(Craft* craft, const Vec3* push, CraftHit* hit, f32 strength, f32 seconds, f32 step);
