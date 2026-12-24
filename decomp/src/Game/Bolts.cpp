#include "Game/Bolts.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelFrame.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/HudSpriteInit.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/ShotFlash.hpp"
#include "Game/SoundPool.hpp"
#include "Game/Stats.hpp"
#include "Game/Weapons.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

#ifndef __MWERKS__
#define CALLED [[clang::noinline]]      // the game calls it here
#endif
#include "Game/NewObject.hpp"
#include "System/Runtime.hpp"


struct BoltGroup {
    Bolt mBolts[kBoltsInGroup];
    u8 xe80_[0x80];             // the locked cache is filled 32 bytes at a time
};
CHECK_SIZEOF(BoltGroup, 0xF00);

enum { kMostSolids = 16, kNumBoltLists = 4, kBoltListSize = 0xA80, kIonRearKind = 0x14 };

const f32 kFar = 1e37f;

s32 gImageKinds[kNumBoltColors] = {0x10, 0xF, 0x11, 0x12, 0x13};        // the objects are drawn color by color
f32 gBuildNumbers[5] = {0.5f, 0.0f, 1.0f, 0.1f, 10.0f};     // for BoltsBuild
static const char* gBoltPictures[kNumBoltColors] = {"weapons/lasGreen", "weapons/lasRed", "weapons/lasBlue", "weapons/lasPinkyRed",
                                                    "weapons/lasDeepRed"};
char gPaletteFile[] = "weapons/colors";
static const char* gNozzlePictures[kNumBoltColors] = {"weapons/lasNozGreen", "weapons/lasNozRed", "weapons/lasNozBlue",
                                                      "weapons/lasNozPinkyRed", "weapons/lasNozDeepRed"};
extern const u32 gIonRearTable[];
extern const u32 gNozzleTable[];
extern const u32 gImageTable[];
u8 gGlowRows[kNumBoltColors] = {0x10, 0x20, 0x30, 0x20, 0x20};         // where in gBoltPalette they begin
GXColor gBoltAmbient = {255, 255, 255, 255};
const u32 kBoltTargets[1] = {9};
const u32 kIonRearStops[1] = {9};

void ImagesDraw();
IonRear* IonRearNew();
bool IonRearInit(IonRear* rear, const Placement* place, ObjectId owner, f32 speed, f32 ownSpeed);
void IonRearSetUpDraw();

#ifdef __MWERKS__
#define RootEstimate(x) __frsqrte(x)
#else
#define RootEstimate(x) __builtin_ppc_frsqrte(x)
#endif

GXTexObj gNozzleTextures[kNumBoltColors];
ImageHeader* gNozzleImages[kNumBoltColors];
ObjectId gSolids[kMostSolids];
HudSprite gBoltSprites[kNumBoltColors];
u32 gBoltsUsed[kNumBoltGroups];                         // a bit for each
u16 gBoltListSizes[kNumBoltGroups];
Camera gBoltCamera;

u8 gReady[kNumBoltColors];
u32* gBoltPalette;                                      // "weapons/colors": 16 for each of 4 rows
s32 gNumSolids;
typedef u8 BoltLists[kNumBoltLists][kBoltListSize];

BoltGroup* gBoltGroups;
BoltLists* gBoltLists;                                  // for each group kNumBoltLists, in turns
u8 gBoltList;
u8 gBoltListDrawn;

static inline WObject* Object(LaserImage* image) { return reinterpret_cast<WObject*>(image); }

// How much wider a bolt is drawn at that part of the way to the far plane, so that it stays visible.
static inline f32 Widen(f32 part) { return part > 0.1f ? 1.0f + 10.0f * (part - 0.1f) : 1.0f; }

bool ImageInit(LaserImage* image, const Placement* place, s32 color, s32 kind, f32 size, f32 length) {
    image->mType = color;
    WObjectAddKind(reinterpret_cast<WObject*>(image), 10);
    WObjectAddKind(reinterpret_cast<WObject*>(image), kind);
    image->mPlace.mAxis.z = place->mAxis.z;
    image->mPlace.mAxis.x = place->mAxis.x;
    image->mPlace.mAxis.y = place->mAxis.y;
    image->mPlace.mPos = place->mPos;
    image->mSize = size;
    image->mLength = length;
    image->mTo = 0.0f;
    image->mFrom = 1.0f;
    image->mColor.a = 255;
    return true;
}

// Additive light: the texture times the alpha of a color.
static inline void SetUpGlow() {
    fn_7FD33BDC(lbl_80096200);
    fn_80036468(0, 15, 3, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 7, 7, 6);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0, 0, 255);
    fn_800327D4(0, 1, 4, 60, 0, 125);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 1, 1, 0);
    fn_800370F8(1, 3, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80036C8C(1);
    fn_80032AA4(1);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 4, 0);
}

