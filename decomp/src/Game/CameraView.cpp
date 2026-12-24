#include "Game/MissionTables.hpp"

#include "Engine/ScreenFade.hpp"
#include "Game/CameraView.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/Game.hpp"
#include "Game/Listener.hpp"
#include "Game/ObjectRegistry.hpp"

const f32 kRadians = 0.017453292f;          // in a degree
const f32 kDegrees = 57.29578f;             // in a radian

extern f32 lbl_80092DF8;                                        // both 1: how hard the camera is pulled to its distance,
extern f32 lbl_80092DFC;                                        // and how much of the seat's own speed it takes

// Objects

static inline bool NearZero(const Vec3* v, f32 most) {
    if (FAbs(v->x) <= most && FAbs(v->y) <= most && FAbs(v->z) <= most) return true;
    return false;
}

static inline bool NearTo(const Vec3* a, const Vec3* b, f32 most) {
    if (FAbs(a->x - b->x) <= most && FAbs(a->y - b->y) <= most && FAbs(a->z - b->z) <= most) return true;
    return false;
}

static inline void CopyAxes(Placement* to, const Placement* from) {
    to->mAxis.z = from->mAxis.z;
    to->mAxis.y = from->mAxis.y;
    to->mAxis.x = from->mAxis.x;
}

static inline f32 FMost(f32 a, f32 b) { return a > b ? a : b; }

static inline f32 FLeast(f32 a, f32 b) { return a < b ? a : b; }

static inline bool IsZero(const Vec3* v) {
    if (0.0f == v->x && 0.0f == v->y && 0.0f == v->z) return true;
    return false;
}

static inline f32 Distance(const Vec3* a, const Vec3* b) {
    Vec3 way;
    VecSub(&way, a, b);
    if (NearZero(&way, 1e-6f)) return 0.0f;
    return fn_7FC90A9C(&way);
}

static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

static inline f32 Sign(f32 x) { return x < 0.0f ? -1.0f : 1.0f; }

f32 fn_7FC14B78(f32 x) { return 26.0f * (0.25f * x); }

static inline f32 Depth(const Camera* camera) { return camera->mFar - camera->mNear; }

void CameraProjection(const Camera* camera, Mtx44* projection, Mtx44* inverse) {
    const f32 tangent = fn_80053800(kRadians * (0.5f * camera->mFovY));
    const f32 far = camera->mFar;
    const f32 near = camera->mNear;
    const f32 depth = Depth(camera);
    projection->m[0][0] = 1.0f / (tangent * camera->mAspect);
    projection->m[0][1] = 0.0f;
    projection->m[0][2] = 0.0f;
    projection->m[0][3] = 0.0f;
    projection->m[1][0] = 0.0f;
    projection->m[1][1] = 1.0f / tangent;
    projection->m[1][2] = 0.0f;
    projection->m[1][3] = 0.0f;
    projection->m[2][0] = 0.0f;
    projection->m[2][1] = 0.0f;
    projection->m[2][2] = -near / depth;
    projection->m[2][3] = -(far * near) / depth;
    projection->m[3][0] = 0.0f;
    projection->m[3][1] = 0.0f;
    projection->m[3][2] = -1.0f;
    projection->m[3][3] = 0.0f;
    fn_7FC9116C(inverse, projection);
}

void fn_7FC14C6C(Camera* camera, const Placement* place, f32 aspect, f32 fovY) { CameraSetup(camera, aspect, fovY, place); }

static inline void SetupNow(Camera* camera) {
    CameraSetup(camera, CameraNow()->mAspect, CameraNow()->mFovY, &CameraNow()->mPlace);
}

void fn_7FC14C8C(Camera* camera) { SetupNow(camera); }

// The matrix from the camera to the world, the camera looking along -z.
static inline void PlaceToView(Mtx34* m, const Placement* place) {
    m->m[0][0] = -place->mAxes[0][0];
    m->m[1][0] = -place->mAxes[0][1];
    m->m[2][0] = -place->mAxes[0][2];
    m->m[0][1] = place->mAxes[1][0];
    m->m[1][1] = place->mAxes[1][1];
    m->m[2][1] = place->mAxes[1][2];
    m->m[0][2] = -place->mAxes[2][0];
    m->m[1][2] = -place->mAxes[2][1];
    m->m[2][2] = -place->mAxes[2][2];
    m->m[0][3] = place->mPos.x;
    m->m[1][3] = place->mPos.y;
    m->m[2][3] = place->mPos.z;
}

void CameraSetup(Camera* camera, f32 aspect, f32 fovY, const Placement* place) {
    camera->mAspect = aspect;
    camera->mFovY = fovY;
    camera->mFovX = 2.0f * CameraHFovAtan(camera->mAspect * fn_80053800(kRadians * (0.5f * camera->mFovY)));
    camera->mNear = fn_7FC08410();
    camera->mFar = MissionTerrainDistance();
    camera->mPlace = *place;
    PlacementSquare(&camera->mPlace);
    PlacementSquare(&camera->mPlace);
    CameraProjection(camera, &camera->xa4_, &camera->xe4_);
    PlaceToView(&camera->mView, &camera->mPlace);
    fn_7FC904DC(&camera->mWorld, &camera->mView);

    Vec3 v, w;
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    fn_7FC8F9F0(&camera->mPoints[0], &camera->mView, &v);
    const f32 up = fn_80053800(0.5f * (kRadians * camera->mFovY));
    const f32 side = fn_80053800(0.5f * camera->mFovX);
    v.x = -side;
    v.y = up;
    v.z = -1.0f;
    VecScale(&v, &v, camera->mFar);
    fn_7FC8F9F0(&camera->mPoints[1], &camera->mView, &v);
    v.x = -v.x;
    fn_7FC8F9F0(&camera->mPoints[2], &camera->mView, &v);
    v.y = -v.y;
    fn_7FC8F9F0(&camera->mPoints[3], &camera->mView, &v);
    v.x = -v.x;
    fn_7FC8F9F0(&camera->mPoints[4], &camera->mView, &v);

    VecSub(&v, &camera->mPoints[2], &camera->mPoints[1]);
    VecSub(&w, &camera->mPoints[4], &camera->mPoints[1]);
    fn_7FC8F8B4(&camera->mPlanes[0], &v, &w);
    camera->mPlaneDists[0] = VecDot(&camera->mPlanes[0], &camera->mPoints[1]);
    for (int i = 1; i <= 4; i++) {
        VecSub(&v, &camera->mPoints[i % 4 + 1], &camera->mPoints[0]);
        VecSub(&w, &camera->mPoints[i], &camera->mPoints[0]);
        fn_7FC8F8B4(&camera->mPlanes[i], &v, &w);
        camera->mPlaneDists[i] = VecDot(&camera->mPlanes[i], &camera->mPoints[0]);
    }
}

