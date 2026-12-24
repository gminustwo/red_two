#pragma once

#include "Game/AiMoving.hpp"
#include "types.h"

// An object that moves like a craft but has no model (OBJdummy): something for others to follow or to look at, a guess.

typedef AiMovingObject ObjDummy;

WObject* ObjDummyNew();
bool ObjDummyInit(WObject* object, LevelObject* record);    // true
void ObjDummyDestroy(ObjDummy* dummy);
void ObjDummyUpdate(ObjDummy* dummy);
ObjDummy* ObjDummyDelete(ObjDummy* dummy, s16 how);
