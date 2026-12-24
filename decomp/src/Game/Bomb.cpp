#include "Game/Bomb.hpp"

#include "Engine/MaterialEdit.hpp"
#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/TevColors.hpp"
#include "Engine/Textures.hpp"
#include "Engine/Vec.hpp"
#include "Game/BlastWave.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/HudSprite.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/Shockwave.hpp"
#include "Game/Sounds.hpp"
#include "Game/Stats.hpp"
#include "Game/Weapons.hpp"
#include "Sdk/GX.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"

// The tables of virtual functions.
extern const u32 lbl_7FDC91C4[];    // WPNBombImage
extern const u32 lbl_7FDC9170[];    // WPNBomb


s32 kBombKinds[kNumBombTypes] = {23, 24};
static const char* kBombResources[kNumBombTypes] = {"weapons/bmbTIE", "weapons/bmbYWNG"};
Color kBombColor = {255, 255, 255, 255};
RgbColor kBombGlowColor = {5, 5, 5};

Material gBombMaterials[kNumBombTypes];
bool gBombMaterialSet[kNumBombTypes];       // since the last frame
u8 gBombAimed;
Vec3 gBombSpot;                             // what the last BombTrace found

static inline WObject* Object(Bomb* bomb) { return reinterpret_cast<WObject*>(bomb); }

void BombImageDestroy(Bomb* bomb) {
    for (s32 i = 0; i < Bomb::kNumGlows; i++) fn_7FD32484(bomb->mGlows[i]);
}

void BombDraw(Bomb* bomb, s32 pass) {
    switch (pass) {
    case 1: {                   // the trail
        if (!gBombMaterialSet[bomb->mType]) {
            gBombMaterialSet[bomb->mType] = true;
            fn_7FD34F94(&gBombMaterials[bomb->mType], reinterpret_cast<const GXColor*>(&kBombColor), 0, nullptr, 0, 0, 0.0f);
        }
        Vec3 a, b;
        Vec3 x, y, z;
        fn_7FC8FCBC(&gObjectCamera->mView, &x, &y, &z);
        VecScaledSum(&a, &x, &y, 0.5f * bomb->mSize);
        VecScaledDiff(&b, &y, &x, 0.5f * bomb->mSize);
        fn_80037BB4(0);
        Vec3 pos = bomb->mPlace.mPos;
        s32 count = Bomb::kTrail;
        s32 last;
        s32 at = bomb->mNext - 1;
        if (at < 0) at += Bomb::kTrail;
        Vec3 way;
        VecSub(&way, &bomb->mTrail[at], &bomb->mPlace.mPos);
        for (s32 i = 0; i < count; i++) {
            fn_80033130(0x80, 0, 4);
            GXPosition3f32(pos.x + b.x, pos.y + b.y, pos.z + b.z);
            GXTexCoord2u8(0, 0);
            GXPosition3f32(pos.x + a.x, pos.y + a.y, pos.z + a.z);
            GXTexCoord2u8(1, 0);
            GXPosition3f32(pos.x - b.x, pos.y - b.y, pos.z - b.z);
            GXTexCoord2u8(1, 1);
            GXPosition3f32(pos.x - a.x, pos.y - a.y, pos.z - a.z);
            GXTexCoord2u8(0, 1);
            fn_7FC90D50(&way);
            VecAddScaled(&pos, &pos, &way, 0.7f * bomb->mSize);
            last = at;
            at--;
            if (at < 0) at += Bomb::kTrail;
            VecSub(&way, &bomb->mTrail[at], &bomb->mTrail[last]);
            fn_7FD2CA50(0, 160 - (i + 1) * 16);
        }
        break;
    }
    case 2: {                   // the light in front
        Vec3 pos;
        Vec3 dir = bomb->mPlace.x30_;
        fn_7FC90D50(&dir);
        Placement place = bomb->mPlace;
        PlacementAim(&place, &dir, 1);
        const f32 alpha = FClamp(800.0f * bomb->mAge, 0.0f, 255.0f);
        for (s32 i = 0; i < Bomb::kNumGlows; i++) {
            const f32 part = i / 3.0f;
            Mtx34 m;
            PlacementMatrix(&place, &m);
            fn_7FC9077C(&m, 1.5f + 2.5f * part);
            VecAddScaled(&pos, &bomb->mPlace.mPos, &dir, 15.0f * -(0.25f + part));
            fn_7FC8FD64(&m, &pos, 3);
            fn_7FD324C4(bomb->mGlows[i], static_cast<u8>(alpha), &kBombGlowColor, &m);
        }
        break;
    }
    }
}

