#pragma once

#include "types.h"

// The cape of the pilot in the hangar when he is Vader: a cloth whose points, 13 by 11, move bones of his model.

struct ObjHangarPilot;
struct Vec3;

void VaderCapeOpen(ObjHangarPilot* pilot);
void VaderCapeAddSpheres(ObjHangarPilot* pilot);
void VaderCapeClose(ObjHangarPilot* pilot);                 // also for pilots without one
void VaderCapeUpdate(ObjHangarPilot* pilot);
void fn_7FD6506C(Vec3* out, const Vec3* a, const Vec3* b, f32 scale);      // (a - b) * scale
void VaderCapeFindBones(ObjHangarPilot* pilot);             // and puts the points where they are
void VaderCapeHold(ObjHangarPilot* pilot);                  // the points that hang on him follow his bones
void VaderCapePose(ObjHangarPilot* pilot);                  // the other bones follow the cloth
