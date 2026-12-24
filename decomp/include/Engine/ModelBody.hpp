#pragma once

#include "Engine/ModelGeometry.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Vec.hpp"
#include "types.h"

// (0x7FD24970 to 0x7FD27108) Models with bones: from animations to the matrices of the bones, from those to the matrices of the
// meshes, and drawing.

// The locked cache while a pose is worked out
struct PoseScratch {
    u8 mSlots[ModelBody::kNumSlots];    // the ones with any weight
    Vec4 mRotation;                     // +0x08: of the angles; the next three are what becomes of it
    Vec4 mTurned;                       // +0x18
    Vec4 mOriented;                     // +0x28
    Vec4 mMixed;                        // +0x38
    Vec3 mA;                            // +0x48: these four hold what BoneMatrix and JointMatrix take
    Vec3 mB;                            // +0x54
    Vec3 mC;                            // +0x60
    Vec3 mScale;                        // +0x6C
    Mtx34 mMatrix;                      // +0x78: of the bone in its parent
    Vec3 mSines;                        // +0xA8: of half the angles
    Vec3 mCosines;                      // +0xB4
};
CHECK_OFFSETOF(PoseScratch, mMatrix, 0x78);
CHECK_OFFSETOF(PoseScratch, mCosines, 0xB4);
#define POSE_SCRATCH (reinterpret_cast<PoseScratch*>(0xE0000000))

// src/Engine/ModelPose.cpp
void RotationXYZ(Vec4* out, const Vec3* sines, const Vec3* cosines);        // of half the angles: about x first, then y, then z
void RotationFromAngles(Vec4* out, s32 order, const Vec3* angles, PoseScratch* scratch);   // order: 0 to 5
// A move * a rotation * a scale and, in front of the rotation, the parent's scale taken back
void JointMatrix(Mtx34* out, const Vec3* scale, const Vec4* rotation, const Vec3* parentScale, const Vec3* move);
// A move * a rotation * a move to where it turns * a scale * a move to where it is scaled
void BoneMatrix(Mtx34* out, const Vec3* toScale, const Vec3* scale, const Vec3* toRotate, const Vec4* rotation, const Vec3* move);
void fn_7FD24EF4(ModelBody* body);                        // works mBones out
void fn_7FD25C64(ModelBody* body, const u8* slots);   // null for that of their numbers
// The numbers of the bones from a bone up to the first one; false if there is none of that number, a guess
bool fn_7FD25C6C(ModelBody* body, u16* out, s32* count, u16 bone);

// src/Engine/ModelBody.cpp
void fn_7FD25D6C(ModelBody* body, ModelGeometry** geometry, ModelTextures* textures);
void fn_7FD25DEC(ModelBody* body, u8 alpha);
void fn_7FD25DF4(ModelBody* body, const ModelColor* color);
ModelTextures* fn_7FD25E00(ModelBody* body);
// clear: the see-through half of it. depth: how far away it is, for the order of the see-through ones. pass: of
// ModelBody::mMatrices, 0 for the camera.
void fn_7FD25E08(ModelBody* body, const Mtx34* place, bool clear, s32 flags, f32 depth, Shadow* shadow, u32 detail, s32 pass,
                   f32 fade);
ObjectSphere* ModelBodySphere(ModelBody* body);
Vec3* fn_7FD268C4(ModelBody* body);                  // its middle and its axes, a guess
ModelCorners* fn_7FD268D4(ModelBody* body);
ObjectSphere* fn_7FD268E4(ModelGeometry** geometry);

// src/Engine/ModelSkin.cpp: with MatrixQueueAdd of MeshDraw.hpp, matrices through the locked cache into main memory
void fn_7FD268F0();                                     // until all of them are there
void MatrixQueueBegin(void* to, s32 perBuffer);
void MatrixQueueEnd();                                      // sends the last ones
// One for each of the skin's bones. MODEL_SCRATCH->mMatrix is the model's place, or that * a bone's; x30_ the same * a bind.
void MatrixQueueSkin(const ModelSkinBone* bones, u32 count, const Mtx34* boneMatrices, const Mtx34* binds, u32 size);

// (0x80009DFC to 0x8000AC10) The animations' part of the library; a slot is one of the poses that are mixed.
struct ModelCameraData {
    const Mtx34* mBone;
    f32 mFov;               // degrees
    f32 x08_;
    f32 x0c_;
    f32 x10_;
    f32 mAspect;
};
struct ModelLightData {
    const Mtx34* mBone;
    u8 mColor[3];
    u8 mKind;
    f32 mRange;
    f32 mAngle;             // radians
    f32 x10_;
    u8 x14_;
};

void AnimSlotRest(ModelBody* body, u8 slot);
void AnimSlotSetTime(ModelBody* body, u8 slot, f32 time);
void AnimSlotStop(ModelBody* body, u8 slot);
void AnimSlotSetWeight(ModelBody* body, u8 slot, f32 weight);
void ModelBodySetTrackCallback(ModelBody* body, void (*callback)(u32, u32, u32, Model*), bool before, Model* model);
void ModelBodySetJointCallback(ModelBody* body, void (*callback)(u32, u32, u32, Model*), bool before, Model* model);
void AnimSlotStart(ModelBody* body, u8 slot, f32 weight, const ModelAnim* anim, u8* pose);
void AnimSlotSetFloat(ModelBody* body, u8 slot, u32 offset, f32 value);
void* AnimSlotValues(ModelBody* body, u8 slot);
f32 AnimSlotFloat(ModelBody* body, u8 slot, u32 offset);
u32 AnimSlotWord(ModelBody* body, u8 slot, u32 offset);
void ModelBodyInit(ModelBody* body, u8* pose, Mtx34* bones, ModelSkeleton** skeleton);
void ModelAnimFix(ModelAnim* anim, ModelSkeleton** skeleton, f32* start, f32* end);     // makes its offsets pointers
void ModelBodyCamera(ModelBody* body, u8 slot, ModelCameraData* out, s32 index);
void ModelBodyLight(ModelBody* body, u8 slot, ModelLightData* out, s32 index);
Mtx34* ModelBodyBone(ModelBody* body, Mtx34* out, const Mtx34* place, u32 bone);        // -> out; bone: counted from 1
void* fn_8000ABF4(ModelBody* body, s32* count);
