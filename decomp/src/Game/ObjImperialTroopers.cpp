#ifndef __MWERKS__
#define AI_CALLED [[clang::noinline]]   // the game's compiler expands three levels of constructors and calls the fourth
#endif
#include "Game/ObjImperialTroopers.hpp"

#include "Game/AiObjects.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/WalkerParts.hpp"

extern const u32 lbl_7FDD7958[];    // ImperialSnowTrooper
extern const u32 lbl_7FDD7854[];    // ImperialOfficer
extern const u32 lbl_7FDD7754[];    // ImperialStormTrooper
extern const u32 lbl_7FDD7650[];    // ImperialTiePilot
extern const u32 lbl_7FDD7550[];    // Womprat
extern const u32 lbl_7FDD7458[];    // ImperialStormDancer

// The level loads them; in the order of BlokeAnim.
AnimId gImperialSnowTrooperAnims[kNumBlokeAnims];
AnimId gImperialOfficerAnims[kNumBlokeAnims];
AnimId gImperialStormTrooperAnims[kNumBlokeAnims];
AnimId gImperialTiePilotAnims[kNumBlokeAnims];
AnimId gWompratAnims[kNumBlokeAnims];
extern AnimId gImperialStormDancerAnims[];          // only one

#define MUZZLE -0.182f, 1.802f, 1.688f

const AnimId* ImperialSnowTrooperGetAnims(ObjBloke*) { return gImperialSnowTrooperAnims; }

const char* ImperialSnowTrooperGetModelName(ObjBloke*) { return "imperialsnowtrooper_ai"; }

void ImperialSnowTrooperGetMuzzle(ObjBloke*, Vec3* out) { VecSet(out, MUZZLE); }

const AnimId* ImperialOfficerGetAnims(ObjBloke*) { return gImperialOfficerAnims; }

const char* ImperialOfficerGetModelName(ObjBloke*) { return "imperialofficer_ai"; }

void ImperialOfficerGetMuzzle(ObjBloke*, Vec3* out) { VecSet(out, MUZZLE); }

void ImperialOfficerShoot(ObjBloke*) {}

void ImperialOfficerShootSound(ObjBloke*) {}

const AnimId* ImperialStormTrooperGetAnims(ObjBloke*) { return gImperialStormTrooperAnims; }

const char* ImperialStormTrooperGetModelName(ObjBloke*) { return "stormTrooper_ai"; }

void ImperialStormTrooperGetMuzzle(ObjBloke*, Vec3* out) { VecSet(out, MUZZLE); }

const AnimId* ImperialTiePilotGetAnims(ObjBloke*) { return gImperialTiePilotAnims; }

const char* ImperialTiePilotGetModelName(ObjBloke*) { return "imperialtiePilot_ai"; }

void ImperialTiePilotGetMuzzle(ObjBloke*, Vec3* out) { VecSet(out, MUZZLE); }

void ImperialTiePilotShoot(ObjBloke*) {}

void ImperialTiePilotShootSound(ObjBloke*) {}

const AnimId* WompratGetAnims(ObjBloke*) { return gWompratAnims; }

const char* WompratGetModelName(ObjBloke*) { return "tatooineWomprat_ai"; }

void WompratGetMuzzle(ObjBloke*, Vec3* out) { VecSet(out, MUZZLE); }

void ImperialStormDancerUpdate(ObjBloke* bloke) {
    ObjBlokeUpdate(bloke);
    if (bloke->mModel && bloke->mTrack) bloke->mTrack->mSpeed = 1.0f;
    while (bloke->mFrame >= 16.0f) bloke->mFrame -= 16.0f;
}

const AnimId* ImperialStormDancerGetAnims(ObjBloke*) { return gImperialStormDancerAnims; }

const char* ImperialStormDancerGetModelName(ObjBloke*) { return "stormDancer_ai"; }

void ImperialStormDancerGetMuzzle(ObjBloke*, Vec3* out) { VecSet(out, MUZZLE); }

void ImperialStormDancerPlayAnim(ObjBloke* bloke, s32) { ObjBlokePlayAnim(bloke, 0); }

void ObjBlokeShootSound(ObjBloke*) {}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjBloke* ImperialStormDancerDelete(ObjBloke* bloke, s16 how) {
    if (bloke) {
        SetTable(bloke, 0x80, lbl_7FDD7458);
        CloseBloke(reinterpret_cast<ObjectFront*>(bloke));
        if (how > 0) WObjectFree(bloke);
    }
    return bloke;
}

