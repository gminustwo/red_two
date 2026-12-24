#include "Game/ObjBloke.hpp"

#include "Engine/Camera.hpp"
#include "Engine/LightSets.hpp"
#include "Engine/Material.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/PointLights.hpp"
#include "Engine/Renderer.hpp"
#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/AiShared.hpp"
#include "Game/Bolts.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Flock.hpp"
#include "Game/Game.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/HeightRay.hpp"
#include "Game/Level.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/Picture.hpp"
#include "Game/RayTests.hpp"
#include "Game/WalkerParts.hpp"
#include "Game/Weather.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"
#include "System/Str.hpp"

extern u32 lbl_800961A8;            // the lights that are on, a bit each
extern f32 lbl_800951F0;            // how much of the pictures' alpha there is in the level with the dancers

#ifndef __MWERKS__              // operator new is MemNew, which may return null
void* operator new(unsigned long size) { return MemNew(size); }
#endif

#define Face(bloke) reinterpret_cast<BlokeFace*>(bloke)

enum { kLevelParty = 22 };          // the only level with dancers, a guess at what it is

// ---- Numbers for each look

struct ShootTimes {
    f32 mEnd;                       // seconds until he goes on
    f32 mShot;                      // when the shot leaves his gun
};
extern const ShootTimes kShootTimes[kNumLooks] = {
    {1.0f, 0.7f}, {0.8f, 0.5f}, {1.0f, 0.7f}, {1.0f, 0.7f}, {1.0f, 0.7f}, {1.0f, 0.7f}, {1.0f, 0.7f}, {1.0f, 0.7f}, {1.0f, 0.7f},
};
extern const f32 kBlokeRadii[kNumLooks] = {
    1.599097f, 1.606742f, 1.599097f, 1.599097f, 1.599097f, 1.599097f, 1.599097f, 1.599097f, 1.599097f,
};
#define USUAL_CENTER {0.134766f, 1.55014f, -0.11084f}
extern const Vec3 kBlokeCenters[kNumLooks] = {
    USUAL_CENTER, {-0.050781f, 1.439774f, -0.106934f}, USUAL_CENTER, USUAL_CENTER, USUAL_CENTER,
    USUAL_CENTER, USUAL_CENTER, USUAL_CENTER, USUAL_CENTER,
};
#define USUAL_BOX {0.8f, 1.606742f, 0.8f}
extern const Vec3 kBlokeBoxes[kNumLooks] = {        // half of their sizes
    USUAL_BOX, USUAL_BOX, USUAL_BOX, USUAL_BOX, USUAL_BOX, USUAL_BOX, USUAL_BOX, USUAL_BOX, USUAL_BOX,
};

// How the pictures show a BlokeAnim
struct PictureAnim {
    f32 mWidth;                     // of a column
    u8 mTexture;                    // the look's first or second one
    u8 mColumn;
    u8 mMoves;                      // else mFrame stays 0
};
CHECK_SIZEOF(PictureAnim, 8);
static const PictureAnim kPictureAnims[kNumBlokeAnims] = {
    {0.0625f, 0, 0, 1},
    {0.5f, 1, 1, 0},
    {0.5f, 1, 0, 0},
};

// ---- The pictures of this frame

static GXColor kPictureColor = {255, 255, 255, 255};
static GXColor kPartyAmbient = {255, 255, 255, 255};

// These functions come before the variables: the game's compiler takes the address of each by itself then.
extern void* gBlokeTextures[kNumBlokeTextures];
extern GXTexObj gBlokeTexObjs[kNumBlokeTextures];
extern u32 gBlokeUsers;
extern u16 gMostBlokePictures;
extern BlokePicture* gBlokePictures;
extern u16* gBlokeLists[kNumBlokeTextures];

bool BlokesLoad(const char* setName, s32 numAnims, s32* set, AnimId* anims, const char* const* names) {
    char name[64];
    const char* const textures[kNumBlokeTextures] = {
        "", "Shoot", "Imp", "ImpShoot", "ImpOfficer", "ImpOfficerShoot", "ImpStormTrooper", "ImpStormTrooperShoot", "RebelAssault",
        "RebelAssaultShoot", "RebelPilot", "RebelPilotShoot", "TiePilot", "TiePilotShoot", "Womprat", "WompratShoot", "Dancers",
        "DancersShoot",
    };
    s32 i;
    *set = AnimSetNew(setName, numAnims);
    for (i = 0; i < numAnims; i++) {
        u32 size;
        const void* const file = LevelFindAnimation(names[i], &size);
        if (file)
            anims[i] = AnimSetAdd(*set, static_cast<const AnimFile*>(file), size);
        else
            anims[i] = 0;
    }
    for (i = 0; i < kNumBlokeTextures; i++) {
        fn_80051498(name, "blokeLods%s", textures[i]);
        gBlokeTextures[i] = fn_7FD5A93C(name, nullptr);
        if (gBlokeTextures[i]) {
            fn_7FCC9840(&gBlokeTexObjs[i], nullptr, static_cast<const PictureFile*>(gBlokeTextures[i]),
                        static_cast<const u8*>(gBlokeTextures[i]) + PictureFile::kHeadSize, true);
        }
    }
    if (gBlokeUsers == 0) {
        gMostBlokePictures = gGame.mMission == kLevelParty ? 810 : 400;
        gBlokePictures = static_cast<BlokePicture*>(HeapAlloc(gMostBlokePictures * sizeof(BlokePicture), 8));
        for (i = 0; i < kNumBlokeTextures; i++) {
            gBlokeLists[i] = static_cast<u16*>(HeapAlloc(gMostBlokePictures * sizeof(u16), 8));
        }
    }
    gBlokeUsers++;
    return true;
}

