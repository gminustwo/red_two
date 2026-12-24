#include "Game/Flares.hpp"

#include "Engine/ScreenFade.hpp"
#include "Game/MissionTables.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"

HudSprite gFlareSprites[kNumFlareKinds];
u8 gFlareTurn;
f32 gGlare;
f32 gGlareWanted;

static const char* kFlareImages[kNumFlareKinds] = {"glw/glwWhite", "glw/glwRed", "glw/glwBlue", "glw/glwOrange", "glw/glwYellow",
                                            "glw/glwCapBlue", "glw/glwCapWhite"};


static inline void LoadSprites() {
    for (u32 i = 0; i < kNumFlareKinds; i++) {
        fn_7FC6910C(&gFlareSprites[i], fn_7FD5A8A4(kFlareImages[i], nullptr), true, 0);
        gFlareSprites[i].mFlags |= HudSprite::kKeepPixels;
    }
}

static inline void FreeSprites() {
    for (u32 i = 0; i < kNumFlareKinds; i++) fn_7FC69254(&gFlareSprites[i]);
}

bool FlaresInit() {
    u32 unused[2];          // the game keeps room for them
    fn_7FC7F570();
    LoadSprites();
    gFlareTurn = 0;
    return true;
}

void FlaresClose() { FreeSprites(); }

void FlaresDraw() { fn_7FC7FECC(); }

void GlareReset() {
    gGlare = 0.0f;
    gGlareWanted = 0.0f;
}

void GlareAdd(f32 strength) {
    if (strength > gGlareWanted) gGlareWanted = 0.7f * strength;
}

void GlareDraw() {
    if (gGlareWanted != gGlare) {
        if (gGlareWanted > gGlare) {
            gGlare += 0.25f * gObjectDelta;
            if (gGlare > gGlareWanted) gGlare = gGlareWanted;
        } else {
            gGlare -= 0.125f * gObjectDelta;
            if (gGlare < gGlareWanted) gGlare = gGlareWanted;
        }
    }
    if (gGlare != 0.0f) {
        Color color;
        color.r = color.g = color.b = 255;
        color.a = s32(255.0f * gGlare);
        ScreenFill(&color);
    }
    gGlareWanted = 0.0f;
}