void ImageDraw(LaserImage* image, s32) {
    if (!image->GetReady()[image->mType]) {
        image->GetReady()[image->mType] = true;
        SetUpGlow();
        fn_80035284(image->GetTexture(image->mType), 0);
        fn_8003785C(60);
    }
    Vec3 pos, end, middle, side, dir, way;
    Mtx34 m;
    PlacementMatrix(&image->mPlace, &m);
    fn_7FC90610(&m, &gObjectCamera->mWorld, &m);
    pos.x = m.m[0][3];
    dir.x = m.m[0][2];
    pos.y = m.m[1][3];
    dir.y = m.m[1][2];
    pos.z = m.m[2][3];
    dir.z = m.m[2][2];
    VecSubScaled(&middle, &pos, &dir, 0.5f * image->mLength);
    if (fn_7FD27E54(&middle, 0.5f * image->mLength)) {
        VecSubScaled(&end, &pos, &dir, image->mLength);
        fn_7FC8FC40(&side, &dir, &pos);
        side.z = 0.0f;
        fn_7FC90D50(&side);
        VecSub(&way, &image->mPlace.mPos, &gObjectCamera->mPlace.mPos);
        const f32 wide = Widen(FClamp(fn_7FC90A9C(&way) / gObjectCamera->mFar, 0.0f, 1.0f));
        side.x *= image->mSize * wide;
        side.y *= image->mSize * wide;
        fn_800366EC(1, image->mColor);
        fn_80037BB4(0);
        fn_80033130(0x80, 0, 4);
        GXPosition3f32(pos.x + side.x, pos.y + side.y, pos.z);
        GXPosition2f32(image->mTo, 0.0f);
        GXPosition3f32(end.x + side.x, end.y + side.y, end.z);
        GXPosition2f32(image->mFrom, 0.0f);
        GXPosition3f32(end.x - side.x, end.y - side.y, end.z);
        GXPosition2f32(image->mFrom, 1.0f);
        GXPosition3f32(pos.x - side.x, pos.y - side.y, pos.z);
        GXPosition2f32(image->mTo, 1.0f);
    }
}

u32 BoltTake(bool player) {
    for (u32 group = player ? 0 : kFirstOtherGroup; group < kNumBoltGroups; group++) {
        u32 used;
        if ((used = gBoltsUsed[group]) != 0xFFFFFFFF) {
            u32 bit = 1;
            for (u32 i = 0; i < kBoltsInGroup; i++) {
                if (!(bit & used)) {
                    gBoltsUsed[group] |= bit;
                    return i + group * kBoltsInGroup;
                }
                bit <<= 1;
            }
        }
    }
    return kNoBolt;
}

// The locked cache: two hits and one more, then two groups of bolts and the lists made from them.
#define CACHED(type, offset) (reinterpret_cast<type*>(0xE0000000 + (offset)))

f32 BoltFindGround(const Bolt* bolt, RayHit* out) {
    f32 length = bolt->mRange - bolt->mDone;
    if (length > 0.0f) {
        const bool onGround = fn_7FCACFA4(&bolt->mPos, &bolt->mDir, 4, CACHED(RayHit, 0xCC), nullptr, 0, nullptr, 0, length, 0.0f);
        if (onGround == true) length = CACHED(RayHit, 0xCC)->mDistance;
        s32 i;
        bool onSolid = false;
        for (i = gNumSolids - 1; i >= 0; i--) {
            if (ObjectById(gSolids[i])) {
                if (fn_7FCACFC4(gSolids[i], &bolt->mPos, &bolt->mDir, 2, 0, CACHED(RayHit, 0x12C), length, 0.0f)) {
                    length = CACHED(RayHit, 0x12C)->mDistance;
                    onSolid = true;
                }
            } else {
                gNumSolids--;
                for (s32 j = i; j < gNumSolids; j++) gSolids[j] = gSolids[j + 1];
            }
        }
        if (onSolid) {
            if (out) *out = *CACHED(RayHit, 0x12C);
            return CACHED(RayHit, 0x12C)->mDistance;
        }
        if (onGround) {
            if (out) *out = *CACHED(RayHit, 0xCC);
            return CACHED(RayHit, 0xCC)->mDistance;
        }
    }
    return kFar;
}

