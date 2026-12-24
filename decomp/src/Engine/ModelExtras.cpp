#include "Engine/ModelExtras.hpp"

#include "Engine/FlatShadow.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Vec.hpp"
#include "Engine/WireFrame.hpp"

void fn_7FC13C94(ModelHandle handle, u32 width, u32 height, bool r6) {
    Model* model = ModelGet(handle);
    if (model) model->mFlatShadow = FlatShadowNew(width, height, r6 ? 0 : 1, 0xC0, &model->mBody);
}

void fn_7FC13D30(ModelHandle handle, const Mtx34* place) {
    Model* model = ModelGet(handle);
    if (model) FlatShadowRender(model->mFlatShadow, place);
}

void fn_7FC13D9C(ModelHandle handle) {
    Model* model = ModelGet(handle);
    if (model) {
        FlatShadowsStart();
        FlatShadowDraw(model->mFlatShadow, 0.0f);
    }
}

// Which parts to leave out of something so far away and so large.
s32 ModelDetailBits(f32 depth, f32 radius) {
    const f32 dist = depth - radius;
    s32 flags = 0;
    FKeep(&radius, 1.0f, 1500.0f);
    f32 far = 35.0f * radius;
    FKeep(&far, 10.0f, 1e9f);
    f32 near = 75.0f * radius;
    FKeep(&near, 20.0f, 1e9f);
    f32 most = 150.0f * radius;
    FKeep(&most, 150.0f, 1e9f);
    if (dist > 0.2f * far) flags |= 0x10;
    if (dist > far) flags |= 4;
    if (dist > near) flags |= 2;
    if (dist > most) flags |= 9;
    return flags;
}

// ModelGet written with a variable less, which this function shows.
static inline Model* Get(ModelHandle handle) {
    if (handle == 0) return nullptr;
    const u32 place = handle & 0xFFF;
    if (handle >> 12 != gModels.mSerials[place]) return nullptr;
    return gModels.mModels[place];
}

void ModelMakeWireFrame(ModelHandle handle) {
    Model* model = Get(handle);
    ModelPackage* package = model->mPackage;
    if (!package->x3c_) package->x3c_ = WireFrameCreate(package->mFiles.mCollision);
    model->x20c_ = package->x3c_;
    package->x40_++;
}

void ModelDropWireFrame(ModelHandle handle) {
    Model* model = ModelGet(handle);
    model->mPackage->x40_--;
    if (model->mPackage->x40_ == 0) {
        WireFrameFree(static_cast<WireFrame*>(model->x20c_));
        model->mPackage->x3c_ = nullptr;
    }
    model->x20c_ = nullptr;
}

void ModelDrawWireFrame(ModelHandle handle, const Mtx34* place, u32 r5, u8 r6) {
    Model* model = ModelGet(handle);
    if (model->mColor.a != 0) WireFrameDraw(static_cast<WireFrame*>(model->x20c_), place, &model->mColor, r5, r6);
}
