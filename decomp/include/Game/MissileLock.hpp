#pragma once

#include "Game/CraftParts.hpp"
#include "types.h"

// Locking on to targets for the missiles: while their button is held, what stays in the middle long enough gets a lock, and
// letting go fires at all that are locked on to. It draws the marks around them too.

void MissileLockLoad(MissileTargeting* targeting, bool better, u32 maxLocks);
void MissileLockDrop(MissileTargeting* targeting);
void MissileLockReset(MissileTargeting* targeting, bool better, u32 maxLocks);
void MissileLockDisable(MissileTargeting* targeting);
void MissileLockEnable(MissileTargeting* targeting);
void MissileLockShow(MissileTargeting* targeting);
void MissileLockHide(MissileTargeting* targeting);
void MissileLockDraw(MissileTargeting* targeting, u8 computer);         // only if the computer is on, or only if it is off
// Returns 0, 1 to fire at the targets it wrote, kNoTarget for none, or 2 to fire the stronger shot. With 'hold' the button
// can be held for that one, it gets the time.
s32 MissileLockUpdate(MissileTargeting* targeting, MissileTarget* out, s32 count, const CraftInput* input, const Placement* from,
                      u32 kind, f32* hold, f32 dt, f32 reach);
