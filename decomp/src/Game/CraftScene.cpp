#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/Hud.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Progress.hpp"


static inline f32 ToDegrees(f32 radians) { return 57.29578f * radians; }

bool CraftSetInScene(Craft* craft, bool on) {
    if (on)
        craft->x340_();
    else
        craft->x344_();
    return true;
}

static inline WObject* Object(Craft* craft) { return reinterpret_cast<WObject*>(craft); }
static inline bool IsIn(const Craft* craft, s32 kind) { return WObjectIs(reinterpret_cast<const WObject*>(craft), kind); }
static inline u32 AddTo(Craft* craft, s32 kind) { return WObjectAddKind(reinterpret_cast<WObject*>(craft), kind); }

static inline void LeaveLists(Craft* craft) {
    if (IsIn(craft, 1)) WObjectRemoveNode(Object(craft), craft->mPlayerNode);
    if (craft->mData->GetSide() == kSideRebels) {
        if (IsIn(craft, 0x19)) WObjectRemoveNode(Object(craft), craft->mSideNode);
    } else {
        if (IsIn(craft, 0x1C)) WObjectRemoveNode(Object(craft), craft->mSideNode);
    }
    if (IsIn(craft, 9)) WObjectRemoveNode(Object(craft), craft->mNode9);
}

static inline void EnterLists(Craft* craft) {
    if (!IsIn(craft, 1)) craft->mPlayerNode = AddTo(craft, 1);
    if (craft->mData->GetSide() == kSideRebels) {
        if (!IsIn(craft, 0x19)) craft->mSideNode = AddTo(craft, 0x19);
    } else {
        if (!IsIn(craft, 0x1C)) craft->mSideNode = AddTo(craft, 0x1C);
    }
    if (!IsIn(craft, 9)) craft->mNode9 = AddTo(craft, 9);
}

// Reads the state again on purpose: the game does so too.
static inline CraftState StateNow(const Craft* craft) {
    const CraftState state = *(const volatile CraftState*)&craft->mState;
    return state;
}

static inline void SetState(Craft* craft, CraftState state) {
    const CraftState now = StateNow(craft);
    if (state != now) craft->mLastState = craft->mState;
    craft->mState = state;
}

static inline f32 HudX00() { return *reinterpret_cast<const f32*>(&lbl_7FDF6310); }     // not yet described

void CraftSceneBegin(Craft* craft) {
    CraftInputHold(craft->mInput);
    craft->x184_(true, false);
    if (craft->mState != kCraftInScene) {
        craft->x744_ = !craft->mHealth.mDisabled;
        craft->x745_ = HudX00() > 0.0f;
    }
    craft->x6fc_ = false;
    LeaveLists(craft);
    if (craft->mState == kCraftGoing)
        SetState(craft, kCraftHeld);
    else if (craft->mState == kCraftTurning)
        SetState(craft, kCraftFlying);
    SetState(craft, kCraftInScene);
    fn_7FCCDAAC(&lbl_7FDF6310, false);
    fn_7FD4F7FC(&craft->mEngine);
    craft->mHealth.x34_();
    craft->Reset(0x80);
}

static inline CraftState LastState(const Craft* craft) { return craft->mLastState; }

void CraftSceneEnd(Craft* craft) {
    CraftInputHold(craft->mInput);
    craft->x6fc_ = true;
    EnterLists(craft);
    const CraftState state = craft->mState;
    if (state == kCraftInScene) SetState(craft, LastState(craft));
    if (craft->x744_) craft->mHealth.x38_();
    fn_7FCCDAAC(&lbl_7FDF6310, craft->x745_);
    fn_7FD4F854(&craft->mEngine);
    craft->Reset(0x80);
}

