#pragma once

#include "Game/CraftParts.hpp"
#include "Game/EngineGlow.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// What the ships that the game itself flies have in common (OBJxWing, OBJyWing, OBJbWing, OBJfalcon...): the player's
// glow and flames, each with a number that says which of the ship's lists of bones it takes.

enum { kObjectSilent = 0x200000 };      // of WObject::mFlags: a cutscene turned its engine's sound off

struct ShipGlow : CraftGlow {
    u8 mKind;                           // +0x254
};
CHECK_OFFSETOF(ShipGlow, mKind, 0x254);
CHECK_SIZEOF(ShipGlow, 0x258);

struct ShipFlames : CraftFlames {
    u8 mKind;                           // +0x30
};
CHECK_OFFSETOF(ShipFlames, mKind, 0x30);
CHECK_SIZEOF(ShipFlames, 0x34);

// The glow as its constructors see it
struct NewGlow {
    u8 x000_[0x24C];
    const u32* mTable;

    NewGlow() { SetTable(this, 0x24C, lbl_7FDBF40C); }
};
CHECK_SIZEOF(NewGlow, 0x250);
struct NewCraftGlow : NewGlow {
    bool x250_;
    u8 x251_[3];

    NewCraftGlow() {
        mTable = lbl_7FDBF3FC;
        x250_ = true;
    }
};
CHECK_SIZEOF(NewCraftGlow, sizeof(CraftGlow));

// And the flames, with the table of the base class first
struct NewFlames {
    u8 x00_[0x24];
    const u32* mTable;
    u8 x28_[8];

    NewFlames() {
        mTable = lbl_7FDBF3C0;
        mTable = lbl_7FDBF3B0;
    }
};
CHECK_SIZEOF(NewFlames, sizeof(CraftFlames));

// The start of their constructors, in Game/ObjSkyhopper.cpp
void ShipFlamesNew(ShipFlames* flames);
void ShipGlowNew(ShipGlow* glow);

// Ends the glow: one copy with the effects of each player's craft
void fn_7FC4B07C(CraftGlow* glow);      // A-wing
void fn_7FC4D898(CraftGlow* glow);      // B-wing
void fn_7FC4F340(CraftGlow* glow);      // cloud car
void fn_7FC514A4(CraftGlow* glow);      // Falcon
void fn_7FC59D98(CraftGlow* glow);      // shuttle
void fn_7FC5B758(CraftGlow* glow);      // skyhopper
void fn_7FC653DC(CraftGlow* glow);      // X-wing
void fn_7FC66BE8(CraftGlow* glow);      // Y-wing

// The parts as the ships' constructors see them; the first table is the player's craft's, whose part this one is made from.
struct ShipEngine : EngineSound {       // a base class of theirs: it comes before the table
    ShipEngine() { Init(); }
};
struct NewShipGlow : ShipGlow {
    NewShipGlow(const u32* player, const u32* own) {
        ShipGlowNew(this);
        mTable = player;
        mTable = own;
        mKind = 0;
    }
};
struct NewShipFlames : ShipFlames {
    NewShipFlames(const u32* player, const u32* own) {
        ShipFlamesNew(this);
        mTable = lbl_7FDBF3B0;
        mTable = player;
        mTable = own;
        mKind = 0;
    }
};

struct ModelDrawPart;
// What the callback for a detailed model's material does: the light on its cockpit. ship: 0 X-wing, 1 Y-wing, 3 B-wing,
// 5 Falcon.
bool fn_7FD61330(const WObject* object, bool r4, bool calamari, u32 ship, ModelDrawPart* part);