// The compiler's form of destructors: how > 0 frees the memory as well.
Bomb* BombImageDelete(Bomb* bomb, s16 how) {
    if (bomb) {
        SetTable(bomb, 0x80, lbl_7FDC91C4);
        WObjectDelete(Object(bomb), 0);
        if (how > 0) WObjectFree(bomb);
    }
    return bomb;
}

static inline void CloseBombImage(ObjectFront* bomb) {
    if (bomb) {
        bomb->mTable = lbl_7FDC91C4;
        WObjectDelete(reinterpret_cast<WObject*>(bomb), 0);
    }
}

static inline void Destroy(Bomb* bomb) {
    Bomb* const self = bomb;
    if (self) self->Delete(1);
}

void BombDestroy(Bomb* bomb) {
    BombImageDestroy(bomb);
    Destroy(bomb);
}

Bomb* BombDelete(Bomb* bomb, s16 how) {
    if (bomb) {
        SetTable(bomb, 0x80, lbl_7FDC9170);
        CloseBombImage(reinterpret_cast<ObjectFront*>(bomb));
        if (how > 0) WObjectFree(bomb);
    }
    return bomb;
}

const Vec3 kGlowCorners[4] = {{-1.0f, 0.0f, -1.0f}, {1.0f, 0.0f, -1.0f}, {1.0f, 0.0f, 1.0f}, {-1.0f, 0.0f, 1.0f}};

static inline void BombImageInit(Bomb* bomb, const Placement* place, s32 type, f32 size) {
    const s32 kind = kBombKinds[type];
    bomb->mType = type;
    bomb->mPlace = *place;
    bomb->mPlace.mScale = 1.0f;
    bomb->mSize = size;
    bomb->mAge = 0.0f;
    WObjectAddKind(reinterpret_cast<WObject*>(bomb), 0x16);
    WObjectAddKind(reinterpret_cast<WObject*>(bomb), kind);
    for (s32 i = 0; i < Bomb::kNumGlows; i++) bomb->mGlows[i] = fn_7FD32384(1, 2, kGlowCorners, 4, nullptr, 0);
}

bool BombInit(Bomb* bomb, const Placement* place, f32 size, s32 type, f32 speed, s32 damage, f32 radius, ObjectId owner, bool r8,
              bool splits, f32 fall) {
    BombImageInit(bomb, place, type, size);
    bomb->mOwner = owner;
    WObject* const shooter = ObjectById(bomb->mOwner);
    if (shooter) {
        bomb->mSide = shooter->mSide;
        VecAddScaled(&bomb->mPlace.x30_, &shooter->mPlace.x30_, &bomb->mPlace.mAxis.z, speed);
    } else {
        VecScale(&bomb->mPlace.x30_, &bomb->mPlace.mAxis.z, speed);
    }
    for (s32 i = 0; i < Bomb::kTrail; i++) bomb->mTrail[i] = bomb->mPlace.mPos;
    bomb->mNext = 0;
    bomb->mPlace.x3c_ = fn_7FC90A9C(&bomb->mPlace.x30_);
    bomb->mDamage = damage;
    bomb->mRadius = radius;
    bomb->mRadiusSq = radius * radius;
    bomb->mTimeLeft = 10.0f;
    bomb->x17c_ = r8;
    bomb->mSplits = splits;
    bomb->mFall = fall;
    bomb->mAge = 0.0f;
    return true;
}

bool BombAim(Vec3* out) {
    Placement place;
    if (!gCraftManager.GetCraft()->mHealth.BombMuzzle(&place)) return false;
    return BombTrace(out, &place, gCraftManager.GetCraft()->GetData()->GetMissileSpeed(gCraftManager.GetCraft()->mHealth.GetSlot()),
                     gCraftManager.GetCraft()->GetId(), false);
}

extern const u32 kCraftOnly[1];
const u32 kCraftOnly[1] = {9};

