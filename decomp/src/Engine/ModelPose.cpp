#include "Engine/ModelBody.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelAnim.hpp"

// The bones in the order they are worked out, parents before children. A number for each, 0xFFFF at the end.
enum PoseStep {
    kStepParent = 0x8000,           // not a bone: the parent of the next ones, counted from 1; 0 for the model itself
    kStepJoint = 0x4000,            // has a JointTrack, the others a BoneTrack
    kStepNumber = 0x3FFF            // of the track; the bones themselves are counted as they come
};

// The original of these is paired-single assembly.

void RotationXYZ(Vec4* out, const Vec3* sines, const Vec3* cosines) {
    const f32 sx = sines->x, sy = sines->y, sz = sines->z;
    const f32 cx = cosines->x, cy = cosines->y, cz = cosines->z;
    out->x = MulAdd(cx * sy, -sz, cy * sx * cz);
    out->y = MulAdd(cy * sx, sz, cx * sy * cz);
    out->z = MulAdd(cy * cx, sz, sy * -sx * cz);
    out->w = MulAdd(sy * -sx, -sz, cy * cx * cz);
}

#pragma peephole off            // what the compiler does by itself after an assembly function

void RotationFromAngles(Vec4* out, s32 order, const Vec3* angles, PoseScratch* scratch) {
    Vec4 x, y, z, two;
    fn_7FC8E070(&scratch->mSines, &scratch->mCosines, 0.5f * angles->x, 0.5f * angles->y, 0.5f * angles->z);
    switch (order) {
    case 0:                     // x first, y, z last
        RotationXYZ(out, &scratch->mSines, &scratch->mCosines);
        return;
    }
    x.x = scratch->mSines.x;
    x.y = 0.0f;
    x.z = 0.0f;
    x.w = scratch->mCosines.x;
    y.x = 0.0f;
    y.y = scratch->mSines.y;
    y.z = 0.0f;
    y.w = scratch->mCosines.y;
    z.x = 0.0f;
    z.y = 0.0f;
    z.z = scratch->mSines.z;
    z.w = scratch->mCosines.z;
    switch (order) {
    case 1:                     // x, z, y
        fn_7FC8EE04(&two, &z, &x);
        fn_7FC8EE04(out, &y, &two);
        break;
    case 2:                     // y, x, z
        fn_7FC8EE04(&two, &x, &y);
        fn_7FC8EE04(out, &z, &two);
        break;
    case 3:                     // y, z, x
        fn_7FC8EE04(&two, &z, &y);
        fn_7FC8EE04(out, &x, &two);
        break;
    case 4:                     // z, y, x
        fn_7FC8EE04(&two, &y, &z);
        fn_7FC8EE04(out, &x, &two);
        break;
    case 5:                     // z, x, y
        fn_7FC8EE04(&two, &x, &z);
        fn_7FC8EE04(out, &y, &two);
        break;
    }
}

// The rotation as a matrix; it need not be 1 long.
static inline void RotationMatrix(f32 (*r)[3], const Vec4* rotation) {
    const f32 x = rotation->x, y = rotation->y, z = rotation->z, w = rotation->w;
    const f32 square = (x * x + y * y) + (z * z + w * w);
    const f32 half = ROUGH_INVERSE(square);
    const f32 scale = half + half;
    const f32 xs = x * scale, ys = y * scale, zs = z * scale, ws = w * scale;
    const f32 xw = xs * w, yw = ys * w, zw = zs * w;
    const f32 xx = xs * x, xy = ys * x, xz = zs * x;
    const f32 yy = y * ys, yz = y * zs, zz = z * zs;
    r[0][0] = 1.0f - (yy + zz);
    r[0][1] = 0.0f - (zw - xy);
    r[0][2] = xz + yw;
    r[1][0] = 0.0f + (xy + zw);
    r[1][1] = 1.0f - (xx + zz);
    r[1][2] = yz - xw;
    r[2][0] = xz - yw;
    r[2][1] = yz + xw;
    r[2][2] = 1.0f - (xx + yy);
}

void JointMatrix(Mtx34* out, const Vec3* scale, const Vec4* rotation, const Vec3* parentScale, const Vec3* move) {
    f32 r[3][3];
    RotationMatrix(r, rotation);
    const f32* const own = &scale->x;
    const f32* const parent = &parentScale->x;
    const f32 at[3] = {move->x, move->y, move->z};
    for (int i = 0; i < 3; i++) {
        for (int k = 0; k < 3; k++) {
            // The original leaves this one out: a mistake, seen only where a joint is stretched along z and turned about x
            const f32 stretch = i == 1 && k == 2 ? 1.0f : own[k];
            r[i][k] = r[i][k] * stretch * parent[i];
        }
    }
    for (int i = 0; i < 3; i++) {
        for (int k = 0; k < 3; k++) out->m[i][k] = r[i][k];
        out->m[i][3] = at[i];
    }
}

