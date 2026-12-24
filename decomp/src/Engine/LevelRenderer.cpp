#include "Engine/LevelRenderer.hpp"

#include "Engine/DrawFifo.hpp"
#include "Engine/FrameMemory.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelFrame.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/ShadingImage.hpp"
#include "Engine/VertexMesh.hpp"
#include "Game/Briefing.hpp"
#include "Game/Craft.hpp"
#include "Game/Game.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"


u32 lbl_80096110;
u32 lbl_80096114;
u32 lbl_80096118;
u32 lbl_8009611C;
u32 lbl_80096120;
GXColor lbl_80096124;
GXColor lbl_80096128;
SunAngles lbl_8009612C;
u32 lbl_80096134;                        // how many suns LevelSetSuns has set
bool lbl_80096138;                       // LevelSetAmbient has set
Color lbl_8009613C[2];
u32 lbl_80096144;
Vec3 lbl_7FE05CD0[2];

static inline void SetPlanet(f32 pitch, f32 heading, u8 r, u8 g, u8 b) {
    lbl_8009612C.mPitch = pitch;
    lbl_8009612C.mHeading = heading;
    lbl_80096124.r = r;
    lbl_80096124.g = g;
    lbl_80096124.b = b;
    lbl_80096124.a = 0xFF;
}

static inline void SetPlanetLight(u8 r, u8 g, u8 b) {
    lbl_80096128.r = r;
    lbl_80096128.g = g;
    lbl_80096128.b = b;
    lbl_80096128.a = 0xFF;
}

void fn_7FD29758() {
    lbl_80096200 = static_cast<Renderer*>(MemNew(sizeof(Renderer)));
    fn_7FD33910(lbl_80096200, 3, 0x80, 4, 4, 0x18, 0x20);
    GXColor ambient;
    ambient.r = 0xFF;
    ambient.g = 0;
    ambient.b = 0xFF;
    ambient.a = 0xFF;
    GXColor logo;
    logo.r = 0x28;
    logo.g = 0x24;
    logo.b = 0x20;
    logo.a = 0xFF;
    ImageFilter filters[2];
    MemClear(filters, sizeof(filters));
    filters[0].mBias = -1.5f;
    filters[1].mBias = 0.0f;
    fn_7FD33D34(lbl_80096200, filters);
    lbl_80096110 = fn_7FD341D8(lbl_80096200, "onlyDir", &ambient, 0);
    lbl_80096114 = fn_7FD341D8(lbl_80096200, "planetFX", &lbl_80096124, 0);
    lbl_80096118 = fn_7FD341D8(lbl_80096200, "rebellogoFX", &logo, 0);
    lbl_8009611C = 1;
    lbl_80096120 = lbl_80096110 | 1;
    lbl_80096134 = 0;
    lbl_80096138 = false;
}

