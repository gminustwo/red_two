#pragma once

#include "Engine/Camera.hpp"
#include "Game/Craft.hpp"
#include "types.h"

// What runs next; the main loop (GameMain) looks at it whenever a part of the game is over.
enum GameStep {
    kStepBack,              // the part was left: back to the one before it
    kStepHangar,
    kStepBriefing,
    kStepMission,
    kStepRestart,           // the mission once more, from its first part
    kStepScenes,            // a level that only shows something: the title, the demo
    kStepFrontEnd,
    kStepResults            // the front end too, after a mission
};

// The game object. Offsets come from Red Two's notes and the code that uses them.
struct Game {
    u32 mArchive;           // +0x000: "main", the disc file with what every level needs
    Camera mCamera;         // +0x004
    bool x1c8_;             // +0x1C8: while it is set, the player's craft isn't updated or drawn
    bool x1c9_;
    bool x1ca_;
    u8 x1cb_;
    bool x1cc_;
    u8 x1cd_;
    bool x1ce_;             // +0x1CE: the world stands still
    bool x1cf_;
    bool x1d0_;
    u8 x1d1_;
    bool x1d2_;
    Placement x1d4_;        // +0x1D4
    bool mHalted;           // +0x218: a guess: the disc or a reset stops everything, and all waits go on
    bool x219_;             // while either is set, a lost craft doesn't come back. This one ends the frame loops
    bool x21a_;             // and this one starts the fade before that
    bool mInScene;          // +0x21B: a cutscene plays that ends with SceneFinished, or with a callback of its own
    bool mSceneOver;        // +0x21C
    u8 x21d_[3];
    s32 mScene;             // +0x220: its number
    f32 mTime;              // +0x224: seconds since the part of the game began
    s32 mFrame;             // +0x228: counts frames, starting with 10
    s32 mMission;           // +0x22C: MissionId, or another level's number
    s32 mMissionPart;       // +0x230: some missions have several, with craft of their own
    u32 mLevelArchives[8];  // +0x234: "l00" to "l06"
    s32 mNextStep;          // +0x254: a GameStep
    s32 mNextMission;       // +0x258
    s32 mNextPart;          // +0x25C
    u8 x260_[4];
    s32 mHangar;            // +0x264: the hangar's level, 18 to 21
    s32 x268_;
    s32 mHangarChoice;      // +0x26C: the craft picked in the hangar, -1 for none
    bool x270_;             // the mission ends here, whatever parts are left
    bool mWon;              // +0x271
    s32 mLostReason;        // +0x274: which of the mission's reasons, 0 for none
    u16 mWidth;             // +0x278: of the picture
    u16 mHeight;            // +0x27A
    u16 x27c_;              // 16 and 14; VideoInit works out the size with them
    u16 x27e_;
    f32 mAspect;            // +0x280: 4 to 3
    s32 mMode;              // +0x284: which part of the game runs; 0 and 4 let VoiceEnqueue drop lines
    f32 mDelta;             // +0x288: seconds the last frame took
    f32 x28c_;
    u8 x290_[4];
};
CHECK_OFFSETOF(Game, x1c8_, 0x1C8);
CHECK_OFFSETOF(Game, mHalted, 0x218);
CHECK_OFFSETOF(Game, mFrame, 0x228);
CHECK_OFFSETOF(Game, mHangarChoice, 0x26C);
CHECK_OFFSETOF(Game, mMode, 0x284);
CHECK_SIZEOF(Game, 0x294);

extern Game gGame;