void BlokesUnload(s32 set) {
    AnimSetClear(set);
    AnimSetDelete(set);
    if (--gBlokeUsers == 0) {
        HeapFree(gBlokePictures);
        for (u32 i = 0; i < kNumBlokeTextures; i++) HeapFree(gBlokeLists[i]);
    }
}

void* gBlokeTextures[kNumBlokeTextures];        // of the level, the picture behind each; null for looks it doesn't have
GXTexObj gBlokeTexObjs[kNumBlokeTextures];
ObjectSphere gBlokeSphere;          // ObjBlokeGetSphere's
u32 gBlokeUsers;                    // the kinds of soldiers that the level has loaded
u16 gMostBlokePictures;
BlokePicture* gBlokePictures;
u16 gNumBlokePictures;

#define MoveOf(bloke) bloke->mMoving.mState->mMove
static inline const PictureAnim* AnimOf(const ObjBloke* bloke) { return &kPictureAnims[bloke->mAnim]; }
static inline f32 TanX() { return gAiShared.mTanX; }
static inline AiMoveState* GetState(const ObjBloke* bloke) { return bloke->mMoving.mState; }
static inline AiGenericMove* GetMove(const ObjBloke* bloke) { return GetState(bloke)->mMove; }
#define IsSolid(bloke) (GetMove(bloke) && (GetMove(bloke)->mFlags & kMoveSolid))

void ObjBlokeTakeModel(ObjBloke* bloke) {
    if (bloke->mModel) return;
    if (!AiSharedTakeModel(&gAiShared)) return;
    bloke->mModel = ModelNew(Face(bloke)->GetModelName(), 3);
    if (bloke->mLook != kLookDancer) {
        ModelSetShadow(bloke->mModel, 0, kShadowShared | kShadowSmall | kShadowMode2);
        WObjectAddKind(bloke, 0x34);
    }
    bloke->mAnims = new AnimHandler(bloke, 3, 1, bloke->mModel);
    bloke->mAnims->mCrowded = 1.0f;
    bloke->mAnims->mWanted = 2;
    bloke->mAnimId = Face(bloke)->GetAnims()[bloke->mAnim];
    bloke->mTrack = AnimPlay(bloke->mAnims, 0, bloke->mAnimId, bloke->mAnimId, ObjBlokeOnAnimEvent, 0.0f);
    AnimTrackSetEnds(bloke->mTrack, true);
    bloke->mLastFoot = bloke->mPlace.mPos;
    if (IsSolid(bloke)) bloke->mRays = RaysAddObject(bloke);
}

s32 ObjBlokeOnAnimEvent(AnimTrack* track, AnimEvent* event) {
    ObjBloke* const bloke = static_cast<ObjBloke*>(event->mObject);
    return Face(bloke)->AnimEvent_(track, event);
}

s32 ObjBlokeAnimEvent(ObjBloke* bloke, AnimTrack* track, AnimEvent*) {
    if (track == bloke->mTrack) bloke->mTrack = nullptr;
    return 1;
}

const AnimId* ObjBlokeGetAnims(ObjBloke*) { return nullptr; }

static inline void GiveModel(ObjBloke* bloke) {
    if (bloke->mModel) {
        AiSharedGiveModel(&gAiShared);
        AnimHandlerStop(bloke->mAnims, 0);
        AnimHandlerDelete(bloke->mAnims, 1);
        bloke->mAnims = nullptr;
        bloke->mAnimId = 0;
        bloke->mTrack = nullptr;
        WObjectRemoveKind(bloke, 0x34);
        ModelDelete(bloke->mModel);
        bloke->mModel = 0;
    }
}