CameraView::CameraView() {}

CameraView::~CameraView() {}

void fn_7FC150B0(CameraView* view) {
    view->mTargetKind = 0;
    view->mFlags = 0;
    view->mFovY = 40.0f;
    view->mAspect = 4.0f / 3.0f;
    PlacementReset(&view->mPlace);
    view->mPlace.mPos.y = 30.0f;
    view->mPlace.mPos.z = 60.0f;
    PlacementRotateAround(&view->mPlace, &view->mPlace.mAxis.y, 180.0f);
    PlacementRotateAround(&view->mPlace, &view->mPlace.mAxis.x, 10.0f);
    view->x278_.x = 0.0f;
    view->x278_.y = 1.0f;
    view->x278_.z = 0.0f;
    view->x338_ = 10.0f;
    view->mSeatPos.x = 0.0f;
    view->mSeatPos.y = 0.0f;
    view->mSeatPos.z = 0.0f;
    view->x32c_ = view->mSeatPos;
    view->mSeatBone = -1;
    view->mTargetBone = -1;
    VecZero(&view->x320_);
    VecZero(&view->x284_);
    PlacementMatrix(&view->mPlace, &view->mView);
    fn_7FC9025C(&view->mWorld, &view->mView);
    SetupNow(&view->mCamera);
    view->x360_ = 0.075f;
    view->x364_ = 0.0f;
    view->x374_ = 0.0f;
    view->mSpeed = 0.0f;
    view->mFullSpeed = 0.0f;
    view->mMode = CameraView::kNoMode;
    view->x358_ = 1.0f;
    view->mRayRadius = 2.0f;
    view->x2b8_ = 0.0f;
    view->x33c_ = 0.0f;
    view->mTurnRate = 720.0f;
    view->x370_ = 0.0f;
    view->x35c_ = false;
}

static inline bool OnCraft(const CameraView* view) {
    const Craft* craft = gCraftManager.GetCraft();
    if (craft) {
        if (view->x35c_) return true;
        if (view == GetCraftCamera()->GetView() && view->mSeat == craft->GetId() && view->mFlags & CameraView::kFollow) return true;
    }
    return false;
}

bool fn_7FC1523C(CameraView* view) { return OnCraft(view); }

void fn_7FC1529C(CameraView* view, const ViewOffset* offset) {
    if (offset->mKind & 1) {
        VecScale(&view->mSeatOffset, &offset->mPos, 1.0f);
        view->mSeatOffsetNow = view->mSeatOffset;
    }
    if (offset->mKind & 2) {
        VecScale(&view->mTargetOffset, &offset->mTarget, 1.0f);
        view->mTargetOffsetNow = view->mTargetOffset;
    }
    if (offset->mKind & 4) {
        view->mSpeed = offset->x1c_;
        view->mFullSpeed = offset->x1c_;
    }
    if (offset->mKind & 8) view->x360_ = offset->x2c_;
    if (offset->mKind & 0x10) view->x320_ = offset->x20_;
    if (offset->mKind & 0x20) view->x338_ = offset->x30_;
    if (offset->mKind & 0x40) view->mSeatBone = offset->mBone;
    if (offset->mKind & 0x80) view->mTargetBone = offset->mTargetBone;
}

// Draws with the view in use.
void fn_7FC153C0() {
    Camera* camera = &CameraNow()->mCamera;
    SetupNow(camera);
    SetLens(camera->mFovY, camera->mAspect, camera->mNear, camera->mFar);
}

void fn_7FC15438(CameraView* view, Camera* out) { *out = view->mCamera; }

void fn_7FC15468(CameraView* view, u32 object, const Vec3* offset, s32 bone) {
    view->mTargetKind = 1;
    view->mTarget = object;
    if (offset) {
        VecScale(&view->mTargetOffset, offset, 1.0f);
    } else {
        view->mTargetOffset.x = 0.0f;
        view->mTargetOffset.y = 0.0f;
        view->mTargetOffset.z = 0.0f;
    }
    view->mTargetBone = bone;
    view->mTargetOffsetNow = view->mTargetOffset;
}

void fn_7FC154D0(CameraView* view, u32 object, f32 x338, const Vec3* offset, s32 bone) {
    view->x338_ = x338;
    if (offset) {
        VecScale(&view->mSeatOffset, offset, 1.0f);
    } else {
        view->mSeatOffset.x = 0.0f;
        view->mSeatOffset.y = 0.0f;
        view->mSeatOffset.z = 0.0f;
    }
    view->mSeatOffsetNow = view->mSeatOffset;
    view->mSeat = object;
    view->mSeatBone = bone;
    view->mFlags |= CameraView::kFollow;
}

bool fn_7FC15540(CameraView* view, Vec3* out) {
    Mtx34 m;
    Vec3 pos;
    Vec3 other;
    const Placement* place = ObjectPlace(view->mTarget);
    if (place) {
        if (view->mFlags & 0x10) {
            // Freely looking around: the offset goes to the other one while the button is held
            other = view->x320_;
            other.z = view->mTargetOffsetNow.z;
            VecSub(&view->mTargetOffset, &other, &view->mTargetOffsetNow);
            VecAddScaled(&view->mTargetOffset, &view->mTargetOffsetNow, &view->mTargetOffset, view->x364_);
        } else {
            view->mTargetOffset = view->mTargetOffsetNow;
        }
        PlacementMatrix(place, &m);
        if (view->mTargetBone != kNoBone) ModelBoneUnscaled(&m, ObjectById(view->mTarget)->mModel, &m, view->mTargetBone);
        fn_7FC8F9F0(&pos, &m, &view->mTargetOffset);
        *out = pos;
    } else {
        return false;
    }
    return true;
}

