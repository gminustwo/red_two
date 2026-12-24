#pragma once

#include "Engine/Camera.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Sdk/GX.hpp"
#include "System/IndexList.hpp"
#include "System/Thread.hpp"
#include "types.h"

// Models by name. A package is a model's files in memory; any number of instances, known by their handles, share it.
// The game's own prefix here is "opkg", from two of its messages. The source file goes on to 0x7FC14850.

struct ModelCorners {
    Vec3 mMin;
    Vec3 mMax;
};

// The files of a model, by their extensions. Offsets in them become pointers when they are first used.
struct RestTrack;                   // see Engine/ModelAnim.hpp, like the next ones
struct RestJoint;
struct RestCamera;
struct RestLight;
struct KeyTrack;
struct KeyCursor;
struct CameraTrack;
struct LightTrack;
struct ModelSkeleton {              // .su
    struct Item18 {                 // unknown, like the others
        u32 x00_;
        void* x04_;
    };
    struct Item50 {
        u32 x00_;
        void* x04_;
        u32 x08_;
    };
    struct Item58 {
        void* x00_;
        u32 x04_;
    };

    void* x00_;
    u8* mCode;                      // +0x04: PowerPC code that works out the poses, a guess
    u32 mCodeSize;
    u32* mCodeWords;                // +0x0C: where the code has addresses in itself
    u32 mNumCodeWords;              // +0x10
    u32 mNum18;                     // +0x14
    Item18* x18_;
    u32 mNumBones;                  // +0x1C
    u32 mNumCurves;                 // the counts of what a pose is made of
    u32 mValuesSize;
    void* mValues;                  // +0x28: how they are without an animation, like the next ones
    u32 mNumTracks;
    RestTrack* mTracks;             // +0x30
    u32 mNumJoints;
    RestJoint* mJoints;             // +0x38
    u32 mNumCameras;
    RestCamera* mCameras;           // +0x40
    u32 mNumLights;
    RestLight* mLights;             // +0x48
    u32 mNum50;                     // +0x4C
    Item50* x50_;
    u32 mNum58;                     // +0x54
    Item58* x58_;
};
CHECK_OFFSETOF(ModelSkeleton, x58_, 0x58);
struct ModelGeometry;               // .ge
struct ModelTextures;               // .si

// Shapes to hit, one after another; the length of each depends on its kind.
struct ModelShape {
    enum { kBox = 0, kSphere = 2 };

    u8 x00_;
    u8 mKind;
    u8 x02_[2];
    union {
        struct {
            Vec3 mHalf;             // half its size
            Vec3 mMiddle;
            Vec3 mAxes[3];
        } mBox;
        ObjectSphere mSphere;
    };                              // +0x04
};
struct ModelShapeList {
    u16 mCount;
    ModelShape* mFirst;
};
// Polygons of a collision file, one after another.
struct ModelPolygon {
    u8 mKind;                       // 0: only points; 3: three numbers for each corner; others: two
    u8 mCount;                      // corners
    u16 mNormal;
    u8 x04_[4];
    u16 mPoints[2];                 // the first number of each corner is its point; as many as there are
};
struct ModelPolygonList {
    u32 mCount;
    ModelPolygon mFirst;
};
struct ModelShapeNode {
    ModelShapeNode* mChildren[8];
    ModelShapeList mShapes;         // +0x20: no children if there are any
    ModelPolygonList mPolygons;     // +0x28
};
CHECK_OFFSETOF(ModelShapeNode, mShapes, 0x20);
struct ModelHitPart {
    u16 mBone;                      // counted from 1, 0 for none
    u8* mTree;                      // +0x04: 0x18 bytes, then the root
};
struct ModelHitTree {               // what mTree points at
    Vec3 mMin;
    Vec3 mMax;
    ModelShapeNode mRoot;           // +0x18
};
struct ModelHitParts {
    u32 mCount;
    ModelHitPart mParts[1];
};
struct ModelCollision {             // .cl
    Vec3* mPoints;
    Vec3* mNormals;
    void* x08_;
    void* x0c_;
    void* x10_;
    void* x14_;
    u8 x18_[4];
    u32 mVersion;                   // +0x1C: and how many lists of parts follow
    ModelHitParts* mParts;          // +0x20: the ones used when the next two are empty
    ModelHitParts* x24_;
    ModelHitParts* x28_;
    ModelHitParts* mHitParts;       // +0x2C: from version 4 on
};
CHECK_OFFSETOF(ModelCollision, mHitParts, 0x2C);