// How far it goes in that time.
static inline void Step(Vec3* step, const Placement* place, f32 dt) { VecScale(step, &place->x30_, dt); }

bool BombTrace(Vec3* out, const Placement* from, f32 speed, ObjectId owner, bool keep) {
    RayHit hit;
    Vec3 step;
    Placement place = *from;
    f32 left = 10.0f;
    WObject* const shooter = ObjectById(owner);
    if (shooter)
        VecAddScaled(&place.x30_, &shooter->mPlace.x30_, &place.mAxis.z, speed);
    else
        VecScale(&place.x30_, &place.mAxis.z, speed);
    place.x3c_ = fn_7FC90A9C(&place.x30_);
    while (left > 0.0f) {
        Step(&step, &place, 0.125f);
        VecAdd(&place.mPos, &place.mPos, &step);
        VecAddScaled(&place.x30_, &place.x30_, &lbl_7FDCA058, 0.125f * 100.0f);
        place.x3c_ = fn_7FC90A9C(&place.x30_);
        const f32 length = fn_7FC90D50(&step);
        if (0.0f == length) break;
        if (fn_7FCACF80(&place.mPos, &step, 0xE, &hit, kCraftOnly, 1, &owner, 1, length)) {
            *out = hit.mSpot;
            if (keep) {
                gBombAimed = 1;
                gBombSpot = hit.mSpot;
            }
            return true;
        }
        left -= 0.125f;
    }
    if (keep) {
        gBombAimed = 0;
        gBombSpot = hit.mSpot;      // not set, or of an earlier step
    }
    return false;
}

bool BombGetAim(Vec3* out) {
    if (gBombAimed) *out = gBombSpot;
    return gBombAimed;
}

struct NewBombImage : NewObject {
    TABLE(NewBombImage)

    NewBombImage() { SET_TABLE(lbl_7FDC91C4); }
};
struct NewBomb : NewBombImage {
    TABLE(NewBomb)
    u8 xe0_[sizeof(Bomb) - sizeof(WObject)];

    NewBomb() { SET_TABLE(lbl_7FDC9170); }
};
CHECK_SIZEOF(NewBomb, sizeof(Bomb));

extern const Color kMyBlast;
const Color kMyBlast = {255, 200, 200, 140};
extern const Color kBlast;
const Color kBlast = {200, 200, 255, 140};
extern const Color kMyMark;
const Color kMyMark = {0, 0, 0, 200};
extern const Color kMark;
const Color kMark = {40, 40, 40, 160};

