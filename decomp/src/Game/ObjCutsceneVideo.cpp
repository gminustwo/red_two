#include "Game/ObjCutsceneVideo.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/MoviePlayer.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/LevelPlace.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Scene.hpp"
#include "Sdk/Printf.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDE2270[];    // OBJcutsceneVideoObj
extern const u32 lbl_7FDE21FC[];    // OBJcutsceneLogoObj

ObjectId gCutsceneMovieObject = kNoObject;

struct NewCutsceneVideo : NewObject {
    TABLE(NewCutsceneVideo)
    u8 xe0_[0x3C];

    NewCutsceneVideo() { SET_TABLE(lbl_7FDE2270); }
};
CHECK_SIZEOF(NewCutsceneVideo, sizeof(ObjCutsceneVideo));

struct NewCutsceneLogo : NewObject {
    TABLE(NewCutsceneLogo)
    u8 xe0_[0x18];

    NewCutsceneLogo() { SET_TABLE(lbl_7FDE21FC); }
};
CHECK_SIZEOF(NewCutsceneLogo, sizeof(ObjCutsceneLogo));

static inline void Drop(WObject* object) {
    WObject* const it = object;
    if (it) it->mTable->Delete(it, 1);
}

WObject* ObjCutsceneVideoNew() {
    NewCutsceneVideo* const video = new NewCutsceneVideo;
    return reinterpret_cast<WObject*>(video);
}