// Where the seat is now. The place it follows can turn the offset (0x8000: the view stays behind it), and things in the
// way shorten it.
bool fn_7FC1568C(CameraView* view, Vec3* out, bool ignoreWalls, f32 dt) {
    Mtx34 m;
    Vec3 other;
    const Placement* place = ObjectPlace(view->mSeat);
    if (place) {
        if (view->mFlags & 0x10) {
            other = view->x320_;
            other.z = view->mSeatOffsetNow.z;
            VecSub(&view->mSeatOffset, &other, &view->mSeatOffsetNow);
            VecAddScaled(&view->mSeatOffset, &view->mSeatOffsetNow, &view->mSeatOffset, view->x364_);
        } else {
            view->mSeatOffset = view->mSeatOffsetNow;
        }
        if (view->mFlags & 0x8000 && VecDot(&place->mAxis.z, &view->mPlace.mAxis.z) < 0.3f) {
            const f32 part = FMost(0.3f, FAbs(VecDot(&place->mAxis.z, &view->mPlace.mAxis.z)));
            f32 angle = 180.0f * part;
            Vec3 up = {0.0f, 1.0f, 0.0f};
            if (VecDot(&place->mAxis.x, &view->mPlace.mAxis.z) < 0.0f) angle *= -1.0f;
            fn_7FC90F94(&view->mSeatOffset, &view->mSeatOffset, &up, angle);
            Vec3 flat = view->mSeatOffset;
            flat.y = 0.0f;
            VecAddScaled(&view->mSeatOffset, &view->mSeatOffset, &flat, 1.5f * part);
        }
        if (!ignoreWalls && view->mFlags & CameraView::kFlag1000 && !NearZero(&view->mPlace.x30_, 1e-6f)) {
            Vec3 way = view->mPlace.x30_;
            fn_7FC90D50(&way);
            const f32 length = fn_7FC90A9C(&view->mSeatOffset);
            const f32 square = VecLengthSq(&way);
            if (fn_7FC8F99C(square, 1.0f, 0.0001f) && !fn_7FC8F9C0(square)) {
                RayHit hit;
                Vec3 end;
                u32 kinds[3] = {0x2B, 4, 5};
                if (fn_7FCACFA4(&view->mPlace.mPos, &way, 0xE, &hit, kinds, 3, &view->mSeat, 1, length, view->mRayRadius)) {
                    if (hit.mPart < 0.0f) hit.mPart = 0.0f;
                    if (hit.mPart > 1.0f) hit.mPart = 1.0f;
                    VecAddScaled(&end, &view->mPlace.mPos, &way, length * hit.mPart);
                    view->x358_ = FLeast(view->x358_, hit.mPart);
                } else {
                    if (view->x358_ < 1.0f) {
                        view->x358_ += dt;
                        if (view->x358_ > 1.0f) view->x358_ = 1.0f;
                    }
                    VecAddScaled(&end, &view->mPlace.mPos, &way, length);
                }
                VecScale(&view->mSeatOffset, &view->mSeatOffset, view->x358_);
            }
        }
        PlacementMatrix(place, &m);
        if (view->mFlags & 0x8000) {
            Vec3 center = ObjectById(view->mSeat)->GetSphere()->mCenter;
            if (0.0f == view->x33c_) {
                view->mClearPos = center;
                Vec3 away;
                VecSub(&away, &center, &view->mPlace.mPos);
                away.y = 0.0f;
                if (!NearZero(&away, 1e-6f)) {
                    fn_7FC90D50(&away);
                    VecAddScaled(&view->mClearPos, &center, &away, 1.0f);
                }
            } else {
                // Out of sight: goes to where it was last seen, and up to four steps on
                Vec3 real = center;
                center = view->mClearPos;
                VecZero(&view->mSeatOffset);
                Vec3 pos = view->mPlace.mPos;
                if (!NearTo(&pos, &center, 1e-6f)) {
                    view->mPlace.mPos = center;
                    Vec3 step;
                    VecSub(&step, &center, &pos);
                    step.y = 0.0f;
                    if (!NearZero(&step, 1e-6f)) {
                        fn_7FC90D50(&step);
                        for (u32 i = 0; i < 4; i++) {
                            if (fn_7FC18BA4(view, view->mSeat)) {
                                center = view->mPlace.mPos;
                                break;
                            }
                            VecAddScaled(&view->mPlace.mPos, &view->mPlace.mPos, &step, 1.0f);
                        }
                    }
                }
                view->mPlace.mPos = pos;
            }
            fn_7FC8FD64(&m, &center, 3);
        }
        if (view->mSeatBone != kNoBone) ModelBoneUnscaled(&m, ObjectById(view->mSeat)->mModel, &m, view->mSeatBone);
        fn_7FC8F9F0(out, &m, &view->mSeatOffset);
    } else {
        view->mSeat = kNoObject;
        return false;
    }
    return true;
}

void fn_7FC15F1C(CameraView* view, f32 dt) {
    Vec3 dir;
    VecSub(&dir, &view->mTargetPos, &view->mPlace.mPos);
    const f32 length = fn_7FC90A9C(&dir);
    if (length <= 1e-6f) return;
    const f32 scale = 1.0f / length;
    dir.x *= scale;
    dir.y *= scale;
    dir.z *= scale;
    const f32 up = VecDot(&dir, &view->mPlace.mAxis.y);
    if (FAbs(up) < 0.999999f) {
        view->mPlace.mAxis.z = dir;
    } else {
        fn_7FC8F8B4(&view->mPlace.mAxis.x, &dir, &view->mPlace.mAxis.z);
        PlacementRotateAround(&view->mPlace, &view->mPlace.mAxis.x, kDegrees * fn_7FC8DCF4(up));
        view->mPlace.mAxis.z = dir;
    }
    PlacementSquareClean(&view->mPlace);
}

static inline void CountHidden(CameraView* view, f32 dt) {
    if (view->mFlags & 0x2000 && view->mSeat != kNoObject) {
        if (!fn_7FC18BA4(view, view->mSeat)) {
            view->x33c_ += dt;
        } else {
            view->x33c_ = 0.0f;
        }
    }
}

void fn_7FC17CF0(CameraView* view, const Placement* to, bool slowly, f32 dt);
bool fn_7FC18504(CameraView* view, Vec3* out, f32 dt);
void fn_7FC18434(CameraView* view, f32 dt);
void fn_7FC187E8(CameraView* view, f32 dt);

