#include "Game/Demo.hpp"

#include "Game/Game.hpp"
#include "Game/Scene.hpp"
#include "System/Heap.hpp"

Demo* lbl_80096350;

void DemoReset() { lbl_80096350 = nullptr; }

void DemoBegin() {
    lbl_80096350 = static_cast<Demo*>(MemNew(sizeof(Demo)));
    lbl_80096350->x00_ = 10.0f;
    fn_7FD56AD8();
    SceneBegin(0, SceneDone(DemoSceneIsOver));
}

static inline void End(bool toFrontEnd) {
    fn_7FD56D00();
    gGame.x21a_ = true;
    if (toFrontEnd) {
        gGame.mNextStep = kStepFrontEnd;
    } else {
        gGame.mNextStep = kStepScenes;
        gGame.mNextMission = 22;
        gGame.mNextPart = 0;
    }
}

void DemoEnd(bool toFrontEnd) { End(toFrontEnd); }

void DemoDelete() {
    if (lbl_80096350) {
        SceneStop();
        if (lbl_80096350) {
            MemDelete(lbl_80096350);
            lbl_80096350 = nullptr;
        }
    }
}

void DemoTick() {
    if (lbl_80096350) DemoThink(lbl_80096350);
}

void DemoThink(Demo*) {}

void DemoClearControls(Controls* controls) {
    controls->mStickX = 0.0f;
    controls->mStickY = 0.0f;
    controls->mCStickX = 0.0f;
    controls->mCStickY = 0.0f;
    controls->mAnalogA = 0.0f;
    controls->mAnalogB = 0.0f;
    controls->mLeft = 0.0f;
    controls->mRight = 0.0f;
    controls->mPressed = 0;
    controls->mHeld = 0;
}

s32 DemoSceneIsOver(bool toFrontEnd) {
    End(toFrontEnd);
    return 1;
}
