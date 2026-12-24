#ifndef __MWERKS__
#define AI_CALLED [[clang::noinline]]   // the game's compiler expands three levels of constructors and calls the fourth
#endif
#include "Game/ObjRebelTroopers.hpp"

#include "Game/AiObjects.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Sounds.hpp"
#include "Game/WalkerParts.hpp"

extern const u32 lbl_7FDD6FFC[];    // RebelSnowTrooper
extern const u32 lbl_7FDD6EFC[];    // RebelAssaultTrooper
extern const u32 lbl_7FDD6DF8[];    // RebelPilot

// The level loads them; in the order of BlokeAnim.
AnimId gRebelSnowTrooperAnims[kNumBlokeAnims];
AnimId gRebelAssaultTrooperAnims[kNumBlokeAnims];
AnimId gRebelPilotAnims[kNumBlokeAnims];

#define MUZZLE -0.628f, 2.54f, 1.71f

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjBloke* ObjBlokeDelete(ObjBloke* bloke, s16 how) {
    if (bloke) {
        SetTable(bloke, 0x80, lbl_7FDD7CE4);
        CloseFiring(reinterpret_cast<ObjectFront*>(bloke));
        if (how > 0) WObjectFree(bloke);
    }
    return bloke;
}

const AnimId* RebelSnowTrooperGetAnims(ObjBloke*) { return gRebelSnowTrooperAnims; }

const char* RebelSnowTrooperGetModelName(ObjBloke*) { return "rebelsnowtrooper_ai"; }

void RebelSnowTrooperGetMuzzle(ObjBloke*, Vec3* out) { VecSet(out, MUZZLE); }

void RebelSnowTrooperShootSound(ObjBloke* bloke) { fn_7FD512F8(0x189, &bloke->mPlace, 0); }

const AnimId* RebelAssaultTrooperGetAnims(ObjBloke*) { return gRebelAssaultTrooperAnims; }

const char* RebelAssaultTrooperGetModelName(ObjBloke*) { return "rebelassaultTrooper_ai"; }

void RebelAssaultTrooperGetMuzzle(ObjBloke*, Vec3* out) { VecSet(out, MUZZLE); }

void RebelAssaultTrooperShootSound(ObjBloke* bloke) { fn_7FD512F8(0x189, &bloke->mPlace, 0); }

const AnimId* RebelPilotGetAnims(ObjBloke*) { return gRebelPilotAnims; }

const char* RebelPilotGetModelName(ObjBloke*) { return "rebelpilot_ai"; }

void RebelPilotGetMuzzle(ObjBloke*, Vec3* out) { VecSet(out, MUZZLE); }

void RebelPilotShootSound(ObjBloke* bloke) { fn_7FD512F8(0x189, &bloke->mPlace, 0); }

ObjBloke* RebelPilotDelete(ObjBloke* bloke, s16 how) {
    if (bloke) {
        SetTable(bloke, 0x80, lbl_7FDD6DF8);
        CloseBloke(reinterpret_cast<ObjectFront*>(bloke));
        if (how > 0) WObjectFree(bloke);
    }
    return bloke;
}

ObjBloke* RebelAssaultTrooperDelete(ObjBloke* bloke, s16 how) {
    if (bloke) {
        SetTable(bloke, 0x80, lbl_7FDD6EFC);
        CloseBloke(reinterpret_cast<ObjectFront*>(bloke));
        if (how > 0) WObjectFree(bloke);
    }
    return bloke;
}

ObjBloke* RebelSnowTrooperDelete(ObjBloke* bloke, s16 how) {
    if (bloke) {
        SetTable(bloke, 0x80, lbl_7FDD6FFC);
        CloseBloke(reinterpret_cast<ObjectFront*>(bloke));
        if (how > 0) WObjectFree(bloke);
    }
    return bloke;
}

// ---- What makes them and takes them away: ObjBlokeDestroy is for all of them