void ObjBlokeUpdate(ObjBloke* bloke) {
    AiFiringUpdate(bloke);
    if (0.0f != bloke->mStateWait) {
        bloke->mStateWait -= gObjectDelta;
        if (bloke->mStateWait < 0.0f) bloke->mStateWait = 0.0f;
        if (bloke->mNextState != kNoBlokeState) {
            ObjBlokeSetState(bloke, bloke->mNextState);
            bloke->mNextState = kNoBlokeState;
        }
    }
    if (bloke->mState == kBlokeMoving) {
        if (0.0f == bloke->mPlace.x3c_)
            Face(bloke)->PlayAnim(kBlokeStands);
        else
            Face(bloke)->PlayAnim(kBlokeWalks);
    } else if (bloke->mState == kBlokeShooting) {
        bloke->mStateTime += gObjectDelta;
        if (bloke->mStateTime >= kShootTimes[bloke->mLook].mEnd)
            ObjBlokeSetState(bloke, kBlokeMoving);
        else if (bloke->mStateTime >= kShootTimes[bloke->mLook].mShot &&
                 bloke->mStateTime - gObjectDelta < kShootTimes[bloke->mLook].mShot)
            Face(bloke)->Shoot();
    }
    f32 range;
    if (bloke->mLook == kLookDancer)
        range = 80.0f;
    else if (bloke->mLook != kLookWomprat)
        range = 120.0f;
    else
        range = 400.0f;
    if (IsSolid(bloke)) {
        ObjBlokeTakeModel(bloke);
    } else if (bloke->mDistance < range) {
        ObjectSphere sphere;
        bloke->mTable->FindSphere(bloke, &sphere);
        if (CameraSeesSphere(&sphere, gObjectCamera))
            ObjBlokeTakeModel(bloke);
        else
            GiveModel(bloke);
    } else {
        GiveModel(bloke);
    }
    bool timed = false;
    if (bloke->mModel) {
        Vec3 at;
        fn_7FC8F9F0(&at, &gObjectCamera->mWorld, &bloke->mPlace.mPos);
        at.x = FAbs(at.x);
        at.x -= kBlokeRadii[bloke->mLook];
        if (at.x < 0.0f) at.x = 0.0f;
        if (FAbs(at.x / at.z) < TanX()) {
            at.y = FAbs(at.y);
            at.y -= kBlokeRadii[bloke->mLook];
            if (at.y < 0.0f) at.y = 0.0f;
            if (FAbs(at.y / at.z) < TanX()) {      // also here not mTanY
                AnimHandlerUpdate(bloke->mAnims, gObjectDelta);
                if (bloke->mState == kBlokeMoving && bloke->mTrack) {
                    const Vec3* const step = &bloke->mTrack->mMove;
                    const Vec3 move = *step;
                    if (move.z > 0.0f) bloke->mTrack->mSpeed = bloke->mPlace.x3c_ / move.z;
                    if (fn_7FC90B08(&bloke->mPlace.mPos, fn_7FD33C50(lbl_80096200)) < 1000.0f &&
                        fn_7FC90B08(&bloke->mLastFoot, &bloke->mPlace.mPos) > 1.5f) {
                        if (!(Random() & 1)) {
                            Color color;
                            Placement foot = bloke->mPlace;
                            color.r = color.g = color.b = 255;
                            color.a = 240 + (Random() & 15);
                            foot.mPos.y += 0.05f;
                            VecAddScaled(&foot.mPos, &foot.mPos, &bloke->mPlace.mAxis.x, Random() & 1 ? 0.3f : -0.3f);
                            MarkAdd(kMarkFoot, kMarkFades, &foot, &color, nullptr, 0, 0.25f, 0.15f, 8.0f);
                        }
                        bloke->mLastFoot = bloke->mPlace.mPos;
                    }
                    timed = true;
                    bloke->mFrame = bloke->mTrack->mTime;
                }
                ModelPoseFor(bloke, bloke->mModel);
            }
        }
    }
    if (!timed && AnimOf(bloke)->mMoves) {
        const f32 rate = bloke->mLook != kLookDancer ? 8.0f * bloke->mPlace.x3c_ : 16.0f;
        bloke->mFrame += gObjectDelta * rate;
        if (bloke->mFrame >= 16.0f) bloke->mFrame -= 16.0f;
    }
    if (IsSolid(bloke)) RaysMoveObject(bloke, bloke->mRays);
}

void ObjBlokeUpdateAsleep(ObjBloke* bloke) {
    Vec3 down, from;
    RayHit hit;
    f32 water;
    bloke->mPlace.x30_.y = 0.0f;
    bloke->mPlace.x3c_ = fn_7FC90A9C(&bloke->mPlace.x30_);
    PlacementAim(&bloke->mPlace, &gGame.x1d4_.mAxis.y, kAxisY);
    if (!HeightGroundAndWater(bloke->mPlace.mPos.x, bloke->mPlace.mPos.z, &bloke->mPlace.mPos.y, &water, nullptr, nullptr)) {
        VecAddScaled(&from, &bloke->mPlace.mPos, &bloke->mPlace.mAxis.y, 20.0f);
        VecNeg(&down, &bloke->mPlace.mAxis.y);
        if (fn_7FCACF80(&from, &down, 0xC, &hit, nullptr, 0, nullptr, 0, 20.0f)) bloke->mPlace.mPos.y = hit.mSpot.y;
    }
    bloke->mTable->Update(bloke);
    RaysMoveObject(bloke, bloke->mRays);
}

void ObjBlokePlayAnim(ObjBloke* bloke, s32 anim) {
    if (anim == bloke->mAnim) return;
    bloke->mAnim = anim;
    if (!bloke->mModel) return;
    const AnimId id = Face(bloke)->GetAnims()[anim];
    if (bloke->mAnimId == id) return;
    bloke->mTrack = AnimBlend(bloke->mAnims, 0, bloke->mAnimId, id, id, true, ObjBlokeOnAnimEvent, 0.0f, 1.0f, 0.3f, 0.3f, 0.0f);
    AnimTrackSetEnds(bloke->mTrack, true);
    bloke->mAnimId = id;
}

