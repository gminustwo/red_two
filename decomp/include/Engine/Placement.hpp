#pragma once

#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"           // the struct itself
#include "types.h"

// Placement's functions. An object's axes are x to its left or right, y up and z ahead.
enum Axis {
    kAxisX,
    kAxisY,
    kAxisZ
};

// Two axes: angles count from the first to the second.
enum Plane {
    kPlaneXY,
    kPlaneYZ,
    kPlaneZX
};

void PlacementReset(Placement* place);                      // the origin, at speed 0 and scale 1
void PlacementSet(Placement* place, const Vec3* pos, f32 degreesX, f32 degreesY, f32 degreesZ);     // pos may be null
void PlacementAngles(const Placement* place, Vec3* radians);
void PlacementTransform(Placement* place, const Mtx34* m, bool keepSpeed);
Mtx34* PlacementMatrix(const Placement* place, Mtx34* m);
Mtx34* PlacementMatrixScaled(const Placement* place, Mtx34* m, f32 scale);              // with this scale, not its own
Mtx34* PlacementMatrixStretched(const Placement* place, Mtx34* m, const Vec3* scale);   // the same, one for each axis
void PlacementFromMatrix(Placement* place, const Mtx34* m);     // the length of the z axis becomes the speed
void PlacementFromScaledMatrix(Placement* place, const Mtx34* m);   // the axes made 1 long; the speed stays
void PlacementSetAxes(Placement* place, const Mtx34* m);        // as they are
void PlacementSquare(Placement* place);                     // right angles again, z stays
void PlacementSquareClean(Placement* place);                // the same, and tiny numbers become 0
void PlacementSquareAround(Placement* place, s32 axis);     // that axis stays
void PlacementSquareAroundClean(Placement* place, s32 axis);
void PlacementRotate(Placement* place, const Vec4* rotation);
void PlacementRotateAround(Placement* place, const Vec3* axis, f32 degrees);
void PlacementRotateAxis(Placement* place, s32 axis, f32 degrees);      // around one of its own
void PlacementTurnTo(Placement* place, const Placement* target, f32 most);      // z towards the target's place, radians
void PlacementTurnLike(Placement* place, const Placement* other, f32 most);     // towards the other's axes, radians
void PlacementAim(Placement* place, const Vec3* dir, s32 axis);         // turns so that the axis points there
bool PlacementAngleTo(const Placement* place, f32* degrees, const Vec3* dir, s32 plane);    // false if it stands on the plane
void PlacementLead(const Placement* target, const Placement* from, Vec3* out, f32 speed);   // where to aim at it
