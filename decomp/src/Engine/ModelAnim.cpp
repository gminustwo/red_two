#include "Engine/ModelAnim.hpp"

#include "Engine/Math.hpp"
#include "System/Memory.hpp"

#define SKELETON(body) (*(body)->mSkeleton)

void AnimSlotRest(ModelBody* body, u8 slot) {
    AnimSlot* const its = &body->mSlots[slot];
    u32 i;
    for (i = 0; i < SKELETON(body)->mNumTracks; i++) its->mTracks[i] = SKELETON(body)->mTracks[i].mTrack;
    for (i = 0; i < SKELETON(body)->mNumJoints; i++) its->mJoints[i] = SKELETON(body)->mJoints[i].mTrack;
    for (i = 0; i < SKELETON(body)->mNumCameras; i++) its->mCameras[i] = SKELETON(body)->mCameras[i].mTrack;
    for (i = 0; i < SKELETON(body)->mNumLights; i++) its->mLights[i] = SKELETON(body)->mLights[i].mTrack;
    if (SKELETON(body)->mValuesSize) {
        MemCopy(body->mSlots[slot].mValues, SKELETON(body)->mValues, SKELETON(body)->mValuesSize);
    }
}

// Times and slopes are stored as 16-bit numbers, in 1/128 frames and in 1/16384. The cubics' first two factors have
// 24 bits: a float without its last byte.
#define FLOAT_AT(p) (*reinterpret_cast<const f32*>(p))
#define KEY_TIME(p) (0.0078125f * f32(*reinterpret_cast<const u16*>(p)))
#define FIRST_TIME(p) (0.0078125f * f32(*(p)))
#define SMALL(x) (6.1035156e-5f * f32(x))

static inline f32 Float24(const void* at) {
    f32 x;
    *reinterpret_cast<u32*>(&x) = *static_cast<const u32*>(at);
    *reinterpret_cast<u32*>(&x) &= 0xFFFFFF00;
    return x;
}

static inline f32 Cubic(f32 x, f32 a, f32 b, f32 c, f32 d) { return d + x * (c + x * (b + x * a)); }

void KeyTrackFollow(const KeyTrack* track, KeyCursor* cursor, f32 time) {
    if (track->mKind & KeyTrack::kConstant) {
        cursor->mValue = track->mValue;
        return;
    }

    s32 size;
    f32 end;
    const s16* keys;
    if (track->mKind & KeyTrack::kSlopes) {
        size = track->mKind & KeyTrack::kCubics ? 8 : 5;
        end = track->mEnd;
        keys = track->mKeys;
    } else {
        size = track->mKind & KeyTrack::kCubics ? 8 : 4;
        end = track->mEnd;
        keys = track->mKeys;
    }

    const s16* key;
    f32 since;
    f32 length;
    f32 start;
    f32 a, b, c, d;
    if (track->mKind & (KeyTrack::kFloats | KeyTrack::kCubics)) {
        size += 2;
        if (time < FLOAT_AT(keys)) {
            time = FLOAT_AT(keys);
        } else if (time > end) {
            time = end;
        }
        key = cursor->mKey;
        if (time < cursor->mTime) {
            while (time < FLOAT_AT(key)) key -= size;
            cursor->mTime = time;
            cursor->mKey = key;
        } else if (time > cursor->mTime) {
            const s16* const last = cursor->mLast - size;
            while (key < last && time >= FLOAT_AT(key + size)) key += size;
            if (key == cursor->mLast) key -= size;
            cursor->mTime = time;
            cursor->mKey = key;
        }
        start = FLOAT_AT(key);
        length = FLOAT_AT(key + size) - start;
        key += 2;
    } else {
        size += 1;
        if (time < FIRST_TIME(keys)) {
            time = FIRST_TIME(keys);
        } else if (time > end) {
            time = end;
        }
        key = cursor->mKey;
        if (time < cursor->mTime) {
            while (time < KEY_TIME(key)) key -= size;
            cursor->mTime = time;
            cursor->mKey = key;
        } else if (time > cursor->mTime) {
            const s16* const last = cursor->mLast - size;
            while (key < last && time >= KEY_TIME(key + size)) key += size;
            cursor->mTime = time;
            cursor->mKey = key;
        }
        start = KEY_TIME(key);
        length = KEY_TIME(key + size) - start;
        key += 1;
    }

    since = time - start;
    if (track->mKind & KeyTrack::kCubics) {
        a = FLOAT_AT(key);
        b = FLOAT_AT(key + 2);
        c = FLOAT_AT(key + 4);
        d = FLOAT_AT(key + 6);
    } else {
        a = Float24(key + 1);
        b = Float24(reinterpret_cast<const u8*>(key) + 5);
        if (track->mKind & KeyTrack::kSlopes) {
            c = SMALL(key[4]) * track->mValue;
            d = SMALL(key[0]) * track->mValue;
        } else {
            // the slope that ends at the next key's value
            d = SMALL(key[0]) * track->mValue;
            const f32 next = SMALL(key[size]) * track->mValue;
            c = (next - d) / length - length * (length * a + b);
        }
    }
    cursor->mValue = Cubic(since, a, b, c, d);
}