void ObjBlokeSetState(ObjBloke* bloke, s32 state) {
    if (bloke->mState == u8(state)) return;
    if (0.0f == bloke->mStateWait) {
        bloke->mState = state;
        bloke->mStateWait = 0.2f;
        if (bloke->mState == kBlokeMoving) {
            Face(bloke)->PlayAnim(kBlokeStands);
            if (MoveOf(bloke)) MoveOf(bloke)->mFlags &= ~kMoveHalts;
        } else if (bloke->mState == kBlokeShooting) {
            bloke->mStateTime = 0.0f;
            Face(bloke)->PlayAnim(kBlokeShoots);
            if (MoveOf(bloke)) MoveOf(bloke)->mFlags |= kMoveHalts;
        }
    } else {
        bloke->mNextState = state;
    }
}

void ObjBlokeDraw(ObjBloke* bloke, s32 pass) {
    Mtx34 matrix;
    const f32 distance = bloke->mDistance;
    switch (pass) {
    default: break;
    case 0:
        if (bloke->mModel) {
            PlacementMatrix(&bloke->mPlace, &matrix);
            if (bloke->mLook != kLookDancer) ModelShadow(bloke->mModel, &matrix, bloke->xdc_, 1.0f);
        }
        break;
    case 1: {
        f32 from, to;
        if (bloke->mLook == kLookDancer) {
            from = 50.0f;
            to = 80.0f;
        } else if (bloke->mLook != kLookWomprat) {
            from = 90.0f;
            to = 120.0f;
        } else {
            from = 370.0f;
            to = 400.0f;
        }
        if (distance < to) {
            if (bloke->mModel) {
                PlacementMatrix(&bloke->mPlace, &matrix);
                u8 alpha;
                if (distance > from)
                    alpha = u8(255.0f * (to - distance) / (to - from));
                else
                    alpha = 255;
                ModelSetAlpha(bloke->mModel, alpha);
                const f32 later = gGame.mMission == kLevelParty ? 0.4f : 0.0f;
                bloke->xdc_ = ModelDraw(bloke->mModel, 0, &matrix, 0, later);
            }
        } else {
            bloke->xdc_ = false;
        }
        break;
    }
    case 4: {
        f32 to, from;
        if (bloke->mLook == kLookDancer) {
            to = 50.0f;
            from = 20.0f;
        } else if (bloke->mLook != kLookWomprat) {
            to = 90.0f;
            from = 60.0f;
        } else {
            to = 370.0f;
            from = 340.0f;
        }
        if (distance >= from || !bloke->mModel) {
            const PictureAnim* anim = &kPictureAnims[bloke->mAnim];
            if (!anim->mMoves) bloke->mFrame = 0.0f;
            if (bloke->mModel && distance < to) {
                s32 alpha;
                if (u8(alpha = s32(255.0f * (distance - from) / (to - from))))
                    BlokeAddPicture(&bloke->mPlace.mPos, &bloke->mPlace.mAxis.z, anim->mTexture + bloke->mLook * 2, anim->mColumn,
                                    u8(bloke->mFrame), alpha, false, bloke->mLook, anim->mWidth);
            } else if (bloke->mLook != kLookDancer) {
                BlokeAddPicture(&bloke->mPlace.mPos, &bloke->mPlace.mAxis.z, anim->mTexture + bloke->mLook * 2, anim->mColumn,
                                u8(bloke->mFrame), 255, bloke->mModel == 0, bloke->mLook, anim->mWidth);
            } else {
                BlokeAddPicture(&bloke->mPlace.mPos, &bloke->mPlace.mAxis.z, anim->mTexture + bloke->mLook * 2, anim->mColumn,
                                u8(bloke->mFrame), 255, false, bloke->mLook, anim->mWidth);
            }
        }
        break;
    }
    case 5: break;
    }
}

Vec3 gBlokeNormal;                   // the pictures' normal: they are lit as if they faced the camera from a little below
u16* gBlokeLists[kNumBlokeTextures];        // numbers of gBlokePictures
u16 gBlokeCounts[kNumBlokeTextures];
u16 gBlokeShadows[kNumBlokeTextures];       // how many of those have one

// Not farther away than about 5000
#define PICTURE_SEEN(pos)                                                                           \
    Vec3 way;                                                                                       \
    VecSub(&way, pos, &gObjectCamera->mPlace.mPos);                                                 \
    const f32 distance = VecLengthSq(&way);                                                         \
    if (distance < 25000000.0f && VecDot(&gObjectCamera->mPlace.mAxis.z, &way) >= 0.0f)

void BlokeAddSpot(const FlockSpot* spot, const Vec3* around) {
    if (gNumBlokePictures >= gMostBlokePictures) return;
    const u32 texture = u32(spot->mLook) * 2;
    BlokePicture* picture = &gBlokePictures[gNumBlokePictures];
    if (around)
        VecAdd(&picture->mPos, &spot->mPos, around);
    else
        picture->mPos = spot->mPos;
    PICTURE_SEEN(&picture->mPos) {
        gBlokeLists[texture][gBlokeCounts[texture]++] = gNumBlokePictures++;
        picture->mDir = lbl_7FDCA04C;
        picture->mWidth = 0.0625f;
        picture->mColumn = 0;
        picture->mFrame = 0;
        picture->mAlpha = 255;
        if (distance < 1000000.0f) {
            if (spot->mLook != kLookDancer) {
                picture->mLook = spot->mLook | 0x80;
                gBlokeShadows[texture]++;
            } else {
                picture->mLook = *(const volatile u8*)(&spot->mLook);       // the game reads it again here
            }
        } else {
            picture->mLook = spot->mLook;
        }
    }
}