void BombUpdate(Bomb* bomb) {
    if ((bomb->mTimeLeft -= gObjectDelta) <= 0.0f) {
        ObjectDelete(Object(bomb));
        return;
    }
    bomb->mAge += gObjectDelta;
    bomb->mTrail[bomb->mNext] = bomb->mPlace.mPos;
    bomb->mNext = (bomb->mNext + 1) % 10u;
    RayHit hit;
    Vec3 step;
    Step(&step, &bomb->mPlace, gObjectDelta);
    VecAdd(&bomb->mPlace.mPos, &bomb->mPlace.mPos, &step);
    VecAddScaled(&bomb->mPlace.x30_, &bomb->mPlace.x30_, &lbl_7FDCA058, gObjectDelta * (100.0f * bomb->mFall));
    bomb->mPlace.x3c_ = fn_7FC90A9C(&bomb->mPlace.x30_);
    const f32 length = fn_7FC90D50(&step);
    if (0.0f == length) {
        ObjectDelete(Object(bomb));
        return;
    }
    if (!fn_7FCACF80(&bomb->mPlace.mPos, &step, 0xE, &hit, kCraftOnly, 1, &bomb->mOwner, 1, length)) return;

    if (bomb->mSplits) {        // eight fly off in a ring
        Placement place;
        Vec3 up = lbl_7FDCA040;
        VecScaledSum(&up, &hit.mNormal, &up, 0.5f);
        fn_7FC90D24(&up);
        VecAddScaled(&place.mPos, &hit.mSpot, &hit.mNormal, 2.0f);
        place.mAxis.x = bomb->mPlace.mAxis.x;
        place.mAxis.z = up;
        fn_7FC8FC40(&place.mAxis.y, &place.mAxis.x, &place.mAxis.z);
        fn_7FC90D24(&place.mAxis.y);
        fn_7FC8FC40(&place.mAxis.x, &place.mAxis.z, &place.mAxis.y);
        fn_7FC90D24(&place.mAxis.x);
        Vec4 turn;
        fn_7FC8ED48(&turn, &place.mAxis.x, 0.17453292f);
        fn_7FC8E9E0(&place.mAxis.y, &place.mAxis.y, &turn);
        fn_7FC8E9E0(&place.mAxis.z, &place.mAxis.z, &turn);
        fn_7FC8ED48(&turn, &up, 0.7853982f);
        for (u32 i = 0; i < 8; i++) {
            gObjectPriority = 4;
            NewBomb* const part = new NewBomb;
            BombInit(reinterpret_cast<Bomb*>(part), &place, bomb->mSize, bomb->mType, 0.5f * bomb->mPlace.x3c_, bomb->mDamage,
                     0.5f * fn_7FC8E954(bomb->mRadius), bomb->mOwner, bomb->x17c_, false, 2.0f);
            fn_7FC8E9E0(&place.mAxis.x, &place.mAxis.x, &turn);
            fn_7FC8E9E0(&place.mAxis.y, &place.mAxis.y, &turn);
            fn_7FC8E9E0(&place.mAxis.z, &place.mAxis.z, &turn);
            PlacementSquare(&place);
        }
    }

    bomb->mPlace.mPos = hit.mSpot;
    WObject* object = ObjectById(hit.mObject);
    if (object) {
        HitInfo info;
        KindWalk walk;
        ObjectId id;
        info.mAmount = bomb->mDamage;
        info.mKind = 4;
        info.x00_ = bomb->mId;
        info.mShooter = bomb->mOwner;
        info.mSide = bomb->mSide;
        info.mWhere = &hit;
        info.mDirection = &bomb->mPlace.mAxis.z;
        HitObject(&info, object);
        if (gGame.mMission == 5 || gGame.mMission == 9) {
            info.x00_ = -1;
            for (id = ObjectsFirst(9, &walk); id != kNoObject; id = ObjectsNext(&walk)) {
                if (id == bomb->mOwner) continue;
                object = ObjectById(id);
                if (!object) continue;
                Vec3 way;
                if (ModelExists(object->mModel)) {
                    const ObjectSphere* const sphere = ModelSphereAt(&object->mPlace, object->mModel, nullptr);
                    VecSub(&way, &sphere->mCenter, &bomb->mPlace.mPos);
                    const f32 distance = fn_7FC90A9C(&way);
                    if (distance > 1e-05f) {
                        if (distance < sphere->mRadius + bomb->mRadius) {
                            const f32 reach = sphere->mRadius + bomb->mRadius;
                            const f32 part = FClamp(reach - distance, 0.0f, reach) / reach;
                            if (part > 0.0f) {
                                info.mAmount = static_cast<s32>(bomb->mDamage * part);
                                HitObject(&info, object);
                            }
                        }
                    } else {
                        info.mAmount = bomb->mDamage;
                        HitObject(&info, object);
                    }
                } else {
                    VecSub(&way, &object->mPlace.mPos, &bomb->mPlace.mPos);
                    const f32 inside = bomb->mRadiusSq - VecLengthSq(&way);
                    if (inside > 0.0f) {
                        const s32 amount = static_cast<s32>(bomb->mDamage * (inside / bomb->mRadiusSq));
                        info.mAmount = amount;
                        if (amount > 0) HitObject(&info, object);
                    }
                }
            }
        } else {
            info.x00_ = -1;
            for (id = ObjectsFirst(9, &walk); id != kNoObject; id = ObjectsNext(&walk)) {
                if (id == bomb->mOwner) continue;
                object = ObjectById(id);
                if (!object) continue;
                Vec3 way;
                VecSub(&way, &object->mPlace.mPos, &bomb->mPlace.mPos);
                const f32 inside = bomb->mRadiusSq - VecLengthSq(&way);
                if (inside > 0.0f) {
                    const s32 amount = static_cast<s32>(bomb->mDamage * inside);        // not a part of it, as above
                    info.mAmount = amount;
                    if (amount > 0) HitObject(&info, object);
                }
            }
        }
    }

    Vec3 from, to;
    Placement place;
    PlacementAlong(&place, &hit.mNormal, nullptr);
    place.mPos = hit.mSpot;
    const bool mine = gCraftManager.GetCraft()->GetId() == bomb->mOwner;
    bomb->mPlace.mPos.y += 0.1f;
    ExplosionAddOn(hit.mObject, &bomb->mPlace.mPos, true, true, 40.0f);
    ShockwaveAdd(kWaveRing, &bomb->mPlace);
    if (hit.mWhat == 3) {
        const f32 width = 14.0f + 0.2f * RandomUpTo(15);
        const f32 length = 14.0f + 0.2f * RandomUpTo(15);
        MarkAdd(4, 1, &place, mine ? &kMyMark : &kMark, nullptr, 0, width, length, mine ? 20.0f : 10.0f);
    }
    from.x = 0.5f;
    from.y = 5.0f;
    from.z = 0.5f;
    to.x = 6.0f;
    to.y = 30.0f;
    to.z = 6.0f;
    BlastWaveAdd(&bomb->mPlace, kNoObject, 0, &from, &to, mine ? &kMyBlast : &kBlast, true, 0.3f, 0.1f, 0.0f, 0.0f);
    FireParams fire;
    fire.mSpeed = 5.0f;
    fire.mRingTo = 1.0f;
    fire.mRingFrom = 0.0f;
    fire.mLife = 2.0f;
    fire.mSize = 4.0f;
    fire.mSpread = 15.0f;
    fire.mRate = 1.0f;
    fire.mLife = 1.0f;
    fire.mSpeed = 50.0f;
    fire.mSize = 30.0f;
    fire.mRingTo = 10.0f;
    fire.mRate = 2.0f;
    fire.mRingTo = 5.0f;
    fire.mSpread = 5.0f;
    PlacementReset(&place);
    place.mPos = hit.mSpot;
    FireStop(FireStart(&fire, &place, hit.mObject, -1, false), 0.5f);
    fn_7FD50CF8(&bomb->mPlace, 0x91, 0xFFFF);
    ObjectDelete(Object(bomb));
}

