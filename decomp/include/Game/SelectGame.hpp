#pragma once

#include "Engine/Vec.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// (0x7FD7C4E8 to 0x7FD7D514) The ring of five screens in the menu where the player chooses a pilot, one for each saved
// game: a movie of the last mission runs on those in use, the others show the Rebels' sign. The class names,
// OBJfrontendSelectGame and OBJfrontendSelectGameRebelLogo, are the game's.

struct Material;

struct SelectGameScreen : WObject {
    s8 mShown;                      // +0xE0: -1 for not
    Material* mMaterial;            // +0xE4: the movie's
    f32 mBright;                    // +0xE8: 0 to 1, 1 for the one in front
    u8 mPicture;                    // +0xEC: which sixteenth of the movie
    u8 mUsed;                       // +0xED: black without a saved game
    u8 mPage;                       // +0xEE: of the menu
};
CHECK_OFFSETOF(SelectGameScreen, mPage, 0xEE);
CHECK_SIZEOF(SelectGameScreen, 0xF0);

struct SelectGameLogo : WObject {
    s8 mShown;                      // +0xE0
    Material* mMaterial;
    u8 mPicture;                    // +0xE8
    u8 mPage;                       // +0xE9

    u8 GetPicture() const { return mPicture; }
};
CHECK_OFFSETOF(SelectGameLogo, mPage, 0xE9);
CHECK_SIZEOF(SelectGameLogo, 0xEC);

// The start of a table by its own type: match.py wants the table in the struct itself.
struct SelectGameFace;
struct SelectGameFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0x4C];                  // as WObject's
    void (*SetUp)(SelectGameFace*); // +0x54
};
struct SelectGameFace {
    u8 x00_[0x80];
    SelectGameFaceTable* mTable;    // +0x80

    void SetUp() { mTable->SetUp(this); }
};
CHECK_OFFSETOF(SelectGameFace, mTable, 0x80);

struct SelectGame {
    enum { kNumPlaces = 5 };        // the first is in front, the others stand in a row behind it
    enum State {
        kHidden,
        kStill,
        kTurning,
        kLeaving                    // hidden once the picture's change begins
    };

    SelectGameScreen* mScreens[kNumPlaces];
    SelectGameLogo* mLogos[kNumPlaces];     // +0x14
    f32 mTurned;                    // +0x28: 0 to 1
    u8 mForward;                    // +0x2C: every place's pilot goes on to the next one
    u8 mState;                      // +0x2D

    SelectGameLogo* GetLogo(s32 i) { return mLogos[i]; }
};
CHECK_OFFSETOF(SelectGame, mTurned, 0x28);
CHECK_SIZEOF(SelectGame, 0x30);

void SelectGameScreenSetUp(SelectGameScreen* screen);
void SelectGameScreenDestroy(SelectGameScreen* screen);
SelectGameScreen* SelectGameScreenDelete(SelectGameScreen* screen, s16 how);
void SelectGameScreenUpdate(SelectGameScreen* screen);              // nothing
void SelectGameScreenDraw(SelectGameScreen* screen, s32 pass);
void SelectGameLogoSetUp(SelectGameLogo* logo);
void SelectGameLogoDestroy(SelectGameLogo* logo);
SelectGameLogo* SelectGameLogoDelete(SelectGameLogo* logo, s16 how);
void SelectGameLogoUpdate(SelectGameLogo* logo);
void SelectGameLogoDraw(SelectGameLogo* logo, s32 pass);

SelectGame* SelectGameInit(SelectGame* select);
void SelectGameOpen(SelectGame* select);                    // makes the objects
void SelectGameClose(SelectGame* select);
void SelectGameShow(SelectGame* select);                    // on the menu's page
void SelectGameSetPilots(SelectGame* select);               // the current one in front
void SelectGameLeave(SelectGame* select);
void SelectGameTurn(SelectGame* select, u8 forward);
void SelectGameUpdate(SelectGame* select);
void SelectGamePlace(SelectGame* select, s32 place, Vec3* pos, f32* scale);    // where one stands: x and y
void SelectGameClearLogoFlags(SelectGame* select);          // of the first logo's material, those its SetUp sets
