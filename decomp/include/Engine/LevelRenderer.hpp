#pragma once

#include "Engine/ModelPackage.hpp"
#include "Engine/Vec.hpp"
#include "Game/MissionTables.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// (0x7FD29758 to 0x7FD2A270) Sets the renderer up for the game and for each level: fog, memory and the lights.

extern u32 lbl_80096110;                // sets of lights: "onlyDir"
extern u32 lbl_80096114;                // "planetFX"
extern u32 lbl_80096118;                // "rebellogoFX", used by the menus
extern u32 lbl_80096120;                // the ones that get the level's suns
extern GXColor lbl_80096124;            // of the planet: what is in the shade
extern GXColor lbl_80096128;            // and in the light
extern SunAngles lbl_8009612C;          // where that light comes from

void fn_7FD29758();
void fn_7FD29870(s32 mission, s32 part);
void fn_7FD29CF0();
void fn_7FD29D28(const Mtx34* world, const Vec3* pos);
void fn_7FD29D58(const Mtx34* world, const Vec3* pos);
// Other suns than the mission's: 1 or 2, 0 for the mission's again
void LevelSetSuns(u32 count, const Vec3* first, const Vec3* second, const Color* firstColor, const Color* secondColor);
void LevelSetAmbient(const Color* color);       // null for the mission's again
void LevelApplySuns();