struct ModelFiles {
    ModelSkeleton* mSkeleton;
    ModelGeometry* mGeometry;
    ModelTextures* mTextures;
    ModelCollision* mCollision;
};

struct ModelPackage {
    enum { kNameSize = 0x20 };

    char mName[kNameSize];
    ModelPackage* mNext;            // +0x20: in the list of those in use or the free ones
    ModelPackage* mPrev;            // +0x24
    s16 mNumModels;                 // +0x28
    bool mStatic;                   // +0x2A: the files belong to somebody else
    ModelFiles mFiles;              // +0x2C
    void* x3c_;                     // made for the first model that wants it, see ModelMakeWireFrame
    s16 x40_;                       // counts those that do
    ModelSkeleton* mSkeleton;       // +0x44: these two are what the models point at
    ModelGeometry* mGeometry;       // +0x48
    u32 mNumBones;                  // +0x4C
    u32 mPoseSize;                  // +0x50
    ObjectSphere mSphere;           // +0x54
    s32 mSphereBone;                // +0x64: it moves with this one, counted from 1; 0 for none, -1 for the skeleton's
};
CHECK_OFFSETOF(ModelPackage, mFiles, 0x2C);
CHECK_OFFSETOF(ModelPackage, mSphere, 0x54);
CHECK_SIZEOF(ModelPackage, 0x68);

// An animation in a model file; the other half of what Game/Craft.hpp names.
struct AnimMove {
    u8 x00_[4];
    Vec3 mWay;                      // from its start to its end
};
struct ModelAnim {
    AnimMove* mMove;                // or null
    f32 mStart;
    f32 mEnd;
    KeyTrack* mCurves[1];           // +0x0C: as many as the skeleton has; offsets until the animation is prepared
};

struct ModelBody;
struct Shadow {                     // see Engine/Shadow.hpp
    u16 mSize;                      // of the texture, in pixels
    GXTexObj mTexture;              // +0x04
    void* mPixels;                  // +0x24
    u32 mDrawFlags;                 // +0x28: what the renderer leaves out of a model's shadow, a guess
    f32 mRadius;                    // +0x2C
    Mtx34 mMatrices[2];             // +0x30: from the camera's space to the texture; the second a little narrower
    Mtx34 mDepth;                   // +0x90: from the camera's space to how far it is from the sun, 0 to 1
    bool mIsNew;                    // +0xC0: has not been drawn for this model yet
    Vec3 mAxes[3];                  // +0xC4: how the model was turned the last time
    ModelBody* mBody;               // +0xE8
    GXColor mColor;                 // +0xEC: only its alpha is set
    bool mKeepsDepth;               // +0xF0: mDepth is worked out; not if the shadow was asked for with flag 2
    u8 mStrength;                   // +0xF1
    u8 xf2_[2];
};
CHECK_OFFSETOF(Shadow, mDepth, 0x90);
CHECK_OFFSETOF(Shadow, mAxes, 0xC4);
CHECK_SIZEOF(Shadow, 0xF4);
struct Reflection;
struct FlatShadow;                  // see Engine/FlatShadow.hpp

struct ModelColor {
    u8 r, g, b, a;
};

