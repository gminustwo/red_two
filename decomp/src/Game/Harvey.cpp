#include "Game/Harvey.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Bolts.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Arrays.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"
#include "System/Str.hpp"

extern const u32 gHarveyTable[];
extern const u32 gHarveyDs1Table[];
extern const u32 gHarveyBespinTable[];
extern const u32 gHarveyEndorTable[];
extern const u32 gHarveyRazorTable[];

enum { kCraftKind = 9, kSideOther = 2 };

const Vec3 kEndorBattle = {-3800.0f, 6700.0f, 11700.0f};
const Vec3 kBespinCity = {1045.0f, 0.0f, 470.0f};

Harvey* gHarvey;

// Written out in each place: as inline functions the game's compiler puts them into other registers
#define UP_TO_16(most) ((most) / 65535.0f * s32(Random() & 0xFFFF))
#define UP_TO_8(most) ((most) / 255.0f * s32(Random() & 0xFF))
#define FIREBALL(at, size, more) ExplosionAdd(at, false, true, size, more, 1.2f + UP_TO_8(1.4f))
#define PAUSE() (0.016f + UP_TO_16(0.05f))            // until the next fireball

bool HarveyIsOff() {
    switch (gGame.mMission) {
    case kMissionDs1:
        if (gGame.mMissionPart == 0 && gGame.mInScene && gGame.mScene == 0) return true;
        if (gGame.mMissionPart == 2 && gGame.mInScene && gGame.mScene == 1) return true;
        if (gGame.mMissionPart == 0 && gGame.mInScene && gGame.mScene == 2) return true;
        if (gGame.mMissionPart == 1 && gGame.mInScene && gGame.mScene == 1) return true;
        if (gGame.mMissionPart == 2 && gGame.mInScene && gGame.mScene == 2) return true;
        break;
    case kMissionDs2:
        if (gGame.mMissionPart == 1 || gGame.mMissionPart == 3) return true;
        // on to the next
    case kMissionYavin:
        if (gGame.mMissionPart == 0 && gGame.mInScene && gGame.mScene == 0) return true;
        break;
    case 16:
        if (gGame.mMissionPart == 0 && gGame.mInScene && gGame.mScene == 1) return true;
        if (gGame.mMissionPart == 1 && gGame.mInScene && gGame.mScene == 1) return true;
        break;
    }
    return false;
}

bool HarveyLaserStart(HarveyLaser* laser, s32 kind, u8 burst, u32 flash, const Vec3* around, bool level, f32 width, f32 length,
                      f32 speed, f32 radius) {
    laser->mKind = kind;
    laser->mWidth = width;
    laser->mLength = length;
    laser->mSpeed = speed;
    laser->mLeft = burst;
    laser->mBurst = burst;
    laser->mFlash = flash;
    Vec3 ahead, side;
    Mtx34 m;
    Vec3 off;
    ahead.x = gObjectCamera->mPlace.mAxis.z.x;
    ahead.y = 0.0f;
    ahead.z = gObjectCamera->mPlace.mAxis.z.z;
    if (fn_7FC90D50(&ahead) > 0.01f) {
        fn_7FC90014(&m, UP_TO_16(220.0f) - 110.0f);
        fn_7FC8FBEC(&ahead, &m, &ahead);
        if (!around) {
            VecAddScaled(&laser->mPos, &gObjectCamera->mPlace.mPos, &ahead, 1000.0f + UP_TO_8(2000.0f));
            laser->mPos.y = 40.0f;
        } else {
            off.x = s32(Random() & 0xFFFF) - 32768.0f;
            off.y = s32(Random() & 0xFFFF) - 32768.0f;
            off.z = s32(Random() & 0xFFFF) - 32768.0f;
            fn_7FC90D24(&off);
            VecAddScaled(&laser->mPos, around, &off, UP_TO_16(radius));
        }
        if (!level)
            fn_7FC8FF80(&m, -(10.0f + UP_TO_16(70.0f)));
        else
            fn_7FC8FF80(&m, -(UP_TO_16(140.0f) - 70.0f));
        fn_7FC908C0(&m, UP_TO_16(240.0f) - 120.0f);
        fn_7FC8FBEC(&laser->mDir, &m, &lbl_7FDCA04C);
        ahead.x = gObjectCamera->mPlace.mAxis.z.x;
        ahead.y = 0.0f;
        ahead.z = gObjectCamera->mPlace.mAxis.z.z;
        fn_7FC90D50(&ahead);
        fn_7FC8FC40(&side, &ahead, &lbl_7FDCA040);
        fn_7FC8FD88(&m, &side, &lbl_7FDCA040, &ahead);
        fn_7FC8FBEC(&laser->mDir, &m, &laser->mDir);
        laser->mLife = 1.0f + UP_TO_8(2.0f);
        laser->mNext = 0.0f;
        laser->mActive = true;
        return true;
    }
    return false;
}