void fn_7FD29870(s32 mission, s32 part) {
    fn_7FD3429C(lbl_80096200, fn_7FC07D90());
    fn_7FD341D0(lbl_80096200, 1.0f);
    fn_7FD342C0(lbl_80096200, 0);
    fn_7FD345D4(lbl_80096200, 1, 25);
    fn_7FD33D7C(lbl_80096200, fn_7FC07DB0());
    fn_7FD33D84(lbl_80096200, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0.04f, 200.0f, -200.0f, 0.0f, 500.0f, 0.0f);
    fn_7FD33FA4(lbl_80096200, "envmap/hilite");
    fn_7FD33EF0(lbl_80096200);
    FrameMemoryInit(fn_7FC08164(), lbl_800960F8);
    fn_7FD2B934(fn_7FC0828C());
    fn_7FD31FF4();
    switch (mission) {
        case kMissionTatooine:
            if (part == 2) {
                fn_7FD33D84(lbl_80096200, 2, 0xFF, 0x5B, 0x65, 0x69, 0, 0, 0.04f, 164.0f, -207.0f, 50.0f, 650.0f, 0.0f);
            }
            break;
        case kMissionDs1:
        case kMission16:
            SetPlanet(345.0f, 357.0f, 0x29, 0x2D, 0x34);
            SetPlanetLight(0xFF, 0xFE, 0xFF);
            break;
        case kMission17:
            SetPlanet(190.0f, 327.5f, 0x9E, 0x87, 0xA5);
            SetPlanetLight(0xE1, 0xEE, 0xFF);
            break;
        case kMissionHoth: fn_7FD345D4(lbl_80096200, 1, 45); break;
        case kMissionPrefsbelt:
            switch (part) {
                case 0:
                    fn_7FD33D84(lbl_80096200, 2, 0xDB, 0x57, 0x5E, 0x63, 0, 1, 0.04f, -21.1f, -146.2f, -184.2f, 90.9f, 0.0f);
                    fn_7FD33E54(lbl_80096200, 0xCD, 0x6A, 0x71, 0x81, -151.1f, -200.8f, 2.7f, 150.1f);
                    break;
                case 1:
                    fn_7FD33D84(lbl_80096200, 2, 0xA0, 0x95, 0x92, 0x98, 0, 0, 0.04f, 650.0f, -247.0f, -2416.0f, 1100.0f, 0.0f);
                    fn_7FD33E54(lbl_80096200, 0x64, 0x95, 0x92, 0x98, 650.0f, -247.0f, -2416.0f, 1100.0f);
                    fn_7FD33E84(lbl_80096200, 0x95, 0x94, 0x97, 1450.0f, 1700.0f, -200.0f);
                    break;
            }
            break;
        case kMissionBespin:
            switch (part) {
                case 0:
                    fn_7FD33D84(lbl_80096200, 1, 0xFF, 0x8C, 0x5A, 0x37, 0, 0, 0.005f, -1150.0f, -1350.0f, -340.0f, 85.0f, 0.0f);
                    fn_7FD33E84(lbl_80096200, 0xD1, 0x8C, 0x43, 1150.0f, 1350.0f, -200.0f);
                    break;
                case 1:
                    fn_7FD33D84(lbl_80096200, 1, 0xFF, 0xD1, 0x8C, 0x43, 1, 0, 0.005f, 2150.0f, 2350.0f, -340.0f, 85.0f, -200.0f);
                    break;
            }
            break;
        case kMissionEndor:
            SetPlanet(168.5f, 290.0f, 0x1C, 0x1D, 0x20);
            SetPlanetLight(0xFF, 0xFE, 0xFF);
            break;
        case kMissionDs2:
            SetPlanet(352.5f, 290.0f, 0x1C, 0x1D, 0x20);
            SetPlanetLight(0xFF, 0xFE, 0xFF);
            break;
    }
    lbl_80096134 = 0;
    lbl_80096138 = false;
}

void fn_7FD29CF0() {
    fn_7FD2B9D8();
    fn_7FD322A4();
    FrameMemoryClose();
    fn_7FD33F4C(lbl_80096200);
    fn_7FD33FF0(lbl_80096200);
}

void fn_7FD29D28(const Mtx34* world, const Vec3* pos) { fn_7FD33ACC(lbl_80096200, const_cast<Mtx34*>(world), pos); }

void fn_7FD29D58(const Mtx34* world, const Vec3* pos) {
    const Vec3* directions;
    Vec3 light;
    const Color* colors;
    GXColor color;
    Mtx34 turn;
    u32 ambient;
    s32 i;
    const GXColor* own;
    if (lbl_80096138) {
        ambient = lbl_80096144;
    } else {
        ambient = MissionAmbient();
    }
    color = reinterpret_cast<GXColor&>(ambient);
    fn_7FD33CA4(lbl_80096200, 1, &color);
    fn_7FD33CA4(lbl_80096200, lbl_80096110, &color);
    fn_7FD33CCC(lbl_80096200, const_cast<Mtx34*>(world), pos);
    if (lbl_80096134) {
        LevelApplySuns();
    } else {
        switch (gGame.mMission) {
            case 24: {
                own = BriefingGetLight(&light);
                fn_7FD33CA4(lbl_80096200, 1, own);
                fn_7FD34208(lbl_80096200, lbl_80096120, 1, &own[1], &light);
                break;
            }
            default: {
                const s32 count = MissionSuns(&directions, &colors);
                for (i = 0; i < count; i++) {
                    const s32 leads = i == 0 ? 1 : 0;
                    fn_7FD34208(lbl_80096200, lbl_80096120, leads, reinterpret_cast<const GXColor*>(&colors[i]),
                                &directions[i]);
                }
                break;
            }
        }
    }

    switch (gGame.mMission) {
        case kMissionDs1:
        case kMissionEndor:
        case kMissionDs2:
        case kMission16:
        case kMission17:
            fn_7FC8FF80(&turn, lbl_8009612C.mPitch);
            fn_7FC908C0(&turn, lbl_8009612C.mHeading);
            fn_7FC8FBEC(&light, &turn, &lbl_7FDCA04C);
            fn_7FD33CA4(lbl_80096200, lbl_80096114, &lbl_80096124);
            fn_7FD34208(lbl_80096200, lbl_80096114, 1, &lbl_80096128, &light);
            break;
    }
    fn_7FD33D7C(lbl_80096200, fn_7FC07DB0());
    fn_7FD33B58(lbl_80096200, gGame.mDelta);
    fn_7FD340EC(lbl_80096200);
    fn_7FD34048(lbl_80096200);
}