// What an animation knows of a bone; the skeleton file has the same with the number of the angles' order behind it.
struct BoneTrack {
    Vec3 mScalePivot;               // these are Maya's names, by what is done with them
    Vec3 mScale;                    // +0x0C
    Vec3 mScalePivotMove;           // +0x18
    Vec3 mRotatePivot;              // +0x24
    Vec4 mRotateAxis;               // +0x30: a rotation before that of the angles
    Vec3 mAngles;                   // +0x40: radians
    Vec3 mRotatePivotMove;          // +0x4C
    Vec3 mMove;                     // +0x58
};
CHECK_SIZEOF(BoneTrack, 0x64);
struct JointTrack {
    Vec3 mScale;
    Vec4 mRotateAxis;               // +0x0C
    Vec3 mAngles;                   // +0x1C
    Vec4 mOrient;                   // +0x28: a rotation after that of the angles
    Vec3 mParentScale;              // +0x38: taken back
    Vec3 mMove;                     // +0x44
};
CHECK_SIZEOF(JointTrack, 0x50);

struct AnimSlot {
    BoneTrack* mTracks;
    JointTrack* mJoints;            // +0x04
    KeyCursor* mCursors;            // one for each curve
    CameraTrack* mCameras;
    LightTrack* mLights;            // +0x10
    void* mValues;                  // the values of ModelAnimFloat and its like
    const f32* mJointWeights;       // +0x18: null for mWeight only, like the next one
    const f32* mTrackWeights;       // +0x1C
    const ModelAnim* mAnim;         // +0x20
    f32 mWeight;                    // +0x24
};
CHECK_SIZEOF(AnimSlot, 0x28);

// May change a bone's matrix, before or after it is worked out. true: it stays as it is, not turned with its parent's.
typedef bool (*BoneCallback)(Mtx34* local, u16 number, const Mtx34* parent, void* user);

// The renderer's and the animation player's part of a model.
struct ModelBody {
    enum { kNumSlots = 8, kNumPasses = 5 };

    AnimSlot mSlots[kNumSlots];
    const u8* x140_;                // the order the slots are mixed in; null for that of their numbers
    u8* x144_;                      // a texture is at +0x50 of it
    ModelSkeleton** mSkeleton;      // +0x148
    Mtx34* mBones;                  // +0x14C: where they are in the model
    ModelGeometry** mGeometry;      // +0x150
    f32 x154_;                      // what the levels of detail go by: see fn_7FD25E08
    u8* mMatrices[kNumPasses];      // +0x158: BoneMatrices of the frame's memory, for the camera and what else it is drawn for
    u32 mMatrixFrames[kNumPasses];  // +0x16C: and when they were made
    u16 mMatrixSize;                // +0x180
    u8 mMatricesPerBuffer;          // +0x182: see ModelScratch
    u8 mActiveSlots;                // +0x183: a bit for each
    u8 mNumActiveSlots;             // +0x184
    bool x185_;                     // it moved since its shadow was drawn, a guess
    ModelColor mColor;              // +0x186
    BoneCallback mBeforeTrack;      // +0x18C: these are for the bones of BoneTracks
    BoneCallback mAfterTrack;
    void* mBeforeTrackUser;         // +0x194
    void* mAfterTrackUser;
    BoneCallback mBeforeJoint;      // +0x19C: and these for those of JointTracks
    BoneCallback mAfterJoint;
    void* mBeforeJointUser;         // +0x1A4
    void* mAfterJointUser;
};
CHECK_OFFSETOF(ModelBody, mMatrixFrames, 0x16C);
CHECK_OFFSETOF(ModelBody, mColor, 0x186);
CHECK_OFFSETOF(ModelBody, mBeforeTrack, 0x18C);
CHECK_SIZEOF(ModelBody, 0x1AC);

