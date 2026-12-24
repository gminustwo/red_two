#include "Game/MissionTables.hpp"

#include "Engine/Math.hpp"
#include "Game/Game.hpp"
#include "Game/Level.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Sun.hpp"
#include "Game/WObject.hpp"
#include "Sdk/GX.hpp"
#include "System/Memory.hpp"

struct BytePair {
    u8 a, b;
};
struct ShortPair {
    u16 a, b;
};
struct HeightParams {
    f32 a, b, c, d;
};

// The tables stand in the game's data in this order and have no gaps but one. Their values are the game's own and are
// not kept here.
u8 lbl_7FDB8D40[kNumMissions];
u16 lbl_7FDB8D5C[kNumMissionPhases];                // KB
ShortPair lbl_7FDB8E2C[kNumMissions];
Color lbl_7FDB8E94[kNumMissionPhases];              // ambient light
Vec3 lbl_7FDB9034[kNumMissionPhases];               // red, green, blue: how much of it is left later
SunColors lbl_7FDB9514[kNumMissionPhases];
Vec3 lbl_7FDB9854[kNumMissionPhases];               // the same for the suns
SunAngles lbl_7FDB9D34[kNumMissionPhases][2];
u8 lbl_7FDBA3B4[kNumMissions];
u8 lbl_7FDBA3D0[kNumMissions];
f32 lbl_7FDBA3EC[kNumMissions];
f32 lbl_7FDBA454[kNumMissions];
f32 lbl_7FDBA4BC[kNumMissions];
f32 lbl_7FDBA524[kNumMissions];
f32 lbl_7FDBA58C[kNumMissions];
f32 lbl_7FDBA5F4[kNumMissions];
BytePair lbl_7FDBA65C[kNumMissions];
HeightParams lbl_7FDBA690[kNumMissions];
bool lbl_7FDBA830[kNumMissions];
u8 lbl_7FDBA84C[kNumMissions];
s32 lbl_7FDBA868[kNumMissionPhases];                // KB
BytePair lbl_7FDBAA08[kNumMissions];
// here come the colors that MissionView::mColorKeys points at
MissionView lbl_7FDBB57C[kNumMissions];
extern const MissionHangar lbl_7FDBC27C[];

Color lbl_80095D70[2];              // the suns' colors now
extern Vec3 lbl_7FDE9828[2];        // and directions

extern s32 lbl_80096040;            // bytes that fn_7FC0828C takes off

static inline s32 Phase() { return gGame.mMissionPart + gGame.mMission * kNumMissionParts; }

s32 MissionPhase() { return Phase(); }

u32 MissionAmbient() {
    Color color, later;
    color = lbl_7FDB8E94[Phase()];
    const Vec3* by = &lbl_7FDB9034[Phase()];
    later.r = u8(by->x * color.r);
    later.g = u8(by->y * color.g);
    later.b = u8(by->z * color.b);
    fn_7FCC9158(&color, &later);
    return *reinterpret_cast<u32*>(&color);
}

u8 fn_7FC07D90() { return lbl_7FDB8D40[gGame.mMission]; }

u8 fn_7FC07DB0() {
    const s32 phase = Phase();
    const u8 value = lbl_7FDBA3B4[gGame.mMission];
    const Vec3* by = &lbl_7FDB9854[phase];
    return fn_7FCC9324(value, u8(0.666f * value * (by->x + by->y + by->z) / 3.0f));
}

s32 MissionSuns(const Vec3** directions, const Color** colors) {
    Color later;
    const Color* suns;
    lbl_80095D70[0] = lbl_7FDB9514[Phase()].mColors[0];
    lbl_80095D70[1] = lbl_7FDB9514[Phase()].mColors[1];
    const Vec3* by = &lbl_7FDB9854[Phase()];
    later.r = u8(by->x * lbl_80095D70[0].r);
    later.g = u8(by->y * lbl_80095D70[0].g);
    later.b = u8(by->z * lbl_80095D70[0].b);
    fn_7FCC9158(&lbl_80095D70[0], &later);
    suns = lbl_80095D70;
    const u32 count = lbl_80095D70[1].r + lbl_80095D70[1].g + lbl_80095D70[1].b != 0 ? 2 : 1;
    if (colors) *colors = suns;
    if (directions) {
        *directions = lbl_7FDE9828;
        for (s32 i = fn_7FCC9130(const_cast<Vec3*>(*directions)) ? 1 : 0; i < s32(count); i++) {
            Mtx34 m;
            fn_7FC8FF80(&m, lbl_7FDB9D34[Phase()][i].mPitch);
            fn_7FC908C0(&m, lbl_7FDB9D34[Phase()][i].mHeading);
            fn_7FC8FBEC(&lbl_7FDE9828[i], &m, &lbl_7FDCA04C);
        }
    }
    return count;
}

