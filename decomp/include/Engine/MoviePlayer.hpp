#pragma once

#include "Engine/Movie.hpp"
#include "Engine/Vec.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

struct TevStages;

// The one movie that can run at a time: its sound, and its pictures as textures for whoever draws them (things of a level that
// show it, the menus).

struct GameMovie : Movie {
    bool mFromPauseMenu;    // +0x300: from what the pause menu put aside
    u8 x301_[3];
};
CHECK_OFFSETOF(GameMovie, mFromPauseMenu, 0x300);
CHECK_SIZEOF(GameMovie, 0x304);

enum MovieFlags {
    kMovieLoop = 1,
    kMoviePaused = 2,
    kMovieFromPauseMenu = 4,
    kMovieThenBack = 8              // the one that runs comes back afterward
};

struct MoviePlayer {
    bool mPaused;           // +0x00
    bool mUpdated;          // +0x01
    u8 mAlpha;              // +0x02: of its pictures
    void (*mOnPicture)();   // +0x04: called once with the next picture
    char mInfo[0x40];       // +0x08: the name of what is known of it in the package
    char mFile[0x40];       // +0x48
    bool mStopping;         // +0x88
    bool mStartNext;        // +0x89: mFile, when the one that runs has stopped
    u32 mFlags;             // +0x8C
    u32 mBackFlags;         // +0x90
    Movie* mMovie;          // +0x94: null for none
    bool mGoBack;           // +0x98: to mBack
    char mBack[0x40];       // +0x99
    char mName[0x40];       // +0xD9
};
CHECK_OFFSETOF(MoviePlayer, mMovie, 0x94);
CHECK_OFFSETOF(MoviePlayer, mName, 0xD9);
CHECK_SIZEOF(MoviePlayer, 0x11C);

extern MoviePlayer* lbl_800961E0;

void fn_7FD30874();                                             // makes the player
void fn_7FD308BC(const char* file, s32 flags);                  // plays one ("Rogue2/x.movie"); MovieFlags
void fn_7FD30A38();                                             // stops it, or goes back to the one before
bool fn_7FD30AC0();                                             // whether none runs; also puts away one that has stopped
void fn_7FD30B8C(bool paused);
void fn_7FD30B98(void (*onPicture)());
void fn_7FD30BA4(u8 alpha);
void fn_7FD30BB0(f32 delta);                                    // every frame

// The color stages that show its picture, white where there is none. onlyBrightness: without its colors. shade: how bright.
void fn_7FD30D98(TevStages* stages, u8 onlyBrightness, u32 matrix, f32 shade);
