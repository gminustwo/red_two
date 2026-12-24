#pragma once

#include "Game/Game.hpp"
#include "types.h"

// Loading and unloading for the parts of the game, and what all frame loops share.

void fn_7FC0232C();
void fn_7FC02330();
void GameModeOpen(s32 mode);        // 0 a mission or its scenes, 1 the hangar, 2 the briefing, 3 the front end
void GameModeClose();
void fn_7FC02408();
void TimersUpdate();
void StartScriptsRun();
void LevelLoad();                   // with the first part
void LevelUnload();
void LevelNextPart();
void LevelReset();
void MenuLoad();                    // what the briefing and the front end need
void MenuUnload();
void FrameClockReset();

// The steps of a frame
void FrameBegin();
void FrameInput();
void FrameSound(f32 dt);
void FrameCamera();
void FrameDraw();
void FrameEnd(bool pauseMenu);

f32 GameFrameDelta();

// The scripts' timers
enum { kNumTimers = 64 };
extern u64 gTimersRunning;              // a bit for each
extern u64 gTimersDone;
extern f32 gTimers[kNumTimers];         // seconds left