// Turns to the object the view looks at.
void fn_7FC16070(CameraView* view, f32 dt) {
    CountHidden(view, dt);
    if (!fn_7FC15540(view, &view->mTargetPos)) {
        view->mTargetKind &= ~1;
        return;
    }
    const Placement* place = ObjectPlace(view->mTarget);
    if (view->mFlags & CameraView::kKeepUp) {
        Mtx34 mine;
        Vec4 mineTurn;
        Mtx34 its;
        Vec4 itsTurn, turn;
        PlacementMatrix(&view->mPlace, &mine);
        fn_7FC8F184(&mineTurn, &mine);
        PlacementMatrix(place, &its);
        if (view->mTargetBone != kNoBone) {
            const WObject* target = ObjectById(view->mTarget);
            ModelBoneUnscaled(&its, target->mModel, &its, view->mTargetBone);
            PlacementSetAxes(&view->mPlace, &its);
        } else {
            fn_7FC8F184(&itsTurn, &its);
            fn_7FC8F0C4(&turn, &mineTurn, &itsTurn, 0.8f);
            fn_7FC8F304(&mine, &turn);
            PlacementSetAxes(&view->mPlace, &mine);
        }
    } else if (view->mFlags & CameraView::kFlag20) {
        Placement to = *place;
        to.mPos = view->mTargetPos;
        fn_7FC17CF0(view, &to, view->mFlags & CameraView::kFlag800, dt);
    } else {
        fn_7FC15F1C(view, dt);
    }
}

// Brings mUp above the camera, bit by bit.
void fn_7FC16250(CameraView* view, f32 dt) {
    const f32 ahead = VecDot(&view->mPlace.mAxis.z, &view->mUp);
    const bool upsideDown = VecDot(&view->mPlace.mAxis.y, &view->mUp) < 0.0f ? true : false;
    FAbs(VecDot(&view->mPlace.mAxis.x, &view->mUp));
    Vec4 now, none, turn;
    Vec3 side;
    f32 angle, flat, part;
    if (!view->mUpOver) {
        if (FAbs(ahead) > 1e-6f) {
            fn_7FC8FC40(&side, &view->mPlace.mAxis.z, &view->mUp);
            flat = side.x * side.x + side.y * side.y + side.z * side.z;
            if (flat < 0.02f) return;
            fn_7FC8F8B4(&side, &view->mPlace.mAxis.z, &side);
            angle = kDegrees * fn_7FC8DCF4(VecDot(&view->mPlace.mAxis.x, &side));
            if (upsideDown && FAbs(angle) < 10.0f) angle = 10.0f * Sign(angle);
            if (FAbs(angle) >= 0.1f) {
                if (FAbs(angle) > 30.0f) angle = 30.0f * Sign(angle);
                fn_7FC8EAD4(&none, &view->mPlace.mAxis.z, 0.0f);
                fn_7FC8EAD4(&turn, &view->mPlace.mAxis.z, angle);
                const f32 speed = FClamp(fn_7FC8E954(FAbs(angle)), 1.0f, 30.0f);
                part = dt * (speed * (flat * (0.1f * view->mUpSpeed)));
                fn_7FC8F0C4(&now, &none, &turn, part);
                fn_7FC8E9E0(&view->mPlace.mAxis.x, &view->mPlace.mAxis.x, &now);
                fn_7FC8E9E0(&view->mPlace.mAxis.y, &view->mPlace.mAxis.y, &now);
            } else {
                if (!upsideDown) {
                    fn_7FC8FC40(&view->mPlace.mAxis.x, &view->mUp, &view->mPlace.mAxis.z);
                } else {
                    fn_7FC8FC40(&view->mPlace.mAxis.x, &view->mPlace.mAxis.z, &view->mUp);
                }
                fn_7FC90D50(&view->mPlace.mAxis.x);
                fn_7FC8FC40(&view->mPlace.mAxis.y, &view->mPlace.mAxis.z, &view->mPlace.mAxis.x);
            }
        }
    } else {
        if (FAbs(ahead) > 1e-6f) {
            fn_7FC8FC40(&side, &view->mPlace.mAxis.z, &view->mUp);
            flat = side.x * side.x + side.y * side.y + side.z * side.z;
            if (flat < 0.02f) return;
            fn_7FC8F8B4(&side, &view->mPlace.mAxis.z, &side);
            angle = kDegrees * fn_7FC8DCF4(VecDot(&view->mPlace.mAxis.x, &side));
            if (FAbs(angle) >= 0.1f) {
                if (!view->x2f5_) {
                    view->x2f5_ = true;
                    view->mUpsideDown = upsideDown;
                } else {
                    if (view->mUpsideDown != upsideDown && FAbs(angle) > 10.0f && 0.0f == view->mUpBlend) {
                        view->mUpBlend = 1.0f;
                        view->mUpTurnBefore = view->mUpTurn;
                    }
                    view->mUpsideDown = upsideDown;
                }
                if (upsideDown) angle = -angle;
                if (FAbs(angle) > 30.0f) angle = 30.0f * Sign(angle);
                const f32 speed = FClamp(fn_7FC8E954(FAbs(angle)), 1.0f, 30.0f);
                part = dt * (speed * (flat * (0.1f * view->mUpSpeed)));
                fn_7FC8EAD4(&none, &view->mPlace.mAxis.z, 0.0f);
                fn_7FC8EAD4(&view->mUpTurn, &view->mPlace.mAxis.z, angle);
                if (view->mUpBlend > 0.0f) {
                    if ((view->mUpBlend -= dt) <= 0.0f) view->mUpBlend = 0.0f;
                    fn_7FC8F0C4(&none, &none, &view->mUpTurnBefore, view->mUpBlend * part);
                }
                fn_7FC8F0C4(&now, &none, &view->mUpTurn, part);
                fn_7FC8E9E0(&view->mPlace.mAxis.x, &view->mPlace.mAxis.x, &now);
                fn_7FC8E9E0(&view->mPlace.mAxis.y, &view->mPlace.mAxis.y, &now);
            } else {
                if (!upsideDown) {
                    fn_7FC8FC40(&view->mPlace.mAxis.x, &view->mUp, &view->mPlace.mAxis.z);
                } else {
                    fn_7FC8FC40(&view->mPlace.mAxis.x, &view->mPlace.mAxis.z, &view->mUp);
                }
                fn_7FC90D50(&view->mPlace.mAxis.x);
                fn_7FC8FC40(&view->mPlace.mAxis.y, &view->mPlace.mAxis.z, &view->mPlace.mAxis.x);
                view->x2f5_ = false;
            }
        } else {
            view->x2f5_ = false;
        }
    }
}

