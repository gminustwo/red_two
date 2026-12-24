#include "Engine/Camera.hpp"
#include "Engine/Geometry.hpp"
#include "Engine/Math.hpp"
#include "Engine/Renderer.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/EngineGlow.hpp"
#include "Game/Flares.hpp"
#include "Game/Game.hpp"
#include "Game/HudSpriteInit.hpp"
#include "Game/ObjectRegistry.hpp"

// The first half of Flares.cpp: which flares can be seen, and the pictures of one frame.

struct FlareSpot {
    FlareSpot* mNext;
    f32 mX;                 // +0x04: on the screen, -1 to 1
    f32 mY;
    f32 mAngle;             // +0x0C
    f32 mSize;              // +0x10
    u8 mBright;             // +0x14
};
CHECK_SIZEOF(FlareSpot, 0x18);

enum { kNumFlareSpots = 128, kCraftKind = 9, kKind6 = 6 };

extern FlareSpot gFlareSpots[kNumFlareSpots];
extern FlareSpot* gFlareLists[kNumFlareKinds];
extern FlareSpot* gFreeFlareSpots;
extern u8 gFlareTurn;       // a turn, 0 to 7, for the next new flare: each one looks only every eighth time whether it is hidden


static inline void EmptyLists() {
    u32 i;
    for (i = 1; i < kNumFlareSpots; i++) gFlareSpots[i - 1].mNext = &gFlareSpots[i];
    gFlareSpots[i - 1].mNext = nullptr;
    gFreeFlareSpots = gFlareSpots;
    for (i = 0; i < kNumFlareKinds; i++) gFlareLists[i] = nullptr;
}

void fn_7FC7F570() {
    u32 i;
    for (i = 1; i < kNumFlareSpots; i++) gFlareSpots[i - 1].mNext = &gFlareSpots[i];
    gFlareSpots[i - 1].mNext = nullptr;
    gFreeFlareSpots = gFlareSpots;
    for (u32 k = 0; k < kNumFlareKinds; k++) gFlareLists[k] = nullptr;
}

static inline f32 Close(f32 distance, f32 range) { return 1.0f - FClamp(distance, 0.0f, range) / range; }

static inline bool WasSeen(const Flare* flare) {
    const bool seen = flare->mSeen;
    return seen;
}

static inline bool InScenePart(s32 part) { return gGame.mMissionPart == part && gGame.mInScene; }
static inline bool InFirstScene() {
    bool result = false;
    if (InScenePart(0) && gGame.mScene == 0) result = true;
    return result;
}

static const u32 kHides[2] = {kCraftKind, kKind6};      // the kinds of objects that hide a flare

