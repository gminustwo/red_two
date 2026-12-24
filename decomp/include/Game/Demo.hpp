#pragma once

#include "Game/Controls.hpp"
#include "types.h"

// (0x7FD795F4 to 0x7FD797C3) The mission that is shown when nobody touches the title: a cutscene, until a button is pressed.

struct Demo {
    f32 x00_;                       // 10, seconds most likely; nothing reads it any longer
};

extern Demo* lbl_80096350;          // null when there is none

void DemoReset();                   // when the game starts
void DemoBegin();                   // with the mission's loop
void DemoEnd(bool toFrontEnd);      // to the menus, or back to the title
void DemoDelete();
void DemoTick();                    // every frame
void DemoThink(Demo* demo);         // empty
void DemoClearControls(Controls* controls);     // nobody flies
s32 DemoSceneIsOver(bool toFrontEnd);           // a SceneEvent