void BoltStart(u32 number, const Placement* muzzle, s32 color, s32 damage, ObjectId owner, bool glows, f32 width, f32 length,
               f32 speed, f32 ownSpeed, f32 late, f32 speedUp, f32 speedUpFrom) {
    Bolt* bolt = &gBoltGroups[u16(number) >> 5].mBolts[u16(number) & 31];
    bolt->mWidth = width;
    bolt->mLength = length;
    bolt->mFrom = 0.0f;
    bolt->mTo = 1.0f;
    bolt->mAlpha = 255;
    bolt->mColor = color;
    bolt->mFlags = glows ? Bolt::kGlows : 0;
    bolt->mOwner = owner;
    bolt->mNumExcept = 1;
    if (bolt->mOwner == gCraftManager.GetCraft()->mId) bolt->mFlags |= Bolt::kPlayers;
    bolt->mDamage = damage;
    bolt->mRange = 2.0f * speed;
    bolt->mDone = 0.0f;
    bolt->mAge = 0.0f;
    bolt->mInside = 0.0f;
    bolt->mFullLength = length;
    bolt->mOwnSpeed = ownSpeed;
    bolt->mSpeed = speed;
    bolt->mDir = muzzle->mAxis.z;
    bolt->mPos = muzzle->mPos;
    bolt->mFree = 0.0f;
    bolt->mLate = late;
    bolt->mSpeedUp = speedUp;
    if (0.0f != speedUp)
        bolt->mSpeedUpFrom = speedUpFrom;
    else
        bolt->mSpeedUpFrom = kFar;
    bolt->mGround = 0.0f;
    DCFlushRangeNoSync(bolt, sizeof(Bolt));
}

const f32 kPassNumbers[3] = {1000.0f, 0.0f, 56.25f};        // the last is 7.5 squared

// Assembly in the original, with a mistake: it takes the wrong halves of the registers, so x doesn't count.
#ifdef __MWERKS__
#pragma auto_inline off
#else
[[clang::noinline]]
#endif
bool BoltPasses(const Bolt* bolt, const Vec3* ear, f32 dt) {
    if (bolt->mDistance > kPassNumbers[0]) return false;
    const f32 y = ear->y - bolt->mPos.y, z = ear->z - bolt->mPos.z;
    const f32 along = z * bolt->mDir.z + y * bolt->mDir.y;
    if (along < kPassNumbers[1]) return false;
    if (along > bolt->mSpeed * dt) return false;
    if (z * z + y * y - along * along > kPassNumbers[2]) return false;
    return true;
}

#ifdef __MWERKS__
#pragma auto_inline on
#pragma peephole off            // what the compiler does by itself after an assembly function
#endif

static inline void BoltMove(Bolt* bolt, f32 way) {
    VecAddScaled(&bolt->mPos, &bolt->mPos, &bolt->mDir, way);
    bolt->mDone += way;
}

bool BoltUpdate(Bolt* bolt, f32 dt) {
    const f32 kFadeFrom = 0.95f;            // of its range
    f32 way = dt * (1.0f + bolt->mLate);
    bolt->mLate = 0.0f;
    bolt->mAge += way;
    if (bolt->mDone >= kFadeFrom * bolt->mRange) {
        if (bolt->mDone >= bolt->mRange) return false;
        bolt->mAlpha = u8(255.0f * (1.0f - 1.0f / (1.0f - kFadeFrom) * (bolt->mDone / bolt->mRange - kFadeFrom)));
    }
    bolt->mLength = FClamp(bolt->mAge * (bolt->mSpeed - bolt->mOwnSpeed), 0.0f, bolt->mFullLength);
    bolt->mTo = bolt->mLength / bolt->mFullLength;
    if (!(bolt->mFlags & Bolt::kHit)) {
        if (bolt->mSpeed * bolt->mAge >= bolt->mSpeedUpFrom) bolt->mSpeed += bolt->mSpeedUp * way;
        Vec3 off;
        if (BoltPasses(bolt, &gObjectCamera->mPlace.mPos, way)) {
            Placement at;
            at.mPos = bolt->mPos;
            at.mAxis.z = bolt->mDir;
            at.x3c_ = bolt->mSpeed;
            fn_7FD4EA9C(0x98, &at, true, 0, 1);
        }
        f32 reach;                  // it looks further ahead the further away it is
        way = bolt->mSpeed * way;
        const f32 next = bolt->mDone + way;
        VecSub(&off, &bolt->mPos, &gBoltCamera.mPlace.mPos);
        bolt->mDistance = fn_7FC90A9C(&off);
        bool found;
        RayHit* hit;
        if (!bolt->mDamage) goto free;
        if (bolt->mFlags & Bolt::kPlayers)
            reach = bolt->mSpeed * (0.033333335f + 0.05f * FClamp((bolt->mDistance - 500.0f) / 500.0f, 0.0f, 1.0f));
        else
            reach = bolt->mSpeed * (0.05f + 0.083333336f * FClamp((bolt->mDistance - 200.0f) / 300.0f, 0.0f, 1.0f));
        if (next >= bolt->mGround) {
            bolt->mGround = BoltFindGround(bolt, CACHED(RayHit, 0xC));
            if (next < bolt->mGround) goto notYet;
            ObjectsPause(true, gSolids, gNumSolids);
            found = fn_7FCACF80(&bolt->mPos, &bolt->mDir, 10, CACHED(RayHit, 0x6C), kBoltTargets, 1, &bolt->mOwner,
                                bolt->mNumExcept, 1.5f * reach);
            ObjectsPause(false, gSolids, gNumSolids);
            if (found) {
                hit = CACHED(RayHit, 0xC)->mDistance < CACHED(RayHit, 0x6C)->mDistance ? CACHED(RayHit, 0xC) : CACHED(RayHit, 0x6C);
            } else {
                hit = CACHED(RayHit, 0xC);
                found = true;
            }
            goto hits;
        }
    notYet:
        if (bolt->mFree > way) {
        free:
            BoltMove(bolt, way);
            bolt->mFree -= way;
            goto done;
        } else {
            ObjectsPause(true, gSolids, gNumSolids);
            found = fn_7FCACF80(&bolt->mPos, &bolt->mDir, 10, CACHED(RayHit, 0xC), kBoltTargets, 1, &bolt->mOwner,
                                bolt->mNumExcept, 1.5f * reach);
            ObjectsPause(false, gSolids, gNumSolids);
            hit = CACHED(RayHit, 0xC);
        }
    hits:
        if (!found || hit->mDistance > 1.1f * way) {
            BoltMove(bolt, way);
            bolt->mFree = found ? 0.0f : reach - way;
            goto done;
        }
        switch (hit->mWhat) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4: {
                WObject* object = ObjectById(hit->mObject);
                if (object) {
                    HitInfo info;
                    info.mAmount = bolt->mDamage;
                    info.mKind = bolt->mColor == kBoltBlue ? 2 : 1;
                    info.x00_ = -1;
                    info.mShooter = bolt->mOwner;
                    info.mSide = ObjectSide(bolt->mOwner);
                    info.mWhere = hit;
                    info.mDirection = &bolt->mDir;
                    HitObject(&info, object);
                }
                break;
            }
        }
        bolt->mFlags |= Bolt::kHit;
        if (bolt->mDone > kFadeFrom * bolt->mRange) bolt->mDone = kFadeFrom * bolt->mRange;
        bolt->mPos = hit->mSpot;
        if (reach > hit->mDistance) bolt->mInside = reach - hit->mDistance;
    } else {
        bolt->mInside += bolt->mSpeed * way;
    }
    bolt->mLength -= bolt->mInside;
    bolt->mFrom = bolt->mInside / bolt->mFullLength;
    if (bolt->mLength <= 0.0f) return false;