bool HarveyLaserUpdate(HarveyLaser* laser, f32 dt) {
    if (laser->mLife <= 0.0f) {
        laser->mActive = false;
        return false;
    }
    if (!CameraSeesPoint(300.0f, &laser->mPos, gObjectCamera)) {
        laser->mActive = false;
        return false;
    }
    laser->mLife -= dt;
    if (laser->mNext <= 0.0f) {
        if (--laser->mLeft == 0) {
            laser->mNext = 0.75f + UP_TO_16(1.0f);
            laser->mLeft = laser->mBurst;
        } else {
            laser->mNext = 0.4f;
        }
        Placement muzzle;
        muzzle.mPos = laser->mPos;
        muzzle.mAxis.z = laser->mDir;
        BoltShow(&muzzle, laser->mWidth, laser->mLength, laser->mKind, false, laser->mSpeed, 0.0f, 0.0f);
        ShotFlashAdd(laser->mFlash, &laser->mPos, 255, 8.0f, 3000.0f);
    }
    laser->mNext -= dt;
    return true;
}

HarveyLaser* HarveyLaserInit(HarveyLaser* laser) {
    laser->mActive = false;
    return laser;
}

static inline void SetTable(Harvey* harvey, const u32* table) { *reinterpret_cast<const u32**>(harvey) = table; }

Harvey* HarveyDelete(Harvey* harvey, s16 how) {
    if (harvey) {
        SetTable(harvey, gHarveyTable);
        if (how > 0) MemDelete(harvey);
    }
    return harvey;
}

static inline void DeleteBase(Harvey* harvey) {
    if (harvey) SetTable(harvey, gHarveyTable);
}

Harvey* HarveyDs1Delete(Harvey* harvey, s16 how) {
    if (harvey) {
        SetTable(harvey, gHarveyDs1Table);
        DeleteBase(harvey);
        if (how > 0) MemDelete(harvey);
    }
    return harvey;
}

void HarveyDs1Update(HarveyDs1* ds1, f32 dt) {
    if (HarveyIsOff()) return;
    for (u32 i = 0; i < HarveyDs1::kNumLasers; i++) {
        if (ds1->mLasers[i].mActive)
            HarveyLaserUpdate(&ds1->mLasers[i], dt);
        else
            HarveyLaserStart(&ds1->mLasers[i], 0, 3, 0, nullptr, false, 0.62f, 100.0f, 800.0f, 1.0f);
    }
    if (ds1->mNext <= 0.0f) {
        Vec3 at, ahead;
        ahead.x = gObjectCamera->mPlace.mAxis.z.x;
        ahead.y = 0.0f;
        ahead.z = gObjectCamera->mPlace.mAxis.z.z;
        if (fn_7FC90D50(&ahead) > 0.01f) {
            Mtx34 m;
            fn_7FC90014(&m, UP_TO_16(220.0f) - 110.0f);
            fn_7FC8FBEC(&ahead, &m, &ahead);
            VecAddScaled(&at, &gObjectCamera->mPlace.mPos, &ahead, 1000.0f + UP_TO_8(2000.0f));
            at.y = 50.0f + UP_TO_8(250.0f);
            FIREBALL(&at, 5.0f, 40.0f);
        }
        ds1->mNext = PAUSE();
    }
    ds1->mNext -= dt;
}

Harvey* HarveyEndorDelete(Harvey* harvey, s16 how) {
    if (harvey) {
        SetTable(harvey, gHarveyEndorTable);
        DeleteBase(harvey);
        if (how > 0) MemDelete(harvey);
    }
    return harvey;
}

void HarveyEndorNote(HarveyEndor* endor, const Vec3* pos, const char*) {
    VecAdd(&endor->mSum, &endor->mSum, pos);
    endor->mCount++;
}