void BlokeAddPicture(const Vec3* pos, const Vec3* dir, u32 texture, u8 column, u8 frame, s32 alpha, u8 shadow, u8 look, f32 width) {
    if (gNumBlokePictures >= gMostBlokePictures) return;
    PICTURE_SEEN(pos) {
        gBlokeLists[texture][gBlokeCounts[texture]++] = gNumBlokePictures;
        BlokePicture* picture = &gBlokePictures[gNumBlokePictures++];
        picture->mPos = *pos;
        picture->mDir = *dir;
        picture->mWidth = width;
        picture->mColumn = column;
        picture->mFrame = frame;
        picture->mAlpha = alpha;
        if (distance < 1000000.0f) {
            if (shadow) {
                picture->mLook = look | 0x80;
                gBlokeShadows[texture]++;
            } else {
                picture->mLook = look;
            }
        } else {
            picture->mLook = look;
        }
    }
}

// How large a picture is and what of its texture it shows, in the locked cache
struct PictureShape {
    f32 mHalfX;                     // half of its width, along the camera's x axis
    f32 mHeight;
    f32 mHalfZ;
    f32 mS;                         // the left end in the texture
    f32 mT;                         // the upper one: of the 8 rows, by the direction from which it is seen
};
CHECK_SIZEOF(PictureShape, 0x14);
#define PICTURE_SHAPES (reinterpret_cast<PictureShape*>(0xE0000000))

extern const GXColor kPictureShadow;
const GXColor kPictureShadow = {255, 255, 255, 100};

#define PictureCoord(s, t) PutTextureBytes(&gGxFifo, s, t)
#define PictureVertex(px, py, pz, alpha, s, t)                                  \
    GXPosition3f32(px, py, pz);                                                 \
    PutNormalBytes(&gGxFifo, gBlokeNormal.x, gBlokeNormal.y, gBlokeNormal.z);   \
    GXColor1u16(alpha << 3);                                                    \
    PictureCoord(s, t)

static inline s32 Lighter(s32 light) {
    light += 80;
    if (light > 255) light = 255;
    return light;
}