ObjBloke* WompratDelete(ObjBloke* bloke, s16 how) {
    if (bloke) {
        SetTable(bloke, 0x80, lbl_7FDD7550);
        CloseBloke(reinterpret_cast<ObjectFront*>(bloke));
        if (how > 0) WObjectFree(bloke);
    }
    return bloke;
}

ObjBloke* ImperialTiePilotDelete(ObjBloke* bloke, s16 how) {
    if (bloke) {
        SetTable(bloke, 0x80, lbl_7FDD7650);
        CloseBloke(reinterpret_cast<ObjectFront*>(bloke));
        if (how > 0) WObjectFree(bloke);
    }
    return bloke;
}

ObjBloke* ImperialStormTrooperDelete(ObjBloke* bloke, s16 how) {
    if (bloke) {
        SetTable(bloke, 0x80, lbl_7FDD7754);
        CloseBloke(reinterpret_cast<ObjectFront*>(bloke));
        if (how > 0) WObjectFree(bloke);
    }
    return bloke;
}

ObjBloke* ImperialOfficerDelete(ObjBloke* bloke, s16 how) {
    if (bloke) {
        SetTable(bloke, 0x80, lbl_7FDD7854);
        CloseBloke(reinterpret_cast<ObjectFront*>(bloke));
        if (how > 0) WObjectFree(bloke);
    }
    return bloke;
}

ObjBloke* ImperialSnowTrooperDelete(ObjBloke* bloke, s16 how) {
    if (bloke) {
        SetTable(bloke, 0x80, lbl_7FDD7958);
        CloseBloke(reinterpret_cast<ObjectFront*>(bloke));
        if (how > 0) WObjectFree(bloke);
    }
    return bloke;
}

AnimId gImperialStormDancerAnims[1];

// ---- What makes them and takes them away: ObjBlokeDestroy is for all of them

s32 gImperialSnowTrooperAnimSet;
static const char* const kImperialSnowTrooperAnimNames[kNumBlokeAnims] = {
    "imperialSnowTrooper_ai_run",
    "imperialSnowTrooper_ai_stand",
    "imperialSnowTrooper_ai_shoot",
};

struct NewImperialSnowTrooper : NewBloke {
    TABLE(NewImperialSnowTrooper)

    NewImperialSnowTrooper() { SET_TABLE(lbl_7FDD7958); }
};

bool ImperialSnowTrooperLoad(LevelObject*) {
    return BlokesLoad("imperialSnowTrooper", kNumBlokeAnims, &gImperialSnowTrooperAnimSet, gImperialSnowTrooperAnims, kImperialSnowTrooperAnimNames);
}

void ImperialSnowTrooperUnload() { BlokesUnload(gImperialSnowTrooperAnimSet); }

WObject* ImperialSnowTrooperNew() {
    NewImperialSnowTrooper* const bloke = new NewImperialSnowTrooper;
    return reinterpret_cast<WObject*>(bloke);
}

bool ImperialSnowTrooperInit(ObjBloke* bloke, const LevelObject* record) {
    AiObjectAddKinds(bloke, record, 0, 1, 2, 0);
    ObjBlokeInit(bloke, kLookImperialSnow, record, kBlokeWalks);
    return true;
}

s32 gImperialOfficerAnimSet;
static const char* const kImperialOfficerAnimNames[kNumBlokeAnims] = {
    "imperialOfficer_ai_run",
    "imperialOfficer_ai_stand",
    "imperialOfficer_ai_point",
};

struct NewImperialOfficer : NewBloke {
    TABLE(NewImperialOfficer)

    NewImperialOfficer() { SET_TABLE(lbl_7FDD7854); }
};

bool ImperialOfficerLoad(LevelObject*) {
    return BlokesLoad("imperialOfficer", kNumBlokeAnims, &gImperialOfficerAnimSet, gImperialOfficerAnims, kImperialOfficerAnimNames);
}

void ImperialOfficerUnload() { BlokesUnload(gImperialOfficerAnimSet); }

WObject* ImperialOfficerNew() {
    NewImperialOfficer* const bloke = new NewImperialOfficer;
    return reinterpret_cast<WObject*>(bloke);
}

bool ImperialOfficerInit(ObjBloke* bloke, const LevelObject* record) {
    AiObjectAddKinds(bloke, record, 0, 1, 2, 0);
    ObjBlokeInit(bloke, kLookOfficer, record, kBlokeWalks);
    return true;
}

s32 gImperialStormTrooperAnimSet;
static const char* const kImperialStormTrooperAnimNames[kNumBlokeAnims] = {
    "stormTrooper_ai_run",
    "stormTrooper_ai_stand",
    "stormTrooper_ai_shoot",
};