// The target has been hidden for too long: jumps to a seat that sees it, turning around it in eighths.
void fn_7FC1683C(CameraView* view) {
    const Placement* place = ObjectPlace(view->mSeat);
    if (!place) return;
    view->mClearPos = place->mPos;
    view->x33c_ = 0.0f;
    Mtx34 m;
    PlacementMatrix(place, &m);
    fn_7FC8FD64(&m, &ObjectById(view->mSeat)->GetSphere()->mCenter, 3);
    Vec3 offset = view->mSeatOffsetNow;
    view->mPlace = *place;
    for (u32 i = 0; i < 8; i++) {
        fn_7FC8F9F0(&view->mSeatPos, &m, &offset);
        if (fn_7FC18A10(view, &view->mSeatPos, view->mSeat)) break;
        fn_7FC90F94(&offset, &offset, &lbl_7FDCA040, 45.0f);
    }
    view->mPlace.mPos = view->mSeatPos;
    view->mTargetPos = place->mPos;
    fn_7FC15F1C(view, 0.0f);
    PlacementSquare(&view->mPlace);
    ListenerCut();
}

// Moves to the seat, or is carried by it. With x3ac_ the craft learns how far it is from its camera.
void fn_7FC169C0(CameraView* view, f32 dt) {
    if (view->mFlags & 0x2000 && view->mSeat != kNoObject) {
        if (!fn_7FC18BA4(view, view->mSeat)) {
            view->x33c_ += dt;
        } else {
            view->x33c_ = 0.0f;
        }
        if (view->mFlags & 0x8000 && view->x33c_ > 4.0f) fn_7FC1683C(view);
    }
    Vec3 away;
    VecZero(&away);
    if (!fn_7FC1568C(view, &view->mSeatPos, false, dt)) {
        view->mFlags &= ~CameraView::kFollow;
        return;
    }
    const Placement* place = ObjectPlace(view->mSeat);
    if (OnCraft(view)) {
        Mtx34 m;
        PlacementMatrix(place, &m);
        fn_7FC8FBEC(&away, &m, &view->mSeatOffset);
    }
    Vec3 seatSpeed;
    VecSub(&seatSpeed, &view->mSeatPos, &view->x32c_);
    VecScale(&seatSpeed, &seatSpeed, 1.0f / dt);
    if (view->mFlags & CameraView::kFlag100) {
        Vec3 pos = view->mSeatPos;
        if (OnCraft(view)) {
            VecAdd(&away, &away, &gCraftManager.GetCraft()->mMove);
            VecAdd(&away, &away, &gCraftManager.GetCraft()->x3a0_);
            gCraftManager.GetCraft()->x3ac_ = away;
        }
        view->mPlace.mPos = pos;
    } else if (view->mFlags & CameraView::kFlag40) {
        Vec3 speed;
        VecZero(&speed);
        if (fn_7FC18504(view, &speed, dt)) {
            speed = seatSpeed;
            if (Distance(&view->mPlace.mPos, &place->mPos) > 0.001f) {
                Vec3 to;
                VecSub(&to, &place->mPos, &view->mPlace.mPos);
                fn_7FC90D50(&to);
                VecScale(&to, &to, VecDot(&to, &place->x30_));
                speed = to;
            }
        }
        if (view->mFlags & CameraView::kFlag10000) {
            if (view->x34c_ > 0.0f) {
                f32 part = view->x34c_ / 0.5f;
                if (part < 0.0f) part = 0.0f;
                if (part > 1.0f) part = 1.0f;
                speed.x = Lerp(speed.x, seatSpeed.x, part);
                speed.y = Lerp(speed.y, seatSpeed.y, part);
                speed.z = Lerp(speed.z, seatSpeed.z, part);
            }
            view->x34c_ -= dt;
            if (view->x34c_ < 0.0f) {
                view->x34c_ = 0.0f;
                view->mFlags &= ~CameraView::kFlag10000;
            }
        }
        if (OnCraft(view)) {
            Vec3 moved;
            VecScale(&moved, &speed, dt);
            gCraftManager.GetCraft()->x3ac_ = moved;
        }
        if (view->mFlags & 0x8000) {
            Vec3 to = view->mPlace.mPos;
            to.y = place->mPos.y;
            VecSub(&to, &place->mPos, &to);
            fn_7FC90D50(&to);
            const f32 closer = VecDot(&place->x30_, &to);
            if (closer < 0.0f) {
                VecScale(&to, &to, closer);
                VecAdd(&speed, &speed, &to);
            }
        }
        VecAddScaled(&view->mPlace.mPos, &view->mPlace.mPos, &speed, dt);
        view->mPlace.x30_ = speed;
        view->mPlace.x3c_ = fn_7FC90A9C(&view->mPlace.x30_);
    } else {
        // Keeps a distance to the seat, like on a spring
        Vec3 way;
        VecSub(&way, &view->mPlace.mPos, &view->mSeatPos);
        VecScale(&way, &way, 1.0f);
        const f32 distance = fn_7FC90A9C(&way);
        if (distance > 0.001f && !NearZero(&way, 0.001f)) {
            f32 wanted = view->x338_;
            f32 factor = 1.0f;
            Vec3 moved, step;
            if (view->mFlags & 0x8000) {
                WObject* object = ObjectById(view->mSeat);
                Vec3 center = object->GetSphere()->mCenter;
                if (view->x33c_ > 0.0f && Distance(&view->mPlace.mPos, &center) > 2.0f * object->GetSphere()->mRadius) {
                    wanted = 0.1f;
                    factor = 2.0f;
                }
            }
            VecSub(&moved, &view->x32c_, &view->mSeatPos);
            VecScale(&step, &moved, dt);
            const f32 speed =
                factor * (lbl_80092DF8 * (wanted - distance)) + lbl_80092DFC * (VecDot(&way, &step) / distance);
            fn_7FC90D50(&way);
            VecScale(&way, &way, speed);
            bool apart = false;
            if (view->mFlags & 0x8000) {
                // Not through the object it follows
                WObject* object = ObjectById(view->mSeat);
                Vec3 center = object->GetSphere()->mCenter;
                Vec3 out = view->mPlace.mPos;
                out.y = center.y;
                VecSub(&out, &out, &center);
                const f32 far = fn_7FC90D50(&out);
                Vec3 mine = way;
                if (far <= 2.0f * object->GetSphere()->mRadius) {
                    Vec3 its = place->x30_;
                    Vec3 rest;
                    VecSub(&rest, &mine, &its);
                    if (VecDot(&out, &rest) < 0.0f) {
                        Vec3 along = out;
                        VecScale(&along, &along, VecDot(&out, &mine));
                        Vec3 side = mine;
                        VecSub(&side, &side, &along);
                        VecScale(&along, &along, 0.0f);
                        VecScale(&side, &side, 1.0f);
                        VecSub(&mine, &side, &along);
                        const f32 push = VecDot(&out, &its);
                        if (push > 0.0f) VecAddScaled(&mine, &mine, &out, push);
                    }
                }
                if (VecDot(&out, &mine) > 0.0f) apart = true;
                way = mine;
            }
            view->mPlace.x30_ = way;
            view->mPlace.x3c_ = fn_7FC90A9C(&way);
            if (view->mFlags & CameraView::kFlag1000 && view->mFlags & 0x8000 && apart) {
                Vec3 pos = view->mPlace.mPos;
                Vec3 along = view->mPlace.x30_;
                RayHit hit;
                Vec3 dir;
                VecScale(&dir, &along, dt);
                VecAdd(&pos, &pos, &dir);
                if (!NearZero(&dir, 1e-6f)) {
                    const f32 length = fn_7FC90D50(&dir);
                    u32 kinds[3] = {0x2B, 4, 5};
                    if (fn_7FCACFA4(&view->mPlace.mPos, &dir, 0xE, &hit, kinds, 3, &view->mSeat, 1, length,
                                    view->mRayRadius)) {
                        if (hit.mPart < 0.0f) hit.mPart = 0.0f;
                        if (hit.mPart > 1.0f) hit.mPart = 1.0f;
                        VecAddScaled(&pos, &view->mPlace.mPos, &dir, length * hit.mPart);
                        if (view->mPlace.mPos.y < 3.0f + place->mPos.y) pos.y += 2.0f * dt;
                        VecSubScaled(&along, &along, &hit.mNormal, VecDot(&along, &hit.mNormal));
                        if (!NearZero(&along, 1e-6f)) {
                            view->mPlace.x3c_ = fn_7FC90A9C(&along);
                        } else {
                            VecZero(&along);
                            view->mPlace.x3c_ = 0.0f;
                        }
                    }
                }
                view->mPlace.x30_ = along;
                view->mPlace.mPos = pos;
                VecScale(&way, &view->mPlace.x30_, dt);
            } else {
                VecScale(&way, &view->mPlace.x30_, dt);
                VecAddScaled(&view->mPlace.mPos, &view->mPlace.mPos, &way, 1.0f);
            }
            if (OnCraft(view)) {
                VecScale(&away, &way, 1.0f);
                gCraftManager.GetCraft()->x3ac_ = away;
            }
        }
    }
    view->x32c_ = view->mSeatPos;
}