done:
    if (bolt->mFlags & Bolt::kGlows) {
        const u32 step = fn_8004F5DC(20.0f * bolt->mAge) & 15;
        GXColor color = *reinterpret_cast<GXColor*>(&gBoltPalette[gGlowRows[bolt->mColor] + step]);
        const u32 pass = bolt->mFlags & Bolt::kPlayers ? 2 : 0;
        fn_7FD2EC74(lbl_8009611C, pass, &color, &bolt->mPos, gGame.mMission == 8 ? 100.0f : 30.0f);
    }
    return true;
}

// The display list of a group: for each bolt its texture, its alpha and a strip that faces the camera. Assembly in the
// original.
struct BoltCorner {
    Vec3 mPos;
    u16 mS;                 // 1 is 0x4000
    u16 mT;
};
struct BoltCommands {
    u8 mSetTexture;         // 0x61: a register of the chip, here 0x28
    u8 mRegister;
    u8 x02_[2];
    u8 mTexture;            // +0x04: 0x40 and the number
    u8 mSetColor;           // 0x10: the material's, 0x100C
    u8 x06_[2];
    u8 mColorRegister[2];   // +0x08
    u8 mColor[4];
    u8 x0e_[3];
    u8 mQuads;              // 0x80
    u8 mCount[2];           // 4 corners
    BoltCorner mCorners[4];
};
CHECK_SIZEOF(BoltCommands, 0x54);

static inline void SetCorner(BoltCorner* corner, f32 x, f32 y, f32 z, f32 s, u16 t) {
    corner->mPos.x = x;
    corner->mPos.y = y;
    corner->mPos.z = z;
    s *= 16384.0f;          // stored through a quantizer, which keeps to the limits
    corner->mS = s > 0.0f ? s < 65535.0f ? u16(s) : 0xffff : 0;
    corner->mT = t;
}

