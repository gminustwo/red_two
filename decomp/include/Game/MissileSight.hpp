#pragma once

#include "Game/CraftParts.hpp"
#include "types.h"

// The sight of the missiles' turret, which the C-stick moves, and the mark where a missile without a target would come down.

void SightLoad(MissileSight* sight);
void SightDrop(MissileSight* sight);
void SightReset(MissileSight* sight);
void SightStart(MissileSight* sight);                               // the turret
void SightStop(MissileSight* sight);
void SightAngles(const MissileSight* sight, f32* pitch, f32* yaw);
void SightUpdate(MissileSight* sight, f32 dt);
// Only if the turret is in use or not, as the third parameter says; x and y are for the turret's.
void SightDraw(MissileSight* sight, bool turret, f32 x, f32 y);
