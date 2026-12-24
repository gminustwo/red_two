#include "Engine/ModelPackage.hpp"
#include "Game/CraftParts.hpp"
#include "System/Heap.hpp"

BonePose::BonePose(void* user, u32 model) {
    mModel = model;
    mUser = user;
}

void* fn_7FC99A08(u32* pose, s16 kind) {
    if (pose && kind > 0) MemDelete(pose);
    return pose;
}

void BonePoseInit(u32* pose, void* user, u32 model, const ModelAnim* anim) {
    BonePose* bones = reinterpret_cast<BonePose*>(pose);
    bones->mModel = model;
    bones->mUser = user;
    fn_7FC99A74(pose, anim);
}

// The bones move with an animation of the caller, whose values fn_7FC99AC0 sets.
void fn_7FC99A74(u32* pose, const ModelAnim* anim) {
    BonePose* bones = reinterpret_cast<BonePose*>(pose);
    bones->mAnim = anim;
    AnimRange range;
    const bool ready = ModelPrepareAnim(bones->mModel, const_cast<ModelAnim*>(bones->mAnim), &range);
    ModelStartAnim(bones->mModel, &range, 0);
}

void fn_7FC99AC0(u32* pose, u32 offset, f32 value) {
    ModelSetAnimFloat(reinterpret_cast<BonePose*>(pose)->mModel, offset, 0, value);
}

void fn_7FC99AE8(u32* pose) { ModelSetAnimTime(reinterpret_cast<BonePose*>(pose)->mModel, 0.0f, 0); }
