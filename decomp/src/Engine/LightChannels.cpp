#include "Engine/Material.hpp"

// Which lights the chip's two color channels get. Nothing is sent that the chip has already.

struct LightChannel {
    u8 mOn;
    s32 mAmbient;                       // where the color comes from: a register or the vertices
    s32 mMaterial;
    u32 mLights;                        // bits
};
struct LightChannels {
    s32 mWhat;                          // the arguments of the last call, -1 for none
    u8 mAll;
    LightChannel mChannels[2];
    u8 mNum;
};
CHECK_SIZEOF(LightChannels, 0x2C);

extern u32 lbl_800961A8;                // the lights that are on, a bit each
extern u32 lbl_800961AC;                // those that have a direction only, a guess

LightChannels gLightChannels;

void fn_7FD2A270() {
    gLightChannels.mChannels[0].mAmbient = -1;
    gLightChannels.mChannels[0].mMaterial = -1;
    gLightChannels.mChannels[0].mLights = 0;
    gLightChannels.mChannels[1].mAmbient = -1;
    gLightChannels.mChannels[1].mMaterial = -1;
    gLightChannels.mChannels[1].mLights = 0;
    gLightChannels.mNum = 0;
    gLightChannels.mWhat = -1;
    gLightChannels.mAll = 0;
}

void fn_7FD2A2A8(s32 what, s32 vertexColors, u8 all) {
    LightChannels* const state = &gLightChannels;
    u32 lights[2];
    u8 lit[2];
    s32 ambient[2];
    s32 material[2];
    u8 count = 1;
    lit[0] = 1;
    state->mWhat = what;
    state->mAll = all;
    const u32 on = lbl_800961A8;
    const u32 directions = lbl_800961AC;
    for (u8 i = 0; i < 2; i++) ambient[1 - i] = material[1 - i] = 0;
    switch (what) {
        case 0:
            lit[0] = 0;
            lights[0] = 0;
            break;
        case 1:
            if (all) {
                lights[0] = on;
            } else {
                lights[0] = directions;
            }
            break;
        case 2:
            count = 2;
            lights[0] = all ? on & ~directions : 0;
            lit[1] = 1;
            lights[1] = directions;
            break;
    }
    switch (vertexColors) {
        case 2: ambient[0] = 1; break;
        case 1: material[0] = 1; break;
    }
    if (state->mNum != count) {
        fn_8003477C(count);
        state->mNum = count;
    }
#define SET(I, LIT, LIGHTS) \
    if (LIT != state->mChannels[I].mOn || ambient[I] != state->mChannels[I].mAmbient || \
        material[I] != state->mChannels[I].mMaterial || LIGHTS != state->mChannels[I].mLights) { \
        fn_800347C8(I, LIT, ambient[I], material[I], LIGHTS, 2, 1); \
        state->mChannels[I].mOn = LIT; \
        state->mChannels[I].mAmbient = ambient[I]; \
        state->mChannels[I].mMaterial = material[I]; \
        state->mChannels[I].mLights = LIGHTS; \
    }
    SET(0, lit[0], lights[0])
    if (count == 2) {
        SET(1, lit[1], lights[1])
    }
}

// The lights have changed
void fn_7FD2A4A0() {
    LightChannels* const state = &gLightChannels;
    const s32 what = state->mWhat;
    if (what == -1) return;
    const u32 on = lbl_800961A8;
    const u32 directions = lbl_800961AC;
    u32 lights[2];
    switch (what) {
        case 0: lights[0] = 0; break;
        case 1:
            if (state->mAll) {
                lights[0] = on;
            } else {
                lights[0] = directions;
            }
            break;
        case 2:
            lights[0] = on & ~directions;
            lights[1] = directions;
            break;
    }
#define SEND(I, LIGHTS) \
    if (LIGHTS != state->mChannels[I].mLights) { \
        fn_800347C8(I, state->mChannels[I].mOn, state->mChannels[I].mAmbient, state->mChannels[I].mMaterial, \
                    LIGHTS, 2, 1); \
        state->mChannels[I].mLights = LIGHTS; \
    }
    SEND(0, lights[0])
    if (state->mNum == 2) {
        SEND(1, lights[1])
    }
}