void HarveyEndorUpdate(HarveyEndor* endor, f32 dt) {
    if (gGame.mMissionPart == 1) {
        const bool seen = CameraSeesPoint(5000.0f, &kEndorBattle, gObjectCamera);
        for (u32 i = 0; i < HarveyEndor::kNumLasers; i++) {
            if (endor->mLasers[i].mActive)
                HarveyLaserUpdate(&endor->mLasers[i], dt);
            else if (seen)
                HarveyLaserStart(&endor->mLasers[i], 0, 3, 0, &kEndorBattle, true, 0.62f, 100.0f, 800.0f, 4000.0f);
        }
        if (seen) {
            if (endor->mNext <= 0.0f) {
                for (u32 i = 0; i < 5; i++) {
                    Vec3 at;
                    at.x = s32(Random() & 0xFFFF) - 32768.0f;
                    at.y = s32(Random() & 0xFFFF) - 32768.0f;
                    at.z = s32(Random() & 0xFFFF) - 32768.0f;
                    fn_7FC90D24(&at);
                    VecAddScaled(&at, &kEndorBattle, &at, 200.0f + UP_TO_16(4200.0f));
                    FIREBALL(&at, 20.0f, 80.0f);
                }
                endor->mNext = PAUSE();
            }
            endor->mNext -= dt;
        }
    }
    if (endor->mHasMiddle) {
        KindWalk walk;
        u32 count = 0;
        for (ObjectId id = ObjectsFirst(kCraftKind, &walk); id != kNoObject; id = ObjectsNext(&walk)) {
            if (ObjectSide(id) != kSideOther) continue;
            WObject* object = ObjectById(id);
            if (!object) continue;
            Vec3 way;
            VecSub(&way, &object->mPlace.mPos, &endor->mMiddle);
            if (VecLengthSq(&way) < 2500.0f * 2500.0f) {
                endor->mTable->Note(endor, &object->mPlace.mPos, nullptr);
                count++;
            }
        }
        if (count >= 10) {
            Vec3 way;
            VecSub(&way, &endor->mMiddle, &gObjectCamera->mPlace.mPos);
            if (fn_7FC90A9C(&way) < 3000.0f) {
                if (endor->mNextNear <= 0.0f) {
                    for (u32 i = 0; i < 3; i++) {
                        Vec3 at, dir;
                        Mtx34 m;
                        fn_7FC8FF80(&m, UP_TO_16(220.0f) - 110.0f);
                        fn_7FC908C0(&m, UP_TO_16(220.0f) - 110.0f);
                        fn_7FC8FBEC(&dir, &m, &gObjectCamera->mPlace.mAxis.z);
                        VecAddScaled(&at, &gObjectCamera->mPlace.mPos, &dir, 500.0f + UP_TO_8(2000.0f));
                        FIREBALL(&at, 5.0f, 40.0f);
                    }
                    endor->mNextNear = PAUSE();
                }
                endor->mNextNear -= dt;
            }
        }
    }
    if (endor->mCount != 0) {
        VecScale(&endor->mMiddle, &endor->mSum, 1.0f / endor->mCount);
        endor->mHasMiddle = true;
        VecZero(&endor->mSum);
        endor->mCount = 0;
    }
}

Harvey* HarveyRazorDelete(Harvey* harvey, s16 how) {
    if (harvey) {
        SetTable(harvey, gHarveyRazorTable);
        DeleteBase(harvey);
        if (how > 0) MemDelete(harvey);
    }
    return harvey;
}

void HarveyRazorNote(HarveyRazor* razor, const Vec3* pos, const char* name) {
    if (StrCompare(name, "stardest") == 0)
        razor->mShips[0] = *pos;
    else
        razor->mShips[1] = *pos;
    razor->mCount++;
}

// For each of the two ships
extern const u32 kRazorLeastCraft[2] = {40, 10000};         // so many close by; the second one never has them
extern const f32 kRazorRadius[2] = {800.0f, 160.0f};
extern const f32 kRazorNear[2] = {400.0f, 100.0f};
extern const f32 kRazorFar[2] = {350.0f, 200.0f};           // on top of kRazorNear, by chance

