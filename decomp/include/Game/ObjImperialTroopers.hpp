#pragma once

#include "Game/ObjBloke.hpp"

// The soldiers of the Empire, and what else goes about on two or four legs: only what differs from ObjBloke.

bool ImperialSnowTrooperLoad(LevelObject* record);
void ImperialSnowTrooperUnload();
WObject* ImperialSnowTrooperNew();
bool ImperialSnowTrooperInit(ObjBloke* bloke, const LevelObject* record);
const AnimId* ImperialSnowTrooperGetAnims(ObjBloke* bloke);
const char* ImperialSnowTrooperGetModelName(ObjBloke* bloke);
void ImperialSnowTrooperGetMuzzle(ObjBloke* bloke, Vec3* out);
ObjBloke* ImperialSnowTrooperDelete(ObjBloke* bloke, s16 how);

bool ImperialOfficerLoad(LevelObject* record);
void ImperialOfficerUnload();
WObject* ImperialOfficerNew();
bool ImperialOfficerInit(ObjBloke* bloke, const LevelObject* record);
const AnimId* ImperialOfficerGetAnims(ObjBloke* bloke);
const char* ImperialOfficerGetModelName(ObjBloke* bloke);
void ImperialOfficerGetMuzzle(ObjBloke* bloke, Vec3* out);
void ImperialOfficerShoot(ObjBloke* bloke);                  // nothing
void ImperialOfficerShootSound(ObjBloke* bloke);             // nothing
ObjBloke* ImperialOfficerDelete(ObjBloke* bloke, s16 how);

bool ImperialStormTrooperLoad(LevelObject* record);
void ImperialStormTrooperUnload();
WObject* ImperialStormTrooperNew();
bool ImperialStormTrooperInit(ObjBloke* bloke, const LevelObject* record);
const AnimId* ImperialStormTrooperGetAnims(ObjBloke* bloke);
const char* ImperialStormTrooperGetModelName(ObjBloke* bloke);
void ImperialStormTrooperGetMuzzle(ObjBloke* bloke, Vec3* out);
ObjBloke* ImperialStormTrooperDelete(ObjBloke* bloke, s16 how);

bool ImperialTiePilotLoad(LevelObject* record);
void ImperialTiePilotUnload();
WObject* ImperialTiePilotNew();
bool ImperialTiePilotInit(ObjBloke* bloke, const LevelObject* record);
const AnimId* ImperialTiePilotGetAnims(ObjBloke* bloke);
const char* ImperialTiePilotGetModelName(ObjBloke* bloke);
void ImperialTiePilotGetMuzzle(ObjBloke* bloke, Vec3* out);
void ImperialTiePilotShoot(ObjBloke* bloke);                  // nothing
void ImperialTiePilotShootSound(ObjBloke* bloke);             // nothing
ObjBloke* ImperialTiePilotDelete(ObjBloke* bloke, s16 how);

bool WompratLoad(LevelObject* record);
void WompratUnload();
WObject* WompratNew();
bool WompratInit(ObjBloke* bloke, const LevelObject* record);
const AnimId* WompratGetAnims(ObjBloke* bloke);
const char* WompratGetModelName(ObjBloke* bloke);
void WompratGetMuzzle(ObjBloke* bloke, Vec3* out);
ObjBloke* WompratDelete(ObjBloke* bloke, s16 how);

bool ImperialStormDancerLoad(LevelObject* record);
void ImperialStormDancerUnload();
WObject* ImperialStormDancerNew();
bool ImperialStormDancerInit(ObjBloke* bloke, const LevelObject* record);
const AnimId* ImperialStormDancerGetAnims(ObjBloke* bloke);
const char* ImperialStormDancerGetModelName(ObjBloke* bloke);
void ImperialStormDancerGetMuzzle(ObjBloke* bloke, Vec3* out);
void ImperialStormDancerUpdate(ObjBloke* bloke);
void ImperialStormDancerPlayAnim(ObjBloke* bloke, s32 anim);   // always the first one: he has no other
ObjBloke* ImperialStormDancerDelete(ObjBloke* bloke, s16 how);