void fn_7FC7F74C(Flare* flare, const Placement* place, f32 forward) {
    if (flare->mKind == Flare::kNone) return;
    if (flare->mNew) {
        const s32 turn = gFlareTurn;
        flare->mTurnToLook = turn;
        gFlareTurn = (turn + 1) & 7;
        flare->mSeen = false;
    }
    FlareSpot* spot = gFreeFlareSpots;
    if (spot) {
        Vec3 at, toCamera, pos;
        Vec4 screen;
        VecAddScaled(&pos, &place->mPos, &place->mAxis.z, forward);
        fn_7FC8F9F0(&at, &gObjectCamera->mWorld, &pos);
        if (-at.z >= gObjectCamera->mNear) {
            MtxMulPoint(&screen, &gObjectCamera->xa4_, &at);
            if (FAbs(0.5f * screen.x) <= screen.w && FAbs(0.5f * screen.y) <= screen.w) {
                VecSub(&toCamera, &gObjectCamera->mPlace.mPos, &pos);
                const f32 distance = fn_7FC90D50(&toCamera);
                bool blinds = false;
                u8 visible;
                f32 facing = VecDot(&place->mAxis.z, &toCamera);
                if (facing > 0.0f) {
                    f32 strength;
                    if (flare->mGlareRange != 0.0f && distance < flare->mGlareRange) {
                        f32 edge;
                        strength = 0.5f * (1.0f - (FClamp(distance, 0.25f * flare->mGlareRange, flare->mGlareRange) - 0.25f * flare->mGlareRange) / (0.75f * flare->mGlareRange));
                        const f32 close = 0.15f * flare->mGlareRange;
                        strength += Close(distance, close);
                        edge = 0.02f + 0.08f * (1.0f - distance / flare->mGlareRange);
                        const f32 ahead = (FClamp(-VecDot(&place->mAxis.z, &gObjectCamera->mPlace.mAxis.z), 1.0f - edge, 1.0f) - (1.0f - edge)) / edge;
                        if (ahead > 0.0f) {
                            Vec3 way;
                            VecSubScaled(&way, &place->mPos, &place->mAxis.z, 3.484f * (0.5f * flare->mSize));
                            VecSub(&way, &gObjectCamera->mPlace.mPos, &way);
                            fn_7FC90D50(&way);
                            const f32 cosine = VecDot(&place->mAxis.z, &way);
                            if (cosine >= 0.0f) {
                                edge = 0.002f + 0.01f * (1.0f - distance / flare->mGlareRange);
                                const f32 glare = strength * ahead * (FClamp(cosine, 1.0f - edge, 1.0f) - (1.0f - edge)) / edge;
                                GlareAdd(glare);
                                if (glare > 0.25f) blinds = true;
                            }
                        }
                    }
                    facing = 10.0f * FMin(facing, 0.1f);
                    bool always;
                    if (gGame.mMode == 1)
                        always = true;
                    else
                        always = InFirstScene();
                    if (flare->mTurnToLook == 0 || flare->mNew || always) {
                        const f32 start = 2.0f + flare->mClear;
                        RayHit hit;
                        if (!InCockpit()) {
                            if (distance > start) {
                                VecAddScaled(&at, &pos, &toCamera, start);
                                visible = !fn_7FCACF5C(&at, &toCamera, 14, &hit, kHides, 2, nullptr, 0, distance - start);
                            } else {
                                visible = true;
                            }
                        } else {
                            if (distance > start) {
                                const ObjectId craft = gCraftManager.mCraft->mId;
                                VecNeg(&toCamera, &toCamera);
                                VecAddScaled(&at, &gObjectCamera->mPlace.mPos, &toCamera, start);
                                visible = !fn_7FCACF5C(&at, &toCamera, 14, &hit, kHides, 2, &craft, 1, distance - start);
                            } else {
                                visible = true;
                            }
                        }
                        flare->mSeen = visible;
                    } else {
                        visible = WasSeen(flare);
                    }
                } else {
                    visible = false;
                    facing = 0.0f;
                }
                // it comes and goes
                if (visible) {
                    if (flare->mFade != 1.0f) {
                        flare->mFade += 6.0f * gObjectDelta;
                        if (flare->mFade > 1.0f) flare->mFade = 1.0f;
                    }
                } else {
                    if (flare->mFade != 0.0f) {
                        flare->mFade -= 12.0f * gObjectDelta;
                        if (flare->mFade < 0.0f) flare->mFade = 0.0f;
                    }
                }
                // and is larger while it blinds
                if (blinds && flare->mGrows) {
                    if (flare->mGrown < 1.5f) {
                        flare->mGrown += 1.5f * gObjectDelta;
                        if (flare->mGrown > 1.5f) flare->mGrown = 1.5f;
                    }
                } else {
                    if (flare->mGrown > 1.0f) {
                        flare->mGrown -= 0.25f * gObjectDelta;
                        if (flare->mGrown < 1.0f) flare->mGrown = 1.0f;
                    }
                }
                if (flare->mFade != 0.0f) {
                    gFreeFlareSpots = gFreeFlareSpots->mNext;
                    spot->mNext = gFlareLists[flare->mKind];
                    gFlareLists[flare->mKind] = spot;
                    spot->mX = screen.x / screen.w;
                    spot->mY = screen.y / screen.w;
                    spot->mSize = flare->mGrown * flare->mSize / screen.w;
                    const f32 length = fn_7FC8E954(spot->mX * spot->mX + spot->mY * spot->mY);
                    if (length != 0.0f)
                        spot->mAngle = flare->mTurn * -fn_7FC8DE10(spot->mY / length);
                    else
                        spot->mAngle = 0.0f;
                    spot->mBright = s32(facing * (flare->mBrightness * flare->mFade));
                }
            }
        }
    }
    flare->mTurnToLook = (flare->mTurnToLook + 1) & 7;
    flare->mNew = false;
}

static inline void DrawSpots(HudSprite* sprite, const FlareSpot* first) {
    for (const FlareSpot* spot = first; spot; spot = spot->mNext) {
        fn_7FC69494(sprite, spot->mBright, spot->mBright, spot->mBright, 255);
        fn_7FC69634(sprite, false, spot->mX, spot->mY, spot->mSize, spot->mSize, spot->mAngle);
    }
}

static inline void DrawList(HudSprite* sprite, const FlareSpot* spots) {
    fn_7FC6929C(sprite);
    fn_80036F74(1, 1, 1, 0);
    if (InCockpit()) fn_800370F8(1, 3, 0);
    DrawSpots(sprite, spots);
}

void fn_7FC7FECC() {
    if (InCockpit()) fn_7FD34424(lbl_80096200, -15.0f);
    fn_7FC69444();
    for (u32 i = 0; i < kNumFlareKinds; i++) {
        if (gFlareLists[i]) DrawList(&gFlareSprites[i], gFlareLists[i]);
    }
    if (lbl_80095DC8->IsView(CraftView::kCockpit)) fn_7FD34510(lbl_80096200);
    EmptyLists();
    fn_7FC153C0();
}
