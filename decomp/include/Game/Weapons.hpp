#pragma once

#include "Game/Stats.hpp"
#include "Game/WObject.hpp"
#include "types.h"

void WeaponsLoad();                                     // the bolts, the bombs and the missiles' models
void WeaponsDrop();

void HitClear(HitInfo* hit);
// Every hit there is goes through one of these two. They return what the object's Damage does; -1 without an object. During
// the scenes nothing takes damage.
s32 HitObject(HitInfo* hit, WObject* object);
s32 HitObjectId(HitInfo* hit, ObjectId object);