void HarveyRazorUpdate(HarveyRazor* razor, f32 dt) {
    if (razor->mCount == 2) {
        u32 counts[2];
        Vec3 way;
        KindWalk walk;
        Vec3 at, dir;
        Mtx34 m;
        if (gCraftManager.mCraft) {
            VecSub(&way, &razor->mShips[0], &gCraftManager.mCraft->mPlace.mPos);
            if (VecLengthSq(&way) < 800.0f * 800.0f) razor->mBeenThere = true;
        }
        counts[0] = counts[1] = 0;
        for (ObjectId id = ObjectsFirst(kCraftKind, &walk); id != kNoObject; id = ObjectsNext(&walk)) {
            if (ObjectSide(id) != kSideOther) continue;
            WObject* object = ObjectById(id);
            if (!object) continue;
            for (u32 k = 0; k < 2; k++) {
                VecSub(&way, &object->mPlace.mPos, &razor->mShips[k]);
                if (VecLengthSq(&way) < 1500.0f * 1500.0f) counts[k]++;
            }
        }
        for (u32 i = 0; i < 2; i++) {
            if (counts[i] >= kRazorLeastCraft[i] && CameraSeesPoint(kRazorRadius[i], &razor->mShips[i],
                                                                    gObjectCamera)) {
                if (razor->mNext <= 0.0f) {
                    bool one = true;
                    if (i == 0 && razor->mBeenThere) one = false;
                    const u32 num = one ? 1 : 2;
                    for (u32 k = 0; k < num; k++) {
                        if (i == 0 && !razor->mBeenThere) {
                            fn_7FC8FF80(&m, 20.0f + UP_TO_16(140.0f));
                        } else {
                            razor->mBeenThere = true;
                            fn_7FC8FF80(&m, UP_TO_16(360.0f) - 180.0f);
                        }
                        fn_7FC908C0(&m, UP_TO_16(360.0f) - 180.0f);
                        fn_7FC8FBEC(&dir, &m, &lbl_7FDCA04C);
                        VecAddScaled(&at, &razor->mShips[i], &dir, kRazorNear[i] + UP_TO_8(kRazorFar[i]));
                        VecSub(&dir, &at, &gObjectCamera->mPlace.mPos);
                        if (VecDot(&dir, &gObjectCamera->mPlace.mAxis.z) > 0.0f) {
                            const f32 length = fn_7FC90A9C(&dir);
                            if (length < 300.0f) VecAddScaled(&at, &at, &dir, (length - 300.0f) / length);
                            FIREBALL(&at, 5.0f, 40.0f);
                        }
                    }
                    razor->mNext = PAUSE();
                }
                razor->mNext -= dt;
            }
        }
    }
    razor->mCount = 0;
}

Harvey* HarveyBespinDelete(Harvey* harvey, s16 how) {
    if (harvey) {
        SetTable(harvey, gHarveyBespinTable);
        DeleteBase(harvey);
        if (how > 0) MemDelete(harvey);
    }
    return harvey;
}

void HarveyBespinUpdate(HarveyBespin* bespin, f32 dt) {
    if (gGame.mMissionPart != 1) return;
    Vec3 way;
    VecSub(&way, &gObjectCamera->mPlace.mPos, &kBespinCity);
    way.y = 0.0f;
    const f32 distance = fn_7FC90A9C(&way);
    if (distance < 4500.0f) {
        if (distance >= 2000.0f) {
            Vec3 dir;
            fn_7FC90DB8(&dir, &way);
            if (VecDot(&dir, &gObjectCamera->mPlace.mAxis.z) > -0.6f) {
                for (u32 i = 0; i < HarveyBespin::kNumLasers; i++) bespin->mLasers[i].mActive = false;
                return;
            }
        }
        for (u32 i = 0; i < HarveyBespin::kNumLasers; i++) {
            if (bespin->mLasers[i].mActive)
                HarveyLaserUpdate(&bespin->mLasers[i], dt);
            else
                HarveyLaserStart(&bespin->mLasers[i], 0, 3, 0, nullptr, false, 0.62f, 100.0f, 800.0f, 1.0f);
        }
        if (bespin->mNext <= 0.0f) {
            Vec3 at, ahead;
            ahead.x = gObjectCamera->mPlace.mAxis.z.x;
            ahead.y = 0.0f;
            ahead.z = gObjectCamera->mPlace.mAxis.z.z;
            if (fn_7FC90D50(&ahead) > 0.01f) {
                Mtx34 m;
                fn_7FC90014(&m, UP_TO_16(220.0f) - 110.0f);
                fn_7FC8FBEC(&ahead, &m, &ahead);
                VecAddScaled(&at, &gObjectCamera->mPlace.mPos, &ahead, 1000.0f + UP_TO_8(2000.0f));
                at.y = 200.0f + UP_TO_8(300.0f);
                FIREBALL(&at, 5.0f, 40.0f);
            }
            bespin->mNext = PAUSE();
        }
        bespin->mNext -= dt;
    } else {
        for (u32 i = 0; i < HarveyBespin::kNumLasers; i++) bespin->mLasers[i].mActive = false;
    }
}