// The nearest enemy the turret can point at.
u32 CraftTurretTarget(Craft* craft, const Placement* muzzle, u32 turret) {
    Placement from = *muzzle;
    Vec3 way;
    ObjectSearch search;
    ObjectId found[5];
    Vec3 axis;
    f32 width = 1.0f;
    const f32 range = craft->mTurrets[turret].x18_;
    const f32 cosine = fn_80053884(craft->mTurrets[turret].mLimit);
    switch (craft->mTurrets[turret].x1c_) {
    case 2:
        axis = from.mAxis.z;
        break;
    case 0:
        axis = from.mAxis.x;
        break;
    case 1:
    default:
        axis = from.mAxis.y;
        break;
    }
    VecScale(&way, &axis, range);
    const s32 kinds[4] = {0x1C, 0x1D, 0x1E, 0x3B};
    search.mHow = kSearchNearestFirst;
    search.mWidth = width;
    search.mCosine = cosine;
    search.mNear = 0.0f;
    const s32 count = ObjectsFind(found, 5, &from, &way, &search, kinds);
    if (count == 0) return kNoObject;
    for (s32 i = 0; i < count; i++) {}
    return found[0];
}

static inline bool IsZero(const Vec3* v, f32 tolerance) {
    if (FAbs(v->x) <= tolerance && FAbs(v->y) <= tolerance && FAbs(v->z) <= tolerance) return true;
    return false;
}

// The angles that turn the muzzle to the target: x up or down, y to the side.
void CraftTurretAim(Craft*, u32 target, const Placement* muzzle, const Placement*, Vec3* angles) {
    Placement from = *muzzle;
    Vec3 to, way;
    VecZero(angles);
    if (target == kNoObject) return;
    const WObject* object = ObjectById(target);
    if (!object) return;
    to = object->mPlace.mPos;
    VecSub(&way, &to, &from.mPos);
    fn_7FC90D50(&way);
    Mtx34 m, inverse;
    Vec3 local, flat;
    PlacementMatrix(&from, &m);
    fn_7FC9025C(&inverse, &m);
    fn_7FC8F9F0(&local, &inverse, &to);
    if (IsZero(&local, 1e-6f)) return;
    fn_7FC90D50(&local);
    flat = local;
    flat.y = 0.0f;
    if (IsZero(&flat, 1e-6f)) {
        angles->x = -90.0f;
        if (local.y < 0.0f) angles->x *= -1.0f;
        return;
    }
    fn_7FC90D50(&flat);
    if (local.y < 0.0f) local = flat;
    const f32 cosine = VecDot(&lbl_7FDCA04C, &flat);
    angles->y = ToDegrees(fn_7FC8DE10(cosine));
    if (VecDot(&lbl_7FDCA034, &flat) < 0.0f) angles->y = -angles->y;
    angles->x = ToDegrees(fn_7FC8DE10(VecDot(&local, &flat)));
    if (local.y < 0.0f) angles->x = -angles->x;
}

void CraftTurretMuzzle(Craft* craft, u32 turret, Placement* out) {
    *out = craft->mPlace;
    ModelBonePos(&out->mPos, craft->mModel, &craft->mPlace, craft->mTurrets[turret].mBone);
}

static inline bool HasOption(u32 option) { return (gProgress.mOptions & option) != 0; }

void CraftTakeOptions(Craft* craft) {
    craft->x6fa_ = HasOption(4);
    craft->x6f9_ = HasOption(8);
    craft->x714_ = HasOption(2);
    if (!craft->x6fa_ || !craft->x6f9_)
        craft->x6fe_ = false;
    else
        craft->x6fe_ = true;
    if (gGame.mMission == kMissionDs2) {
        craft->x714_ = false;
        if (gGame.mMissionPart > 0 && craft->x6f9_) craft->x6f9_ = gCraftManager.x6d7_;
    }
}

bool fn_7FC3508C(Craft*) { return true; }
void fn_7FC35094(Craft*) {}
void fn_7FC35098(Craft*) {}
void fn_7FC3509C(Craft*) {}
void fn_7FC350A0(Craft*, s32) {}