// What a draw callback gets: when it is called and for which part of the model.
struct ModelDrawPart {
    s32 mWhat;                      // 0 vertices, 1 material: guesses
    s32 mWhen;                      // 0 before, 1 after: a guess too
    u32 x08_;
    u32 x0c_;
    u32 x10_;
};
typedef void (*ModelCallback)(void* user, ModelDrawPart* part);

struct Model {
    enum { kNumAnims = 8 };

    ModelPackage* mPackage;
    u32 mFlags;                     // +0x004: added to those of every draw
    ModelColor mColor;              // +0x008
    ModelBody mBody;                // +0x00C
    ObjectSphere mSphere;           // +0x1B8: in the world
    ModelCallback mCallbacks[2][2]; // +0x1C8
    Mtx34* mBones;                  // +0x1D8
    u8 x1dc_[4];
    u8* mPoses[kNumAnims];          // +0x1E0
    FlatShadow* mFlatShadow;        // +0x200
    Shadow* mShadow;                // +0x204
    u8 mShadowFlags;                // +0x208: ModelShadowFlags
    bool mReflects;                      // +0x209: it is mirrored in water
    u8 x20a_[2];
    void* x20c_;
    s8 mNumAnims;                   // +0x210
    bool mSphereReady;              // +0x211
    f32 mDepth;                     // +0x214: in front of the camera
};
CHECK_OFFSETOF(Model, mSphere, 0x1B8);
CHECK_OFFSETOF(Model, mFlatShadow, 0x200);
CHECK_OFFSETOF(Model, mDepth, 0x214);

enum ModelShadowFlags {
    kShadowDetailed = 0x01,         // the first three are guesses
    kShadowShared = 0x02,           // has none of its own, gets one from the pool while it is near
    kShadowSmall = 0x04,            // the fourth bit asks for a pooled one of the second kind in any case
    kShadowSimple = 0x08,
    kShadowMode2 = 0x10,
    kShadowMode3 = 0x20
};

// Bits for ModelDraw. The lower half goes to the renderer.
enum ModelDrawFlags {
    kDrawBestDetail = 0x8,
    kDrawAlways = 0x10000,          // even when the camera can't see it
    kDrawFullDetail = 0x20000,
    kDrawNoShadow = 0x40000,
    kDrawLowDetail = 0x80000,
    kDrawX100000 = 0x100000,
    kDrawMode4 = 0x800000,
    kDrawMode3 = 0x400000
};

// Shadows and reflections are lent for one frame to the nearest that ask for them; each pool has two kinds.
template <class T, int kMax>
struct PoolRequests {
    u32 mCount;
    T mItems[kMax];
};
template <class T>
struct PoolSide {
    enum { kMax = 16 };

    u32 mCount;
    u32 mUsed;
    T* mItems[kMax];
};

struct ShadowRequest {
    Model* mModel;
    Mtx34 mPlace;                   // +0x04
    u32 mFlags;                     // +0x34
    const ObjectSphere* mSphere;    // +0x38
    f32 mSize;                      // +0x3C
    f32 mDist;                      // +0x40
    Vec3 mGround;                    // +0x44: these four are only set for mDist < 1
    f32 x50_;
    f32 x54_;
    f32 x58_;
    f32 mStrength;                  // +0x5C
};
CHECK_SIZEOF(ShadowRequest, 0x60);

struct ShadowPool {
    enum { kMaxRequests = 255 };

    PoolSide<Shadow> mSides[2];
    u8 x090_[0x200];
    PoolRequests<ShadowRequest, kMaxRequests> mRequests;    // +0x290
};
CHECK_OFFSETOF(ShadowPool, mRequests, 0x290);
CHECK_SIZEOF(ShadowPool, 0x6234);

struct ReflectionRequest {
    Model* mModel;
    f32 mDist;                      // +0x04
    f32 mStrength;                  // +0x08
    const ObjectSphere* mSphere;    // +0x0C
    f32 mRadius;                    // +0x10
    Mtx34 mPlace;                   // +0x14
    Vec3 mPos;                      // +0x44
    Vec3 mNormal;                   // +0x50
    f32 x5c_;
    u8 x60_;
};
CHECK_SIZEOF(ReflectionRequest, 0x64);