void ObjCutsceneVideoDestroy(ObjCutsceneVideo* video) {
    gCutsceneMovieObject = kNoObject;
    if (video->mPlays) fn_7FD30A38();
    if (video->mRays) RaysRemoveObject(video->mRays);
    if (video->mModel) ModelDelete(video->mModel);
    Drop(video);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjCutsceneVideo* ObjCutsceneVideoDelete(ObjCutsceneVideo* video, s16 how) {
    if (video) {
        SetTable(video, 0x80, lbl_7FDE2270);
        WObjectDelete(video, 0);
        if (how > 0) WObjectFree(video);
    }
    return video;
}

bool ObjCutsceneVideoInit(ObjCutsceneVideo* video, LevelObject* record) {
    WObjectAddKind(video, 0);
    WObjectAddKind(video, 0x37);
    PlacementReset(&video->mPlace);
    video->mModel = 0;
    fn_7FC22824(&video->mPlace, record);
    video->mRays = nullptr;
    video->mName[0] = 0;
    video->mPlays = false;
    video->mLoaded = false;
    video->mOver = false;
    video->mFrames = 0;
    video->mScale.x = 1.0f;
    video->mScale.y = 1.0f;
    video->mScale.z = 1.0f;
    video->mAlpha = 0xFF;
    return true;
}

static inline void SetScale(ObjCutsceneVideo* video, f32 scale) {
    video->mScale.x = scale;
    video->mScale.y = scale;
    video->mScale.z = scale;
}

bool ObjCutsceneVideoSetModel(ObjCutsceneVideo* video, const char* model) {
    video->mModel = ModelNew(model, 0);
    ModelSetFlags(video->mModel, 0x10000, 0);
    ModelPoseFor(video, video->mModel);
    StrCopy(video->mName, model + 3);
    video->mRays = RaysAddObject(video);
    if (StrCompareNoCase(video->mName, "deathstarexplosion") == 0) {
        if (gGame.mMission == 1)
            SetScale(video, 1.0f);
        else
            SetScale(video, 2.721f);
    }
    if (StrCompareNoCase(video->mName, "PlntXpld") == 0) SetScale(video, 10.0f);
    if (StrCompareNoCase(video->mName, "capitalship") == 0) {
        if (gGame.mMission == 22)
            SetScale(video, 0.05f);
        else if (gGame.mMission == 10)
            SetScale(video, 3.0f);
    }
    return true;
}

void ObjCutsceneVideoUpdate(ObjCutsceneVideo* video) {
    ModelPoseFor(video, video->mModel);
    if (video->mRays) RaysMoveObject(video, video->mRays);
    if (video->mOver && --video->mFrames == 0) ObjectDelete(video);
}

void CutsceneVideoDraw(ObjCutsceneVideo* video, s32 pass) {
    if (video->mOver || video->mAlpha == 0) return;
    if (!video->mModel) return;
    Mtx34 matrix;
    if (gGame.mMission == 22)
        PlacementMatrix(&video->mPlace, &matrix);
    else
        PlacementMatrixStretched(&video->mPlace, &matrix, &video->mScale);
    switch (pass) {
    case 2: video->xdc_ = ModelDraw(video->mModel, 0, &matrix, 0, 0.0f); break;
    }
}

void ObjCutsceneVideoUpdateAsleep(ObjCutsceneVideo* video) { video->mTable->Update(video); }

bool ObjCutsceneVideoX44(ObjCutsceneVideo*) { return true; }

void ObjCutsceneVideoMovieEnds() {
    ObjCutsceneVideo* const video = static_cast<ObjCutsceneVideo*>(ObjectById(gCutsceneMovieObject));
    if (video) ObjCutsceneVideoEnd(video);
}

void ObjCutsceneVideoEnd(ObjCutsceneVideo* video) {
    video->mOver = true;
    video->mFrames = 5;
}

s32 ObjCutsceneVideoSceneCue(ObjCutsceneVideo* video, u32 r4, u32 cue, u32 value, f32 time) {
    char file[0x100];
    switch (s32(cue)) {
    case 20:
        video->mAlpha = u8(FClamp(255.0f * *reinterpret_cast<const f32*>(value), 0.0f, 255.0f));
        ModelSetAlpha(video->mModel, video->mAlpha);
        return 2;
    case 14:
        if (gCutsceneMovieObject == kNoObject) {
            fn_80051498(file, "Rogue2/%s.movie", video->mName);
            gCutsceneMovieObject = video->mId;
            fn_7FD30B98(ObjCutsceneVideoMovieEnds);
            fn_7FD308BC(file, 2);
            video->mLoaded = true;
            video->mOver = false;
        }
        break;
    case 15:
        if (video->mLoaded && !video->mPlays) {
            fn_7FD30B8C(false);
            video->mPlays = true;
        }
        break;
    default: return fn_7FD56A6C(video, r4, cue, value, -1, time);
    }
    return 0;
}

WObject* ObjCutsceneLogoNew() {
    NewCutsceneLogo* const logo = new NewCutsceneLogo;
    return reinterpret_cast<WObject*>(logo);
}

void ObjCutsceneLogoDestroy(ObjCutsceneLogo* logo) {
    if (logo->mRays) RaysRemoveObject(logo->mRays);
    if (logo->mModel) ModelDelete(logo->mModel);
    Drop(logo);
}

ObjCutsceneLogo* ObjCutsceneLogoDelete(ObjCutsceneLogo* logo, s16 how) {
    if (logo) {
        SetTable(logo, 0x80, lbl_7FDE21FC);
        WObjectDelete(logo, 0);
        if (how > 0) WObjectFree(logo);
    }
    return logo;
}

bool ObjCutsceneLogoInit(ObjCutsceneLogo* logo, LevelObject* record) {
    WObjectAddKind(logo, 0);
    WObjectAddKind(logo, 0x33);
    PlacementReset(&logo->mPlace);
    logo->mModel = 0;
    fn_7FC22824(&logo->mPlace, record);
    logo->mRays = nullptr;
    logo->xf0_ = 0;
    logo->mScale.x = 1.0f;
    logo->mScale.y = 1.0f;
    logo->mScale.z = 1.0f;
    logo->mAlpha = 0xFF;
    return true;
}

bool ObjCutsceneLogoSetModel(ObjCutsceneLogo* logo, const char* model) {
    logo->mModel = ModelNew(model, 0);
    ModelSetFlags(logo->mModel, 0x10000, 0);
    ModelPoseFor(logo, logo->mModel);
    logo->mRays = RaysAddObject(logo);
    return true;
}

void ObjCutsceneLogoUpdate(ObjCutsceneLogo* logo) {
    ModelPoseFor(logo, logo->mModel);
    if (logo->mRays) RaysMoveObject(logo, logo->mRays);
}

void CutsceneLogoDraw(ObjCutsceneLogo* logo, s32 pass) {
    if (logo->mModel && logo->mAlpha) {
        Mtx34 matrix;
        PlacementMatrixStretched(&logo->mPlace, &matrix, &logo->mScale);
        switch (pass) {
        case 1: logo->xdc_ = ModelDraw(logo->mModel, 0, &matrix, 0, 0.0f); break;
        }
    }
}

void ObjCutsceneLogoUpdateAsleep(ObjCutsceneLogo* logo) { logo->mTable->Update(logo); }

bool ObjCutsceneLogoX44(ObjCutsceneLogo*) { return true; }

s32 ObjCutsceneLogoSceneCue(ObjCutsceneLogo* logo, u32 r4, u32 cue, u32 value, f32 time) {
    switch (s32(cue)) {
    case 20:
        logo->mAlpha = u8(FClamp(255.0f * *reinterpret_cast<const f32*>(value), 0.0f, 255.0f));
        ModelSetAlpha(logo->mModel, logo->mAlpha);
        return 2;
    }
    return fn_7FD56A6C(logo, r4, cue, value, -1, time);
}