// used: a bit for each bolt. The bytes written, a multiple of 32.
u16 BoltsBuild(u32 used, const Bolt* bolts, u8* out) {
#ifndef __MWERKS__
#pragma clang fp contract(on)
#endif
    if (!used) return 0;
    BoltCommands* next = reinterpret_cast<BoltCommands*>(out);
    for (u32 bit = 1; bit; bit <<= 1, bolts++) {
        if (!(bit & used)) continue;
        Vec3 pos, dir, end;
        fn_7FC8F9F0(&pos, &gBoltCamera.mWorld, &bolts->mPos);
        fn_7FC8FBEC(&dir, &gBoltCamera.mWorld, &bolts->mDir);
        const f32 half = gBuildNumbers[0] * bolts->mLength;
        VecAddScaled(CACHED(Vec3, 0), &pos, &dir, -half);
        if (!fn_7FD27E54(CACHED(Vec3, 0), half)) continue;
        VecAddScaled(&end, &pos, &dir, -bolts->mLength);
        f32 x = dir.y * pos.z - dir.z * pos.y;
        f32 y = dir.z * pos.x - dir.x * pos.z;
        const f32 wide = Widen(FAtMost(bolts->mDistance / gBoltCamera.mFar, gBuildNumbers[2])) * bolts->mWidth;
        const f32 scale = RootEstimate(x * x + y * y);
        x *= scale;
        y *= scale;
        const f32 from = bolts->mFrom, to = bolts->mTo;

        MemClear(next, 20);
        next->mSetTexture = 0x61;
        next->mRegister = 0x28;
        next->mTexture = 0x40 | (bolts->mColor & 7);
        next->mSetColor = 0x10;
        next->mColorRegister[0] = 0x10;
        next->mColorRegister[1] = 0x0C;
        next->mColor[3] = bolts->mAlpha;
        next->mQuads = 0x80;
        next->mCount[1] = 4;
        SetCorner(&next->mCorners[0], pos.x + x * wide, pos.y + y * wide, pos.z, from, 0);
        SetCorner(&next->mCorners[1], end.x + x * wide, end.y + y * wide, end.z, to, 0);
        SetCorner(&next->mCorners[2], -(x * wide - end.x), -(y * wide - end.y), end.z, to, 0x4000);
        SetCorner(&next->mCorners[3], -(x * wide - pos.x), -(y * wide - pos.y), pos.z, from, 0x4000);
        next++;
    }
    u8* last = reinterpret_cast<u8*>(next);
    while (reinterpret_cast<u32>(last) & 31) *last++ = 0;       // the chip reads 32 bytes at a time
    return last - out;
}

// Two groups are in the locked cache: one is worked on while the next one is loaded.
static inline Bolt* CachedBolts(u8 which) { return which ? CACHED(Bolt, 0x1500) : CACHED(Bolt, 0x600); }
static inline u8* CachedList(u8 which) { return which ? CACHED(u8, 0x3200) : CACHED(u8, 0x2400); }

void BoltsUpdate(f32 dt) {
    CameraGet(&gBoltCamera);
    SetTextureQuantizer();
    for (u32 group = 0; group < kNumBoltGroups; group++) {
        if (gBoltsUsed[group]) {
            LCQueueWait(14);
            PPCSync();
            LCLoadBlocks(CACHED(Bolt, 0x600), &gBoltGroups[group], sizeof(BoltGroup) / 32);
            LCQueueWait(0);
            u32 next;
            u8 which = 0;
            do {
                for (next = group + 1; next < kNumBoltGroups; next++) {
                    if (gBoltsUsed[next]) {
                        LCLoadBlocks(which ? CACHED(Bolt, 0x600) : CACHED(Bolt, 0x1500), &gBoltGroups[next], sizeof(BoltGroup) / 32);
                        break;
                    }
                    gBoltListSizes[next] = 0;
                }
                u32 bit;
                Bolt* bolt = CachedBolts(which);
                for (bit = 1; bit; bit <<= 1) {
                    if (bit & gBoltsUsed[group]) {
                        if (!BoltUpdate(bolt, dt)) gBoltsUsed[group] &= ~bit;
                    }
                    bolt++;
                }
                gBoltListSizes[group] = BoltsBuild(gBoltsUsed[group], CachedBolts(which), CachedList(which));
                LCQueueWait(0);
                LCStoreBlocks(&gBoltGroups[group], CachedBolts(which), sizeof(BoltGroup) / 32);
                if (gBoltListSizes[group])
                    LCStoreBlocks(gBoltLists[group][gBoltList],
                                CachedList(which), gBoltListSizes[group] >> 5);
                group = next;
                which ^= 1;
            } while (group < kNumBoltGroups);
            break;
        }
        gBoltListSizes[group] = 0;
    }
    LCQueueWait(0);
    PPCSync();
    gBoltListDrawn = gBoltList;
    gBoltList = (gBoltList + 1) % kNumBoltLists;
}

void BoltsDraw() {
    fn_7FD33BDC(lbl_80096200);
    fn_80036468(0, 15, 11, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 7, 7, 6);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0, 0, 2);
    fn_800327D4(0, 1, 4, 60, 0, 125);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 1, 1, 0);
    fn_800370F8(1, 3, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_800344AC(4, gBoltAmbient);
    fn_800347C8(2, 1, 0, 0, 0, 2, 1);
    fn_8003477C(1);
    fn_80036C8C(1);
    fn_80032AA4(1);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 2, 14);
    fn_80035284(&gBoltSprites[kBoltGreen].mTexture, 0);
    fn_80035284(&gBoltSprites[kBoltRed].mTexture, 1);
    fn_80035284(&gBoltSprites[kBoltBlue].mTexture, 2);
    fn_80035284(&gBoltSprites[kBoltPinkyRed].mTexture, 3);
    fn_80035284(&gBoltSprites[kBoltDeepRed].mTexture, 4);
    fn_8003785C(60);
    for (u32 group = 0; group < kNumBoltGroups; group++) {
        if (gBoltListSizes[group])
            fn_800375AC(gBoltLists[group][gBoltListDrawn], gBoltListSizes[group]);
    }
    ImagesDraw();
    IonRearSetUpDraw();
    ObjectsDraw(kIonRearKind, 2);
}