void BlokePicturesDraw() {
    if (!gNumBlokePictures) return;
    fn_7FD33BDC(lbl_80096200);
    LCQueueWait(0);
    fn_80036920(1, 1, 0);
    fn_800327D4(0, 1, 4, 60, 0, 125);
    fn_80036F74(1, 4, 5, 0);
    fn_800333A4(0);
    fn_8003785C(0);
    fn_8003777C(&gObjectCamera->mWorld, 0);
    fn_800377E8(&gObjectCamera->mWorld, 0);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 10, 0, 1, 6);
    fn_80032340(0, 11, 0, 0, 0);
    fn_80032340(0, 13, 1, 0, 7);
    fn_7FD2A270();
    fn_7FD2F168();
    fn_800347C8(0, 0, 1, 1, 0, 0, 2);
    fn_80034614(1, kPictureColor);
    if (gGame.mMission == kLevelParty) {
        fn_800344AC(1, kPartyAmbient);
    } else {
        GXColor ambient = lbl_800961A0->mAmbient;
        ambient.r = Lighter(ambient.r);
        ambient.g = Lighter(ambient.g);
        ambient.b = Lighter(ambient.b);
        fn_800344AC(1, ambient);
    }
    fn_800347C8(1, 1, 0, 0, lbl_800961A8, 2, 2);
    fn_80036468(1, 15, 15, 15, 0);
    fn_8003656C(1, 0, 0, 0, 1, 0);
    fn_800364E8(1, 7, 5, 0, 7);
    fn_8003662C(1, 0, 0, 0, 1, 0);
    fn_80036AEC(1, 255, 255, 0);
    TevStages stages;
    fn_7FD2A924(&stages);
    fn_7FD2A940(&stages, 2, 1, 1);
    if (lbl_80096180 && lbl_80096180->mMode == 2) WeatherAddStages(&stages, true);
    fn_7FD2A9E8(&stages);
    SetByteQuantizers();
    gBlokeNormal.x = -gObjectCamera->mPlace.mAxis.z.x;
    gBlokeNormal.y = 0.2f - gObjectCamera->mPlace.mAxis.z.y;
    gBlokeNormal.z = -gObjectCamera->mPlace.mAxis.z.z;
    fn_7FC90D24(&gBlokeNormal);
    const Vec3* const toSun = &lbl_800961A0->mToSun;
    f32 rise = 0.0001f;
    if (FAbs(toSun->y) > rise) rise = toSun->y;

    for (u32 texture = 0; texture < kNumBlokeTextures; texture++) {
        if (!gBlokeCounts[texture]) continue;
        fn_80035284(&gBlokeTexObjs[texture], 0);
        PictureShape* shape = PICTURE_SHAPES;
        for (u32 i = 0; i < gBlokeCounts[texture]; i++, shape++) {
            const BlokePicture* picture = &gBlokePictures[gBlokeLists[texture][i]];
            shape->mHalfX = gAiShared.mRightX;
            shape->mHalfZ = gAiShared.mRightZ;
            const s32 look = picture->mLook & 0x7F;
            if (look == kLookDancer) {
                shape->mHalfX *= 0.6f * 1.11f;
                shape->mHeight = 0.6f * 2.96f;
                shape->mHalfZ *= 0.6f * 1.11f;
            } else if (look != kLookWomprat) {
                shape->mHalfX *= 1.11f;
                shape->mHeight = 2.96f;
                shape->mHalfZ *= 1.11f;
            } else {
                shape->mHalfX *= 1.7f * 1.11f;
                shape->mHeight = 1.7f * 2.96f;
                shape->mHalfZ *= 1.7f * 1.11f;
            }
            Vec3 facing;
            fn_7FC8FBEC(&facing, &gObjectCamera->mWorld, &picture->mDir);
            const f32 x = FAbs(facing.x), z = FAbs(facing.z);
            u8 octant;
            f32 past;
            if (x >= z) {
                octant = 1;
                past = x - 2.0f * z;
            } else {
                octant = 0;
                past = 2.0f * x - z;
            }
            if (past >= 0.0f) octant++;
            if (facing.z < 0.0f) octant = 4 - octant;
            if (facing.x < 0.0f) octant = 8 - octant;
            if (octant == 8) octant = 0;
            shape->mS = picture->mWidth * (picture->mFrame + picture->mColumn);
            shape->mT = 0.125f * octant;
        }

        if (gBlokeShadows[texture]) {
            fn_80036468(0, 15, 15, 15, 15);
            fn_8003656C(0, 0, 0, 0, 1, 0);
            fn_800364E8(0, 7, 1, 4, 7);
            fn_8003662C(0, 0, 0, 0, 1, 0);
            fn_80036AEC(0, 0, 0, 255);
            fn_80036AEC(1, 255, 255, 255);
            fn_80036468(1, 15, 15, 15, 0);
            fn_8003656C(1, 0, 0, 0, 1, 0);
            fn_800364E8(1, 7, 7, 7, 0);
            fn_8003662C(1, 0, 0, 0, 1, 0);
            fn_800366EC(1, kPictureShadow);
            fn_8003477C(0);
            fn_80036A18(7, 0, 0, 7, 0);
            fn_800370F8(0, 3, 1);
            fn_80037170(1);
            fn_800322F4();
            fn_80031E54(9, 1);
            fn_80031E54(13, 1);
            fn_80037BB4(0);
            fn_80033130(0x80, 0, gBlokeShadows[texture] * 4);
            shape = PICTURE_SHAPES;
            for (u32 i = 0; i < gBlokeCounts[texture]; i++) {
                const BlokePicture* picture = &gBlokePictures[gBlokeLists[texture][i]];
                if (picture->mLook & 0x80) {
                    Vec3 head, tip, side;           // tip: where the sun throws the shadow of his head
                    VecSet(&head, picture->mPos.x, picture->mPos.y + shape->mHeight, picture->mPos.z);
                    VecAddScaled(&tip, &head, toSun, (picture->mPos.y - head.y) / rise);
                    VecSub(&side, &tip, &picture->mPos);
                    fn_7FC90D24(&side);
                    fn_7FC8FC40(&side, &side, &lbl_7FDCA040);
                    tip.y += 0.15f;
                    GXPosition3f32(picture->mPos.x - side.x, tip.y, picture->mPos.z - side.z);
                    PictureCoord(shape->mS, 0.125f + shape->mT);
                    GXPosition3f32(tip.x - side.x, tip.y, tip.z - side.z);
                    PictureCoord(shape->mS, shape->mT);
                    GXPosition3f32(tip.x + side.x, tip.y, tip.z + side.z);
                    PictureCoord(shape->mS + picture->mWidth, shape->mT);
                    GXPosition3f32(picture->mPos.x + side.x, tip.y, picture->mPos.z + side.z);
                    PictureCoord(shape->mS + picture->mWidth, 0.125f + shape->mT);
                }
                shape++;
            }
        }

        fn_80036468(0, 15, 10, 8, 15);
        fn_8003656C(0, 0, 0, 0, 1, 0);
        fn_800364E8(0, 7, 7, 7, 4);
        fn_8003662C(0, 0, 0, 0, 1, 0);
        fn_80036AEC(0, 0, 0, 1);
        fn_80036468(1, 15, 15, 15, 0);
        fn_8003656C(1, 0, 0, 0, 1, 0);
        fn_800364E8(1, 7, 5, 0, 7);
        fn_8003662C(1, 0, 0, 0, 1, 0);
        fn_80036AEC(1, 255, 255, 0);
        fn_80036C8C(2);
        fn_8003477C(2);
        fn_80036A18(4, 20, 0, 7, 0);
        fn_800370F8(1, 3, 1);
        fn_80037170(0);
        fn_800322F4();
        fn_80031E54(9, 1);
        fn_80031E54(10, 1);
        fn_80031E54(11, 1);
        fn_80031E54(13, 1);
        fn_80037BB4(0);
        if (gGame.mMission != kLevelParty) {
            fn_80033130(0x80, 0, gBlokeCounts[texture] * 4);
            shape = PICTURE_SHAPES;
            for (u32 i = 0; i < gBlokeCounts[texture]; i++) {
                const BlokePicture* picture = &gBlokePictures[gBlokeLists[texture][i]];
                PictureVertex(picture->mPos.x - shape->mHalfX, picture->mPos.y, picture->mPos.z - shape->mHalfZ, picture->mAlpha,
                              shape->mS, 0.125f + shape->mT);
                PictureVertex(picture->mPos.x - shape->mHalfX, picture->mPos.y + shape->mHeight, picture->mPos.z - shape->mHalfZ,
                              picture->mAlpha, shape->mS, shape->mT);
                PictureVertex(picture->mPos.x + shape->mHalfX, picture->mPos.y + shape->mHeight, picture->mPos.z + shape->mHalfZ,
                              picture->mAlpha, shape->mS + picture->mWidth, shape->mT);
                PictureVertex(picture->mPos.x + shape->mHalfX, picture->mPos.y, picture->mPos.z + shape->mHalfZ, picture->mAlpha,
                              shape->mS + picture->mWidth, 0.125f + shape->mT);
                shape++;
            }
        } else {
            // Two for each: the lower part of the texture turns about the upright axis only, the upper part, the dancer's head,
            // faces the camera and gets larger with the distance
            fn_80033130(0x80, 0, gBlokeCounts[texture] * 8);
            shape = PICTURE_SHAPES;
            for (u32 i = 0; i < gBlokeCounts[texture]; i++) {
                const BlokePicture* picture = &gBlokePictures[gBlokeLists[texture][i]];
                const u8 alpha = u8(picture->mAlpha * lbl_800951F0);
                PictureVertex(picture->mPos.x - shape->mHalfX, picture->mPos.y, picture->mPos.z - shape->mHalfZ, alpha, shape->mS,
                              0.125f + shape->mT);
                PictureVertex(picture->mPos.x - shape->mHalfX, picture->mPos.y + 0.7f * shape->mHeight,
                              picture->mPos.z - shape->mHalfZ, alpha, shape->mS, 0.0375f + shape->mT);
                PictureVertex(picture->mPos.x + shape->mHalfX, picture->mPos.y + 0.7f * shape->mHeight,
                              picture->mPos.z + shape->mHalfZ, alpha, shape->mS + picture->mWidth, 0.0375f + shape->mT);
                PictureVertex(picture->mPos.x + shape->mHalfX, picture->mPos.y, picture->mPos.z + shape->mHalfZ, alpha,
                              shape->mS + picture->mWidth, 0.125f + shape->mT);
                Vec3 middle, right, up;
                VecSub(&middle, &gObjectCamera->mPlace.mPos, &picture->mPos);
                const f32 size = 1.0f + FClamp(0.009000001f * (fn_7FC90A9C(&middle) - 200.0f), 0.0f, 3.0f);
                middle.x = picture->mPos.x;
                middle.y = picture->mPos.y + 0.7f * shape->mHeight;
                middle.z = picture->mPos.z;
                VecScale(&right, &gObjectCamera->mPlace.mAxis.x, 1.1f * size);
                VecScale(&up, &gObjectCamera->mPlace.mAxis.y, 0.6f * size);
                up.y = 0.0f;
                PictureVertex(middle.x - right.x - up.x, middle.y - right.y - up.y, middle.z - right.z - up.z, alpha, shape->mS,
                              0.0375f + shape->mT);
                PictureVertex(up.x + (middle.x - right.x), up.y + (middle.y - right.y), up.z + (middle.z - right.z), alpha, shape->mS,
                              shape->mT);
                PictureVertex(up.x + (middle.x + right.x), up.y + (middle.y + right.y), up.z + (middle.z + right.z), alpha,
                              shape->mS + picture->mWidth, shape->mT);
                PictureVertex(middle.x + right.x - up.x, middle.y + right.y - up.y, middle.z + right.z - up.z, alpha,
                              shape->mS + picture->mWidth, 0.0375f + shape->mT);
                shape++;
            }
        }
        gBlokeCounts[texture] = 0;
        gBlokeShadows[texture] = 0;
    }
    fn_80036920(1, 0, 0);
    gNumBlokePictures = 0;
}

