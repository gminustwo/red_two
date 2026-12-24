#include "Game/BriefingCraft.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelExtras.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Vec.hpp"
#include "Game/Briefing.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Progress.hpp"
#include "Sdk/GX.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"

extern Font* lbl_80096370;              // the briefing room's

enum { kNumModels = 12, kNumCraft = 14 };
enum { kNoCraft = 0xFFFF };

static const char* gBriefingCraftModels[kNumModels] = {
    "gfxWIREOverlaysAWing", "gfxWIREOverlaysXWing", "gfxWIREOverlaysYWing", "gfxWIREOverlaysFalcon",
    "gfxWIREOverlaysSpeeder", "gfxWIREOverlaysSkyhopper", "gfxWIREOverlaysBWing", "gfxWIREOverlaysSlave1",
    "gfxWIREOverlaysTieFighter", "gfxWIREOverlaysVadersTie", "gfxWIREOverlaysImperialShutt", "gfxWIREOverlaysNSF1"};

static const Vec3 kModelPlaces[kNumModels] = {
    {0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, -10.0f}, {0.0f, 7.5f, -10.0f},
    {0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, -10.0f}};
static const f32 kModelSizes[kNumModels] = {0.6f, 0.4f, 0.4f, 0.25f, 0.8f, 0.4f, 0.4f, 0.25f, 0.4f, 0.4f, 0.15f, 0.45f};
static const u8 kCraftModels[kNumCraft] = {1, 6, 0, 1, 4, 2, 3, 3, 8, 9, 5, 10, 7, 11};     // by craft
static const s32 kBitCraft[kNumCraft] = {0, 5, 2, 1, 4, 6, 8, 9, 3, 13, 12, kNoCraft, 10, 11};      // by bit

ModelHandle gBriefingCraftWires[kNumModels];
BriefingCraft* gBriefingCraft;

#define RANDOM(low, range) ((low) + (range) / 255.0f * s32(Random() & 0xFF))

void BriefingCraftLoad() {
    for (u8 i = 0; i < kNumModels; i++) {
        gBriefingCraftWires[i] = ModelNew(gBriefingCraftModels[i], 0);
        ModelMakeWireFrame(gBriefingCraftWires[i]);
    }
}

void BriefingCraftUnload() {
    for (u8 i = 0; i < kNumModels; i++) ModelDelete(gBriefingCraftWires[i]);
}

static inline void Flicker(f32* value, f32* target, f32* time) {
    if (*value < *target) {
        *value = FAtMost(*value + gObjectDelta / *time, *target);
    } else if (*value > *target) {
        *value = FClamp(*value - gObjectDelta / *time, *target, *value);
    } else {
        *target = RANDOM(0.975f, 0.05f);
        *time = RANDOM(0.1f, 0.5f);
    }
}

void BriefingCraftIconDraw(BriefingCraftIcon* icon, f32 x, f32 y, f32 alpha) {
    Mtx44 projection;
    Mtx34 matrix;
    Flicker(&icon->mSize, &icon->mSizeTarget, &icon->mSizeTime);
    Flicker(&icon->mDepth, &icon->mDepthTarget, &icon->mDepthTime);
    MTXPerspective(&projection, 100.0f, gObjectCamera->mAspect, gObjectCamera->mNear, gObjectCamera->mFar);
    fn_8003761C(&projection, 0);
    fn_80037A9C(x + kModelPlaces[icon->mModel].x - 320.0f, y + kModelPlaces[icon->mModel].y - 240.0f, 640.0f, 264.0f, 0.0f,
                1.0f);
    fn_7FC8FE8C(&matrix, icon->mSize * kModelSizes[icon->mModel], icon->mSize * kModelSizes[icon->mModel],
                icon->mDepth * kModelSizes[icon->mModel]);
    fn_7FC908C0(&matrix, icon->mAngleY);
    fn_7FC90820(&matrix, icon->mAngleX);
    fn_7FC907F8(&matrix, 0.0f, 0.0f, kModelPlaces[icon->mModel].z);
    const f32 light = RANDOM(0.9f, 0.2f);
    if (icon->mUsable)
        ModelSetColor(gBriefingCraftWires[icon->mModel], 100, 255, 100, u8(230.0f * light * alpha));
    else
        ModelSetColor(gBriefingCraftWires[icon->mModel], 255, 100, 120, u8(230.0f * light * alpha));
    fn_7FD33D10(lbl_80096200, 7);
    ModelDrawWireFrame(gBriefingCraftWires[icon->mModel], &matrix, 3, 1);
    fn_7FD33D10(lbl_80096200, 3);
    fn_8003761C(&gObjectCamera->xa4_, 0);
    fn_80037A9C(0.0f, 0.0f, 640.0f, 264.0f, 0.0f, 1.0f);
    icon->mAngleX += 25.0f * gObjectDelta;
    if (icon->mAngleX > 360.0f) icon->mAngleX -= 360.0f;
    icon->mAngleY += 45.0f * gObjectDelta;
    if (icon->mAngleY > 360.0f) icon->mAngleY -= 360.0f;
}