static inline void IonRearAdd(const Placement* muzzle, ObjectId owner, f32 speed, f32 ownSpeed) {
    gObjectPriority = 4;
    IonRear* rear = IonRearNew();
    if (rear) IonRearInit(rear, muzzle, owner, speed, ownSpeed);
}

void fn_7FC6EF8C(const Placement* muzzle, f32 width, f32 length, f32 speed, s32 kind, s32 damage, u32 owner, bool glows,
                 f32 ownSpeed, f32 late) {
    u32 number;
    if (u16(number = BoltTake(false)) != kNoBolt) {
        BoltStart(number, muzzle, kind, damage, owner, glows, width, length, speed, ownSpeed, late, 0.0f, 0.0f);
        if (kind == kBoltBlue) IonRearAdd(muzzle, owner, speed, ownSpeed);
    }
}

void WeaponFire(const Placement* muzzle, s32 kind, const WeaponData* data, ObjectId owner, bool glows, f32 ownSpeed) {
    fn_7FC6EF8C(muzzle, data->mWidth, data->mLength, data->mSpeed, kind, data->mDamage, owner, glows, ownSpeed, 0.0f);
}

void BoltFire(const Placement* muzzle, s32 kind, u32 damage, u32 owner, bool glows, f32 width, f32 length, f32 speed,
              f32 ownSpeed, f32 late, f32 speedUp, f32 speedUpFrom) {
    u32 number;
    if (u16(number = BoltTake(true)) != kNoBolt) {
        BoltStart(number, muzzle, kind, damage, owner, glows, width, length, speed, ownSpeed, late, speedUp, speedUpFrom);
        gStats.mShots[0]++;
        gStats.x40_ = gGame.mFrame;
    }
}

void BoltShow(const Placement* muzzle, f32 width, f32 length, s32 kind, bool glows, f32 speed, f32 ownSpeed, f32 late) {
    fn_7FC6EF8C(muzzle, width, length, speed, kind, 0, kNoObject, glows, ownSpeed, late);
}

LaserImage* ImageDelete(LaserImage* image, s16 how) {
    if (image) {
        SetTable(image, 0x80, gImageTable);
        WObjectDelete(Object(image), 0);
        if (how > 0) WObjectFree(image);
    }
    return image;
}

void ImageDestroy(LaserImage* image) {
    if (image) image->Delete(1);
}

static inline void CloseImage(ObjectFront* image) {
    if (image) {
        image->mTable = gImageTable;
        WObjectDelete(reinterpret_cast<WObject*>(image), 0);
    }
}

LaserNozzle* NozzleDelete(LaserNozzle* nozzle, s16 how) {
    if (nozzle) {
        SetTable(nozzle, 0x80, gNozzleTable);
        CloseImage(reinterpret_cast<ObjectFront*>(nozzle));
        if (how > 0) WObjectFree(nozzle);
    }
    return nozzle;
}

static inline void NozzlePlace(LaserNozzle* nozzle, WObject* owner, Placement* out) {
    if (nozzle->mBone != -1)
        ModelBonePlace(out, owner->mModel, &owner->mPlace, nozzle->mBone);
    else
        *out = owner->mPlace;
}

const f32 kFlashTime = 0.15f;        // seconds
const f32 kFade = 0.1f * kFlashTime;

bool NozzleInit(LaserNozzle* nozzle, ObjectId owner, s32 bone, s32 kind, f32 size, f32 length, f32 offset) {
    nozzle->mTimeLeft = kFlashTime;
    nozzle->mOffset = offset;
    nozzle->mOwner = owner;
    nozzle->mBone = bone;
    WObject* object = ObjectById(nozzle->mOwner);
    if (!object) return false;
    Placement place;
    NozzlePlace(nozzle, object, &place);
    nozzle->mOwnerModel = object->mModel;
    return ImageInit(nozzle, &place, kind, gImageKinds[kind], size, length);
}

struct NewLaserImage : NewObject {
    TABLE(NewLaserImage)
    u8 xe0_[sizeof(LaserImage) - sizeof(WObject)];

    NewLaserImage() { SET_TABLE(gImageTable); }
};
struct NewLaserNozzle : NewLaserImage {
    TABLE(NewLaserNozzle)
    u8 xf8_[sizeof(LaserNozzle) - sizeof(LaserImage)];

