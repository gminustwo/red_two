#include "Engine/ModelFrame.hpp"
#include "Engine/ModelGeometry.hpp"
#include "Engine/StaticModel.hpp"
#include "Game/MissionTables.hpp"

#include "Engine/MaterialEdit.hpp"
#include "Engine/ModelPackage.hpp"

#include "Engine/FlatShadow.hpp"
#include "Engine/Geometry.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelBody.hpp"
#include "Engine/ModelExtras.hpp"
#include "Engine/ModelQueue.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Reflection.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Shadow.hpp"
#include "Engine/TileQueue.hpp"
#include "Game/Game.hpp"
#include "Sdk/GX.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"
#include "System/Memory.hpp"
#include "System/Str.hpp"

// The mission's numbers

// Matrices

// The rest of this file

// The renderer

ModelState gModels;

#define ALIGN32(size) (((size) + 31) & ~31)

static inline void VecSet(Vec3* out, f32 x, f32 y, f32 z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

static inline ModelPackage* PackageFind(const char* name) {
    for (ModelPackage* package = gModels.mUsed; package; package = package->mNext)
        if (StrCompareNoCaseN(name, package->mName, ModelPackage::kNameSize) == 0) return package;
    return nullptr;
}

static inline void PackagePut(ModelPackage** to, ModelPackage* package) {
    package->mNext = *to;
    package->mPrev = nullptr;
    if (package->mNext) package->mNext->mPrev = package;
    *to = package;
}

static inline ModelPackage* PackageTake(ModelPackage** from, ModelPackage** to) {
    ModelPackage* package;
    if ((package = *from)) {
        if ((*from = package->mNext)) package->mNext->mPrev = nullptr;
        PackagePut(to, package);
    }
    return package;
}

static inline void PackageGive(ModelPackage* package) {
    if (package) {
        if (package->mNext) package->mNext->mPrev = package->mPrev;
        if (package->mPrev) package->mPrev->mNext = package->mNext;
        if (gModels.mUsed == package) {
            if (!(gModels.mUsed = package->mPrev)) gModels.mUsed = package->mNext;
        }
        package->mPrev = nullptr;
        if ((package->mNext = gModels.mFree)) package->mNext->mPrev = package;
        gModels.mFree = package;
    }
}

// Offsets are small, pointers aren't.
static inline bool IsPointer(u32 value) {
    if (value & 0xF0000000) return true;
    return false;
}

const void* ModelFindShape(const ModelShapeNode* node, s32 kind) {
    const ModelShapeList* list = &node->mShapes;
    if (node->mShapes.mCount) {
        const ModelShape* shape = list->mFirst;
        const void* found;
        for (int i = 0; i < list->mCount; i++) {
            switch (shape->mKind) {
                case ModelShape::kBox:
                    found = &shape->mBox;
                    if (kind == ModelShape::kBox) return found;
                    shape = reinterpret_cast<const ModelShape*>(&shape->mBox + 1);
                    break;
                case ModelShape::kSphere:
                    found = &shape->mSphere;
                    if (kind == ModelShape::kSphere) return found;
                    shape = reinterpret_cast<const ModelShape*>(&shape->mSphere + 1);
                    break;
                case 1:
                default:
                    return nullptr;
            }
        }
    } else {
        for (int i = 0; i < 8; i++) {
            if (node->mChildren[i]) {
                const void* found = ModelFindShape(node->mChildren[i], kind);
                if (found) return found;
            }
        }
    }
    return nullptr;
}

// The collision file may have a better sphere than the skeleton, one that moves with a bone.
void PackageFindSphere(ModelPackage* package) {
    if (package->mFiles.mCollision && package->mFiles.mCollision->mVersion > 3) {
        const ModelHitParts* parts = package->mFiles.mCollision->mHitParts;
        if (parts->mCount) {
            const ModelHitPart* part = parts->mParts;
            const ObjectSphere* sphere = static_cast<const ObjectSphere*>(
                ModelFindShape(reinterpret_cast<const ModelShapeNode*>(part->mTree + 0x18), ModelShape::kSphere));
            if (sphere) {
                package->mSphereBone = part->mBone;
                package->mSphere.mCenter = sphere->mCenter;
                package->mSphere.mRadius = sphere->mRadius;
                return;
            }
        }
    }
    package->mSphereBone = -1;
    const ObjectSphere* sphere = fn_7FD268E4(&package->mGeometry);
    package->mSphere.mCenter = sphere->mCenter;
    package->mSphere.mRadius = sphere->mRadius;
}

bool ModelsInit(u32 r3, u8 reflections) {
    int i;
    MemClear(&gModels, sizeof(gModels));
    gModels.mLock = MutexCreate(true);
    gModels.mMaxPackages = ModelState::kMaxPackages;
    gModels.mUsed = nullptr;
    gModels.mFree = gModels.mPackages;
    for (i = 0; i < ModelState::kMaxPackages; i++) {
        gModels.mPackages[i].mNext = &gModels.mPackages[i + 1];
        gModels.mPackages[i].mPrev = &gModels.mPackages[i - 1];
    }
    gModels.mPackages[0].mPrev = nullptr;
    (gModels.mPackages + i)->mNext = nullptr;       // one too far, in x3420_: the last one's mNext stays &gModels.mUsed
    gModels.mModels = static_cast<Model**>(HeapAlloc(ModelState::kMaxModels * 8, 0x20104));
    gModels.mSerials = reinterpret_cast<u32*>(gModels.mModels + ModelState::kMaxModels);
    gModels.mPlaces = IndexListNew(ModelState::kMaxModels);
    if (!gModels.mPlaces) return false;
    fn_7FD27DD4(0, 1);
    const u32 shadows = fn_7FC083C4();
    gModels.mShadows = ShadowPoolNew(shadows, 0x100, fn_7FC083E8(), 0x30);
    TilesInit(r3);
    if (reflections) {
        const u32 count = fn_7FC0826C();
        gModels.mReflections = ReflectionPoolNew(count, 0xE0, count * 3, 0x60);
    }
    return true;
}

bool ModelsShutdown() {
    if (gModels.mUsed) return false;
    HeapFree(gModels.mModels);
    IndexListDelete(gModels.mPlaces);
    MutexDelete(gModels.mLock);
    TilesClose();
    ReflectionPoolDelete(gModels.mReflections);
    ShadowPoolDelete(gModels.mShadows);
    fn_7FD27DFC();
    MemClear(&gModels, sizeof(gModels));
    return true;
}

bool PackageExists(const char* name) { return PackageFind(name) != nullptr; }

bool opkgRegisterStaticPackage(const char* path, const ModelFiles* files, s32 r5) {
    const char* name = StrFindLastChar(path, '/') + 1;          // without the directories
    if (name == reinterpret_cast<const char*>(1)) name = path;
    if (PackageFind(name)) {
        LogPrintf("opkgRegisterStaticPackage() - %s already registered\n", path);
        return true;
    }
    bool ok = false;
    ModelPackage* package;
    if ((package = PackageTake(&gModels.mFree, &gModels.mUsed))) {
        package->mFiles.mSkeleton = files->mSkeleton;
        package->mFiles.mGeometry = files->mGeometry;
        package->mFiles.mTextures = files->mTextures;
        package->mFiles.mCollision = files->mCollision;
        package->mStatic = true;
        StrCopyN(package->mName, name, ModelPackage::kNameSize);
        package->mPoseSize = ModelSkeletonFix(package->mFiles.mSkeleton, &package->mSkeleton, &package->mNumBones);
        ModelGeometryFix(package->mFiles.mGeometry, &package->mGeometry);
        fn_7FD34164(lbl_80096200, package->mFiles.mTextures, r5);
        if (package->mFiles.mCollision) ModelCollisionFix(package->mFiles.mCollision);
        PackageFindSphere(package);
        ok = true;
    }
    return ok;
}

bool opkgDuplicateStaticPackage(const char* path, const ModelFiles* files) {
    const char* name = StrFindLastChar(path, '/') + 1;          // without the directories
    if (name == reinterpret_cast<const char*>(1)) name = path;
    if (PackageFind(name)) {
        LogPrintf("opkgDuplicateStaticPackage() - %s already registered\n", path);
        return true;
    }
    bool ok = false;
    ModelPackage* package;
    if ((package = PackageTake(&gModels.mFree, &gModels.mUsed))) {
        package->mFiles.mSkeleton = files->mSkeleton;
        package->mFiles.mGeometry = files->mGeometry;
        package->mFiles.mTextures = files->mTextures;
        package->mFiles.mCollision = files->mCollision;
        package->mStatic = true;
        StrCopyN(package->mName, name, ModelPackage::kNameSize);
        const ModelSkeleton* skeleton = package->mFiles.mSkeleton;
        package->mSkeleton = package->mFiles.mSkeleton;
        package->mNumBones = skeleton->mNumBones;
        package->mPoseSize = skeleton->mNumCurves * 16 + skeleton->mNumTracks * 0x64 + skeleton->mNumJoints * 0x50 +
                             skeleton->mNumCameras * 0x1C + skeleton->mNumLights * 0x18 + skeleton->mValuesSize;
        package->mGeometry = package->mFiles.mGeometry;
        PackageFindSphere(package);
        ok = true;
    }
    return ok;
}

bool PackageFree(ModelPackage* package) {
    if (package->mNumModels == 0 && package->x40_ == 0) {
        if (!package->mStatic) {
            fn_7FD345A8(lbl_80096200);
            HeapFree(package->mFiles.mCollision);
            HeapFree(package->mFiles.mTextures);
            HeapFree(package->mFiles.mGeometry);
            HeapFree(package->mFiles.mSkeleton);
        }
        package->mFiles.mCollision = nullptr;
        package->mFiles.mTextures = nullptr;
        package->mFiles.mGeometry = nullptr;
        package->mFiles.mSkeleton = nullptr;
        package->mStatic = false;
        package->mPoseSize = 0;
        package->mNumBones = 0;
        package->mName[0] = 0;
        MemSet(&package->mSkeleton, 0, sizeof(package->mSkeleton));
        MemSet(&package->mGeometry, 0, sizeof(package->mGeometry));
        PackageGive(package);
        return true;
    }
    return false;
}

bool PackageDrop(const char* name) {
    ModelPackage* package;
    if ((package = PackageFind(name)) && PackageFree(package)) return true;
    return false;
}

bool PackageDropAll() {
    ModelPackage* next;
    bool all = true;
    ModelPackage* package = gModels.mUsed;
    while (package) {
        next = package->mNext;
        if (!PackageFree(package)) all = false;
        package = next;
    }
    return all;
}

// Gives the model a place and that place its next handle.
static inline ModelHandle ModelPlace(Model* model) {
    const u32 place = IndexListTake(gModels.mPlaces);
    gModels.mModels[place] = model;
    if ((++gModels.mSerials[place] & 0xFFFFF) == 0) gModels.mSerials[place] = 1;
    return place | gModels.mSerials[place] << 12;
}

ModelHandle ModelNew(const char* name, s32 anims) {
    Model* model = nullptr;
    if (gModels.mNumModels < ModelState::kMaxModels) {
        ModelPackage* package = PackageFind(name);
        if (package) {
            if (anims <= 0)
                anims = 1;
            else if (anims > Model::kNumAnims)
                anims = Model::kNumAnims;
            const u32 bones = ALIGN32(package->mNumBones * sizeof(Mtx34)) + ALIGN32(sizeof(Model));
            void* memory = HeapAlloc(bones + ALIGN32(package->mPoseSize * anims), 4);
            if (!memory) return 0;
            model = static_cast<Model*>(memory);
            model->mFlags = 0;
            u8* data = static_cast<u8*>(memory) + ALIGN32(sizeof(Model));
            model->mPackage = package;
            if (package->mNumBones) {
                model->mBones = reinterpret_cast<Mtx34*>(data);
                data += ALIGN32(package->mNumBones * sizeof(Mtx34));
            } else {
                model->mBones = nullptr;
            }
            model->mNumAnims = anims;
            int i;
            if (package->mPoseSize) {
                model->mPoses[0] = data;
                for (i = 1; i < model->mNumAnims; i++) model->mPoses[i] = model->mPoses[i - 1] + package->mPoseSize;
            } else {
                for (i = 0; i < model->mNumAnims; i++) model->mPoses[i] = nullptr;
            }
            model->mColor.r = model->mColor.g = model->mColor.b = model->mColor.a = 255;
            model->mCallbacks[0][0] = model->mCallbacks[0][1] = nullptr;
            model->mCallbacks[1][0] = model->mCallbacks[1][1] = nullptr;
            ModelBodyInit(&model->mBody, model->mPoses[0], model->mBones, &package->mSkeleton);
            fn_7FD25D6C(&model->mBody, &package->mGeometry, package->mFiles.mTextures);
            AnimSlotRest(&model->mBody, 0);
            fn_7FD24EF4(&model->mBody);
            model->mSphereReady = false;
            model->mFlatShadow = nullptr;
            model->mShadow = nullptr;
            model->mShadowFlags = 0;
            model->mReflects = false;
            model->x20c_ = nullptr;
            model->mDepth = 0.0f;
            package->mNumModels++;
            gModels.mNumModels++;
        }
    }
    if (!model) return 0;
    return ModelPlace(model);
}

static inline Model* ModelTakeOut(ModelHandle handle) {
    if (handle == 0) return nullptr;
    const u32 place = handle & 0xFFF;
    IndexListGive(gModels.mPlaces, place);
    return gModels.mModels[place];
}

void ModelDelete(ModelHandle handle) {
    Model* model = ModelTakeOut(handle);
    if (model) {
        gModels.mNumModels--;
        model->mPackage->mNumModels--;
        if (model->mFlatShadow) FlatShadowDelete(model->mFlatShadow);
        if (model->mShadow && !(model->mShadowFlags & kShadowShared)) ShadowDelete(model->mShadow);
        if (model->x20c_) ModelDropWireFrame(handle);
        HeapFree(model);
    }
}

bool ModelExists(ModelHandle handle) { return ModelGet(handle) != nullptr; }

f32 ModelSetX154(ModelHandle handle, f32 value) {
    Model* model = ModelGet(handle);
    if (model) {
        const f32 old = model->mBody.x154_;
        model->mBody.x154_ = value;
        return old;
    }
    return 0.0f;
}

f32 ModelX154(ModelHandle handle) {
    Model* model = ModelGet(handle);
    if (model) return model->mBody.x154_;
    return 0.0f;
}

void ModelSetFlags(ModelHandle handle, u32 set, u32 clear) {
    Model* model = ModelGet(handle);
    if (model) {
        model->mFlags &= ~clear;
        model->mFlags |= set;
    }
}

void ModelSetColor(ModelHandle handle, u8 r, u8 g, u8 b, u8 a) {
    Model* model = ModelGet(handle);
    if (model) {
        model->mColor.r = r;
        model->mColor.g = g;
        model->mColor.b = b;
        model->mColor.a = a;
        fn_7FD25DF4(&model->mBody, &model->mColor);
    }
}

void ModelSetAlpha(ModelHandle handle, u8 a) {
    Model* model = ModelGet(handle);
    if (model) {
        model->mColor.a = a;
        fn_7FD25DEC(&model->mBody, a);
    }
}

void StaticModelSetColor(StaticModel* model, u8 r, u8 g, u8 b, u8 a) {
    if (model) {
        ModelColor color;
        color.r = r;
        color.g = g;
        color.b = b;
        color.a = a;
        fn_7FD276B8(model, &color);
    }
}

void StaticModelSetAlpha(StaticModel* model, u8 a) { fn_7FD276B0(model, a); }

StaticModel* StaticModelNew(const char* name, ModelSkeleton* skeleton, ModelGeometry* geometry, ModelTextures* textures,
                            ModelCollision* collision, s32 r8) {
    u32 numBones;
    StaticModel* model = static_cast<StaticModel*>(HeapAlloc(sizeof(StaticModel), 0));
    if (model) {
        const bool ready = IsPointer(*reinterpret_cast<u32*>(skeleton));
        if (!ready) {
            ModelSkeletonFix(skeleton, &model->mSkeleton, &numBones);
            ModelGeometryFix(geometry, &model->mGeometry);
            if (textures) fn_7FD34164(lbl_80096200, textures, r8);
        } else {
            model->mSkeleton = skeleton;
            model->mGeometry = geometry;
        }
        model->mCollision = collision;
        if (collision && !ready) ModelCollisionFix(model->mCollision);
        fn_7FD2768C(model, &model->mSkeleton, &model->mGeometry, textures);
    }
    return model;
}

void* ModelFindTexture(ModelHandle handle, const char* name) {
    ModelTextures* textures = fn_7FD25E00(&ModelGet(handle)->mBody);
    if (textures) return fn_7FD4124C(textures, name);
    return nullptr;
}

StaticModel* StaticModelFromPackage(const char* name) {
    StaticModel* model = nullptr;
    ModelPackage* package = PackageFind(name);
    if (package) {
        model = static_cast<StaticModel*>(HeapAlloc(sizeof(StaticModel), 0));
        if (model) {
            model->mCollision = package->mFiles.mCollision;
            model->mGeometry = package->mGeometry;
            fn_7FD2768C(model, &package->mSkeleton, &model->mGeometry, package->mFiles.mTextures);
        }
    }
    return model;
}

void StaticModelDelete(StaticModel* model) {
    if (model) HeapFree(model);
}

bool ModelPrepareAnim(ModelHandle handle, ModelAnim* anim, AnimRange* out) {
    Model* model = ModelGet(handle);
    if (model) {
        ModelPackage* package = model->mPackage;
        out->mAnim = anim;
        if (!IsPointer(reinterpret_cast<u32>(anim->mCurves[0]))) {
            ModelAnimFix(anim, &package->mSkeleton, &out->mStart, &out->mEnd);
        } else {
            out->mStart = anim->mStart;
            out->mEnd = anim->mEnd;
        }
        return true;
    }
    return false;
}

bool ModelAnimRange(ModelHandle handle, const ModelAnim* anim, AnimRange* out) {
    Model* model = ModelGet(handle);
    if (model) {
        out->mStart = anim->mStart;
        out->mEnd = anim->mEnd;
        return true;
    }
    return false;
}

// How far the animation moves its model as a whole.
bool ModelAnimMove(ModelHandle handle, const ModelAnim* anim, Vec3* out, f32 scale) {
    Model* model = ModelGet(handle);
    if (model) {
        const AnimMove* move = anim->mMove;
        if (move) {
            out->x = move->mWay.x * scale;
            out->y = move->mWay.y * scale;
            out->z = move->mWay.z * scale;
        } else {
            VecSet(out, 0.0f, 0.0f, 0.0f);
        }
        return true;
    }
    return false;
}

bool ModelStartAnim(ModelHandle handle, const AnimRange* range, s32 slot) {
    Model* model = ModelGet(handle);
    if (model) {
        AnimSlotStart(&model->mBody, slot, 1.0f, range->mAnim, model->mPoses[slot]);
        AnimSlotRest(&model->mBody, slot);
        return true;
    }
    return false;
}

bool ModelStopAnim(ModelHandle handle, s32 slot) {
    Model* model = ModelGet(handle);
    if (model) {
        AnimSlotStop(&model->mBody, slot);
        return true;
    }
    return false;
}

bool ModelSetAnimWeight(ModelHandle handle, s32 slot, f32 weight) {
    Model* model = ModelGet(handle);
    if (model) {
        AnimSlotSetWeight(&model->mBody, slot, weight);
        return true;
    }
    return false;
}

bool ModelSetX140(ModelHandle handle, const u8* value) {
    Model* model = ModelGet(handle);
    if (model) {
        fn_7FD25C64(&model->mBody, value);
        return true;
    }
    return false;
}

bool ModelSetAnimTime(ModelHandle handle, f32 time, s32 slot) {
    Model* model = ModelGet(handle);
    if (model) {
        AnimSlotSetTime(&model->mBody, slot, time);
        return true;
    }
    return false;
}

// A camera looks along its z axis in the files, against it in the game.
void ModelCamera(ModelHandle handle, s32 index, ModelCameraPose* out) {
    ModelCameraData camera;
    ModelBodyCamera(&ModelGet(handle)->mBody, 0, &camera, index);
    if (camera.mBone) {
        out->mPlace.m[0][3] = camera.mBone->m[0][3];
        out->mPlace.m[1][3] = camera.mBone->m[1][3];
        out->mPlace.m[2][3] = camera.mBone->m[2][3];
        out->mPlace.m[0][1] = camera.mBone->m[0][1];
        out->mPlace.m[1][1] = camera.mBone->m[1][1];
        out->mPlace.m[2][1] = camera.mBone->m[2][1];
        out->mPlace.m[0][0] = -camera.mBone->m[0][0];
        out->mPlace.m[1][0] = -camera.mBone->m[1][0];
        out->mPlace.m[2][0] = -camera.mBone->m[2][0];
        out->mPlace.m[0][2] = -camera.mBone->m[0][2];
        out->mPlace.m[1][2] = -camera.mBone->m[1][2];
        out->mPlace.m[2][2] = -camera.mBone->m[2][2];
    } else {
        fn_7FC8FC80(&out->mPlace);
    }
    out->x30_ = camera.mFov;
    out->x40_ = camera.mAspect;
    out->x3c_ = camera.x10_;
    out->x34_ = camera.x08_;
    out->x38_ = camera.x0c_;
}

void ModelLight(ModelHandle handle, s32 index, ModelLightPose* out) {
    ModelLightData light;
    ModelBodyLight(&ModelGet(handle)->mBody, 0, &light, index);
    out->mColor[0] = light.mColor[0];
    out->mColor[1] = light.mColor[1];
    out->mColor[2] = light.mColor[2];
    out->mRange = light.mRange;
    switch (light.mKind) {
        case 0:
        default:
            out->mKind = ModelLightPose::kNone;
            break;
        case 1:
            out->mKind = ModelLightPose::kDirection;
            VecSet(&out->mDirection.mDir, -light.mBone->m[0][2], -light.mBone->m[1][2], -light.mBone->m[2][2]);
            fn_7FC90D50(&out->mDirection.mDir);
            break;
        case 2:
            out->mKind = ModelLightPose::kPoint;
            VecSet(&out->mPoint.mPos, light.mBone->m[0][3], light.mBone->m[1][3], light.mBone->m[2][3]);
            out->mPoint.mRange = out->mRange;
            break;
        case 3:
            out->mKind = ModelLightPose::kSpot;
            VecSet(&out->mSpot.mDir, -light.mBone->m[0][2], -light.mBone->m[1][2], -light.mBone->m[2][2]);
            fn_7FC90D50(&out->mSpot.mDir);
            VecSet(&out->mSpot.mPos, light.mBone->m[0][3], light.mBone->m[1][3], light.mBone->m[2][3]);
            out->mSpot.mAngle = 57.29578f * light.mAngle;
            out->mSpot.mRange = out->mRange;
            break;
    }
}

f32 ModelAnimFloat(ModelHandle handle, u32 offset, s32 slot) { return AnimSlotFloat(&ModelGet(handle)->mBody, slot, offset); }

u32 ModelAnimWord(ModelHandle handle, u32 offset, s32 slot) { return AnimSlotWord(&ModelGet(handle)->mBody, slot, offset); }

void ModelSetAnimFloat(ModelHandle handle, u32 offset, s32 slot, f32 value) {
    AnimSlotSetFloat(&ModelGet(handle)->mBody, slot, offset, value);
}

bool SceneTrackGet(SceneTrackView* out, const SceneTrackTable* table, s32 index) {
    if (index >= 0 && index < table->mCount) {
        const SceneTrackDef* track = &table->mTracks[index];
        out->x00_ = track->x00_;
        out->x02_ = track->x02_;
        out->mCount = track->mData[0];
        out->mData = track->mData + 1;
        out->mBase = table->mBase + track->mOffset;
        return true;
    }
    return false;
}

bool ModelAnimValues(AnimValues* out, ModelHandle handle) {
    Model* model = ModelGet(handle);
    if (model) {
        s32 count;
        void* tracks = fn_8000ABF4(&model->mBody, &count);
        if (tracks) {
            out->mCount = count;
            out->mTracks = tracks;
            out->mValues = AnimSlotValues(&model->mBody, 0);
            return true;
        }
    }
    return false;
}

static inline void BoneMatrix(Mtx34* out, ModelHandle handle, const Mtx34* place, s32 bone) {
    Model* model = ModelGet(handle);
    if (place != out) {
        ModelBodyBone(&model->mBody, out, place, bone);
    } else {
        Mtx34 m;
        ModelBodyBone(&model->mBody, &m, place, bone);
        MemCopy(out, &m, sizeof(m));
    }
}

void ModelBone(Mtx34* out, ModelHandle handle, const Mtx34* place, s32 bone) { BoneMatrix(out, handle, place, bone); }

void ModelBoneUnscaled(Mtx34* out, ModelHandle handle, const Mtx34* place, s32 bone) {
    Model* model = ModelGet(handle);
    if (place != out) {
        ModelBodyBone(&model->mBody, out, place, bone);
        MtxRemoveScale(out, out);
    } else {
        Mtx34 m;
        ModelBodyBone(&model->mBody, &m, place, bone);
        MtxRemoveScale(out, &m);
    }
}

void ModelBonePlace(Placement* out, ModelHandle handle, const Placement* place, s32 bone) {
    Mtx34 m;
    Mtx34 from;
    PlacementMatrix(place, &from);
    BoneMatrix(&m, handle, &from, bone);
    PlacementFromScaledMatrix(out, &m);
    VecSet(&out->x30_, 0.0f, 0.0f, 0.0f);
    out->x3c_ = 0.0f;
}

void ModelBonePos(Vec3* out, ModelHandle handle, const Placement* place, s32 bone) {
    Mtx34 m;
    Mtx34 from;
    PlacementMatrix(place, &from);
    BoneMatrix(&m, handle, &from, bone);
    VecSet(out, m.m[0][3], m.m[1][3], m.m[2][3]);
}

void ModelsSetCamera(Camera* camera) { gModels.mCamera = camera; }

static inline void SetProjection() {
    Mtx44 projection;
    MTXPerspective(&projection, gModels.mCamera->mFovY, gModels.mCamera->mAspect, gModels.mCamera->mNear, gModels.mCamera->mFar);
    fn_7FD27EB0(&projection, gModels.mCamera->mNear, gModels.mCamera->mFar);
}

void ModelsSetProjection() { SetProjection(); }

void ModelsFrameBegin() {
    ShadowPoolReset(gModels.mShadows);
    ReflectionPoolReset(gModels.mReflections);
    SetProjection();
    fn_7FD27E00();
}

void ModelsFrameEnd() {
    fn_7FD27E34();
    gModels.mCamera = nullptr;
}

void ModelsFlush() {
    fn_7FD24240();
    fn_7FD24234();
}

void ModelPoseFor(void* user, ModelHandle handle) {
    Model* model = ModelGet(handle);
    gModels.mUser = user;
    fn_7FD24EF4(&model->mBody);
    model->mSphereReady = false;
}

void ModelPose(ModelHandle handle) {
    Model* model = ModelGet(handle);
    fn_7FD24EF4(&model->mBody);
    model->mSphereReady = false;
}

void ModelBeforeVertices(u32 r3, u32 r4, u32 r5, Model* model) {
    ModelDrawPart part;
    part.mWhat = 0;
    part.mWhen = 0;
    part.x0c_ = r3;
    part.x10_ = r4;
    part.x08_ = r5;
    model->mCallbacks[0][0](gModels.mUser, &part);
}

void ModelAfterVertices(u32 r3, u32 r4, u32 r5, Model* model) {
    ModelDrawPart part;
    part.mWhat = 0;
    part.mWhen = 1;
    part.x0c_ = r3;
    part.x10_ = r4;
    part.x08_ = r5;
    model->mCallbacks[0][1](gModels.mUser, &part);
}

void ModelBeforeMaterial(u32 r3, u32 r4, u32 r5, Model* model) {
    ModelDrawPart part;
    part.mWhat = 1;
    part.mWhen = 0;
    part.x0c_ = r3;
    part.x10_ = r4;
    part.x08_ = r5;
    model->mCallbacks[1][0](gModels.mUser, &part);
}

void ModelAfterMaterial(u32 r3, u32 r4, u32 r5, Model* model) {
    ModelDrawPart part;
    part.mWhat = 1;
    part.mWhen = 1;
    part.x0c_ = r3;
    part.x10_ = r4;
    part.x08_ = r5;
    model->mCallbacks[1][1](gModels.mUser, &part);
}

void ModelSetCallback(ModelHandle handle, s32 what, s32 when, ModelCallback callback) {
    Model* model = ModelGet(handle);
    switch (what) {
        case 0:
            switch (when) {
                case 0:
                    ModelBodySetTrackCallback(&model->mBody, ModelBeforeVertices, true, model);
                    model->mCallbacks[0][0] = callback;
                    break;
                case 1:
                    ModelBodySetTrackCallback(&model->mBody, ModelAfterVertices, false, model);
                    model->mCallbacks[0][1] = callback;
                    break;
            }
            break;
        case 1:
            switch (when) {
                case 0:
                    ModelBodySetJointCallback(&model->mBody, ModelBeforeMaterial, true, model);
                    model->mCallbacks[1][0] = callback;
                    break;
                case 1:
                    ModelBodySetJointCallback(&model->mBody, ModelAfterMaterial, false, model);
                    model->mCallbacks[1][1] = callback;
                    break;
            }
            break;
    }
}

f32 ModelDepth(ModelHandle handle) {
    Model* model = ModelGet(handle);
    if (model) return model->mDepth;
    return 0.0f;
}

bool ModelDraw(ModelHandle handle, s32 pass, const Mtx34* place, u32 flags, f32 f1) {
    Mtx34 m;
    Model* model = ModelGet(handle);
    flags |= model->mFlags;
    const ObjectSphere* sphere = ModelWorldSphere(place, model, nullptr);
    if (pass == 0) {
        Vec3 pos;
        if (sphere) {
            fn_7FC8F9F0(&pos, &gModels.mCamera->mWorld, &sphere->mCenter);
        } else {
            VecSet(&pos, place->m[0][3], place->m[1][3], place->m[2][3]);
            fn_7FC8F9F0(&pos, &gModels.mCamera->mWorld, &pos);
        }
        model->mDepth = -pos.z;
    }
    if (!(flags & kDrawAlways) && sphere && !CameraSeesSphere(sphere, gModels.mCamera)) return false;

    fn_7FC90610(&m, &gModels.mCamera->mWorld, place);
    u32 detail;
    if (flags & kDrawFullDetail)
        detail = 0;
    else if (flags & kDrawLowDetail)
        detail = 0x1F;
    else
        detail = ModelDetailBits(model->mDepth, model->mPackage->mSphere.mRadius);
    if (flags & kDrawX100000) detail |= 0x20;
    const u32 low = flags & 0xFFFF;
    Shadow* shadow = flags & kDrawNoShadow ? nullptr : model->mShadow;
    u32 mode;
    if (flags & kDrawMode3)
        mode = 3;
    else if (flags & kDrawMode4)
        mode = 4;
    else
        mode = 0;
    switch (pass) {
        case 0:
            fn_7FD25E08(&model->mBody, &m, false, low, model->mDepth, shadow, detail, mode, f1);
            break;
        case 1:
            fn_7FD25E08(&model->mBody, &m, true, low, model->mDepth, shadow, detail, mode, f1);
            break;
    }
    return true;
}

// Turned like one thing, at the place of another; it is always drawn.
bool ModelDrawAt(ModelHandle handle, s32 pass, const Mtx34* turn, const Vec3* pos, u32 flags) {
    Model* model = ModelGet(handle);
    Vec3 at;
    Mtx34 m;
    fn_7FC8FBEC(&at, &gModels.mCamera->mWorld, pos);
    fn_7FC90610(&m, &gModels.mCamera->mWorld, turn);
    m.m[0][3] = at.x;
    m.m[1][3] = at.y;
    m.m[2][3] = at.z;
    flags |= model->mFlags;
    model->mDepth = -at.z;
    u32 detail;
    if (flags & (kDrawFullDetail | kDrawBestDetail))
        detail = 0;
    else
        detail = ModelDetailBits(model->mDepth, model->mPackage->mSphere.mRadius);
    if (flags & kDrawX100000) detail |= 0x20;
    const u32 low = flags & 0xFFFF;
    u32 mode;
    if (flags & kDrawMode3)
        mode = 3;
    else if (flags & kDrawMode4)
        mode = 4;
    else
        mode = 0;
    switch (pass) {
        case 0:
            fn_7FD25E08(&model->mBody, &m, false, low, model->mDepth, model->mShadow, detail, mode, 0.0f);
            break;
        case 1:
            fn_7FD25E08(&model->mBody, &m, true, low, model->mDepth, model->mShadow, detail, mode, 0.0f);
            break;
    }
    return true;
}

// `place` is already seen from the camera.
void StaticModelDraw(void* handle, const Mtx34* place, s32 pass, u32 flags) {
    const u32 low = flags & 0xFFFF;
    StaticModel* model = static_cast<StaticModel*>(handle);
    u32 detail;
    if (flags & (kDrawFullDetail | kDrawBestDetail))
        detail = 0;
    else
        detail = ModelDetailBits(-place->m[2][3], fn_7FD27DA0(model));
    if (flags & kDrawX100000) detail |= 0x20;
    switch (pass) {
        case 0: fn_7FD276CC(model, place, false, low, detail); break;
        case 1: fn_7FD276CC(model, place, true, low, detail); break;
    }
}

bool fn_7FC12220(StaticModel* model) { return fn_7FD27CA0(model); }

void fn_7FC12240(StaticModel* model) { fn_7FD27D40(model); }

ModelCollision* ModelGetCollision(ModelHandle handle) {
    Model* model = ModelGet(handle);
    if (model) return model->mPackage->mFiles.mCollision;
    return nullptr;
}

ModelCollision* StaticModelCollision(StaticModel* model) {
    if (model) return model->mCollision;
    return nullptr;
}

const Mtx34* ModelBoneInModel(ModelHandle handle, s32 bone, Mtx34* copy) {
    const Mtx34* m = &ModelGet(handle)->mBones[bone];
    if (copy) {
        *copy = *m;
        return copy;
    }
    return m;
}

s32 ModelBoneList(u16* out, s32 max, ModelHandle handle, u16 bone) {
    Model* model = ModelGet(handle);
    if (model) {
        u16 bones[128];
        s32 count = 128;
        if (fn_7FD25C6C(&model->mBody, bones, &count, bone)) {
            const s32 n = max < count ? max : count;
            for (int i = 0; i < n; i++) out[i] = bones[n - i - 1];
            return count;
        }
    }
    return 0;
}

ModelBody* ModelGetBody(ModelHandle handle) {
    Model* model = ModelGet(handle);
    if (model) return &model->mBody;
    return nullptr;
}

// The sphere in the model, where its bone has taken it.
static inline bool LocalSphere(Model* model, ObjectSphere* out) {
    out->mRadius = model->mPackage->mSphere.mRadius;
    if (model->mPackage->mSphereBone > 0)
        fn_7FC8F9F0(&out->mCenter, &model->mBones[model->mPackage->mSphereBone - 1], &model->mPackage->mSphere.mCenter);
    else
        out->mCenter = model->mPackage->mSphere.mCenter;
    return true;
}

static inline bool BodySphere(Model* model, ObjectSphere* out) {
    if (model->mPackage->mSphereBone == -1) {
        *out = model->mPackage->mSphere;
        return true;
    }
    return LocalSphere(model, out);
}

bool ModelLocalSphere(ModelHandle handle, ObjectSphere* out) { return BodySphere(ModelGet(handle), out); }

bool StaticModelSphere(StaticModel* model, ObjectSphere* out) {
    const ObjectSphere* sphere = fn_7FD27DB4(model);
    if (sphere) {
        out->mCenter = sphere->mCenter;
        out->mRadius = sphere->mRadius;
        return true;
    }
    return false;
}

static inline void PlaceSphere(ObjectSphere* out, const Mtx34* place, const ObjectSphere* sphere) {
    out->mRadius = sphere->mRadius;
    fn_7FC8F9F0(&out->mCenter, place, &sphere->mCenter);
}

ObjectSphere* ModelWorldSphere(const Mtx34* place, Model* model, ObjectSphere* out) {
    if (!model->mSphereReady) {
        if (model->mPackage->mSphereBone == -1) {
            PlaceSphere(&model->mSphere, place, &model->mPackage->mSphere);
            model->mSphereReady = true;
        } else {
            LocalSphere(model, &model->mSphere);
            fn_7FC8F9F0(&model->mSphere.mCenter, place, &model->mSphere.mCenter);
            model->mSphereReady = true;
        }
    }
    if (out) *out = model->mSphere;
    return &model->mSphere;
}

ObjectSphere* ModelSphereAt(const Placement* place, ModelHandle handle, ObjectSphere* out) {
    Model* model = ModelGet(handle);
    Mtx34 m;
    PlacementMatrix(place, &m);
    return ModelWorldSphere(&m, model, out);
}

bool ModelTurnedBox(ModelHandle handle, Mtx34* place, Vec3* half) {
    const Vec3* box = fn_7FD268C4(&ModelGet(handle)->mBody);
    if (box) {
        Vec3 axis;
        place->m[0][3] = box[0].x;
        place->m[1][3] = box[0].y;
        place->m[2][3] = box[0].z;
        half->x = fn_7FC90DE4(&axis, &box[1]);
        place->m[0][0] = axis.x;
        place->m[1][0] = axis.y;
        place->m[2][0] = axis.z;
        half->y = fn_7FC90DE4(&axis, &box[2]);
        place->m[0][1] = axis.x;
        place->m[1][1] = axis.y;
        place->m[2][1] = axis.z;
        half->z = fn_7FC90DE4(&axis, &box[3]);
        place->m[0][2] = axis.x;
        place->m[1][2] = axis.y;
        place->m[2][2] = axis.z;
        return true;
    }
    return false;
}

bool ModelBox(ModelHandle handle, ModelCorners* out) {
    const ModelCorners* box = fn_7FD268D4(&ModelGet(handle)->mBody);
    if (box) {
        out->mMin = box->mMin;
        out->mMax = box->mMax;
        return true;
    }
    return false;
}

bool StaticModelBox(StaticModel* model, ModelCorners* out) {
    const ModelCorners* box = fn_7FD27DC4(model);
    if (box) {
        out->mMin = box->mMin;
        out->mMax = box->mMax;
        return true;
    }
    return false;
}

void ModelMoved(ModelHandle handle) {
    Model* model = ModelGet(handle);
    if (model) model->mSphereReady = false;
}

static inline f32 Beyond(f32 along, f32 distance) { return along - distance; }

static inline f32 PlaneDist(const Camera* camera, s32 plane, const Vec3* pos) {
    return Beyond(VecDot(&camera->mPlanes[plane], pos), camera->mPlaneDists[plane]);
}

bool CameraSeesSphere(const ObjectSphere* sphere, const Camera* camera) {
    if (sphere) {
        if (PlaneDist(camera, 0, &sphere->mCenter) >= sphere->mRadius) return false;
        if (PlaneDist(camera, 1, &sphere->mCenter) >= sphere->mRadius) return false;
        if (PlaneDist(camera, 2, &sphere->mCenter) >= sphere->mRadius) return false;
        if (PlaneDist(camera, 3, &sphere->mCenter) >= sphere->mRadius) return false;
        if (PlaneDist(camera, 4, &sphere->mCenter) >= sphere->mRadius) return false;
    }
    return true;
}

bool CameraSeesPoint(f32 radius, const Vec3* pos, const Camera* camera) {
    if (PlaneDist(camera, 0, pos) >= radius) return false;
    if (PlaneDist(camera, 1, pos) >= radius) return false;
    if (PlaneDist(camera, 2, pos) >= radius) return false;
    if (PlaneDist(camera, 3, pos) >= radius) return false;
    if (PlaneDist(camera, 4, pos) >= radius) return false;
    return true;
}

void ModelSetReflects(ModelHandle handle) {
    if (fn_7FC0824C()) {
        Model* model;
        if ((model = ModelGet(handle))) model->mReflects = true;
    }
}

// Asks for a reflection in the water while the camera is near.
void ModelReflect(ModelHandle handle, const Mtx34* place) {
    const ObjectSphere* sphere;
    Model* model = ModelGet(handle);
    if (model->mReflects && gModels.mReflections) {
        sphere = ModelWorldSphere(place, model, nullptr);
        const f32 dist = fn_7FC90B08(&sphere->mCenter, fn_7FD33C50(lbl_80096200));
        const f32 limit = 70.0f * FClamp(sphere->mRadius, 1.0f, 100.0f);
        if (dist < limit) {
            u8 r2c;
            f32 f28;
            Vec3 pos;
            Vec3 normal;
            f32 strength = fn_7FD31738(&sphere->mCenter, &pos, &f28, &normal, &r2c, sphere->mRadius);
            if (strength > 0.0f) {
                const f32 far = dist / limit;
                if (far > 0.8f) {
                    const f32 fade = 5.0f * (far - 0.8f);
                    strength *= 1.0f - fade;
                }
                if (strength > 0.0f)
                    ReflectionPoolAsk(model, place, sphere, &pos, &normal, sphere->mRadius, f28, strength, dist, r2c);
            }
        }
    }
}

ReflectionPool* ReflectionPoolNew(u32 count, u16 size, u32 count2, u16 size2) {
    u32 i;
    ReflectionPool* pool = static_cast<ReflectionPool*>(HeapAlloc(sizeof(ReflectionPool), 0));
    for (i = 0; i < count; i++) pool->mSides[0].mItems[i] = fn_7FD3156C(size, nullptr);
    for (i = 0; i < count2; i++) pool->mSides[1].mItems[i] = fn_7FD3156C(size2, nullptr);
    pool->mSides[0].mCount = count;
    pool->mSides[0].mUsed = 0;
    pool->mSides[1].mCount = count2;
    pool->mSides[1].mUsed = 0;
    return pool;
}

void ReflectionPoolDelete(ReflectionPool* pool) {
    if (pool) {
        u32 i;
        for (i = 0; i < pool->mSides[0].mCount; i++) fn_7FD31660(pool->mSides[0].mItems[i]);
        for (i = 0; i < pool->mSides[1].mCount; i++) fn_7FD31660(pool->mSides[1].mItems[i]);
        HeapFree(pool);
    }
}

void ReflectionPoolReset(ReflectionPool* pool) {
    if (pool) {
        pool->mSides[0].mUsed = 0;
        pool->mSides[1].mUsed = 0;
        pool->mRequests.mCount = 0;
    }
}

void ReflectionPoolAsk(Model* model, const Mtx34* place, const ObjectSphere* sphere, const Vec3* pos, const Vec3* normal,
                  f32 radius, f32 f2, f32 strength, f32 dist, u8 r8) {
    ReflectionPool* pool = gModels.mReflections;
    const u32 index = pool->mRequests.mCount;
    PoolRequests<ReflectionRequest, ReflectionPool::kMaxRequests>* requests = &pool->mRequests;
    if (index < ReflectionPool::kMaxRequests) {
        ReflectionRequest* request = &pool->mRequests.mItems[index];
        requests->mCount = index + 1;
        request->mModel = model;
        request->mPlace = *place;
        request->mSphere = sphere;
        request->mRadius = radius;
        request->mPos = *pos;
        request->mNormal = *normal;
        request->x5c_ = f2;
        request->mStrength = strength;
        request->mDist = dist;
        request->x60_ = r8;
    }
}

static inline Reflection* ReflectionPoolTake(ReflectionPool* pool, Model* model) {
    Reflection* reflection = nullptr;
    if (pool->mSides[0].mUsed < pool->mSides[0].mCount) reflection = pool->mSides[0].mItems[pool->mSides[0].mUsed++];
    if (!reflection && pool->mSides[1].mUsed < pool->mSides[1].mCount)
        reflection = pool->mSides[1].mItems[pool->mSides[1].mUsed++];
    if (reflection) fn_7FD319A0(reflection, &model->mBody);
    return reflection;
}

void ReflectionPoolUpdate() {
    ReflectionPool* pool = gModels.mReflections;
    if (pool) {
        u8 a;
        u8 order[ReflectionPool::kMaxRequests];
        int i, j;
        for (i = 0; i < pool->mRequests.mCount; i++) order[i] = i;
        const ReflectionRequest* items = pool->mRequests.mItems;
        for (i = 0; i < pool->mRequests.mCount; i++) {
            for (j = i + 1; j < pool->mRequests.mCount; j++) {
                if (items[order[i]].mDist > items[order[j]].mDist) {
                    a = order[i];
                    order[i] = order[j];
                    order[j] = a;
                }
            }
        }
        for (i = 0; i < pool->mRequests.mCount; i++) {
            ReflectionRequest* request = &pool->mRequests.mItems[order[i]];
            Reflection* reflection = ReflectionPoolTake(pool, request->mModel);
            if (reflection) {
                fn_7FD319A8(reflection, &request->mPlace, request->mSphere, 4, &request->mNormal, request->mRadius, request->x60_);
                fn_7FD316A0(reflection, &request->mPos, fn_7FC080D8(), request->x5c_, request->mStrength);
            }
        }
    }
}

void ModelSetShadow(ModelHandle handle, u16 size, u32 flags) {
    Model* model = ModelGet(handle);
    if (model) {
        if (!(flags & kShadowShared ? true : false)) model->mShadow = ShadowNew(size, &model->mBody);
        model->mShadowFlags = flags;
    }
}

// Draws the model's shadow for this frame, or asks for a shared one.
void ModelShadow(ModelHandle handle, const Mtx34* place, u8 always, f32 scale) {
    bool near;
    const ObjectSphere* sphere;
    Model* model = ModelGet(handle);
    sphere = ModelWorldSphere(place, model, nullptr);
    const f32 size = sphere->mRadius * scale;
    f32 b, a;
    RayHit ground;
    const f32 dist = ShadowFindGround(sphere, &ground, &a, &b, size);
    near = dist < 1.0f;
    if (always || near) {
        u32 flags = 0;
        if (model->mShadowFlags & kShadowShared) {
            f32 limit, depth;
            depth = model->mDepth - model->mPackage->mSphere.mRadius;
            limit = 150.0f * FClamp(0.125f * size, 1.0f, 15.0f);
            if (depth < limit || near) {
                if (depth >= limit || (model->mShadowFlags & kShadowSmall)) flags |= 2;
                if (depth >= 0.5f * limit && (dist > 0.4f || !near)) flags |= 1;
                if (model->mShadowFlags & kShadowSimple) flags |= 1;
                const f32 far = FClamp(depth / limit, 0.0f, 1.0f);
                f32 strength;
                if (far > 0.9f)
                    strength = 1.0f - 10.0f * (far - 0.9f);
                else
                    strength = 1.0f;
                strength = FClamp(strength, 0.0f, 1.0f);
                if (u32(gGame.mFrame) > 2)
                    ShadowPoolAsk(model, place, flags, sphere, &ground.mSpot, size, dist, a, ground.mPart, b, strength);
            } else {
                model->mShadow = nullptr;
            }
        } else {
            const u32 mode = model->mShadowFlags & kShadowMode2 ? 2 : 1;
            u32 kind = 0;
            if (model->mShadowFlags & kShadowDetailed) kind = 1;
            if (model->mShadowFlags & kShadowMode3) kind = 3;
            ShadowDraw(model->mShadow, place, sphere, mode, kind, size, 1.0f);
            if (near) ShadowOnGround(model->mShadow, &ground.mSpot, a, ground.mPart, b);
        }
    }
}

ShadowPool* ShadowPoolNew(u32 count, u16 size, u32 count2, u16 size2) {
    u32 i;
    ShadowPool* pool = static_cast<ShadowPool*>(HeapAlloc(sizeof(ShadowPool), 0));
    for (i = 0; i < count; i++) pool->mSides[0].mItems[i] = ShadowNew(size, nullptr);
    for (i = 0; i < count2; i++) pool->mSides[1].mItems[i] = ShadowNew(size2, nullptr);
    pool->mSides[0].mCount = count;
    pool->mSides[0].mUsed = 0;
    pool->mSides[1].mCount = count2;
    pool->mSides[1].mUsed = 0;
    return pool;
}

void ShadowPoolDelete(ShadowPool* pool) {
    u32 i;
    for (i = 0; i < pool->mSides[0].mCount; i++) ShadowDelete(pool->mSides[0].mItems[i]);
    for (i = 0; i < pool->mSides[1].mCount; i++) ShadowDelete(pool->mSides[1].mItems[i]);
    HeapFree(pool);
}

void ShadowPoolReset(ShadowPool* pool) {
    pool->mSides[0].mUsed = 0;
    pool->mSides[1].mUsed = 0;
    pool->mRequests.mCount = 0;
}

void ShadowPoolAsk(Model* model, const Mtx34* place, u32 flags, const ObjectSphere* sphere, const Vec3* ground, f32 size,
                   f32 dist, f32 f3, f32 f4, f32 f5, f32 strength) {
    ShadowPool* pool = gModels.mShadows;
    const u32 index = pool->mRequests.mCount;
    PoolRequests<ShadowRequest, ShadowPool::kMaxRequests>* requests = &pool->mRequests;
    if (index < ShadowPool::kMaxRequests) {
        ShadowRequest* request = &pool->mRequests.mItems[index];
        requests->mCount = index + 1;
        request->mModel = model;
        request->mPlace = *place;
        request->mFlags = flags;
        request->mSphere = sphere;
        request->mSize = size;
        request->mStrength = strength;
        request->mDist = dist;
        if (dist < 1.0f) {
            request->mGround = *ground;
            request->x50_ = f3;
            request->x54_ = f4;
            request->x58_ = f5;
        }
    }
}

static inline Shadow* ShadowPoolTake(ShadowPool* pool, u32 flags, Model* model) {
    const bool first = !(flags & 2 ? true : false);
    Shadow* shadow = nullptr;
    if (!(flags & 1) && pool->mSides[0].mUsed < pool->mSides[0].mCount)
        shadow = pool->mSides[0].mItems[pool->mSides[0].mUsed++];
    if (!shadow && pool->mSides[1].mUsed < pool->mSides[1].mCount)
        shadow = pool->mSides[1].mItems[pool->mSides[1].mUsed++];
    if (!shadow && pool->mSides[0].mUsed < pool->mSides[0].mCount)
        shadow = pool->mSides[0].mItems[pool->mSides[0].mUsed++];
    if (shadow) {
        ShadowSetModel(shadow, &model->mBody);
        shadow->mKeepsDepth = first;
    }
    return shadow;
}

void ShadowPoolUpdate() {
    ShadowPool* pool = gModels.mShadows;
    u8 a;
    u8 order[ShadowPool::kMaxRequests + 1];
    int i, j;
    for (i = 0; i < pool->mRequests.mCount; i++) order[i] = i;
    const ShadowRequest* items = pool->mRequests.mItems;
    for (i = 0; i < pool->mRequests.mCount; i++) {
        for (j = i + 1; j < pool->mRequests.mCount; j++) {
            if (items[order[i]].mDist > items[order[j]].mDist) {
                    a = order[i];
                    order[i] = order[j];
                    order[j] = a;
            }
        }
    }
    for (i = 0; i < pool->mRequests.mCount; i++) {
        ShadowRequest* request = &pool->mRequests.mItems[order[i]];
        Shadow* shadow = ShadowPoolTake(pool, request->mFlags, request->mModel);
        if (shadow) {
            const u8 shadowFlags = request->mModel->mShadowFlags;
            const u32 mode = shadowFlags & kShadowMode2 ? 2 : 1;
            u32 kind = 0;
            if (shadowFlags & kShadowDetailed) kind = 1;
            if (shadowFlags & kShadowMode3) kind = 3;
            ShadowDraw(shadow, &request->mPlace, request->mSphere, mode, kind, request->mSize, request->mStrength);
            request->mModel->mShadow = shadow;
            if (request->mDist < 1.0f) ShadowOnGround(shadow, &request->mGround, request->x50_, request->x54_, request->x58_);
        } else {
            request->mModel->mShadow = nullptr;
        }
    }
}