static inline void InitIcon(BriefingCraftIcon* icon, s32 craft, bool usable) {
    icon->mModel = kCraftModels[craft];
    icon->mUsable = usable;
    icon->mSize = icon->mSizeTarget = 1.0f;
    icon->mDepth = icon->mDepthTarget = 1.0f;
    icon->mAngleX = 30.0f / 255.0f * s32(Random() & 0xFF);
    icon->mAngleY = 360.0f / 255.0f * s32(Random() & 0xFF);
}

static inline s32 ByUpgrade(u32 upgrade, s32 with, s32 without) {
    return u8(UpgradeLevel(&gProgress, gProgress.mPilot, upgrade)) ? with : without;
}

BriefingCraft::BriefingCraft(u32 usable, u32 offered) {
    mCount = 0;
    u32 bit = 1;
    for (u32 i = 0; i < 32; i++, bit <<= 1)
        if ((offered & bit) && kBitCraft[i] != kNoCraft)
            InitIcon(&mIcons[mCount++], kBitCraft[i], (usable & bit) != 0);
    fn_7FD3EA2C(&mBox, lbl_80096370);
    fn_7FD3E9D4(&mBox, true, 1.5f, 1.5f, 0.7f);
    fn_7FD3E9C0(&mBox, 2);
    fn_7FD3EA00(&mBox, 0, 255, 255, 255, 255);
    fn_7FD3EA1C(&mBox, 0.27499986f);
    if (mCount == 1)
        fn_7FD3E9A4(&mBox, 320.0f, 270.0f);
    else
        fn_7FD3E9A4(&mBox, 320.0f, 205.0f);
    fn_7FD3FE64(mText, BriefingText(13), BriefingText(ByUpgrade(4, 10, 9)), BriefingText(ByUpgrade(5, 12, 11)));
    mAlpha = 0.0f;
    mDone = false;
    if ((mNext = gBriefingCraft) != nullptr) mNext->mPrev = this;
    mPrev = nullptr;
    gBriefingCraft = this;
}

// The compiler's form of the destructor: how > 0 frees the memory as well.
BriefingCraft* BriefingCraftDelete(BriefingCraft* craft, s16 how) {
    if (craft) {
        for (u8 i = 0; i < craft->mCount; i++) {}
        if (craft->mPrev)
            craft->mPrev->mNext = craft->mNext;
        else
            gBriefingCraft = craft->mNext;
        if (craft->mNext) craft->mNext->mPrev = craft->mPrev;
        fn_7FD3E1F8(&craft->mBox, -1);
        if (how > 0) MemDelete(craft);
    }
    return craft;
}

// One in the middle, or two rows of them
void BriefingCraftDraw(BriefingCraft* craft) {
    if (craft->mCount != 0) {
        if (craft->mCount == 1) {
            BriefingCraftIconDraw(&craft->mIcons[0], 320.0f, 205.0f, craft->mAlpha);
        } else {
            u8 i;
            const u8 upper = craft->mCount / 2;
            f32 x = -0.5f * (80.0f * upper);
            for (i = 0; i < upper; i++) {
                BriefingCraftIconDraw(&craft->mIcons[i], 360.0f + x, 150.0f, craft->mAlpha);
                x += 80.0f;
            }
            const u8 lower = craft->mCount - i;
            if (lower != 0) {
                x = -0.5f * (80.0f * lower);
                for (; i < craft->mCount; i++) {
                    BriefingCraftIconDraw(&craft->mIcons[i], 360.0f + x, 270.0f, craft->mAlpha);
                    x += 80.0f;
                }
            }
        }
    }
}

void BriefingCraftUpdateAll() {
    BriefingCraft* craft;
    BriefingCraft* next;
    for (craft = gBriefingCraft; craft; craft = next) {
        next = craft->mNext;
        if (craft->mCount != 0) {
            const f32 size = RANDOM(0.99f, 0.02f);
            const f32 light = RANDOM(0.9f, 0.2f);
            fn_7FD3EA1C(&craft->mBox, 0.27499986f * size);
            fn_7FD3E9F8(&craft->mBox, FClamp(craft->mAlpha * light, 0.0f, 1.0f));
            fn_7FD3E454(&craft->mBox, craft->mText);
        }
        craft->mAlpha = FClamp(craft->mDone ? craft->mAlpha - 3.0f * gObjectDelta : craft->mAlpha + 3.0f * gObjectDelta,
                               0.0f, 1.0f);
        if (craft->mAlpha == 0.0f) BriefingCraftDelete(craft, 1);
    }
}

void BriefingCraftDrawAll() {
    BriefingCraft* next;
    for (BriefingCraft* craft = gBriefingCraft; craft; craft = next) {
        next = craft->mNext;
        BriefingCraftDraw(craft);
    }
}

void BriefingCraftDeleteAll() {
    BriefingCraft* next;
    for (BriefingCraft* craft = gBriefingCraft; craft; craft = next) {
        next = craft->mNext;
        BriefingCraftDelete(craft, 1);
    }
}
