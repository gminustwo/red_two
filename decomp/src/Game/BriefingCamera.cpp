#include "Game/BriefingCamera.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelBody.hpp"
#include "Engine/ModelPackage.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/Game.hpp"
#include "Game/Packages.hpp"
#include "System/Heap.hpp"

const f32 kFramesPerSecond = 24.0f;

// The skeleton with the camera in it, moved without a model around it
struct BriefingCameraModel {
    ModelSkeleton* mSkeleton;
    u32 mNumBones;
    Mtx34* mBones;                  // +0x08
    u32 mPoseSize;
    u8* mPose;                      // +0x10
    ModelBody mBody;
};
CHECK_OFFSETOF(BriefingCameraModel, mBody, 0x14);

ModelSkeleton* gBriefingCameraFile;
AnimRange gBriefingCameraAnim;
BriefingCameraModel gBriefingCameraModel;

void BriefingCameraFind() {
    gBriefingCameraFile = static_cast<ModelSkeleton*>(fn_7FD5A8A4("briefing_room/_rbr_cam0_su", nullptr));
    gBriefingCameraAnim.mAnim = static_cast<ModelAnim*>(fn_7FD5A8A4("briefing_room/_rbr_cam0_an", nullptr));
}

static inline const ModelAnim* Anim() { return gBriefingCameraAnim.mAnim; }

void BriefingCameraOpen() {
    gBriefingCameraModel.mPoseSize =
        ModelSkeletonFix(gBriefingCameraFile, &gBriefingCameraModel.mSkeleton, &gBriefingCameraModel.mNumBones);
    gBriefingCameraModel.mBones =
        gBriefingCameraModel.mNumBones ? static_cast<Mtx34*>(HeapAlloc(gBriefingCameraModel.mNumBones * sizeof(Mtx34), 0))
                                       : nullptr;
    gBriefingCameraModel.mPose =
        gBriefingCameraModel.mPoseSize ? static_cast<u8*>(HeapAlloc(gBriefingCameraModel.mPoseSize, 0)) : nullptr;
    ModelBodyInit(&gBriefingCameraModel.mBody, gBriefingCameraModel.mPose, gBriefingCameraModel.mBones,
                &gBriefingCameraModel.mSkeleton);
    ModelAnimFix(gBriefingCameraAnim.mAnim, &gBriefingCameraModel.mSkeleton, &gBriefingCameraAnim.mStart,
                &gBriefingCameraAnim.mEnd);
    AnimSlotStart(&gBriefingCameraModel.mBody, 0, 1.0f, Anim(), gBriefingCameraModel.mPose);
    AnimSlotRest(&gBriefingCameraModel.mBody, 0);
}

void BriefingCameraClose() {
    if (gBriefingCameraModel.mBones) HeapFree(gBriefingCameraModel.mBones);
    if (gBriefingCameraModel.mPose) HeapFree(gBriefingCameraModel.mPose);
}

void BriefingCameraShow(f32 time) {
    Mtx34 place;
    ModelCameraData camera;
    Mtx34 turned;
    ModelBody* const body = &gBriefingCameraModel.mBody;
    AnimSlotSetTime(body, 0, kFramesPerSecond * time);
    fn_7FD24EF4(body);
    ModelBodyCamera(body, 0, &camera, 1);
    fn_7FC8FE8C(&turned, -1.0f, 1.0f, -1.0f);       // cameras look along their z axis in the files, against it in the game
    fn_7FC90610(&place, camera.mBone, &turned);
    if (!gGame.x1c8_) CameraPut(&place, camera.mFov, camera.mAspect);
}

f32 BriefingCameraStart() { return gBriefingCameraAnim.mStart / kFramesPerSecond; }

f32 BriefingCameraEnd() { return gBriefingCameraAnim.mEnd / kFramesPerSecond; }
