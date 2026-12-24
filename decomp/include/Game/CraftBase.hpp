#pragma once

#include "Game/CameraView.hpp"
#include "Game/Craft.hpp"
#include "types.h"

// The middle of the base craft's file, in the order of the game: Game/CraftUpdate, CraftSteer, CraftGround and
// CraftScene. Most of it is in the table of virtual functions; its start is Game/CraftSetup, its end Game/CraftStates.

// Game/CraftUpdate.cpp
void CraftSetX70c(Craft* craft, s32 value);
void CraftSetX6f8(Craft* craft, u8 value);
void CraftSetShield(Craft* craft, f32 shield);
void CraftFollowCamera(Craft* craft);
void CraftUpdate(Craft* craft);
void CraftResetInput(Craft* craft);
void CraftStopSound(Craft* craft);
bool CraftWingsOpen(Craft* craft);
void CraftSetX71c(Craft* craft, f32 value);
f32 CraftGetX71c(Craft* craft);
bool CraftSetTurn(Craft* craft, const Vec4* rotation);
void CraftSetRotation(Craft* craft, const Mtx34* m);
void CraftTurnLike(Craft* craft, const Placement* place);
void CraftSetPosition(Craft* craft, const Vec3* pos);
void CraftMoveToPlace(Craft* craft, const Placement* place);
void CraftMoveToMatrix(Craft* craft, const Mtx34* m);
void fn_7FC315E8(Craft* craft, const Placement* level, bool both);     // what counts as level; both: for the game too
void fn_7FC31654(Craft* craft, const Vec3* up);                         // the same from the way up alone
void fn_7FC317B0(Craft* craft);                                         // the same from mHome, for both
void CraftFindInLevel(Craft* craft);                                    // sets x600_

// Game/CraftSteer.cpp
bool CraftNearsLevel(Craft* craft);         // it flies towards the plane that counts as level
f32 CraftAngleToUp(Craft* craft);           // degrees from its nose to the way up or down, whichever is nearer
f32 CraftYawFactor(Craft* craft);
f32 CraftPitchFactor(Craft* craft);
bool CraftCheckButtons(Craft* craft);       // sets x74f_ to x751_
void fn_7FC31D30(Craft* craft);             // sets x6cc_ from the throttle and the brake
f32 CraftSpeed(Craft* craft);               // without either
f32 CraftSlowest(Craft* craft);
void CraftSteer(Craft* craft);              // sets mSteerTurn
bool CraftIsUnderWay(Craft* craft);
bool fn_7FC33148();                         // the mission is in space
void CraftCheckUpgrade(Craft* craft);       // sets x70a_
void CraftAimStart(Craft* craft);
void CraftAimEnd(Craft* craft, bool keepView, bool force);
void CraftAimControl(Craft* craft);

// Game/CraftGround.cpp
f32 fn_7FC33714(const Vec3* pos, RayHit* hit);          // how high the ground is there; hit may be null
f32 CraftClearance(Craft* craft, RayHit* hit);          // the least height over the ground of its parts
u32 CraftNumEngines(Craft* craft);
void fn_7FC33AD8(Craft* craft);                         // turns a craft away that would go through the ground
f32 CraftGroundBelow(Craft* craft, s32 how, RayHit* out);
void CraftFindGround(Craft* craft);

// Game/CraftScene.cpp
bool CraftSetInScene(Craft* craft, bool on);
void CraftSceneBegin(Craft* craft);
void CraftSceneEnd(Craft* craft);
u32 CraftTurretTarget(Craft* craft, const Placement* muzzle, u32 turret);
void CraftTurretAim(Craft* craft, u32 target, const Placement* muzzle, const Placement* base, Vec3* angles);
void CraftTurretMuzzle(Craft* craft, u32 turret, Placement* out);
void CraftTakeOptions(Craft* craft);                    // the pilot's settings
void CraftDraw(Craft* craft, s32 pass);
void MatrixAngles(const Mtx34* m, Vec3* angles);        // degrees
void fn_7FC354BC(const Mtx34* m, Vec3* angles);         // the same
void fn_7FC354DC(const Mtx34* m, Vec3* pos, Vec3* angles);     // the angles as fn_7FC35880 takes them
void fn_7FC35880(Mtx34* m, f32 x, f32 y, f32 z);        // from degrees; leaves the last column alone

// Then come Game/CraftMove, Game/CraftHits, Game/CraftGlow (in Game/CraftParts.hpp) and these two:

// Game/CraftDeath.cpp
void CraftStartFall(Craft* craft);
void CraftRandomSpot(Craft* craft, Vec3* own, Vec3* out);       // on its hull, in its own space and in the world
void CraftExplode(Craft* craft, const RayHit* hit);             // hit: what it flew into, or null
void CraftDestroy(Craft* craft, const HitInfo* hit);     // the shield is gone, or it hit something as it fell
void CraftFallStep(Craft* craft);                               // a frame of a craft that is destroyed
void CraftDie(Craft* craft);
void CraftChargeShield(Craft* craft);

// Game/CraftViews.cpp
void CraftStartView(Craft* craft, s32 view, bool flyIn, f32 time);
void CraftCameraControl(Craft* craft);                          // the buttons and the stick that change the view
void CraftShowKiller(Craft* craft, u32 killer, s32 voice);
void CraftViewCockpit(Craft* craft, ViewOffset* out);    // this one and the next six: a view's place and angle
void fn_7FC401D8(Craft* craft, ViewOffset* out);
void fn_7FC40210(Craft* craft, ViewOffset* out);
void fn_7FC40250(Craft* craft, ViewOffset* out);
void fn_7FC40290(Craft* craft, ViewOffset* out);
void fn_7FC402CC(Craft* craft, ViewOffset* out);
void fn_7FC40308(Craft* craft, ViewOffset* out);