struct NewImperialStormTrooper : NewBloke {
    TABLE(NewImperialStormTrooper)

    NewImperialStormTrooper() { SET_TABLE(lbl_7FDD7754); }
};

bool ImperialStormTrooperLoad(LevelObject*) {
    return BlokesLoad("stormTrooper", kNumBlokeAnims, &gImperialStormTrooperAnimSet, gImperialStormTrooperAnims, kImperialStormTrooperAnimNames);
}

void ImperialStormTrooperUnload() { BlokesUnload(gImperialStormTrooperAnimSet); }

WObject* ImperialStormTrooperNew() {
    NewImperialStormTrooper* const bloke = new NewImperialStormTrooper;
    return reinterpret_cast<WObject*>(bloke);
}

bool ImperialStormTrooperInit(ObjBloke* bloke, const LevelObject* record) {
    AiObjectAddKinds(bloke, record, 0, 1, 2, 0);
    ObjBlokeInit(bloke, kLookStorm, record, kBlokeWalks);
    return true;
}

s32 gImperialTiePilotAnimSet;
static const char* const kImperialTiePilotAnimNames[kNumBlokeAnims] = {
    "imperialTiePilot_ai_run",
    "imperialTiePilot_ai_stand",
    "imperialTiePilot_ai_shoot",
};

struct NewImperialTiePilot : NewBloke {
    TABLE(NewImperialTiePilot)

    NewImperialTiePilot() { SET_TABLE(lbl_7FDD7650); }
};

bool ImperialTiePilotLoad(LevelObject*) {
    return BlokesLoad("imperialTiePilot", kNumBlokeAnims, &gImperialTiePilotAnimSet, gImperialTiePilotAnims, kImperialTiePilotAnimNames);
}

void ImperialTiePilotUnload() { BlokesUnload(gImperialTiePilotAnimSet); }

WObject* ImperialTiePilotNew() {
    NewImperialTiePilot* const bloke = new NewImperialTiePilot;
    return reinterpret_cast<WObject*>(bloke);
}

bool ImperialTiePilotInit(ObjBloke* bloke, const LevelObject* record) {
    AiObjectAddKinds(bloke, record, 0, 1, 2, 0);
    ObjBlokeInit(bloke, kLookTiePilot, record, kBlokeWalks);
    return true;
}

s32 gWompratAnimSet;
static const char* const kWompratAnimNames[kNumBlokeAnims] = {
    "tatooineWomprat_ai_run",
    "tatooineWomprat_ai_stand",
    "tatooineWomprat_ai_shoot",
};

struct NewWomprat : NewBloke {
    TABLE(NewWomprat)

    NewWomprat() { SET_TABLE(lbl_7FDD7550); }
};

bool WompratLoad(LevelObject*) {
    return BlokesLoad("tatooineWomprat", kNumBlokeAnims, &gWompratAnimSet, gWompratAnims, kWompratAnimNames);
}

void WompratUnload() { BlokesUnload(gWompratAnimSet); }

WObject* WompratNew() {
    NewWomprat* const bloke = new NewWomprat;
    return reinterpret_cast<WObject*>(bloke);
}

bool WompratInit(ObjBloke* bloke, const LevelObject* record) {
    AiObjectAddKinds(bloke, record, 0, 2, 3, 0);
    ObjBlokeInit(bloke, kLookWomprat, record, kBlokeWalks);
    return true;
}

s32 gImperialStormDancerAnimSet;
extern const char* const kImperialStormDancerAnimNames[];

struct NewImperialStormDancer : NewBloke {
    TABLE(NewImperialStormDancer)

    NewImperialStormDancer() { SET_TABLE(lbl_7FDD7458); }
};

bool ImperialStormDancerLoad(LevelObject*) {
    return BlokesLoad("stormDancer_ai", 1, &gImperialStormDancerAnimSet, gImperialStormDancerAnims, kImperialStormDancerAnimNames);
}

extern const char* const kImperialStormDancerAnimNames[] = {"stormDancer_ai"};    // out of the small data: its length is not known above

void ImperialStormDancerUnload() { BlokesUnload(gImperialStormDancerAnimSet); }

WObject* ImperialStormDancerNew() {
    NewImperialStormDancer* const bloke = new NewImperialStormDancer;
    return reinterpret_cast<WObject*>(bloke);
}

bool ImperialStormDancerInit(ObjBloke* bloke, const LevelObject* record) {
    AiObjectAddKinds(bloke, record, 0, 1, 2, 0);
    ObjBlokeInit(bloke, kLookDancer, record, kBlokeWalks);
    return true;
}