struct ReflectionPool {
    enum { kMaxRequests = 64 };

    PoolSide<Reflection> mSides[2];
    u8 x090_[0x40];
    PoolRequests<ReflectionRequest, kMaxRequests> mRequests;    // +0xD0
};
CHECK_OFFSETOF(ReflectionPool, mRequests, 0xD0);
CHECK_SIZEOF(ReflectionPool, 0x19D4);

struct ModelState {
    enum { kMaxPackages = 128, kMaxModels = 768 };

    ModelPackage mPackages[kMaxPackages];
    ModelPackage* mUsed;            // +0x3400
    ModelPackage* mFree;
    s16 mMaxPackages;               // +0x3408
    Mutex* mLock;                   // +0x340C
    u8 x3410_[8];
    Camera* mCamera;                // +0x3418: while a frame is drawn
    void* mUser;                    // +0x341C: what the draw callbacks are for
    u32 x3420_;
    Model** mModels;                // +0x3424
    u32* mSerials;                  // +0x3428: one of each place's handles is good at a time
    IndexList* mPlaces;             // +0x342C
    s32 mNumModels;                 // +0x3430
    ShadowPool* mShadows;           // +0x3434
    ReflectionPool* mReflections;             // +0x3438
};
CHECK_OFFSETOF(ModelState, mUsed, 0x3400);
CHECK_OFFSETOF(ModelState, mCamera, 0x3418);
CHECK_SIZEOF(ModelState, 0x343C);

extern ModelState gModels;

typedef u32 ModelHandle;            // the place in the lower 12 bits, its serial number above; 0 for none

// The model behind a handle, or null if it is gone.
inline Model* ModelGet(ModelHandle handle) {
    if (handle == 0) return nullptr;
    const u32 place = handle & 0xFFF;
    const u32 serial = handle >> 12;
    if (serial != gModels.mSerials[place]) return nullptr;
    return gModels.mModels[place];
}

// A model without a package, bones and handle.
struct StaticModel {
    ModelTextures* mTextures;
    ModelSkeleton** x04_;           // these two point at the ones below, or into a package
    ModelGeometry** x08_;
    ModelColor mColor;              // +0x0C
    ModelSkeleton* mSkeleton;       // +0x10
    ModelGeometry* mGeometry;       // +0x14
    ModelCollision* mCollision;     // +0x18
};
CHECK_SIZEOF(StaticModel, 0x1C);
ObjectSphere* fn_7FD27DB4(StaticModel* model);          // around it, in its own space

// What animations keep per track. The place of a value is known by its track's number.
struct AnimValues {
    s32 mCount;
    void* mTracks;
    void* mValues;                  // +0x08
};

// Where a camera inside a model is.
struct ModelCameraPose {
    Mtx34 mPlace;
    f32 x30_;
    f32 x34_;
    f32 x38_;
    f32 x3c_;
    f32 x40_;
};

struct ModelLightPose {
    enum { kNone, kDirection, kPoint, kSpot };

    f32 mRange;                     // a guess
    u8 mKind;
    u8 mColor[3];
    union {
        struct {
            Vec3 mDir;
        } mDirection;
        struct {
            Vec3 mPos;
            f32 mRange;
        } mPoint;
        struct {
            Vec3 mPos;
            Vec3 mDir;              // +0x14
            f32 mRange;             // +0x20
            f32 mAngle;             // +0x24: degrees
        } mSpot;
    };                              // +0x08
};
CHECK_OFFSETOF(ModelLightPose, mSpot.mAngle, 0x24);