f32 fn_7FC0806C() { return lbl_7FDBA4BC[gGame.mMission]; }

f32 fn_7FC08090() { return lbl_7FDBA3EC[gGame.mMission]; }

f32 fn_7FC080B4() { return lbl_7FDBA454[gGame.mMission]; }

u8 fn_7FC080D8() { return lbl_7FDBA3D0[gGame.mMission]; }

f32 fn_7FC080F8() { return lbl_7FDBA524[gGame.mMission]; }

f32 fn_7FC0811C() { return lbl_7FDBA58C[gGame.mMission]; }

f32 fn_7FC08140() { return lbl_7FDBA5F4[gGame.mMission]; }

u32 fn_7FC08164() { return lbl_7FDB8D5C[Phase()] << 10; }

u32 fn_7FC08198() { return lbl_7FDB8E2C[gGame.mMission].a << 16 | lbl_7FDB8E2C[gGame.mMission].b; }

const u8* fn_7FC081C4() { return &lbl_7FDBA65C[gGame.mMission].a; }

void fn_7FC081E4(f32* a, f32* b, f32* c, f32* d) {
    *a = lbl_7FDBA690[gGame.mMission].a;
    *b = lbl_7FDBA690[gGame.mMission].b;
    *c = lbl_7FDBA690[gGame.mMission].c;
    *d = lbl_7FDBA690[gGame.mMission].d;
}

bool fn_7FC0824C() { return lbl_7FDBA830[gGame.mMission]; }

u32 fn_7FC0826C() { return lbl_7FDBA84C[gGame.mMission]; }

static inline LevelObject* FindLevelObject(u32 number) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF)) return nullptr;
    LevelObject* const object = gLevel.mData->mObjects[(number & 0xFFFF) - 1];
    return object->mClass == 0 ? object : nullptr;
}

u32 fn_7FC0828C() {
    if (gGame.mMode == 0 && FindLevelObject(LevelNextOfKind(10, 0))) {
        s32 less = lbl_80096040;
        if (gGame.mMission == 2) less -= 0x64000;
        if (gGame.mMission == 6) less -= 0x32000;
        if (less > 0) return (lbl_7FDBA868[Phase()] << 10) - ((less + 63) & ~63);
    }
    return lbl_7FDBA868[Phase()] << 10;
}

u32 fn_7FC083C4() { return lbl_7FDBAA08[gGame.mMission].a; }

u32 fn_7FC083E8() { return lbl_7FDBAA08[gGame.mMission].b; }

void fn_7FC0840C() {}

f32 fn_7FC08410() { return 0.1f; }

f32 MissionTerrainDistance() {
    if (gGame.mMission == 8 && gGame.mMissionPart == 0) return 40000.0f;
    if (gGame.mMission == 10 && (gGame.mMissionPart == 1 || gGame.mMissionPart == 3)) return 20000.0f;
    return lbl_7FDBB57C[gGame.mMission].mTerrainDistance;
}

f32 fn_7FC08484() { return lbl_7FDBB57C[gGame.mMission].x08_; }

s32 fn_7FC084A8() { return lbl_7FDBB57C[gGame.mMission].x00_; }

void MissionGetTerrain(MissionTerrain* terrain) {
    MemCopy(terrain, &lbl_7FDBB57C[gGame.mMission].mTerrain, sizeof(MissionTerrain));
    if ((gGame.mMission == 1 && gGame.mMissionPart == 2) || (gGame.mMission == 16 && gGame.mMissionPart == 1)) {
        terrain->x10_ = 0.38f;
        terrain->x18_ = 0.0f;
    }
}

void fn_7FC08578(void* out) { MemCopy(out, lbl_7FDBB57C[gGame.mMission].x6c_, 4); }

const ColorKey* MissionColorKeys() { return lbl_7FDBB57C[gGame.mMission].mColorKeys[gGame.mMissionPart]; }

void MissionFogOn(f32 scale) {
    const MissionFog* fog = &lbl_7FDBB57C[gGame.mMission].mFog[gGame.mMissionPart];
    fn_80036CC0(fog->mType, scale * fog->mStart, scale * fog->mEnd, gObjectCamera->mNear, gObjectCamera->mFar, *reinterpret_cast<const GXColor*>(&fog->mColor));
}

void MissionFogOff() {
    GXColor none;
    none.a = 0;
    none.b = 0;
    none.g = 0;
    none.r = 0;
    fn_80036CC0(0, 0.0f, 1.0f, 0.0f, 1.0f, none);
}

const MissionHangar* MissionSetHangar() {
    const MissionHangar* hangar = &lbl_7FDBC27C[gGame.mNextMission];
    gGame.mHangar = hangar->mHangar;
    gGame.x268_ = hangar->x04_;
    if (gGame.mNextMission != 12) return hangar;
    gGame.mHangarChoice = -1;
    gGame.mNextStep = kStepMission;
    return nullptr;
}