void fn_7FC17A98(CameraView* view, f32 dt) {
    fn_7FC18434(view, dt);
    Placement before = view->mPlace;
    if (view->mFlags & CameraView::kFollow && !fn_7FC19248(view)) {
        fn_7FC169C0(view, dt);
        if (!OnCraft(view) && gCraftManager.mCraft) {
            const Vec3 zero = {0.0f, 0.0f, 0.0f};
            gCraftManager.mCraft->x3ac_ = zero;
        }
    } else if (OnCraft(view)) {
        const Vec3 zero = {0.0f, 0.0f, 0.0f};
        gCraftManager.mCraft->x3ac_ = zero;
    }
    switch (s32(view->mTargetKind)) {
        case 1: fn_7FC16070(view, dt); break;
        case 2: fn_7FC15F1C(view, dt); break;
    }
    if (view->mFlags & CameraView::kFlag200) fn_7FC187E8(view, dt);
    if (view->mFlags & CameraView::kFlag400) fn_7FC18968(view);
    if (view->mFlags & 2) fn_7FC16250(view, dt);
    if (view->mFlags & 0x4000) fn_7FC18D50(view, &before, dt);
    PlacementSquareClean(&view->mPlace);
    PlacementMatrix(&view->mPlace, &view->mView);
    fn_7FC9025C(&view->mWorld, &view->mView);
}

static inline void GetColumn(Vec3* out, const Mtx34* m, int column) {
    out->x = m->m[0][column];
    out->y = m->m[1][column];
    out->z = m->m[2][column];
}

static inline void SetColumn(Mtx34* m, int column, const Vec3* v) {
    m->m[0][column] = v->x;
    m->m[1][column] = v->y;
    m->m[2][column] = v->z;
}

static inline void ClearColumn(Mtx34* m, int column) {
    m->m[0][column] = 0.0f;
    m->m[1][column] = 0.0f;
    m->m[2][column] = 0.0f;
}

static inline f32 Look(const CameraView* view) { return view->x364_; }