// One value of a cutscene, looked up.
struct SceneTrackDef {
    u16 x00_;
    u16 x02_;
    u32* mData;
    u32 mOffset;
};
struct SceneTrackTable {
    s32 mCount;
    SceneTrackDef* mTracks;
    u8* mBase;
};
struct SceneTrackView {
    u16 x00_;
    u16 x02_;
    u32 mCount;                     // +0x04
    u32* mData;
    u8* mBase;                      // +0x0C
};

const void* ModelFindShape(const ModelShapeNode* node, s32 kind);        // the first of a kind: what follows its header
void PackageFindSphere(ModelPackage* package);
bool ModelsInit(u32 r3, u8 reflections);
bool ModelsShutdown();                                      // false while there are packages
bool PackageExists(const char* name);
bool opkgRegisterStaticPackage(const char* path, const ModelFiles* files, s32 r5);
bool opkgDuplicateStaticPackage(const char* path, const ModelFiles* files);     // files that are in use already
bool PackageFree(ModelPackage* package);                    // false while it has models
bool PackageDrop(const char* name);
bool PackageDropAll();

ModelHandle ModelNew(const char* package, s32 anims);       // 0 if it can't
void ModelDelete(ModelHandle handle);
bool ModelExists(ModelHandle handle);
f32 ModelSetX154(ModelHandle handle, f32 value);            // the old one
f32 ModelX154(ModelHandle handle);
void ModelSetFlags(ModelHandle handle, u32 set, u32 clear);
void ModelSetColor(ModelHandle handle, u8 r, u8 g, u8 b, u8 a);
void ModelSetAlpha(ModelHandle handle, u8 a);
void* ModelFindTexture(ModelHandle handle, const char* name);
bool ModelPrepareAnim(ModelHandle handle, ModelAnim* anim, AnimRange* out);
bool ModelAnimRange(ModelHandle handle, const ModelAnim* anim, AnimRange* out);
bool ModelAnimMove(ModelHandle handle, const ModelAnim* anim, Vec3* out, f32 scale);
bool ModelStartAnim(ModelHandle handle, const AnimRange* range, s32 slot);
bool ModelStopAnim(ModelHandle handle, s32 slot);
bool ModelSetAnimWeight(ModelHandle handle, s32 slot, f32 weight);
bool ModelSetX140(ModelHandle handle, const u8* value);
bool ModelSetAnimTime(ModelHandle handle, f32 time, s32 slot);
void ModelCamera(ModelHandle handle, s32 index, ModelCameraPose* out);
void ModelLight(ModelHandle handle, s32 index, ModelLightPose* out);
f32 ModelAnimFloat(ModelHandle handle, u32 offset, s32 slot);
u32 ModelAnimWord(ModelHandle handle, u32 offset, s32 slot);
void ModelSetAnimFloat(ModelHandle handle, u32 offset, s32 slot, f32 value);
bool SceneTrackGet(SceneTrackView* out, const SceneTrackTable* table, s32 index);
bool ModelAnimValues(AnimValues* out, ModelHandle handle);
// Where a bone is, counted from 1; 0 for the model itself.
void ModelBone(Mtx34* out, ModelHandle handle, const Mtx34* place, s32 bone);
void ModelBoneUnscaled(Mtx34* out, ModelHandle handle, const Mtx34* place, s32 bone);
void ModelBonePlace(Placement* out, ModelHandle handle, const Placement* place, s32 bone);
void ModelBonePos(Vec3* out, ModelHandle handle, const Placement* place, s32 bone);
const Mtx34* ModelBoneInModel(ModelHandle handle, s32 bone, Mtx34* copy);
s32 ModelBoneList(u16* out, s32 max, ModelHandle handle, u16 bone);     // backwards; the result is how many there are

