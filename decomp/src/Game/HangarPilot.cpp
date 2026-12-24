#include "Game/HangarPilot.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelExtras.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Controls.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/Hangar.hpp"
#include "Game/HangarCraft.hpp"
#include "Game/LevelPlace.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjHangar.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/RayCast.hpp"
#include "Game/RayTests.hpp"
#include "Game/Sounds.hpp"
#include "Game/VaderCape.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

#ifndef __MWERKS__
void* operator new(unsigned long size) { return MemNew(size); }
#endif

extern const u32 lbl_7FDE0258[];    // OBJhangarPilot

enum { kRayAll = kRayObjects | kRayGround | kRayWater };
enum { kMostFiles = 8 };                            // a guess

HangarPilotState gHangarPilotState;
extern DestructorEntry gHangarPilotEntry;
const void* gHangarPilotFiles[kMostFiles];              // the animations; nothing reads them
s32 gNumHangarPilotFiles;

static const Vec3 kSeatNear = {0.0f, 1.0f, -1.0f};
static const Vec3 kSeatUsual = {0.0f, 1.0f, -2.0f};
static const Vec3 kSeatFar = {0.0f, 3.0f, -4.0f};
static const s32 kPilotFootBones[2][HangarPilotState::kFeet] = {{6, 11}, {6, 17}};
static const u32 kPilotFootsteps[4][2] = {{0x1C5, 0x1C6}, {0x1CC, 0x1CD}, {0x1D4, 0x1D5}, {0x1DB, 0x1DC}};    // only the first
static const f32 kPilotFootHeights[2] = {0.0f, 0.065f};

struct NewHangarPilot : NewObject {
    TABLE(NewHangarPilot)
    u8 xe0_[0x100];

    NewHangarPilot() { SET_TABLE(lbl_7FDE0258); }
};
CHECK_SIZEOF(NewHangarPilot, sizeof(ObjHangarPilot));

static inline void Drop(WObject* object) {
    WObject* const it = object;
    if (it) it->mTable->Delete(it, 1);
}

s32 HangarPilotOnAnim(AnimTrack* track, AnimEvent*) {
    if (track == gHangarPilotState.mTrack && track->mUser == gHangarPilotState.mGait) gHangarPilotState.mTrack = nullptr;
    return 1;
}

static inline f32 TrackPart() {
    const AnimTrack* const track = gHangarPilotState.mTrack;
    return track ? track->mPart : 0.0f;
}

void HangarPilotSetGait(s32 gait) {
    if (gHangarPilotState.mGait != gait) {
        f32 start = TrackPart();
        if (gHangarPilotState.mGait == 0 || (gait == 0 && gHangarPilotState.mGait != 0)) start = 0.0f;
        if (gHangarPilotState.mTrack) AnimTrackSetEnds(gHangarPilotState.mTrack, true);
        gHangarPilotState.mTrack =
            AnimBlend(gHangarPilotState.mAnims, 0, gHangarPilotState.mAnimIds[gHangarPilotState.mGait],
                      gHangarPilotState.mAnimIds[gait], gait, true, HangarPilotOnAnim, 0.01f, 1.0f, 0.2f, 0.2f, start);
        gHangarPilotState.mGait = gait;
        AnimTrackSetEnds(gHangarPilotState.mTrack, false);
    }
}

bool HangarPilotLoad(LevelObject*) {
    gNumHangarPilotFiles = 0;
    return true;
}

void HangarPilotUnload() {}

WObject* HangarPilotNew() {
    NewHangarPilot* const pilot = new NewHangarPilot;
    MemSet(&gHangarPilotState, 0, sizeof(gHangarPilotState));
    return reinterpret_cast<WObject*>(pilot);
}

void HangarPilotDestroy(ObjHangarPilot* pilot) {
    if (HangarPilotIsVader(pilot)) sndFXKeyOff(gHangarPilotState.mBreath);
    RaysRemoveObject(pilot->mRays);
    VaderCapeClose(pilot);
    AnimHandlerStop(gHangarPilotState.mAnims, 0);
    AnimSetClear(gHangarPilotState.mAnimSet);
    AnimSetDelete(gHangarPilotState.mAnimSet);
    AnimHandlerDelete(gHangarPilotState.mAnims, 1);
    ModelDelete(pilot->mModel);
    Drop(pilot);
}