// Looks at a place and rolls with it; without slowly, the roll comes at once.
void fn_7FC17CF0(CameraView* view, const Placement* to, bool slowly, f32 dt) {
    if (NearTo(&view->mPlace.mPos, &to->mPos, 0.01f)) {
        CopyAxes(&view->mPlace, to);
        return;
    }
    Mtx34 mine, its;
    Vec3 a, b, c, pos;
    Vec4 start, turn;
    PlacementMatrix(&view->mPlace, &mine);
    PlacementMatrix(to, &its);
    pos = view->mPlace.mPos;
    fn_7FC8F184(&start, &mine);
    a = view->mPlace.mAxis.z;
    c = to->mPos;
    VecSub(&b, &c, &view->mPlace.mPos);
    if (fn_7FC90D50(&b) <= 1e-5f) return;
    f32 angle = kDegrees * fn_7FC8DE10(VecDot(&a, &b));
    if (FAbs(angle) > 0.01f) {
        Mtx34 m;
        Vec4 between;
        fn_7FC8FC40(&c, &a, &b);
        fn_7FC90D50(&c);
        fn_7FC8EAD4(&turn, &c, angle);
        fn_7FC8F304(&m, &turn);
        ClearColumn(&m, 3);
        a = view->mPlace.mPos;
        fn_7FC90610(&mine, &m, &mine);
        fn_7FC8F184(&turn, &mine);
        fn_7FC8F0C4(&between, &start, &turn, 0.99f);
        fn_7FC8F304(&mine, &between);
        SetColumn(&mine, 3, &a);
    } else {
        SetColumn(&mine, 2, &b);
    }

    GetColumn(&a, &mine, 2);
    fn_7FC90D50(&a);
    GetColumn(&b, &its, 2);
    fn_7FC90D50(&b);
    angle = kDegrees * fn_7FC8DE10(VecDot(&a, &b));
    if (FAbs(angle) > 0.01f) {
        fn_7FC8FC40(&c, &b, &a);
        fn_7FC90D50(&c);
        fn_7FC8EAD4(&turn, &c, -angle);
        GetColumn(&b, &mine, 1);
        fn_7FC90D50(&b);
        fn_7FC8E9E0(&a, &b, &turn);
        fn_7FC90D50(&a);
    } else {
        GetColumn(&a, &mine, 1);
    }
    GetColumn(&b, &its, 1);
    fn_7FC90D50(&b);
    angle = kDegrees * fn_7FC8DE10(VecDot(&a, &b));
    if (!(FAbs(angle) < 0.0001f)) {
        fn_7FC8FC40(&a, &a, &b);
        GetColumn(&b, &its, 2);
        fn_7FC90D50(&b);
        if (VecDot(&a, &b) < 0.0f) angle = -angle;
        if (slowly) {
            if (view->mFlags & 8 && 0.0f != Look(view)) {
                f32 part = dt * (30.0f * Look(view));
                if (part > 1.0f) part = 1.0f;
                angle *= Lerp(view->x360_, 1.0f, part);
            } else {
                f32 part = 30.0f * view->x360_ * dt;
                if (FAbs(angle) >= 70.0f) {
                    f32 more = (FAbs(angle) - 70.0f) / 90.0f;
                    if (more < 0.0f) more = 0.0f;
                    if (more > 1.0f) more = 1.0f;
                    part = dt * (30.0f * Lerp(view->x360_, 1.0f, more));
                }
                if (part > 1.0f) part = 1.0f;
                angle *= part;
            }
        }
        if (FAbs(angle) > 0.0001f) {
            Vec4 before, after;
            GetColumn(&c, &mine, 2);
            fn_7FC90D50(&c);
            fn_7FC8EAD4(&turn, &c, angle);
            fn_7FC8F304(&its, &turn);
            ClearColumn(&its, 3);
            GetColumn(&a, &mine, 3);
            fn_7FC8F184(&before, &mine);
            fn_7FC90610(&mine, &its, &mine);
            fn_7FC8F184(&after, &mine);
            fn_7FC8F0C4(&turn, &before, &after, 0.99f);
            fn_7FC8F304(&mine, &turn);
            SetColumn(&mine, 3, &a);
        } else {
            mine = its;
        }
    }
    PlacementFromScaledMatrix(&view->mPlace, &mine);
    PlacementSquare(&view->mPlace);
    view->mPlace.mPos = pos;
}

// Looking around: x364_ goes to 1 while the button is held, and back to 0 after it.
void fn_7FC18434(CameraView* view, f32 dt) {
    if (!CraftInputGet()) return;
    const CraftInput* input = CraftInputGet();
    const f32 held = input->Button(input->x0e4_);
    if (held && lbl_80095DC8 && 0.0f == lbl_80095DC8->mBlendTime) {
        view->x364_ += dt;
        if (view->x364_ > 1.0f) view->x364_ = 1.0f;
    } else {
        view->x364_ -= dt;
        if (view->x364_ < 0.0f) view->x364_ = 0.0f;
    }
}

static inline f32 Speed(const CameraView* view) { return view->mSpeed; }

// How far to move this frame, a second's worth; true if it is there.
bool fn_7FC18504(CameraView* view, Vec3* out, f32 dt) {
    if (0.0f == dt) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        return true;
    }
    Vec3 pos = view->mPlace.mPos;
    f32 speed = view->mPlace.x3c_;
    Vec3 seat = view->mSeatPos;
    if (dt > view->x374_ && 0.0f != view->x374_) {
        Vec3 moved;
        VecSub(&moved, &view->mSeatPos, &view->x32c_);
        VecScale(&moved, &moved, 1.0f - view->x374_ / dt);
        VecSub(&seat, &seat, &moved);
        dt = view->x374_;
    }
    Vec3 way;
    VecSub(&way, &seat, &pos);
    const f32 length = fn_7FC90A9C(&way);
    if (dt > 0.008341676f) view->x374_ = dt;
    if (length > 0.01f) {
        f32 part = length / view->x338_;
        if (part > 1.0f) part = 1.0f;
        const f32 wanted = part * Speed(view);
        if (0.0f != lbl_80095DC8->mBlendTime && view == &lbl_80095DC8->mViews[0]) {
            speed = wanted;
        } else {
            f32 part = dt;
            if (part < 0.0f) part = 0.0f;
            if (part > 1.0f) part = 1.0f;
            const f32 most = part * FAbs(wanted - speed);
            f32 change = dt * Speed(view);
            if (change > most) change = most;
            if (change < 1e-5f) change = 0.0f;
            if (wanted - speed > 0.0f) {
                speed += change;
            } else {
                speed -= change;
            }
            if (speed > wanted) speed = wanted;
        }
        fn_7FC90D50(&way);
        VecAddScaled(&pos, &pos, &way, speed * dt);
    } else {
        VecZero(out);
        return true;
    }
    VecSub(out, &pos, &view->mPlace.mPos);
    VecScale(out, out, 1.0f / dt);
    return false;
}