void ModelsSetCamera(Camera* camera);
void ModelsSetProjection();
void ModelsFrameBegin();
void ModelsFrameEnd();
void ModelsFlush();
void ModelPoseFor(void* user, ModelHandle handle);
void ModelPose(ModelHandle handle);
void ModelBeforeVertices(u32 r3, u32 r4, u32 r5, Model* model);
void ModelAfterVertices(u32 r3, u32 r4, u32 r5, Model* model);
void ModelBeforeMaterial(u32 r3, u32 r4, u32 r5, Model* model);
void ModelAfterMaterial(u32 r3, u32 r4, u32 r5, Model* model);
void ModelSetCallback(ModelHandle handle, s32 what, s32 when, ModelCallback callback);
f32 ModelDepth(ModelHandle handle);                         // of its last draw
bool ModelDraw(ModelHandle handle, s32 pass, const Mtx34* place, u32 flags, f32 f1);       // false: out of sight
bool ModelDrawAt(ModelHandle handle, s32 pass, const Mtx34* turn, const Vec3* pos, u32 flags);
ModelCollision* ModelGetCollision(ModelHandle handle);
ModelBody* ModelGetBody(ModelHandle handle);
bool ModelLocalSphere(ModelHandle handle, ObjectSphere* out);
ObjectSphere* ModelWorldSphere(const Mtx34* place, Model* model, ObjectSphere* out);
ObjectSphere* ModelSphereAt(const Placement* place, ModelHandle handle, ObjectSphere* out);
bool ModelTurnedBox(ModelHandle handle, Mtx34* place, Vec3* half);
bool ModelBox(ModelHandle handle, ModelCorners* out);
void ModelMoved(ModelHandle handle);                        // its sphere has to be worked out again
bool CameraSeesSphere(const ObjectSphere* sphere, const Camera* camera);
bool CameraSeesPoint(f32 radius, const Vec3* pos, const Camera* camera);

StaticModel* StaticModelNew(const char* name, ModelSkeleton* skeleton, ModelGeometry* geometry, ModelTextures* textures,
                            ModelCollision* collision, s32 r8);
StaticModel* StaticModelFromPackage(const char* name);
void StaticModelDelete(StaticModel* model);
bool fn_7FC12220(StaticModel* model);                   // whether it can be one of the squares of the ground, a guess
void fn_7FC12240(StaticModel* model);                   // its material, for the squares of the ground
void StaticModelSetColor(StaticModel* model, u8 r, u8 g, u8 b, u8 a);
void StaticModelSetAlpha(StaticModel* model, u8 a);
void StaticModelDraw(void* model, const Mtx34* place, s32 pass, u32 flags);
ModelCollision* StaticModelCollision(StaticModel* model);
bool StaticModelSphere(StaticModel* model, ObjectSphere* out);
bool StaticModelBox(StaticModel* model, ModelCorners* out);

ReflectionPool* ReflectionPoolNew(u32 count, u16 size, u32 count2, u16 size2);
void ReflectionPoolDelete(ReflectionPool* pool);
void ReflectionPoolReset(ReflectionPool* pool);
void ReflectionPoolAsk(Model* model, const Mtx34* place, const ObjectSphere* sphere, const Vec3* pos, const Vec3* normal,
                  f32 radius, f32 f2, f32 strength, f32 dist, u8 r8);
void ReflectionPoolUpdate();
void ModelSetReflects(ModelHandle handle);
void ModelReflect(ModelHandle handle, const Mtx34* place);

ShadowPool* ShadowPoolNew(u32 count, u16 size, u32 count2, u16 size2);
void ShadowPoolDelete(ShadowPool* pool);
void ShadowPoolReset(ShadowPool* pool);
void ShadowPoolUpdate();
void ShadowPoolAsk(Model* model, const Mtx34* place, u32 flags, const ObjectSphere* sphere, const Vec3* ground, f32 size,
                   f32 dist, f32 f3, f32 f4, f32 f5, f32 strength);
void ModelSetShadow(ModelHandle handle, u16 size, u32 flags);
void ModelShadow(ModelHandle handle, const Mtx34* place, u8 always, f32 scale);