void BlokePicturesClear() {
    for (u32 i = 0; i < kNumBlokeTextures; i++) {
        gBlokeCounts[i] = 0;
        gBlokeShadows[i] = 0;
    }
    gNumBlokePictures = 0;
}

// ---- Shooting

void ObjBlokeFire(ObjBloke* bloke, AiGun*) {
    if (bloke->mLook != kLookRebelPilot && bloke->mLook != kLookTiePilot && bloke->mLook != kLookWomprat)
        ObjBlokeSetState(bloke, kBlokeShooting);
}

void ObjBlokeShoot(ObjBloke* bloke) {
    s32 color;
    if (bloke->mLook == kLookImperialSnow)
        color = kBoltRed;
    else
        color = kBoltDeepRed;
    Placement muzzle = bloke->mPlace;
    Vec3 gun;
    Mtx34 matrix;
    Vec3 target;
    if (AiSeekerPoint(&bloke->mGun, &target)) {
        Placement to;
        to.mPos = target;
        PlacementTurnTo(&muzzle, &to, 0.17453292f);
    }
    PlacementMatrix(&bloke->mPlace, &matrix);
    Face(bloke)->GetMuzzle(&gun);
    fn_7FC8FBEC(&gun, &matrix, &gun);
    VecAdd(&muzzle.mPos, &muzzle.mPos, &gun);
    WeaponFire(&muzzle, color, fn_7FC69078(16), GetId(bloke), true, bloke->mPlace.x3c_);
    Face(bloke)->ShootSound();
}