void LevelSetSuns(u32 count, const Vec3* first, const Vec3* second, const Color* firstColor, const Color* secondColor) {
    if (count) {
        lbl_7FE05CD0[0] = *first;
        lbl_8009613C[0] = *firstColor;
        if (count == 2) {
            lbl_7FE05CD0[1] = *second;
            lbl_8009613C[1] = *secondColor;
        }
    }
    lbl_80096134 = count;
}

void LevelSetAmbient(const Color* color) {
    if (color) {
        lbl_80096144 = *reinterpret_cast<const u32*>(color);
        lbl_80096138 = true;
    } else {
        lbl_80096138 = false;
    }
}

static inline f32 Clamp(f32 x, f32 low, f32 high) { return x < low ? low : x > high ? high : x; }

f32 fn_7FD2A018(const Mtx34* matrix, const ModelCorners* box, f32 from, f32 over, f32 most) {
    // Its corners, the middles of four sides and its own
    static const Vec3 kSpots[13] = {
        {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 1.0f},
        {1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f},
        {1.0f, 0.5f, 0.5f}, {0.0f, 0.5f, 0.5f}, {0.5f, 1.0f, 0.5f}, {0.5f, 0.0f, 0.5f},
        {0.5f, 0.5f, 0.5f}
    };
    f32 nearest = 1e10f;
    for (u32 i = 0; i < 13; i++) {
        Vec3 spot;
        spot.x = box->mMin.x * kSpots[i].x + box->mMax.x * (1.0f - kSpots[i].x);
        spot.y = box->mMin.y * kSpots[i].y + box->mMax.y * (1.0f - kSpots[i].y);
        spot.z = box->mMin.z * kSpots[i].z + box->mMax.z * (1.0f - kSpots[i].z);
        fn_7FC8F9F0(&spot, matrix, &spot);
        VecSub(&spot, &spot, &gGame.mCamera.mPlace.mPos);
        const f32 distance = fn_7FC90A9C(&spot);
        if (distance < nearest) nearest = distance;
    }
    f32 part = Clamp(nearest - from, 0.0f, over) / over;
    part = 1.0f + part * most;
    return part;
}

#define SUM(color) ((color).r + (color).g + (color).b)

// The brighter one of two suns comes first
void LevelApplySuns() {
    const s32 first = SUM(lbl_8009613C[0]);
    s32 second = SUM(lbl_8009613C[1]);
    if (lbl_80096134 == 1) second = 0;
    const s32 firstLeads = second > first ? 0 : 1;
    const s32 secondLeads = second > first ? 1 : 0;
    fn_7FD34208(lbl_80096200, lbl_80096120, firstLeads, reinterpret_cast<const GXColor*>(&lbl_8009613C[0]), &lbl_7FE05CD0[0]);
    if (lbl_80096134 == 2) {
        fn_7FD34208(lbl_80096200, lbl_80096120, secondLeads, reinterpret_cast<const GXColor*>(&lbl_8009613C[1]),
                    &lbl_7FE05CD0[1]);
    }
}