    NewLaserNozzle() { SET_TABLE(gNozzleTable); }
};
struct NewIonRear : NewObject {
    TABLE(NewIonRear)
    u8 xe0_[sizeof(IonRear) - sizeof(WObject)];

    NewIonRear() { SET_TABLE(gIonRearTable); }
};
CHECK_SIZEOF(NewLaserNozzle, sizeof(LaserNozzle));
CHECK_SIZEOF(NewIonRear, sizeof(IonRear));

static inline NewLaserNozzle* NozzleNew() { return new NewLaserNozzle; }

LaserNozzle* MuzzleFlash(u32 owner, s32 bone, s32 kind, f32 size, f32 length, f32 offset) {
    gObjectPriority = 4;
    NewLaserNozzle* made = NozzleNew();
    LaserNozzle* nozzle = reinterpret_cast<LaserNozzle*>(made);
    NozzleInit(nozzle, owner, bone, kind, size, length, offset);
    return reinterpret_cast<LaserNozzle*>(made);
}

LaserNozzle* WeaponFlash(ObjectId owner, s32 bone, s32 kind, const WeaponData* data) {
    return MuzzleFlash(owner, bone, kind, data->mFlashSize, data->mFlashLength, data->mFlashOffset);
}

void NozzleUpdate(LaserNozzle* nozzle) {
    WObject* owner = ObjectById(nozzle->mOwner);
    if (!owner) {
        ObjectDelete(Object(nozzle));
        return;
    }
    if (owner->mModel != nozzle->mOwnerModel) {
        ObjectDelete(Object(nozzle));
        return;
    }
    if (nozzle->mTimeLeft < kFade) nozzle->mColor.a = u8(255.0f * (nozzle->mTimeLeft / kFade));
    nozzle->mTimeLeft -= gObjectDelta;
    if (nozzle->mTimeLeft <= 0.0f) ObjectDelete(Object(nozzle));
    NozzlePlace(nozzle, owner, &nozzle->mPlace);
    VecAddScaled(&nozzle->mPlace.mPos, &nozzle->mPlace.mPos, &nozzle->mPlace.mAxis.z, nozzle->mLength + nozzle->mOffset);
}

void ImagesDraw() {
    MemSet(gReady, 0, sizeof(gReady));
    for (u32 i = 0; i < kNumBoltColors; i++) ObjectsDraw(gImageKinds[i], 1);
}

static inline void ClearBolts() {
    for (u32 i = 0; i < kNumBoltGroups; i++) gBoltsUsed[i] = 0;
    gBoltList = 0;
}

static inline void LoadBoltSprites() {
    for (u32 i = 0; i < kNumBoltColors; i++) {
        fn_7FC6910C(&gBoltSprites[i], fn_7FD5A8A4(gBoltPictures[i], nullptr), true, 0);
        gBoltSprites[i].mFlags |= HudSprite::kKeepPixels;
    }
    gBoltPalette = static_cast<u32*>(fn_7FD5A8A4(gPaletteFile, nullptr));
}
static inline void LoadNozzleTextures() {
    for (u32 i = 0; i < kNumBoltColors; i++) {
        gNozzleImages[i] = static_cast<ImageHeader*>(fn_7FD5A8A4(gNozzlePictures[i], nullptr));
        fn_80034C34(&gNozzleTextures[i], gNozzleImages[i] + 1, gNozzleImages[i]->mWidth, gNozzleImages[i]->mHeight, 14, 0,
                    0, 0);
    }
}

void BoltsLoad() {
    LoadBoltSprites();
    LoadNozzleTextures();
    gBoltGroups = static_cast<BoltGroup*>(HeapAlloc(kNumBoltGroups * sizeof(BoltGroup), 0));
    DCInvalidateRange(reinterpret_cast<u32>(gBoltGroups), kNumBoltGroups * sizeof(BoltGroup));
    gBoltLists = static_cast<BoltLists*>(HeapAlloc(kNumBoltGroups * sizeof(BoltLists), 0));
    DCInvalidateRange(reinterpret_cast<u32>(gBoltLists), kNumBoltGroups * sizeof(BoltLists));
    ClearBolts();
}

static inline void DropBoltSprites() {
    for (u32 i = 0; i < kNumBoltColors; i++) fn_7FC69254(&gBoltSprites[i]);
}
static inline void DropNozzleTextures() {
    for (u32 i = 0; i < kNumBoltColors; i++) fn_7FD34584(lbl_80096200, &gNozzleTextures[i]);
}

void BoltsDrop() {
    HeapFree(gBoltGroups);
    HeapFree(gBoltLists);
    DropBoltSprites();
    DropNozzleTextures();
}

void BoltsClear() { ClearBolts(); }

void BoltsClearSolids() { gNumSolids = 0; }

void BoltsAddSolid(ObjectId object) {
    if (gNumSolids < kMostSolids) gSolids[gNumSolids++] = object;
}