Bomb* BombDrop(const Placement* place, s32 type, f32 size, f32 speed, s32 damage, f32 radius, ObjectId owner, bool r7,
               bool splits) {
    gObjectPriority = 4;
    NewBomb* bomb = new NewBomb;
    BombInit(reinterpret_cast<Bomb*>(bomb), place, size, type, speed, damage, radius, owner, r7, splits, 1.0f);
    return reinterpret_cast<Bomb*>(bomb);
}

void BombImagesDraw(s32 pass) {
    if (pass == 1) {
        MemClear(gBombMaterialSet, sizeof(gBombMaterialSet));
        fn_7FD34A78();
        fn_8003777C(&gObjectCamera->mWorld, 0);
        fn_8003785C(0);
        fn_800322F4();
        fn_80031E54(9, 1);
        fn_80031E54(13, 1);
        fn_80032340(0, 9, 1, 4, 0);
        fn_80032340(0, 13, 1, 0, 0);
    }
    for (u32 i = 0; i < kNumBombTypes; i++) ObjectsDraw(kBombKinds[i], pass);
}

static inline void InitTexture(GXTexObj* texture, ImageHeader* image) { fn_7FD2C894(texture, image, image + 1, 0); }

static inline void BombImagesLoad() {
    for (u32 i = 0; i < kNumBombTypes; i++) {
        Material* const material = &gBombMaterials[i];
        MemClear(material, sizeof(Material));
        ImageHeader* const image = static_cast<ImageHeader*>(fn_7FD5A8A4(kBombResources[i], nullptr));
        InitTexture(fn_7FD412CC(material, 0), image);
        material->mKind = 2;
        material->mFlags = 0x8002;
        material->mColor.r = 255;
        material->mColor.g = 255;
        material->mColor.b = 255;
        material->mColor.a = 255;
        fn_7FD41380(material, 0, 0);
        fn_7FD41394(material, 1);
    }
}

void BombsLoad() { BombImagesLoad(); }

void BombsDraw(s32 pass) { BombImagesDraw(pass); }
