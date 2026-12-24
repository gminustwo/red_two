#pragma once

#include "Game/Game.hpp"
#include "Game/Hud.hpp"
#include "types.h"

// The parts of the game, one after the other, and the frame loop of each.

void GameMain();
void MissionStart();
void HangarRun();
void ScenesRun();
void BriefingRun();
void FrontEndRun();
s32 SceneIsOver(f32 time, bool toFrontEnd, bool quiet);
void MissionLoop();
void SceneLoop();
void TitleLoop();
void HangarLoop();
void BriefingLoop();
void FrontEndLoop();
void FrontEndDraw(s32 second);
void ArchiveOpened(u32 archive);
void fn_7FC022C8(f32 dt, bool r3);
void LeakCheck(u32 freeBefore);

// "player_StartPosition" as the parts of the game see it: distances from here to scripts, 0 for none.
struct StartScripts {
    u8 x00_[0x68];
    u32 mFirst;                     // +0x68: run when the mission begins
    u32 mPerFrame[3];               // +0x6C
    u8 x78_[8];
    u32 mLast;                      // +0x80: run when it is over
};
CHECK_OFFSETOF(StartScripts, mLast, 0x80);
