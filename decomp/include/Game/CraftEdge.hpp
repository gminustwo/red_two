#pragma once

#include "Engine/Placement.hpp"
#include "Engine/Math.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/Game.hpp"
#include "types.h"

// What steers the base craft without the player: at the edge of the level, back to level, home, and where a scene sends it.

// As fn_7FC33148 of Game/CraftSteer has it. The original was one file, and the compiler put this in line there.
static inline bool IsInSpace() {
    if (gGame.mMission == kMissionRazor || gGame.mMission == kMissionIson || gGame.mMission == kMissionEndor ||
        (gGame.mMission == kMissionBespin && gGame.mMissionPart == 0) ||
        (gGame.mMission == kMissionDs2 && gGame.mMissionPart == 1) ||
        (gGame.mMission == kMissionMaw && gGame.mMissionPart == 0) || gGame.mMission == kMissionAsteroids)
        return true;
    return false;
}

// The state is read again on purpose: the game does so too.
static inline void SetState(Craft* craft, s32 state) {
    if (craft->mState != state) craft->mLastState = *(volatile CraftState*)&craft->mState;
    craft->mState = CraftState(state);
}

static inline f32 Clamp(f32 x, f32 low, f32 high) {
    if (x < low) x = low;
    if (x > high) x = high;
    return x;
}

static inline f32 Radians(f32 degrees) { return 0.017453292f * degrees; }
static inline f32 Degrees(f32 radians) { return 57.29578f * radians; }

static inline bool IsZero(const Vec3* v, f32 tolerance) {
    if (FAbs(v->x) <= tolerance && FAbs(v->y) <= tolerance && FAbs(v->z) <= tolerance) return true;
    return false;
}

// Points z that way and keeps the other axes as near as they can be.
static inline void LookAlong(Placement* place, const Vec3* dir) {
    if (fn_7FC8F99C(FAbs(VecDot(&place->mAxis.y, dir)), 1.0f, 0.001f)) place->mAxis.y = place->mAxis.z;
    place->mAxis.z = *dir;
    PlacementSquare(place);
}

// Game/CraftEdge.cpp
f32 CraftCeiling(Craft* craft);
// Whether it is outside; turnBack: and is to be turned back, for which x490_ gets where to.
bool CraftOutOfBounds(Craft* craft, const Vec3* min, const Vec3* max, bool turnBack);
f32 CraftTurnBackHeight(Craft* craft, const Placement* place);
void fn_7FC408C0(Craft* craft);                     // begins to turn it back
bool CraftAtEdge(Craft* craft);
void fn_7FC40D88(Craft* craft, Placement* out);     // how it comes back: from where it last was inside to x490_
void CraftTurnBackPos(Craft* craft, Vec3* out, f32 part);
bool CraftTurnBackDone(Craft* craft, u32 unused);
bool CraftTurnBackStep(Craft* craft);
f32 CraftPitchShare(Craft* craft);                  // 1 to 0, the nearer it is to where it flies too high or too low
bool CraftKeepHeight(Craft* craft);

// Game/CraftLevel.cpp
bool CraftLevelsPitch(Craft* craft);
bool CraftLevelsBank(Craft* craft);
f32 CraftLevelPitchSpeed(Craft* craft);
f32 CraftLevelBankSpeed(Craft* craft);
void CraftAutoLevel(Craft* craft);                  // sets mOtherTurn, and has the edge looked at
// Turns it to its home when the player lets go. Any: only if no button is touched either; wait: after x0e0_ seconds.
void CraftGoHome(Craft* craft, const Placement* home, u32 object, u8 any, bool wait);
f32 CraftGroundShare(Craft* craft, f32 height);     // 1 on the ground to 0 at x088_ and over it
void CraftFollowGround(Craft* craft, const Vec3* up, Vec4* rotation);
void CraftKeepOffGround(Craft* craft, const Vec3* up, Vec4* rotation);
void CraftKeepInHeight(Craft* craft, const Vec3* up, Vec4* rotation);
void CraftGoStep(Craft* craft);
void CraftHoldStep(Craft* craft);
void CraftTurnStep(Craft* craft);