void CraftDraw(Craft* craft, s32 pass) {
    if (GetCraftCamera()->InCockpit() || !craft->x6fc_) return;
    if (!craft->mModel) return;
    const f32 scale = craft->mPlace.mScale;
    Mtx34 place;
    craft->mPlace.mScale = 1.0f;
    PlacementMatrix(&craft->mPlace, &place);
    craft->mPlace.mScale = scale;
    switch (pass) {
    case 3:
        if (gGame.x1ce_ || gGame.x1c8_)
            ModelDraw(craft->mModel, 0, &place, 0x98, 0.0f);
        else
            ModelDrawAt(craft->mModel, 0, &place, craft->X3a0(), 0x98);
        break;
    case 1:
        if (gGame.x1ce_ || gGame.x1c8_)
            craft->mInSight = ModelDraw(craft->mModel, 0, &place, 0, 0.0f);
        else
            craft->mInSight = ModelDrawAt(craft->mModel, 0, &place, craft->X3a0(), 0);
        break;
    case 2:
        craft->EffectsDraw(pass);
        break;
    case 0:
        if (!gGame.x1ce_ && !gGame.x1c8_) {
            const Vec3* eye = fn_7FD33C50(lbl_80096200);
            place.m[0][3] = eye->x + craft->x3a0_.x;
            place.m[1][3] = eye->y + craft->x3a0_.y;
            place.m[2][3] = eye->z + craft->x3a0_.z;
        }
        ModelShadow(craft->mModel, &place, craft->mInSight, 1.0f);
        ModelReflect(craft->mModel, &place);
        break;
    }
}

f32 fn_7FC352B8(Craft* craft) { return craft->mShield; }

// -180 to 180
static inline f32 WrapDegrees(f32 angle) {
    f32 rest = fn_7FC8E90C(180.0f + angle, 360.0f);
    if (rest < 0.0f)
        rest += 180.0f;
    else
        rest -= 180.0f;
    return rest;
}

