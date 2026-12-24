#pragma once

#include "Game/ObjBloke.hpp"

// The soldiers on the side of the Rebels: only what differs from ObjBloke.

bool RebelSnowTrooperLoad(LevelObject* record);
void RebelSnowTrooperUnload();
WObject* RebelSnowTrooperNew();
bool RebelSnowTrooperInit(ObjBloke* bloke, const LevelObject* record);
const AnimId* RebelSnowTrooperGetAnims(ObjBloke* bloke);
const char* RebelSnowTrooperGetModelName(ObjBloke* bloke);
void RebelSnowTrooperGetMuzzle(ObjBloke* bloke, Vec3* out);
void RebelSnowTrooperShootSound(ObjBloke* bloke);
ObjBloke* RebelSnowTrooperDelete(ObjBloke* bloke, s16 how);

bool RebelAssaultTrooperLoad(LevelObject* record);
void RebelAssaultTrooperUnload();
WObject* RebelAssaultTrooperNew();
bool RebelAssaultTrooperInit(ObjBloke* bloke, const LevelObject* record);
const AnimId* RebelAssaultTrooperGetAnims(ObjBloke* bloke);
const char* RebelAssaultTrooperGetModelName(ObjBloke* bloke);
void RebelAssaultTrooperGetMuzzle(ObjBloke* bloke, Vec3* out);
void RebelAssaultTrooperShootSound(ObjBloke* bloke);
ObjBloke* RebelAssaultTrooperDelete(ObjBloke* bloke, s16 how);

bool RebelPilotLoad(LevelObject* record);
void RebelPilotUnload();
WObject* RebelPilotNew();
bool RebelPilotInit(ObjBloke* bloke, const LevelObject* record);
const AnimId* RebelPilotGetAnims(ObjBloke* bloke);
const char* RebelPilotGetModelName(ObjBloke* bloke);
void RebelPilotGetMuzzle(ObjBloke* bloke, Vec3* out);
void RebelPilotShootSound(ObjBloke* bloke);
ObjBloke* RebelPilotDelete(ObjBloke* bloke, s16 how);