void BlokeSpotShoot(u8 look, const Placement* place, const Vec3* gun) {
    s32 color;
    if (look == kLookImperialSnow)
        color = kBoltRed;
    else
        color = kBoltDeepRed;
    Mtx34 matrix;
    Placement muzzle = *place;
    Vec3 at;
    PlacementMatrix(&muzzle, &matrix);
    fn_7FC8FBEC(&at, &matrix, gun);
    VecAdd(&muzzle.mPos, &muzzle.mPos, &at);
    WeaponFire(&muzzle, color, fn_7FC69078(16), kNoObject, true, place->x3c_);
}

// ---- His size

bool ObjBlokeFindSphere(ObjBloke* bloke, ObjectSphere* out) {
    out->mRadius = kBlokeRadii[bloke->mLook];
    VecAdd(&out->mCenter, &bloke->mPlace.mPos, &kBlokeCenters[bloke->mLook]);
    return true;
}

const ObjectSphere* ObjBlokeGetSphere(ObjBloke* bloke) {
    bloke->mTable->FindSphere(bloke, &gBlokeSphere);
    return &gBlokeSphere;
}

bool ObjBlokeX2c(ObjBloke* bloke, Placement* out) {
    out->mPos.x = bloke->mPlace.mPos.x;
    out->mPos.y = bloke->mPlace.mPos.y + kBlokeCenters[bloke->mLook].y;
    out->mPos.z = bloke->mPlace.mPos.z;
    out->mAxis.y = bloke->mPlace.mAxis.y;
    out->mAxis.x = bloke->mPlace.mAxis.x;
    out->mAxis.z = bloke->mPlace.mAxis.z;
    out->x30_ = kBlokeBoxes[bloke->mLook];
    return true;
}

bool ObjBlokeGetBox(ObjBloke* bloke, ModelCorners* out) {
    out->mMin.x = bloke->mPlace.mPos.x - kBlokeBoxes[bloke->mLook].x;
    out->mMin.y = bloke->mPlace.mPos.y + kBlokeCenters[bloke->mLook].y - kBlokeBoxes[bloke->mLook].y;
    out->mMin.z = bloke->mPlace.mPos.z - kBlokeBoxes[bloke->mLook].z;
    out->mMax.x = bloke->mPlace.mPos.x + kBlokeBoxes[bloke->mLook].x;
    out->mMax.y = bloke->mPlace.mPos.y + kBlokeCenters[bloke->mLook].y + kBlokeBoxes[bloke->mLook].y;
    out->mMax.z = bloke->mPlace.mPos.z + kBlokeBoxes[bloke->mLook].z;
    return true;
}

void ObjBlokeDeathSound(ObjBloke*) {}

// ---- What makes them and takes them away

static inline void RemoveKind(WObject* object, s32 kind) {
    if (WObjectIs(object, kind)) WObjectRemoveKind(object, kind);
}

bool ObjBlokeInit(ObjBloke* bloke, u32 look, const LevelObject* record, s32 anim) {
    WObjectAddKind(bloke, 8);
    WObjectAddKind(bloke, 9);
    WObjectAddKind(bloke, 0x33);
    WObjectAddKind(bloke, 0x3A);
    bloke->mLook = look;
    bloke->mFrame = 0.0f;
    bloke->mState = kBlokeMoving;
    bloke->mNextState = kNoBlokeState;
    bloke->mStateWait = 0.0f;
    AiFiringInit(bloke, "", nullptr, record, reinterpret_cast<AiGunFire>(ObjBlokeFire), 3);
    bloke->mAnims = nullptr;
    bloke->mAnim = kNumBlokeAnims;
    Face(bloke)->PlayAnim(anim);
    RemoveKind(bloke, 0x26);
    RemoveKind(bloke, 0x25);
    RemoveKind(bloke, 0x27);
    RemoveKind(bloke, 0x28);
    return true;
}

void ObjBlokeDestroy(ObjBloke* bloke) {
    if (bloke->mAnims) {
        AiSharedGiveModel(&gAiShared);
        AnimHandlerStop(bloke->mAnims, 0);
        AnimHandlerDelete(bloke->mAnims, 1);
    }
    const AiGenericMove* const move = bloke->mMoving.mState->mMove;
    if (move && (move->mFlags & kMoveSolid)) RaysRemoveObject(bloke->mRays);
    AiMovingDestroy(bloke);
}