void BoneMatrix(Mtx34* out, const Vec3* toScale, const Vec3* scale, const Vec3* toRotate, const Vec4* rotation, const Vec3* move) {
    f32 r[3][3];
    RotationMatrix(r, rotation);
    const f32 own[3] = {scale->x, scale->y, scale->z};
    const f32 at[3] = {move->x, move->y, move->z};
    Vec3 to;
    to.x = MulAdd(toScale->x, own[0], toRotate->x);
    to.y = MulAdd(toScale->y, own[1], toRotate->y);
    to.z = MulAdd(toScale->z, own[2], toRotate->z);
    for (int i = 0; i < 3; i++) {
        out->m[i][3] = (r[i][0] * to.x + r[i][1] * to.y) + (r[i][2] * to.z + at[i]);
        for (int k = 0; k < 3; k++) out->m[i][k] = r[i][k] * own[k];
    }
}

#define STEP_NUMBER (*step & kStepNumber)
#define REST_JOINT ((*body->mSkeleton)->mJoints[STEP_NUMBER])
#define REST_TRACK ((*body->mSkeleton)->mTracks[STEP_NUMBER])

void fn_7FD24EF4(ModelBody* body) {
    const BoneTrack* nextTrack;
    u32 k;
    PoseScratch* scratch = POSE_SCRATCH;
    u32 count = 0;
    u32 i;                          // of the slots, then of the bones
    for (i = 0; i < ModelBody::kNumSlots; i++) {
        const u32 slot = body->x140_ == nullptr ? i : body->x140_[i];
        if (body->mActiveSlots & 1 << slot && 0.0f != body->mSlots[slot].mWeight) scratch->mSlots[count++] = slot;
    }
    if (count == 0) POSE_SCRATCH->mSlots[0] = 0;

    u16 parent = 0;
    i = 0;
    for (const u16* step = static_cast<const u16*>((*body->mSkeleton)->x00_); *step != 0xFFFF; step++) {
        if (*step & kStepParent) {
            parent = STEP_NUMBER;
            continue;
        }
        const Mtx34* const above = parent != 0 ? &body->mBones[parent - 1] : nullptr;
        bool done;
        if (count <= 1) {
            if (*step & kStepJoint) {
                done = body->mBeforeJoint ? body->mBeforeJoint(&scratch->mMatrix, STEP_NUMBER, above, body->mBeforeJointUser) : 0;
                if (!done) {
                    const JointTrack* const track = &body->mSlots[scratch->mSlots[0]].mJoints[STEP_NUMBER];
                    RotationFromAngles(&scratch->mRotation, REST_JOINT.mOrder,
                                       &track->mAngles, scratch);
                    fn_7FC8EE04(&scratch->mTurned, &scratch->mRotation, &track->mRotateAxis);
                    fn_7FC8EE04(&scratch->mOriented, &track->mOrient, &scratch->mTurned);
                    scratch->mA.x = 1.0f / track->mParentScale.x;
                    scratch->mA.y = 1.0f / track->mParentScale.y;
                    scratch->mA.z = 1.0f / track->mParentScale.z;
                    JointMatrix(&scratch->mMatrix, &track->mScale, &scratch->mOriented, &scratch->mA, &track->mMove);
                    if (body->mAfterJoint)
                        done = body->mAfterJoint(&scratch->mMatrix, STEP_NUMBER, above, body->mAfterJointUser);
                }
            } else {
                done = body->mBeforeTrack ? body->mBeforeTrack(&scratch->mMatrix, STEP_NUMBER, above, body->mBeforeTrackUser) : 0;
                if (!done) {
                    const BoneTrack* const track = &body->mSlots[scratch->mSlots[0]].mTracks[STEP_NUMBER];
                    scratch->mA.x = -track->mScalePivot.x;
                    scratch->mA.y = -track->mScalePivot.y;
                    scratch->mA.z = -track->mScalePivot.z;
                    scratch->mB.x = track->mScalePivot.x + track->mScalePivotMove.x - track->mRotatePivot.x;
                    scratch->mB.y = track->mScalePivot.y + track->mScalePivotMove.y - track->mRotatePivot.y;
                    scratch->mB.z = track->mScalePivot.z + track->mScalePivotMove.z - track->mRotatePivot.z;
                    RotationFromAngles(&scratch->mRotation, REST_TRACK.mOrder,
                                       &track->mAngles, scratch);
                    fn_7FC8EE04(&scratch->mTurned, &scratch->mRotation, &track->mRotateAxis);
                    scratch->mC.x = track->mRotatePivot.x + track->mRotatePivotMove.x + track->mMove.x;
                    scratch->mC.y = track->mRotatePivot.y + track->mRotatePivotMove.y + track->mMove.y;
                    scratch->mC.z = track->mRotatePivot.z + track->mRotatePivotMove.z + track->mMove.z;
                    BoneMatrix(&scratch->mMatrix, &scratch->mA, &track->mScale, &scratch->mB, &scratch->mTurned, &scratch->mC);
                    if (body->mAfterTrack)
                        done = body->mAfterTrack(&scratch->mMatrix, STEP_NUMBER, above, body->mAfterTrackUser);
                }
            }
        } else if (*step & kStepJoint) {
            done = body->mBeforeJoint ? body->mBeforeJoint(&scratch->mMatrix, STEP_NUMBER, above, body->mBeforeJointUser) : 0;
            if (!done) {
                const AnimSlot* const slot = &body->mSlots[scratch->mSlots[0]];
                const JointTrack* const track = &slot->mJoints[STEP_NUMBER];
                scratch->mA.x = track->mScale.x;
                scratch->mA.y = track->mScale.y;
                scratch->mA.z = track->mScale.z;
                RotationFromAngles(&scratch->mRotation, REST_JOINT.mOrder,
                                   &track->mAngles, scratch);
                fn_7FC8EE04(&scratch->mTurned, &scratch->mRotation, &track->mRotateAxis);
                fn_7FC8EE04(&scratch->mMixed, &track->mOrient, &scratch->mTurned);
                scratch->mB.x = 1.0f / track->mParentScale.x;
                scratch->mB.y = 1.0f / track->mParentScale.y;
                scratch->mB.z = 1.0f / track->mParentScale.z;
                scratch->mC.x = track->mMove.x;
                scratch->mC.y = track->mMove.y;
                scratch->mC.z = track->mMove.z;
                f32 total = slot->mJointWeights == nullptr ? slot->mWeight : slot->mWeight * slot->mJointWeights[STEP_NUMBER];
                for (k = 1; k < count; k++) {
                    const AnimSlot* const other = &body->mSlots[scratch->mSlots[k]];
                    const JointTrack* const next = &other->mJoints[STEP_NUMBER];
                    const f32 weight = other->mJointWeights == nullptr ? other->mWeight : other->mWeight * other->mJointWeights[STEP_NUMBER];
                    const f32 part = total / (weight + total);
                    const f32 rest = 1.0f - part;
                    scratch->mA.x = part * scratch->mA.x + rest * next->mScale.x;
                    scratch->mA.y = part * scratch->mA.y + rest * next->mScale.y;
                    scratch->mA.z = part * scratch->mA.z + rest * next->mScale.z;
                    RotationFromAngles(&scratch->mRotation, REST_JOINT.mOrder,
                                       &next->mAngles, scratch);
                    fn_7FC8EE04(&scratch->mTurned, &scratch->mRotation, &next->mRotateAxis);
                    fn_7FC8EE04(&scratch->mOriented, &next->mOrient, &scratch->mTurned);
                    fn_7FC8EF18(&scratch->mMixed, &scratch->mOriented, &scratch->mMixed, part);
                    scratch->mB.x = part * scratch->mB.x + rest / next->mParentScale.x;
                    scratch->mB.y = part * scratch->mB.y + rest / next->mParentScale.y;
                    scratch->mB.z = part * scratch->mB.z + rest / next->mParentScale.z;
                    scratch->mC.x = part * scratch->mC.x + rest * next->mMove.x;
                    scratch->mC.y = part * scratch->mC.y + rest * next->mMove.y;
                    scratch->mC.z = part * scratch->mC.z + rest * next->mMove.z;
                    total += weight;
                }
                JointMatrix(&scratch->mMatrix, &scratch->mA, &scratch->mMixed, &scratch->mB, &scratch->mC);
                if (body->mAfterJoint)
                    done = body->mAfterJoint(&scratch->mMatrix, STEP_NUMBER, above, body->mAfterJointUser);
            }
        } else {
            done = body->mBeforeTrack ? body->mBeforeTrack(&scratch->mMatrix, STEP_NUMBER, above, body->mBeforeTrackUser) : 0;
            if (!done) {
                const AnimSlot* const slot = &body->mSlots[scratch->mSlots[0]];
                const BoneTrack* const track = &slot->mTracks[STEP_NUMBER];
                scratch->mA.x = -track->mScalePivot.x;
                scratch->mA.y = -track->mScalePivot.y;
                scratch->mA.z = -track->mScalePivot.z;
                scratch->mScale.x = track->mScale.x;
                scratch->mScale.y = track->mScale.y;
                scratch->mScale.z = track->mScale.z;
                scratch->mB.x = track->mScalePivot.x + track->mScalePivotMove.x - track->mRotatePivot.x;
                scratch->mB.y = track->mScalePivot.y + track->mScalePivotMove.y - track->mRotatePivot.y;
                scratch->mB.z = track->mScalePivot.z + track->mScalePivotMove.z - track->mRotatePivot.z;
                RotationFromAngles(&scratch->mRotation, REST_TRACK.mOrder,
                                   &track->mAngles, scratch);
                fn_7FC8EE04(&scratch->mMixed, &scratch->mRotation, &track->mRotateAxis);
                scratch->mC.x = track->mRotatePivot.x + track->mRotatePivotMove.x + track->mMove.x;
                scratch->mC.y = track->mRotatePivot.y + track->mRotatePivotMove.y + track->mMove.y;
                scratch->mC.z = track->mRotatePivot.z + track->mRotatePivotMove.z + track->mMove.z;
                f32 total = slot->mTrackWeights == nullptr ? slot->mWeight : slot->mWeight * slot->mTrackWeights[STEP_NUMBER];
                for (k = 1; k < count; k++) {
                    const AnimSlot* const other = &body->mSlots[scratch->mSlots[k]];
                    nextTrack = &other->mTracks[STEP_NUMBER];
                    const f32 weight = other->mTrackWeights == nullptr ? other->mWeight : other->mWeight * other->mTrackWeights[STEP_NUMBER];
                    const f32 part = total / (weight + total);
                    const f32 rest = 1.0f - part;
                    scratch->mA.x = part * scratch->mA.x - rest * nextTrack->mScalePivot.x;
                    scratch->mA.y = part * scratch->mA.y - rest * nextTrack->mScalePivot.y;
                    scratch->mA.z = part * scratch->mA.z - rest * nextTrack->mScalePivot.z;
                    scratch->mScale.x = part * scratch->mScale.x + rest * nextTrack->mScale.x;
                    scratch->mScale.y = part * scratch->mScale.y + rest * nextTrack->mScale.y;
                    scratch->mScale.z = part * scratch->mScale.z + rest * nextTrack->mScale.z;
                    scratch->mB.x = part * scratch->mB.x + rest * (nextTrack->mScalePivot.x + nextTrack->mScalePivotMove.x - nextTrack->mRotatePivot.x);
                    scratch->mB.y = part * scratch->mB.y + rest * (nextTrack->mScalePivot.y + nextTrack->mScalePivotMove.y - nextTrack->mRotatePivot.y);
                    scratch->mB.z = part * scratch->mB.z + rest * (nextTrack->mScalePivot.z + nextTrack->mScalePivotMove.z - nextTrack->mRotatePivot.z);
                    RotationFromAngles(&scratch->mRotation, REST_TRACK.mOrder,
                                       &nextTrack->mAngles, scratch);
                    fn_7FC8EE04(&scratch->mTurned, &scratch->mRotation, &nextTrack->mRotateAxis);
                    fn_7FC8EF18(&scratch->mMixed, &scratch->mTurned, &scratch->mMixed, part);
                    scratch->mC.x = part * scratch->mC.x + rest * (nextTrack->mRotatePivot.x + nextTrack->mRotatePivotMove.x + nextTrack->mMove.x);
                    scratch->mC.y = part * scratch->mC.y + rest * (nextTrack->mRotatePivot.y + nextTrack->mRotatePivotMove.y + nextTrack->mMove.y);
                    scratch->mC.z = part * scratch->mC.z + rest * (nextTrack->mRotatePivot.z + nextTrack->mRotatePivotMove.z + nextTrack->mMove.z);
                    total += weight;
                }
                BoneMatrix(&scratch->mMatrix, &scratch->mA, &scratch->mScale, &scratch->mB, &scratch->mMixed, &scratch->mC);
                if (body->mAfterTrack)
                    done = body->mAfterTrack(&scratch->mMatrix, STEP_NUMBER, above, body->mAfterTrackUser);
            }
        }
        if (parent != 0 && !done)
            fn_7FC90610(&body->mBones[i++], &body->mBones[parent - 1], &scratch->mMatrix);
        else
            body->mBones[i++] = scratch->mMatrix;
    }
}

void fn_7FD25C64(ModelBody* body, const u8* slots) { body->x140_ = slots; }

bool fn_7FD25C6C(ModelBody* body, u16* out, s32* length, u16 bone) {
    u32* const count = reinterpret_cast<u32*>(length);
    const u16* step = static_cast<const u16*>((*body->mSkeleton)->x00_);
    u16 number = 1;
    const u32 most = *count;
    u16 i;
    *count = 0;
    if (bone == 0) return true;
    for (; *step != 0xFFFF; step++) {
        if (*step & kStepParent) {
            const u32 parent = *step & kStepNumber;
            for (i = 0; i < *count; i++) {
                if (parent == out[i]) {
                    *count = i + 1;
                    break;
                }
            }
            if (*count == i) {
                if (*count == most) return false;
                out[*count] = parent;
                (*count)++;
            }
        } else {
            if (number == bone) return true;
            number++;
        }
    }
    return false;
}
