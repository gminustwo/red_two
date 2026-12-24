#pragma once

#include "Game/AiMoving.hpp"
#include "types.h"

// The space slug in the asteroid field (OBJspaceSlug): nothing hurts it.
AiMovingObject* ObjSlugDelete(AiMovingObject* slug, s16 how);
void ObjSlugUpdate(AiMovingObject* slug);
void ObjSlugUpdateAsleep(AiMovingObject* slug);
s32 ObjSlugDamage(AiMovingObject* slug, HitInfo* hit);      // -1
void ObjSlugDraw(AiMovingObject* slug, s32 pass);
WObject* ObjSlugNew();
void ObjSlugDestroy(AiMovingObject* slug);
bool ObjSlugInit(AiMovingObject* slug, const LevelObject* record);          // true