// The compiler's form of the destructor: how > 0 frees the memory as well.
ObjHangarPilot* HangarPilotDelete(ObjHangarPilot* pilot, s16 how) {
    if (pilot) {
        SetTable(pilot, 0x80, lbl_7FDE0258);
        WObjectDelete(pilot, 0);
        if (how > 0) WObjectFree(pilot);
    }
    return pilot;
}

// Puts a view where its seat and its target are now.
#define VIEW_FROM_HERE(view)                                                                        \
    seat = ObjectPlace((view)->mSeat);                                                              \
    PlacementMatrix(seat, &matrix);                                                                 \
    (view)->mPlace = *seat;                                                                         \
    fn_7FC8F9F0(&(view)->mPlace.mPos, &matrix, &(view)->mSeatOffset);                               \
    (view)->x32c_ = (view)->mPlace.mPos;                                                            \
    PlacementMatrix(ObjectPlace((view)->mTarget), &matrix);                                         \
    fn_7FC8F9F0(&(view)->mTargetPos, &matrix, &(view)->mTargetOffset);                              \
    fn_7FC15F1C(view, 1.0f)

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}
static inline void ClearVec(Vec3* v) {
    f32 x = 0.0f, y = 0.0f, z = 0.0f;
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline void ShowView(const CameraView* view, f32 seconds) {
    CameraSetView(lbl_80095DC8, view, seconds, false, kPosBetween, kTurnBetween);
}

void HangarPilotSetViews(ObjHangarPilot* pilot, bool onlyOutside) {
    Vec3 target;
    Vec3 offset;
    Mtx34 matrix;
    const Placement* seat;
    if (!onlyOutside) {
        fn_7FC150B0(&gHangarPilotState.mOutside);
        SetVec(&target, 0.0f, 1.0f, 0.0f);
        fn_7FC15468(&gHangarPilotState.mOutside, pilot->mId, &target, -1);
        const Vec3* const usual = &kSeatUsual;
        offset = *usual;
        if (HangarPilotIsVader(pilot)) offset.y += -0.5f;
        fn_7FC154D0(&gHangarPilotState.mOutside, pilot->mId, 1.0f, &offset, -1);
        gHangarPilotState.mOutside.mFlags |= 0xB400;
        gHangarPilotState.mOutside.mRayRadius = 0.15f;
        gHangarPilotState.mOutside.mMode = CameraView::kNoMode;
        gHangarPilotState.mOutside.mSpeed = 5.0f;
        gHangarPilotState.mOutside.mFullSpeed = gHangarPilotState.mOutside.mSpeed;
        gHangarPilotState.mOutside.mPlace.x3c_ = gHangarPilotState.mOutside.mSpeed;
    }
    VIEW_FROM_HERE(&gHangarPilotState.mOutside);
    if (!onlyOutside) {
        ShowView(&gHangarPilotState.mOutside, 0.0f);
        fn_7FC150B0(&gHangarPilotState.mInside);
        ClearVec(&target);
        fn_7FC15468(&gHangarPilotState.mInside, pilot->mId, &target, -1);
        SetVec(&gHangarPilotState.mEyes, 0.0f, 1.4f, 0.0f);
        fn_7FC154D0(&gHangarPilotState.mInside, pilot->mId, 1.0f, &gHangarPilotState.mEyes, -1);
        gHangarPilotState.mInside.mFlags |= CameraView::kFlag400;
        gHangarPilotState.mInside.mFlags |= CameraView::kFlag100 | CameraView::kKeepUp;
        gHangarPilotState.mInside.mFlags |= CameraView::kFlag200;
        gHangarPilotState.mInside.mMode = CameraView::kNoMode;
        VIEW_FROM_HERE(&gHangarPilotState.mInside);
        gHangarPilotState.mInside.mSpeed = 10.0f;
        gHangarPilotState.mInside.mPlace.x3c_ = gHangarPilotState.mInside.mSpeed;
    }
}

static inline AnimId LoadAnim(const char* name) {
    u32 size;
    const void* const file = fn_7FD5A8A4(name, &size);
    gHangarPilotFiles[gNumHangarPilotFiles++] = file;
    return AnimSetAdd(gHangarPilotState.mAnimSet, static_cast<const AnimFile*>(file), size);
}

static inline AnimHandler* NewAnims(ObjHangarPilot* pilot) { return new AnimHandler(pilot, 3, 1, pilot->mModel); }

void HangarPilotLoadModel(ObjHangarPilot* pilot) {
    pilot->mCape = nullptr;
    pilot->mGround = nullptr;
    pilot->mSpheres = nullptr;
    pilot->mBones = nullptr;
    pilot->mBoneParents = nullptr;
    pilot->mHeld = nullptr;
    if (pilot->mKind == kPilotLuke) {
        gHangarPilotState.x88c_ = 1;
        gHangarPilotState.mWalkKind = 0;
        pilot->mModel = ModelNew("anim_luke_setup", 3);
        fn_7FC13C94(pilot->mModel, 0x100, 0x100, true);
        gHangarPilotState.mAnims = NewAnims(pilot);
        gHangarPilotState.mAnimSet = AnimSetNew("Pilot", HangarPilotState::kNumGaits);
        gHangarPilotState.mAnims->mCrowded = 1.0f;
        gHangarPilotState.mAnimIds[HangarPilotState::kStand] = LoadAnim("extra/pilLuke/anim_luke_idle_an");
        gHangarPilotState.mAnimIds[HangarPilotState::kShuffle] = LoadAnim("extra/pilLuke/anim_luke_shuffle_an");
        gHangarPilotState.mAnimIds[HangarPilotState::kWalk] = LoadAnim("extra/pilLuke/anim_luke_walk_an");
        gHangarPilotState.mAnimIds[HangarPilotState::kJog] = LoadAnim("extra/pilLuke/anim_luke_jog_an");
        gHangarPilotState.mAnimIds[HangarPilotState::kRun] = LoadAnim("extra/pilLuke/anim_luke_run_an");
    } else {
        gHangarPilotState.x88c_ = 1;
        gHangarPilotState.mWalkKind = 1;
        pilot->mModel = ModelNew("xpt_dv_setup", 3);
        fn_7FC13C94(pilot->mModel, 0x100, 0x100, true);
        gHangarPilotState.mAnims = NewAnims(pilot);
        gHangarPilotState.mAnimSet = AnimSetNew("Pilot", HangarPilotState::kNumGaits);
        gHangarPilotState.mAnims->mCrowded = 1.0f;
        gHangarPilotState.mAnimIds[HangarPilotState::kStand] = LoadAnim("extra/pilVader/xpt_dv_idle_an");
        gHangarPilotState.mAnimIds[HangarPilotState::kWalk] = LoadAnim("extra/pilVader/xpt_dv_walk_an");
        gHangarPilotState.mAnimIds[HangarPilotState::kRun] = LoadAnim("extra/pilVader/xpt_dv_stride_an");
        gHangarPilotState.mAnimIds[HangarPilotState::kShuffle] = 0xFFFFFFFF;
        gHangarPilotState.mAnimIds[HangarPilotState::kJog] = 0xFFFFFFFF;
    }
}

bool HangarPilotInit(ObjHangarPilot* pilot, LevelObject* record) {
    gPilotOfCraft = gHangarPilot = pilot->mId;
    pilot->mKind = record->mScript;
    fn_7FC22824(&pilot->mPlace, record);
    gHangarPilotState.mStart = pilot->mPlace;
    WObjectAddKind(pilot, 5);
    WObjectAddKind(pilot, 0x34);
    pilot->mFirstPerson = false;
    pilot->mViewWait = 0.0f;
    ClearVec(&pilot->mLook);
    WalkInputClear(&gHangarPilotState.mInput);
    HangarPilotLoadModel(pilot);
    gHangarPilotState.mMoves = 0;
    gHangarPilotState.mGait = 0;
    gHangarPilotState.mTrack = AnimPlay(gHangarPilotState.mAnims, 0, gHangarPilotState.mAnimIds[gHangarPilotState.mGait],
                                        gHangarPilotState.mGait, HangarPilotOnAnim, 0.0f);
    pilot->mWalked = pilot->mPlace;
    SetVec(&pilot->x100_, 0.0f, 1.0f, 0.0f);
    SetVec(&pilot->x10c_, 0.0f, 1.0f, 0.0f);
    SetVec(&pilot->mUp, 0.0f, 1.0f, 0.0f);
    SetVec(&pilot->mWalkFrom, 0.0f, 0.0f, 0.0f);
    gHangarPilotState.mTurn.mSpeed = 3600.0f;
    gHangarPilotState.mTurn.mAngle = 0.0f;
    HangarPilotFindChest(pilot);
    pilot->mRays = RaysAddObject(pilot);
    gHangarPilotState.mZoom = 1;
    HangarPilotSetViews(pilot, false);
    HangarPlaces(reinterpret_cast<HangarPlace*>(&pilot->mPlace), reinterpret_cast<HangarPlace*>(lbl_80095DC8->GetView(0)));
    gHangarPilotState.mStart = pilot->mPlace;
    pilot->mWalked = pilot->mPlace;
    gHangarPilotState.mAlpha = 255;
    if (HangarPilotIsVader(pilot)) VaderCapeOpen(pilot);
    gHangarPilotState.mFootWait[0] = 0.0f;
    gHangarPilotState.mFootDown[0] = true;
    gHangarPilotState.mFootWait[1] = 0.0f;
    gHangarPilotState.mFootDown[1] = true;
    if (HangarPilotIsVader(pilot)) gHangarPilotState.mBreathWait = 0.5f;
    return true;
}

void HangarPilotDraw(ObjHangarPilot* pilot, s32 pass) {
    if (gHangarPilotState.mAlpha == 0) return;
    Mtx34 matrix;
    PlacementMatrix(&pilot->mWalked, &matrix);
    switch (pass) {
    case 0: fn_7FC13D30(pilot->mModel, &matrix); break;
    case 1:
        fn_7FC13D9C(pilot->mModel);
        pilot->xdc_ = ModelDraw(pilot->mModel, 0, &matrix, 0, 0.0f);
        break;
    }
}

void HangarPilotSwitchView(ObjHangarPilot* pilot) {
    if (pilot->mViewWait > 0.0f) {
        if ((pilot->mViewWait -= gObjectDelta) > 0.0f) return;
        pilot->mViewWait = 0.0f;
    }
    if (ControlsPressed(kPadX)) {
        if ((pilot->mFirstPerson = !pilot->mFirstPerson)) {
            ClearVec(&pilot->mLook);
            ShowView(&gHangarPilotState.mInside, 0.5f);
            lbl_80095DC8->GetView(0)->x284_ = pilot->mLook;
            TurnStartAtSpeed(&gHangarPilotState.mLookTurn, &lbl_7FDCA04C, &lbl_7FDCA04C, 150.0f);
        } else {
            HangarPilotSetViews(pilot, true);
            gHangarPilotState.mOutside.mPlace = CameraNowForChange()->mPlace;
            fn_7FC1683C(&gHangarPilotState.mOutside);
            ShowView(&gHangarPilotState.mOutside, 0.5f);
        }
        pilot->mViewWait = 0.4f;
    }
}

void HangarPilotFade(ObjHangarPilot* pilot) {
    const CameraView* const now = lbl_80095DC8->GetNow();
    Vec3 way;
    if (pilot->mFirstPerson) {
        VecAdd(&way, &pilot->mPlace.mPos, &gHangarPilotState.mEyes);
    } else {
        way = pilot->mPlace.mPos;
    }
    VecSub(&way, &way, &now->mPlace.mPos);
    const f32 distance = fn_7FC90A9C(&way);
    u8 alpha;
    if (distance <= 1.5f) {
        if (distance >= 0.3f) {
            alpha = u8(255.0f * ((distance - 0.3f) / 1.2f));
        } else {
            alpha = 0;
        }
    } else {
        alpha = 255;
    }
    ModelSetAlpha(pilot->mModel, alpha);
    gHangarPilotState.mAlpha = alpha;
}

// The angle with this cosine, in degrees, negative on the negative side.
static inline f32 SignedAngle(f32 cosine, f32 side) {
    const f32 sign = side < 0.0f ? -1.0f : 1.0f;
    return sign * (57.29578f * fn_7FC8DE10(cosine));
}

void HangarPilotLook(ObjHangarPilot* pilot) {
    Mtx34 matrix;
    f32 x;
    f32 y;
    Vec3 to;
    Vec3 flat;
    Mtx34 back;
    ControlsAxisValue(&x, kAxisCStickX);
    ControlsAxisValue(&y, kAxisCStickY);
    const f32 down = 30.0f * y;
    const f32 side = 75.0f * -x;
    const f32 toDown = -down - pilot->mLook.x;
    const f32 toSide = side - pilot->mLook.y;
    f32 far = toDown * toDown;
    far += toSide * toSide;
    far = fn_7FC8E954(far);
    if (far < 1.0f) return;
    f32 speed = 5.0f * far;
    if (speed < 2.0f) speed = 2.0f;
    TurnSetSpeed(&gHangarPilotState.mLookTurn, speed);
    fn_7FC8FF80(&matrix, down);
    fn_7FC908C0(&matrix, side);
    fn_7FC8FBEC(&to, &matrix, &lbl_7FDCA04C);
    TurnSetTo(&gHangarPilotState.mLookTurn, &to);
    TurnUpdate(&gHangarPilotState.mLookTurn, gObjectDelta);

    const Vec3* const now = gHangarPilotState.mLookTurn.GetValue();
    SetVec(&flat, now->x, 0.0f, now->z);
    fn_7FC90D50(&flat);
    pilot->mLook.y = SignedAngle(VecDot(&lbl_7FDCA04C, &flat), now->x);
    fn_7FC90014(&back, -pilot->mLook.y);
    fn_7FC8FBEC(&flat, &back, now);
    fn_7FC90D50(&flat);
    pilot->mLook.x = SignedAngle(VecDot(&lbl_7FDCA04C, &flat), now->y);
    Vec3* const angles = &lbl_80095DC8->GetView(0)->x284_;
    *angles = pilot->mLook;
}

static inline bool SamePoint(const Vec3* a, const Vec3* b, f32 tolerance) {
    if (FAbs(a->x - b->x) <= tolerance && FAbs(a->y - b->y) <= tolerance && FAbs(a->z - b->z) <= tolerance) return true;
    return false;
}

// Which side of him something is on: 1 ahead, -1 behind.
static inline f32 Ahead(const Placement* place, const Vec3* pos) {
    if (SamePoint(&place->mPos, pos, 1e-6f)) return 1.0f;
    Vec3 way;
    VecSub(&way, pos, &place->mPos);
    fn_7FC90D50(&way);
    return VecDot(&way, &place->mAxis.z);
}

static inline s32 StickStep(f32 y) {
    if (y < -0.5f) return 1;
    if (y > 0.5f) return -1;
    return 0;
}

void HangarPilotZoom(ObjHangarPilot* pilot) {
    if (pilot->mFirstPerson) return;
    f32 y;
    ControlsAxisValue(&y, kAxisCStickY);
    if (gHangarPilotState.mZoomHeld) {
        if (FAbs(y) < 0.2f) gHangarPilotState.mZoomHeld = false;
        return;
    }
    const s32 step = StickStep(y);
    const s32 before = gHangarPilotState.mZoom;
    switch (step) {
    case -1:
        if (before < 2) {
            gHangarPilotState.mZoom = before + 1;
            gHangarPilotState.mZoomHeld = true;
        }
        break;
    case 1:
        if (before > 0) {
            gHangarPilotState.mZoom = before - 1;
            gHangarPilotState.mZoomHeld = true;
        }
        break;
    }
    if (before == gHangarPilotState.mZoom) return;
    Vec3 offset;
    switch (gHangarPilotState.mZoom) {
    case 0: offset = kSeatNear; break;
    case 1: offset = kSeatUsual; break;
    case 2: offset = kSeatFar; break;
    }
    if (HangarPilotIsVader(pilot)) offset.y += -0.5f;
    gHangarPilotState.mOutside.mPlace = CameraNowForChange()->mPlace;
    if (Ahead(&pilot->mPlace, &gHangarPilotState.mOutside.mPlace.mPos) > 0.0f) {
        // On his other side; he may see it turn around him from there
        offset.z *= -1.0f;
        fn_7FC154D0(&gHangarPilotState.mOutside, pilot->mId, 1.0f, &offset, -1);
        fn_7FC1683C(&gHangarPilotState.mOutside);
        offset.z *= -1.0f;
        fn_7FC154D0(&gHangarPilotState.mOutside, pilot->mId, 1.0f, &offset, -1);
    } else {
        fn_7FC154D0(&gHangarPilotState.mOutside, pilot->mId, 1.0f, &offset, -1);
        fn_7FC1683C(&gHangarPilotState.mOutside);
    }
    CameraSetView(lbl_80095DC8, &gHangarPilotState.mOutside, 1.0f, false, kPosBetween, kTurnBothFromHere);
}

void HangarPilotUpdate(ObjHangarPilot* pilot) {
    HangarPilotFade(pilot);
    if (pilot->mFirstPerson) {
        HangarPilotLook(pilot);
        ControlsSetAxis(kAxisStickX, 0.0f);
        ControlsSetAxis(kAxisStickY, 0.0f);
    }
    HangarPilotSwitchView(pilot);
    HangarPilotZoom(pilot);
    pilot->mPlace = pilot->mWalked;
    gHangarPilotState.mPosed = false;
    gHangarPilotState.x181_ = false;
    pilot->x134_ = false;
    HangarPilotInput(pilot);
    HangarPilotStep(pilot);
    pilot->mPlace.mPos.y = gHangarPilotState.mStart.mPos.y;
    HangarPilotPose(pilot);
    HangarPilotFindChest(pilot);
    if (HangarPilotIsVader(pilot)) VaderCapeUpdate(pilot);
    RaysMoveObject(pilot, pilot->mRays);
    pilot->mWalked = pilot->mPlace;
    if (HangarPilotIsVader(pilot)) {
        gHangarPilotState.mBreathWait -= gObjectDelta;
        if (gHangarPilotState.mBreathWait <= 0.0f) {
            gHangarPilotState.mBreath = fn_7FD512F8(0x89, &pilot->mPlace, 1);
            gHangarPilotState.mBreathWait = 4.0f + 0.0019607844f * s32(Random() & 0xFF);
        }
    }
}

void HangarPilotPose(ObjHangarPilot* pilot) {
    if (!gHangarPilotState.mPosed) {
        ModelPoseFor(pilot, pilot->mModel);
        gHangarPilotState.mPosed = true;
    }
}

void HangarPilotMove(ObjHangarPilot* pilot) { WObjectMove(pilot); }

void fn_7FD636EC(WObject*) { gHangarPilotState.mLocked = true; }

void HangarPilotInput(ObjHangarPilot*) {
    if (!gHangarPilotState.mLocked) {
        WalkInputUpdate(&gHangarPilotState.mInput);
    } else {
        MemSet(&gHangarPilotState.mInput, 0, sizeof(gHangarPilotState.mInput));
    }
}

static inline bool GaitChanged() {
    if (gHangarPilotState.mGaitChanged || gHangarPilotState.mInput.mGait[0] != gHangarPilotState.mInput.mLastGait[0] ||
        gHangarPilotState.mInput.mGait[1] != gHangarPilotState.mInput.mLastGait[1]) {
        return true;
    }
    return false;
}

// Which footsteps sound there.
static inline void HangarFloor(u8* floor) {
    switch (gGame.mMission) {
    case kLevelHangar19: *floor = 0; break;
    case kLevelHangar20: *floor = 1; break;
    case kLevelHangar18: *floor = 2; break;
    case kLevelHangar21: *floor = 3; break;
    }
}

static inline void Stop() {
    gHangarPilotState.mGaitChanged = true;
    gHangarPilotState.mWalks = false;
    gHangarPilotState.mMoves = 0;
    HangarPilotSetGait(0);
    AnimTrack* const track = gHangarPilotState.mTrack;
    track->mSpeed = 1.0f;
}

static inline f32 Sign(f32 x) { return x < 0.0f ? -1.0f : 1.0f; }
static inline f32 Least(f32 a, f32 b) { return a > b ? b : a; }
static inline f32 Square(f32 x) { return x * x; }

// Faster the farther the stick is pushed.
static inline void TurnToWay(ObjHangarPilot* pilot) {
    HangarPilotState::Turning* const turning = &gHangarPilotState.mTurn;
    if (PlacementAngleTo(&pilot->mPlace, &turning->mAngle, &gHangarPilotState.mInput.mWay, kPlaneZX) &&
        (gHangarPilotState.mInput.mGait[0] != 0 || !(gHangarPilotState.mInput.mRate[0] < 0.5f))) {
        const f32 rate = 2.0f + 10.0f * Square(1.1f * gHangarPilotState.mInput.mPush);
        const f32 size = FAbs(turning->mAngle);
        if (size > 1.0f) {
            const f32 dt = gObjectDelta;
            const f32 step = size * dt;
            const f32 by = Least(rate * step, turning->mSpeed * dt);
            const f32 sign = Sign(turning->mAngle);
            PlacementRotateAround(&pilot->mPlace, &pilot->mPlace.mAxis.y, sign * by);
        }
    }
}

bool HangarPilotWalk(ObjHangarPilot* pilot) {
    WalkInputWay(&gHangarPilotState.mInput, &pilot->mWalkFrom, &pilot->mUp);
    WalkInputGait(&gHangarPilotState.mInput, &pilot->mPlace, 0, gHangarPilotState.mWalkKind);
    if (gHangarPilotState.mInput.mGait[0] == 0) {
        Stop();
        return true;
    }
    if (GaitChanged()) {
        HangarPilotSetGait(gHangarPilotState.mInput.mGait[0]);
        gHangarPilotState.mGaitChanged = false;
    }
    gHangarPilotState.mTrack->mSpeed = gHangarPilotState.mInput.mRate[0];
    gHangarPilotState.mPosed = false;
    AnimHandlerUpdate(gHangarPilotState.mAnims, gObjectDelta);
    HangarPilotPose(pilot);
    TurnToWay(pilot);
    Vec3 move = gHangarPilotState.mAnims->mMove;
    VecScale(&pilot->mPlace.x30_, &gHangarPilotState.mInput.mWay, move.z);
    pilot->mPlace.x3c_ = FAbs(move.z);
    HangarPilotGo(pilot);
    for (u32 i = 0; i < HangarPilotState::kFeet; i++) {
        Placement foot;
        ModelBonePlace(&foot, pilot->mModel, &pilot->mPlace, kPilotFootBones[pilot->mKind][i]);
        foot.mPos.y -= kPilotFootHeights[pilot->mKind];
        const bool before = gHangarPilotState.mFootDown[i];
        gHangarPilotState.mFootDown[i] = foot.mPos.y <= 0.02f;
        if (!before && gHangarPilotState.mFootDown[i] && gHangarPilotState.mFootWait[i] <= 0.0f) {
            u8 floor = 0;
            HangarFloor(&floor);
            fn_7FD512F8(kPilotFootsteps[floor][0], &foot, 0);
            gHangarPilotState.mFootWait[i] = 0.033f;
        }
        if (gHangarPilotState.mFootWait[i] >= 0.0f) gHangarPilotState.mFootWait[i] -= gObjectDelta;
    }
    return false;
}

static inline bool HangarPilotStand(ObjHangarPilot* pilot) {
    WalkInputWay(&gHangarPilotState.mInput, &pilot->mWalkFrom, &pilot->mUp);
    WalkInputGait(&gHangarPilotState.mInput, &pilot->mPlace, 0, gHangarPilotState.mWalkKind);
    if (gHangarPilotState.mInput.mGait[0] != 0) {
        gHangarPilotState.mGaitChanged = true;
        gHangarPilotState.mWalks = true;
        gHangarPilotState.mMoves = 1;
        return true;
    }
    gHangarPilotState.mPosed = false;
    AnimHandlerUpdate(gHangarPilotState.mAnims, gObjectDelta);
    HangarPilotPose(pilot);
    SetVec(&pilot->mPlace.x30_, 0.0f, 0.0f, 0.0f);
    pilot->mPlace.x3c_ = 0.0f;
    HangarPilotPushAway(pilot);
    return false;
}

void HangarPilotStep(ObjHangarPilot* pilot) {
    bool again;
    do {
        if (gHangarPilotState.mWalks) {
            again = HangarPilotWalk(pilot);
        } else {
            again = HangarPilotStand(pilot);
        }
    } while (again);
    PlacementSquareClean(&pilot->mPlace);
}

static inline void Above(Vec3* out, const Placement* place) { VecAddScaled(out, &place->mPos, &place->mAxis.y, 0.8f); }

void HangarPilotPushAway(ObjHangarPilot* pilot) {
    const u32 kinds[] = {4, 5};
    RayHit hit;
    Vec3 from;
    f32 radius = 0.3f;
    f32 length = 0.01f;
    Above(&from, &pilot->mPlace);
    Vec3 way = pilot->mPlace.mAxis.z;
    pilot->mPaused++;
    for (s32 i = 0; i < 8; i++) {
        if (fn_7FCACFA4(&from, &way, kRayAll, &hit, kinds, 2, nullptr, 0, length, radius)) {
            Vec3 away;
            SetVec(&away, hit.mNormal.x, 0.0f, hit.mNormal.z);
            fn_7FC90D50(&away);
            VecAddScaled(&pilot->mPlace.mPos, &pilot->mPlace.mPos, &away, hit.mDistance);
        }
        fn_7FC90F94(&way, &way, &pilot->mPlace.mAxis.y, 45.0f);
    }
    pilot->mPaused--;
}

void HangarPilotGo(ObjHangarPilot* pilot) {
    const u32 kinds[] = {4, 5};
    u32 self[1];
    f32 radius = 0.3f;
    f32 length;
    self[0] = pilot->mId;
    RayHit hit;
    Vec3 from;
    VecAddScaled(&from, &pilot->mPlace.mPos, &pilot->mPlace.mAxis.y, 0.8f);
    if (fn_7FCACFA4(&from, &pilot->mPlace.mAxis.z, kRayAll, &hit, kinds, 2, self, 1, pilot->mPlace.x3c_, radius) &&
        hit.mDistance <= pilot->mPlace.x3c_ * gObjectDelta) {
        if (fn_7FCAD244(&hit)) {
            Vec3 away;
            SetVec(&away, hit.mNormal.x, 0.0f, hit.mNormal.z);
            fn_7FC90D50(&away);
            VecAddScaled(&pilot->mPlace.mPos, &pilot->mPlace.mPos, &away, 0.01f + hit.mDistance);
        } else {
            length = hit.mDistance - 0.01f;
            if (length > 0.0f) VecAddScaled(&pilot->mPlace.mPos, &pilot->mPlace.mPos, &pilot->mPlace.mAxis.z, length);
        }
        length = 1.0f + VecDot(&hit.mNormal, &pilot->mPlace.mAxis.z);
        if (length > 0.01f) {
            Vec3 along;
            VecAddScaled(&from, &pilot->mPlace.mPos, &pilot->mPlace.mAxis.y, 0.8f);
            fn_7FC8F7C4(&along, &pilot->mPlace.mAxis.z, &hit.mNormal);
            along.y = 0.0f;
            fn_7FC90D50(&along);
            length = pilot->mPlace.x3c_ * length;
            if (fn_7FCACFA4(&from, &along, kRayAll, &hit, kinds, 2, self, 1, length, radius) &&
                hit.mDistance <= length * gObjectDelta) {
                if (!fn_7FCAD244(&hit)) {
                    length = hit.mDistance - 0.01f;
                    if (length > 0.0f) VecAddScaled(&pilot->mPlace.mPos, &pilot->mPlace.mPos, &along, length);
                }
            } else {
                length = (length - 0.01f) * gObjectDelta;
                if (length > 0.0f) VecAddScaled(&pilot->mPlace.mPos, &pilot->mPlace.mPos, &along, length);
            }
        }
        VecZero(&pilot->mPlace.x30_);
        pilot->mPlace.x3c_ = 0.0f;
    } else {
        pilot->mTable->Move(pilot);
    }
}

void HangarPilotFindChest(ObjHangarPilot* pilot) {
    VecAddScaled(&pilot->mChest, &pilot->mPlace.mPos, &pilot->mPlace.mAxis.y, 0.8f);
}

bool HangarPilotX44(ObjHangarPilot* pilot, bool pause) {
    pilot->mPaused += pause ? 1 : -1;
    return true;
}

bool HangarPilotIsVader(const ObjHangarPilot* pilot) {
    if (pilot->mKind == kPilotVader) return true;
    return false;
}

// Made by the compiler for gHangarPilotState, whose two views have a constructor and a destructor. Written out for clang, so
// that the tests can run them.
#ifndef __MWERKS__
void CameraViewConstruct(CameraView* view);
HangarPilotState* HangarPilotStateDtor(HangarPilotState* state, s16 how);
static inline HangarPilotState* Construct(HangarPilotState* state) {
    CameraViewConstruct(&state->mOutside);
    CameraViewConstruct(&state->mInside);
    return state;
}
void HangarPilotStaticInit() {
    fn_8004D65C(Construct(&gHangarPilotState), reinterpret_cast<void*>(HangarPilotStateDtor), &gHangarPilotEntry);
}
HangarPilotState* HangarPilotStateDtor(HangarPilotState* state, s16 how) {
    if (state) {
        state->mInside.~CameraView();
        state->mOutside.~CameraView();
        if (how > 0) MemDelete(state);
    }
    return state;
}
#endif