// A skeleton's code has its own constants behind r2. Assembly in the game; the test runs know neither of the two.
#ifdef __MWERKS__

asm void KeyTrackFollowForCode(const KeyTrack*, KeyCursor*, f32) {
    nofralloc
    mflr r5
    stwu r1, -0x10(r1)
    stw r2, 8(r1)
    stw r5, 0xC(r1)
    lis r2, gPoseCodeR2@ha
    lwz r2, gPoseCodeR2@l(r2)
    bl KeyTrackFollow
    lwz r5, 0xC(r1)
    lwz r2, 8(r1)
    mtlr r5
    addi r1, r1, 0x10
    blr
}

asm void PoseCodeRun(u8*, u32, PoseArguments*, f32, f32, f32) {
    nofralloc
    mflr r6
    stwu r1, -0x10(r1)
    stw r6, 8(r1)
    lis r6, gPoseCodeR2@ha
    stw r2, gPoseCodeR2@l(r6)
    add r2, r3, r4
    mtlr r3
    addi r3, r5, 0
    blrl
    lis r2, gPoseCodeR2@ha
    lwz r2, gPoseCodeR2@l(r2)
    lwz r6, 8(r1)
    mtlr r6
    addi r1, r1, 0x10
    blr
}

#endif

void AnimSlotSetTime(ModelBody* body, u8 slot, f32 time) {
    body->x185_ = true;
    if (!(body->mActiveSlots & 1 << slot)) return;
    PoseArguments arguments;
    arguments.mFollow = KeyTrackFollowForCode;
    arguments.mTracks = body->mSlots[slot].mTracks;
    arguments.mJoints = body->mSlots[slot].mJoints;
    arguments.mCameras = body->mSlots[slot].mCameras;
    arguments.mLights = body->mSlots[slot].mLights;
    arguments.mCursors = body->mSlots[slot].mCursors;
    arguments.mValues = body->mSlots[slot].mValues;
    arguments.mCurves = const_cast<KeyTrack**>(body->mSlots[slot].mAnim->mCurves);
    const BOOL enabled = OSDisableInterrupts();
    PoseCodeRun(SKELETON(body)->mCode, SKELETON(body)->mCodeSize, &arguments, time * (1.0f / 24.0f), time, 24.0f);
    OSRestoreInterrupts(enabled);
}

void AnimSlotStop(ModelBody* body, u8 slot) {
    if (body->mActiveSlots & 1 << slot) {
        body->mActiveSlots &= ~(1 << slot);
        body->mNumActiveSlots--;
    }
}

void AnimSlotSetWeight(ModelBody* body, u8 slot, f32 weight) { body->mSlots[slot].mWeight = weight; }

void ModelBodySetTrackCallback(ModelBody* body, void (*callback)(u32, u32, u32, Model*), bool before, Model* model) {
    switch (before) {
        case false:
            body->mAfterTrack = reinterpret_cast<BoneCallback>(callback);
            body->mAfterTrackUser = model;
            break;
        case true:
            body->mBeforeTrack = reinterpret_cast<BoneCallback>(callback);
            body->mBeforeTrackUser = model;
            break;
    }
}

