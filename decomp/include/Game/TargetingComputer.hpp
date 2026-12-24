#pragma once

#include "Game/CraftParts.hpp"
#include "types.h"

// The targeting computer: while it is on, the C-stick turns the way it looks, and with an upgrade it notes the last targets it
// looked at for long enough. It is a part of MissileTargeting.

void ComputerStart(MissileTargeting* targeting);                    // 7FC6B3A4, not here
void ComputerStop(MissileTargeting* targeting);
void ComputerUpdate(MissileTargeting* targeting);
bool ComputerTargets(MissileTargeting* targeting, u32* targets, u32* count);   // the noted ones; false if they don't fit
void ComputerForget(MissileTargeting* targeting);