IonRear* IonRearNew() {
    IonRear* rear = reinterpret_cast<IonRear*>(new NewIonRear);
    return rear;
}

void IonRearDestroy(WObject* rear) {
    if (rear) rear->mTable->Delete(rear, 1);
}

WObject* IonRearDelete(WObject* rear, s16 how) {
    if (rear) {
        SetTable(rear, 0x80, gIonRearTable);
        WObjectDelete(rear, 0);
        if (how > 0) WObjectFree(rear);
    }
    return rear;
}

bool IonRearInit(IonRear* rear, const Placement* place, ObjectId owner, f32 speed, f32 ownSpeed) {
    WObjectAddKind(rear, 10);
    WObjectAddKind(rear, kIonRearKind);
    rear->mOwner = owner;
    rear->mPlace.mAxis.z = place->mAxis.z;
    rear->mPlace.mAxis.x = place->mAxis.x;
    rear->mPlace.mAxis.y = place->mAxis.y;
    rear->mPlace.mPos = place->mPos;
    rear->mPlace.x3c_ = speed;
    VecScale(&rear->mPlace.x30_, &rear->mPlace.mAxis.z, speed);
    rear->mPlace.mScale = 1.0f;
    rear->mAge = 0.0f;
    rear->mLength = 0.0f;
    rear->mOwnSpeed = ownSpeed;
    rear->mSize = 4.15f;
    return true;
}

void IonRearUpdate(IonRear* rear) {
    rear->mAge += gObjectDelta;
    if (rear->mAge > 2.0f) {
        ObjectDelete(rear);
        return;
    }
    rear->mLength = FClamp(rear->mAge * (rear->mPlace.x3c_ - rear->mOwnSpeed), 0.0f, 300.0f);
    RayHit hit;
    if (!fn_7FCACF80(&rear->mPlace.mPos, &rear->mPlace.mAxis.z, 14, &hit, kIonRearStops, 1, &rear->mOwner, 1,
                     rear->mPlace.x3c_ * gObjectDelta))
        VecAddScaled(&rear->mPlace.mPos, &rear->mPlace.mPos, &rear->mPlace.x30_, gObjectDelta);
    else
        ObjectDelete(rear);
}

void IonRearSetUpDraw() {
    fn_7FD33BDC(lbl_80096200);
    fn_80036468(0, 15, 3, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 6, 7, 6);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0, 0, 255);
    fn_800327D4(0, 1, 4, 60, 0, 125);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 1, 1, 0);
    fn_800370F8(1, 3, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80036C8C(1);
    fn_80032AA4(1);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 0, 0);
    fn_80035284(&gShotFlashSprites[kShotFlashBlue].mTexture, 0);
    fn_8003777C(&gObjectCamera->mWorld, 0);
    fn_8003785C(0);
}

// A row of flashes behind the bolt, growing to its full size and then shrinking.
void IonRearDraw(IonRear* rear, s32) {
    enum { kGrowing = 9, kMost = 80 };
    const f32 kStep = 0.75f;
    GXColor color;
    color.a = 32;
    fn_800366EC(1, color);
    fn_80037BB4(0);
    s32 count = s32((rear->mLength - 5.0f) * (1.0f / kStep));
    if (count <= 0)
        count = 1;
    else if (count > kMost)
        count = kMost;
    fn_80033130(0x80, 0, count * 4);
    f32 back = 2.5f;
    for (s32 i = 0; i < count; i++) {
        f32 size;
        if (i < kGrowing)
            size = rear->mSize / 8.0f * i;
        else
            size = rear->mSize - FClamp(0.5f * rear->mSize / 70.0f * (i - kGrowing), 0.0f, rear->mSize);
        Vec3 pos, x, y;
        VecScale(&x, &rear->mPlace.mAxis.x, size);
        VecScale(&y, &rear->mPlace.mAxis.y, size);
        VecSubScaled(&pos, &rear->mPlace.mPos, &rear->mPlace.mAxis.z, back);
        back += kStep;
        GXPosition3f32(pos.x - x.x + y.x, pos.y - x.y + y.y, pos.z - x.z + y.z);
        GXTexCoord2u8(0, 0);
        GXPosition3f32(pos.x + x.x + y.x, pos.y + x.y + y.y, pos.z + x.z + y.z);
        GXTexCoord2u8(1, 0);
        GXPosition3f32(pos.x + x.x - y.x, pos.y + x.y - y.y, pos.z + x.z - y.z);
        GXTexCoord2u8(1, 1);
        GXPosition3f32(pos.x - x.x - y.x, pos.y - x.y - y.y, pos.z - x.z - y.z);
        GXTexCoord2u8(0, 1);
    }
}

u8* NozzleGetReady(LaserImage*) { return gReady; }
GXTexObj* NozzleGetTexture(LaserImage*, u32 color) { return &gNozzleTextures[color]; }