void ModelBodySetJointCallback(ModelBody* body, void (*callback)(u32, u32, u32, Model*), bool before, Model* model) {
    switch (before) {
        case false:
            body->mAfterJoint = reinterpret_cast<BoneCallback>(callback);
            body->mAfterJointUser = model;
            break;
        case true:
            body->mBeforeJoint = reinterpret_cast<BoneCallback>(callback);
            body->mBeforeJointUser = model;
            break;
    }
}

void KeyCursorInit(KeyCursor* cursor, const KeyTrack* track) {
    if (track->mKind & KeyTrack::kConstant) {
        cursor->mTime = 0.0f;
        cursor->mKey = nullptr;
        cursor->mLast = nullptr;
        return;
    }
    const s16* keys;
    s32 size;
    if (track->mKind & KeyTrack::kSlopes) {
        keys = track->mKeys;
        size = track->mKind & KeyTrack::kCubics ? 8 : 5;
    } else {
        keys = track->mKeys;
        size = track->mKind & KeyTrack::kCubics ? 8 : 4;
    }
    cursor->mKey = keys;
    if (track->mKind & (KeyTrack::kFloats | KeyTrack::kCubics)) {
        cursor->mLast = keys + (size + 2) * track->mNumKeys;
        cursor->mTime = FLOAT_AT(keys);
    } else {
        cursor->mLast = keys + (size + 1) * track->mNumKeys;
        cursor->mTime = FIRST_TIME(keys);
    }
}

void AnimSlotStart(ModelBody* body, u8 slot, f32 weight, const ModelAnim* anim, u8* pose) {
    body->mSlots[slot].mAnim = anim;
    body->mSlots[slot].mWeight = weight;
    body->mSlots[slot].mJointWeights = nullptr;
    body->mSlots[slot].mTrackWeights = nullptr;
    if (!(body->mActiveSlots & 1 << slot)) {
        body->mActiveSlots |= 1 << slot;
        body->mNumActiveSlots++;
    }
    if (pose) {
        body->mSlots[slot].mTracks = reinterpret_cast<BoneTrack*>(pose);
        pose += SKELETON(body)->mNumTracks * sizeof(BoneTrack);
        body->mSlots[slot].mJoints = reinterpret_cast<JointTrack*>(pose);
        pose += SKELETON(body)->mNumJoints * sizeof(JointTrack);
        body->mSlots[slot].mCameras = reinterpret_cast<CameraTrack*>(pose);
        pose += SKELETON(body)->mNumCameras * sizeof(CameraTrack);
        body->mSlots[slot].mLights = reinterpret_cast<LightTrack*>(pose);
        pose += SKELETON(body)->mNumLights * sizeof(LightTrack);
        body->mSlots[slot].mCursors = reinterpret_cast<KeyCursor*>(pose);
        pose += SKELETON(body)->mNumCurves * sizeof(KeyCursor);
        body->mSlots[slot].mValues = pose;
    }
    for (u32 i = 0; i < SKELETON(body)->mNumCurves; i++) {
        KeyCursorInit(&body->mSlots[slot].mCursors[i], body->mSlots[slot].mAnim->mCurves[i]);
    }
}

#define VALUE_AT(T, body, slot, offset) (*reinterpret_cast<T*>(static_cast<u8*>((body)->mSlots[slot].mValues) + (offset)))

void AnimSlotSetFloat(ModelBody* body, u8 slot, u32 offset, f32 value) { VALUE_AT(f32, body, slot, offset) = value; }
void* AnimSlotValues(ModelBody* body, u8 slot) { return body->mSlots[slot].mValues; }
f32 AnimSlotFloat(ModelBody* body, u8 slot, u32 offset) { return VALUE_AT(f32, body, slot, offset); }
u32 AnimSlotWord(ModelBody* body, u8 slot, u32 offset) { return VALUE_AT(u32, body, slot, offset); }

