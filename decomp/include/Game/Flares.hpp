#pragma once

#include "Game/HudSprite.hpp"
#include "types.h"

// Pictures of light on the screen, over lamps and engines, and the glare of a lamp that shines right at the camera.

enum FlareKind {
    kFlareWhite,
    kFlareRed,
    kFlareBlue,
    kFlareOrange,
    kFlareYellow,
    kFlareCapitalBlue,      // these two for the engines of the large ships, a guess
    kFlareCapitalWhite,
    kNumFlareKinds
};

extern HudSprite gFlareSprites[kNumFlareKinds];

bool FlaresInit();
void FlaresClose();
void FlaresDraw();
void fn_7FC7F570();             // empties the lists of flares
void fn_7FC7FECC();             // draws them and empties the lists

void GlareReset();
void GlareAdd(f32 strength);    // the strongest one of a frame counts
void GlareDraw();