// The objects as their constructors see them
struct NewHarvey {
    const u32* mTable;

    NewHarvey() { mTable = gHarveyTable; }
#ifdef __MWERKS__
    ~NewHarvey();
#endif
    static void* operator new(unsigned long size)      // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        { return MemNew(size); }
#endif
};
static inline void InitLasers(HarveyLaser* lasers, u32 count) {
    fn_8004D7E0(lasers, ConstructFn(HarveyLaserInit), nullptr, sizeof(HarveyLaser), count);
}
struct NewDs1 : NewHarvey {
    f32 mNext;
    HarveyLaser mLasers[HarveyDs1::kNumLasers];

    NewDs1() {
        mTable = gHarveyDs1Table;
        InitLasers(mLasers, HarveyDs1::kNumLasers);
        mNext = 0.0f;
    }
};
CHECK_SIZEOF(NewDs1, sizeof(HarveyDs1));
struct NewBespin : NewHarvey {
    f32 mNext;
    HarveyLaser mLasers[HarveyBespin::kNumLasers];

    NewBespin() {
        mTable = gHarveyBespinTable;
        InitLasers(mLasers, HarveyBespin::kNumLasers);
        mNext = 0.0f;
    }
};
CHECK_SIZEOF(NewBespin, sizeof(HarveyBespin));
struct NewEndor : NewHarvey {
    u32 mCount;
    Vec3 mSum;
    Vec3 mMiddle;
    bool mHasMiddle;
    f32 mNextNear;
    f32 mNext;
    bool x2c_;
    HarveyLaser mLasers[HarveyEndor::kNumLasers];

    NewEndor() {
        mTable = gHarveyEndorTable;
        InitLasers(mLasers, HarveyEndor::kNumLasers);
        VecZero(&mSum);
        mCount = 0;
        mHasMiddle = false;
        mNextNear = 0.0f;
        mNext = 0.0f;
        x2c_ = false;
    }
};
CHECK_SIZEOF(NewEndor, sizeof(HarveyEndor));
struct NewRazor : NewHarvey {
    u32 mCount;
    Vec3 mShips[2];
    f32 mNext;
    bool mBeenThere;

    NewRazor() {
        mTable = gHarveyRazorTable;
        mCount = 0;
        mNext = 0.0f;
        mBeenThere = false;
    }
};
CHECK_SIZEOF(NewRazor, sizeof(HarveyRazor));

void fn_7FC7F2D0() {
    gHarvey = nullptr;
    switch (gGame.mMission) {
    case kMissionDs1:
    case kMissionDs2:
    case kMissionYavin:
    case 16:
        gHarvey = reinterpret_cast<Harvey*>(new NewDs1);
        break;
    case kMissionRazor:
        gHarvey = reinterpret_cast<Harvey*>(new NewRazor);
        break;
    case kMissionBespin:
        gHarvey = reinterpret_cast<Harvey*>(new NewBespin);
        break;
    case kMissionEndor:
        gHarvey = reinterpret_cast<Harvey*>(new NewEndor);
        break;
    }
}

static inline void Destroy(Harvey* harvey) {
    if (harvey) harvey->mTable->Delete(harvey, 1);
}

void fn_7FC7F4AC() {
    if (gHarvey) Destroy(gHarvey);
}

void fn_7FC7F4EC(f32 dt) {
    if (gHarvey) gHarvey->mTable->Update(gHarvey, dt);
}

void fn_7FC7F524(const Vec3* pos, const char* name) {
    if (gHarvey) gHarvey->mTable->Note(gHarvey, pos, name);
}

void HarveyNote(Harvey*, const Vec3*, const char*) {}