void ModelBodyInit(ModelBody* body, u8* pose, Mtx34* bones, ModelSkeleton** skeleton) {
    body->mActiveSlots = 0;
    body->mNumActiveSlots = 0;
    body->x140_ = nullptr;
    body->mGeometry = nullptr;
    body->mSkeleton = skeleton;
    body->mBones = bones;
    body->mColor.r = 255;
    body->mColor.g = 255;
    body->mColor.b = 255;
    body->mColor.a = 255;
    body->x154_ = 0.0f;
    body->mBeforeTrack = nullptr;
    body->mAfterTrack = nullptr;
    body->mBeforeJoint = nullptr;
    body->mAfterJoint = nullptr;
    body->mSlots[0].mTracks = reinterpret_cast<BoneTrack*>(pose);
    pose += SKELETON(body)->mNumTracks * sizeof(BoneTrack);
    body->mSlots[0].mJoints = reinterpret_cast<JointTrack*>(pose);
    pose += SKELETON(body)->mNumJoints * sizeof(JointTrack);
    body->mSlots[0].mCameras = reinterpret_cast<CameraTrack*>(pose);
    pose += SKELETON(body)->mNumCameras * sizeof(CameraTrack);
    body->mSlots[0].mLights = reinterpret_cast<LightTrack*>(pose);
    pose += SKELETON(body)->mNumLights * sizeof(LightTrack);
    body->mSlots[0].mCursors = reinterpret_cast<KeyCursor*>(pose);
    pose += SKELETON(body)->mNumCurves * sizeof(KeyCursor);
    body->mSlots[0].mValues = pose;
}

void ModelAnimFix(ModelAnim* anim, ModelSkeleton** skeleton, f32* start, f32* end) {
    if (anim->mMove) anim->mMove = reinterpret_cast<AnimMove*>(u32(anim->mMove) + u32(anim));
    for (u32 i = 0; i < (*skeleton)->mNumCurves; i++) {
        anim->mCurves[i] = reinterpret_cast<KeyTrack*>(u32(anim->mCurves[i]) + u32(anim));
    }
    *start = anim->mStart;
    *end = anim->mEnd;
}

// index: counted from 0. The bone's place in the model is null for one that stands on its own.
void ModelBodyCamera(ModelBody* body, u8 slot, ModelCameraData* out, s32 index) {
    const CameraTrack* const track = &body->mSlots[slot].mCameras[index];
    const u16 bone = SKELETON(body)->mCameras[index].mBone;
    if (bone) {
        out->mBone = &body->mBones[bone - 1];
    } else {
        out->mBone = nullptr;
    }
    out->mFov = 57.295776f * CameraHFovAtan(track->mHeight / (0.03937008f * track->mFocalLength));
    out->x08_ = track->x08_;
    out->x0c_ = track->x0c_;
    out->x10_ = track->x04_;
    out->mAspect = track->mWidth / track->mHeight;
}

void ModelBodyLight(ModelBody* body, u8 slot, ModelLightData* out, s32 index) {
    const LightTrack* const track = &body->mSlots[slot].mLights[index];
    if (const u16 bone = SKELETON(body)->mLights[index].mBone) {
        out->mBone = &body->mBones[bone - 1];
    } else {
        out->mBone = nullptr;
    }
    out->mKind = SKELETON(body)->mLights[index].mKind;
    out->x14_ = SKELETON(body)->mLights[index].x1b_;
    out->mAngle = track->mAngle;
    out->x10_ = track->x14_;
    out->mColor[0] = 255.0f * track->mColor[0];
    out->mColor[1] = 255.0f * track->mColor[1];
    out->mColor[2] = 255.0f * track->mColor[2];
    out->mRange = track->mRange;
}

Mtx34* ModelBodyBone(ModelBody* body, Mtx34* out, const Mtx34* place, u32 bone) {
    if (bone) {
        fn_7FC90610(out, place, &body->mBones[bone - 1]);
    } else {
        *out = *place;
    }
    return out;
}

void* fn_8000ABF4(ModelBody* body, s32* count) {
    *count = SKELETON(body)->mNum50;
    return SKELETON(body)->x50_;
}