static inline void VecSet(Vec3* out, f32 x, f32 y, f32 z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

// x the pitch and z the bank; y stays 0.
void MatrixAngles(const Mtx34* m, Vec3* angles) {
    Placement place;
    Vec3 up, side;
    PlacementFromScaledMatrix(&place, m);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    fn_7FC8FC40(&side, &up, &place.mAxis.z);
    fn_7FC90D50(&side);
    fn_7FC8FC40(&up, &place.mAxis.z, &side);
    fn_7FC90D50(&up);
    const f32 lean = VecDot(&place.mAxis.x, &up);
    f32 bank = WrapDegrees(180.0f * fn_7FC8DCF4(lean) / 3.1415927f);
    if (place.mAxis.y.y < 0.0f) bank = lean > 0.0f ? 180.0f - bank : -180.0f - bank;
    f32 cosine;
    if (FAbs(place.mAxis.z.y) < 0.99f) {
        Vec3 flat;
        VecSet(&flat, place.mAxis.z.x, 0.0f, place.mAxis.z.z);
        fn_7FC90D50(&flat);
        cosine = VecDot(&flat, &place.mAxis.z);
    } else {
        cosine = 0.0f;
    }
    f32 pitch = WrapDegrees(ToDegrees(fn_7FC8DE10(cosine)));
    if (place.mAxis.z.y > 0.0f) pitch *= -1.0f;
    angles->x = pitch;
    angles->z = bank;
    angles->y = 0.0f;
}

void fn_7FC354BC(const Mtx34* m, Vec3* angles) { MatrixAngles(m, angles); }

static inline f32 Length(const Vec3* v) {
    if (IsZero(v, 1e-6f)) return 0.0f;
    return fn_7FC90A9C(v);
}

void fn_7FC354DC(const Mtx34* m, Vec3* pos, Vec3* angles) {
    Vec3 row, flat, side;
    Placement place;
    VecZero(angles);
    pos->x = m->m[0][3];
    pos->y = m->m[1][3];
    pos->z = m->m[2][3];
    PlacementFromScaledMatrix(&place, m);
    row.x = m->m[0][0];
    row.y = m->m[1][0];
    row.z = m->m[2][0];
    flat.x = place.mAxis.z.x;
    flat.y = 0.0f;
    flat.z = place.mAxis.z.z;
    const f32 length = Length(&flat);
    if (length < 0.001f) {
        f32 bank = ToDegrees(fn_7FC8DE10(-row.x));
        if ((row.z > 0.0f) == (place.mAxis.z.y > 0.0f)) bank = -bank;
        angles->z = bank;
        angles->x = 0.0f;
    } else {
        f32 turn = 57.29578f * fn_7FC8DE10(flat.z / length);
        if (place.mAxis.z.x > 0.0f) turn = -turn;
        angles->x = turn;
    }
    if (length < 0.001f) {
        angles->y = 90.0f;
    } else {
        const f32 cosine = VecDot(&flat, &place.mAxis.z) / length;
        if (cosine >= 1.0f)
            angles->y = 0.0f;
        else
            angles->y = ToDegrees(fn_7FC8DE10(cosine));
    }
    if (place.mAxis.z.y < 0.0f) angles->y = -angles->y;
    side.x = flat.z;
    side.y = 0.0f;
    side.z = -flat.x;
    const f32 sideLength = Length(&side);
    if (length >= 0.001f && sideLength >= 0.001f) {
        const f32 cosine = VecDot(&side, &row) / sideLength;
        if (cosine >= 1.0f)
            angles->z = 0.0f;
        else if (cosine <= -1.0f)
            angles->z = 180.0f;
        else
            angles->z = ToDegrees(fn_7FC8DE10(cosine));
        if (row.y > 0.0f) angles->z = -angles->z;
    }
}

void fn_7FC35880(Mtx34* m, f32 x, f32 y, f32 z) {
    const f32 rx = 0.017453292f * x;
    const f32 cx = fn_80053884(rx);
    const f32 sx = fn_80053A18(rx);
    const f32 ry = 0.017453292f * y;
    const f32 cy = fn_80053884(ry);
    const f32 sy = fn_80053A18(ry);
    const f32 rz = 0.017453292f * z;
    const f32 cz = fn_80053884(rz);
    const f32 sz = fn_80053A18(rz);
    const f32 cxcz = cx * cz;
    const f32 sxsz = sx * sz;
    const f32 cxsz = cx * sz;
    const f32 sxcz = sx * cz;
    m->m[0][0] = cxcz - sxsz * sy;
    m->m[1][0] = -sz * cy;
    m->m[2][0] = sxcz + cxsz * sy;
    m->m[0][2] = -sx * cy;
    m->m[1][2] = sy;
    m->m[2][2] = cx * cy;
    m->m[0][1] = cxsz + sxcz * sy;
    m->m[1][1] = cz * cy;
    m->m[2][1] = sxsz - cxcz * sy;
}

const Placement* fn_7FC359A8(Craft* craft) { return &craft->mPlace; }
f32 fn_7FC359B0(Craft* craft) { return craft->mShield / craft->mData->x0f4_; }
u8 fn_7FC359C4(Craft* craft) { return craft->x6f8_; }
static inline bool HasX0fd(const Craft* craft) { return craft->GetData()->x0fd_; }

bool fn_7FC359CC(Craft* craft) { return craft->x148_() || HasX0fd(craft); }
s32 fn_7FC35A30(Craft* craft) { return craft->x70c_; }
f32 fn_7FC35A38(Craft* craft) { return craft->x718_; }
void fn_7FC35A40(Craft* craft, f32 value) { craft->x718_ = value; }
f32 fn_7FC35A48(Craft*) { return 0.0f; }
bool fn_7FC35A50(Craft*) { return false; }

static inline f32 Speeding(const Craft* craft) {
    if (craft->x6fb_ && craft->x74f_) return 1.0f;
    return 0.0f;
}

bool fn_7FC35A58(Craft* craft) {
    if (!craft->mInput->Button(craft->mInput->x0ec_[0])) return false;
    if ((craft->WingsOpen() || craft->x2d8_()) && Speeding(craft) > 0.0f) return false;
    return true;
}