// Turns the view by x284_.
void fn_7FC187E8(CameraView* view, f32 dt) {
    if (view->mFlags & CameraView::kFlag200) {
        const Vec3* by = &view->x284_;
        if (IsZero(by)) return;
        Vec4 turn, turnY;
        Vec3 angles, axis;
        Mtx34 m;
        Vec4 old, now;
        Placement place;
        VecScale(&angles, &view->x284_, kRadians);
        axis.x = 1.0f;
        axis.y = 0.0f;
        axis.z = 0.0f;
        fn_7FC8EBB0(&turn, &axis, angles.x);
        axis.x = 0.0f;
        axis.y = 1.0f;
        axis.z = 0.0f;
        fn_7FC8EBB0(&turnY, &axis, angles.y);
        fn_7FC8EE7C(&turn, &turnY, &turn);
        PlacementMatrix(&view->mPlace, &m);
        fn_7FC8F184(&old, &m);
        fn_7FC8EE7C(&now, &old, &turn);
        fn_7FC8F304(&m, &now);
        PlacementFromScaledMatrix(&place, &m);
        CopyAxes(&view->mPlace, &place);
        PlacementSquareClean(&view->mPlace);
    }
}

// Takes the roll out.
void fn_7FC18968(CameraView* view) {
    Mtx34 m;
    Vec3 angles, r4;
    Placement place;
    PlacementMatrix(&view->mPlace, &m);
    fn_7FC354DC(&m, &r4, &angles);
    fn_7FC35880(&m, angles.x, angles.y, 0.0f);
    PlacementFromScaledMatrix(&place, &m);
    CopyAxes(&view->mPlace, &place);
}

// Whether the camera would see an object there: nothing of the level in between.
bool fn_7FC18A10(CameraView* view, const Vec3* pos, u32 object) {
    Vec3 way;
    VecSub(&way, pos, &view->mPlace.mPos);
    if (NearZero(&way, 1e-6f)) return true;
    const f32 length = fn_7FC90D50(&way);
    if (fn_7FC8F99C(length, 0.0f, 1e-6f)) return true;
    RayHit hit;
    u32 kinds[3] = {0x2b, 4, 5};
    const s32 numExcept = object != kNoObject ? 1 : 0;
    u32 except = object;
    if (fn_7FCACFA4(&view->mPlace.mPos, &way, 14, &hit, kinds, 3, &except, numExcept, length, view->mRayRadius)) return false;
    return true;
}

bool fn_7FC18BA4(CameraView* view, u32 object) {
    const Placement* place = ObjectPlace(object);
    if (place) return fn_7FC18A10(view, &place->mPos, object);
    return false;
}

// Turns toward to, no faster than the view may turn.
void fn_7FC18D50(CameraView* view, const Placement* to, f32 dt) {
    Placement place = *to;
    Mtx34 m;                            // left over from a turn worked out here, it seems: not used
    Vec4 from, wanted, turn, now;
    const f32 rate = view->mTurnRate;
    PlacementTurnLike(&place, &view->mPlace, dt * (kRadians * rate));
    CopyAxes(&view->mPlace, &place);
}

// Puts the camera where it starts: on its seat, looking at its target.
void fn_7FC18E08(CameraView* view) {
    if (view->mFlags & CameraView::kFollow) {
        fn_7FC1568C(view, &view->mSeatPos, true, 1.0f);
        view->x32c_ = view->mSeatPos;
        view->mPlace.mPos = view->mSeatPos;
        if (view->mMode != CameraView::kNoMode && view->mMode != CameraView::kCockpit) {
            view->x34c_ = 0.5f;
            if (!IsZero(&view->mSeatOffset)) {
                const Placement* seat = ObjectPlace(view->mSeat);
                if (Distance(&seat->mPos, &view->mPlace.mPos) > 0.001f) {
                    Vec3 back;
                    VecScale(&back, &seat->mAxis.z, -1.0f);
                    VecScale(&back, &back, 0.5f * FMost(1.0f, view->x338_));
                    VecAdd(&view->mPlace.mPos, &view->mPlace.mPos, &back);
                }
            }
        }
    }
    if (view->mTargetKind == 1 || view->mTargetKind == 2) {
        const Placement* target = ObjectPlace(view->mTarget);
        if (target) {
            fn_7FC15540(view, &view->mTargetPos);
            if (view->mFlags & CameraView::kKeepUp) {
                view->mPlace.mAxis.y = target->mAxis.y;
                view->mPlace.mAxis.x = target->mAxis.x;
                view->mPlace.mAxis.z = target->mAxis.z;
            } else {
                VecSub(&view->mPlace.mAxis.z, &view->mTargetPos, &view->mPlace.mPos);
                fn_7FC90D50(&view->mPlace.mAxis.z);
                view->mPlace.mAxis.y = target->mAxis.y;
                view->mPlace.mAxis.x = target->mAxis.x;
                if (VecDot(&view->mPlace.mAxis.z, &target->mAxis.z) < 0.0f) {
                    VecScale(&view->mPlace.mAxis.z, &target->mAxis.z, -1.0f);
                    VecScale(&view->mPlace.mAxis.x, &view->mPlace.mAxis.x, -1.0f);
                } else {
                    view->mPlace.mAxis.z = target->mAxis.z;
                }
            }
        } else if (FAbs(VecDot(&view->mPlace.mAxis.z, &gGame.x1d4_.mAxis.y)) > 0.95f) {
            view->mPlace.mAxis.y = gGame.x1d4_.mAxis.z;
        } else {
            view->mPlace.mAxis.y = gGame.x1d4_.mAxis.y;
        }
        if (!(view->mFlags & CameraView::kKeepUp)) fn_7FC15F1C(view, 1.0f);
    }
}

// Whether it is still in front of the object it sits on; only for views with that flag.
bool fn_7FC19248(CameraView* view) {
    if (!(view->mFlags & CameraView::kWhileInFront)) return false;
    if (!(view->mFlags & CameraView::kFollow) || view->mSeat == kNoObject) return false;
    const Placement* seat = ObjectPlace(view->mSeat);
    if (!seat) return false;
    Vec3 way;
    VecSub(&way, &view->mPlace.mPos, &seat->mPos);
    if (VecDot(&way, &seat->mAxis.z) >= 0.0f) return true;
    return false;
}

// Keeps it that high above the ground.
void fn_7FC19320(CameraView* view, f32 height) {
    f32 least = fn_7FC33714(&view->mPlace.mPos, nullptr);
    least += height;
    if (view->mPlace.mPos.y < least) view->mPlace.mPos.y = least;
}