s32 gRebelSnowTrooperAnimSet;
static const char* const kRebelSnowTrooperAnimNames[kNumBlokeAnims] = {
    "rebelSnowTrooper_ai_run",
    "rebelSnowTrooper_ai_stand",
    "rebelSnowTrooper_ai_shoot",
};

struct NewRebelSnowTrooper : NewBloke {
    TABLE(NewRebelSnowTrooper)

    NewRebelSnowTrooper() { SET_TABLE(lbl_7FDD6FFC); }
};

bool RebelSnowTrooperLoad(LevelObject*) {
    return BlokesLoad("rebelSnowTrooper", kNumBlokeAnims, &gRebelSnowTrooperAnimSet, gRebelSnowTrooperAnims, kRebelSnowTrooperAnimNames);
}

void RebelSnowTrooperUnload() { BlokesUnload(gRebelSnowTrooperAnimSet); }

WObject* RebelSnowTrooperNew() {
    NewRebelSnowTrooper* const bloke = new NewRebelSnowTrooper;
    return reinterpret_cast<WObject*>(bloke);
}

bool RebelSnowTrooperInit(ObjBloke* bloke, const LevelObject* record) {
    AiObjectAddKinds(bloke, record, 0, 1, 1, 0);
    ObjBlokeInit(bloke, kLookRebelSnow, record, kBlokeWalks);
    return true;
}

s32 gRebelAssaultTrooperAnimSet;
static const char* const kRebelAssaultTrooperAnimNames[kNumBlokeAnims] = {
    "rebelAssaultTrooper_ai_run",
    "rebelAssaultTrooper_ai_stand",
    "rebelAssaultTrooper_ai_shoot",
};

struct NewRebelAssaultTrooper : NewBloke {
    TABLE(NewRebelAssaultTrooper)

    NewRebelAssaultTrooper() { SET_TABLE(lbl_7FDD6EFC); }
};

bool RebelAssaultTrooperLoad(LevelObject*) {
    return BlokesLoad("rebelAssaultTrooper", kNumBlokeAnims, &gRebelAssaultTrooperAnimSet, gRebelAssaultTrooperAnims, kRebelAssaultTrooperAnimNames);
}

void RebelAssaultTrooperUnload() { BlokesUnload(gRebelAssaultTrooperAnimSet); }

WObject* RebelAssaultTrooperNew() {
    NewRebelAssaultTrooper* const bloke = new NewRebelAssaultTrooper;
    return reinterpret_cast<WObject*>(bloke);
}

bool RebelAssaultTrooperInit(ObjBloke* bloke, const LevelObject* record) {
    AiObjectAddKinds(bloke, record, 0, 1, 1, 0);
    ObjBlokeInit(bloke, kLookRebelAssault, record, kBlokeWalks);
    return true;
}

s32 gRebelPilotAnimSet;
static const char* const kRebelPilotAnimNames[kNumBlokeAnims] = {
    "rebelPilot_ai_run",
    "rebelPilot_ai_stand",
    "rebelPilot_ai_shoot",
};

struct NewRebelPilot : NewBloke {
    TABLE(NewRebelPilot)

    NewRebelPilot() { SET_TABLE(lbl_7FDD6DF8); }
};

bool RebelPilotLoad(LevelObject*) {
    return BlokesLoad("rebelPilot", kNumBlokeAnims, &gRebelPilotAnimSet, gRebelPilotAnims, kRebelPilotAnimNames);
}

void RebelPilotUnload() { BlokesUnload(gRebelPilotAnimSet); }

WObject* RebelPilotNew() {
    NewRebelPilot* const bloke = new NewRebelPilot;
    return reinterpret_cast<WObject*>(bloke);
}

bool RebelPilotInit(ObjBloke* bloke, const LevelObject* record) {
    AiObjectAddKinds(bloke, record, 0, 1, 1, 0);
    ObjBlokeInit(bloke, kLookRebelPilot, record, kBlokeWalks);
    return true;
}
