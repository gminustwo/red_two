#include "Game/ObjHangar.hpp"

#include "Engine/LevelRenderer.hpp"
#include "Engine/LightSets.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Controls.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/Hangar.hpp"
#include "Game/HangarCraft.hpp"
#include "Game/HangarPilot.hpp"
#include "Game/LevelPlace.hpp"
#include "Game/NewObject.hpp"
#include "Game/RayTests.hpp"
#include "Game/Sounds.hpp"

ObjectId gHangarPilot = kNoObject;

extern const u32 lbl_7FDDF140[];    // OBJhangar


enum {
    kButtonA = 0x100,
    kSoundChosen = 0x1E3,
    kSoundRefused = 0x1E4
};

struct NewHangar : NewObject {
    TABLE(NewHangar)
    u8 xe0_[0x14];

    NewHangar() { SET_TABLE(lbl_7FDDF140); }
};
CHECK_SIZEOF(NewHangar, sizeof(ObjHangar));

static inline void Drop(WObject* object) {
    WObject* const it = object;
    if (it) it->mTable->Delete(it, 1);
}

WObject* HangarNew() {
    NewHangar* const hangar = new NewHangar;
    return reinterpret_cast<WObject*>(hangar);
}

void HangarDestroy(ObjHangar* hangar) {
    RaysRemoveObject(hangar->mRays);
    ModelDelete(hangar->mModel);
    Drop(hangar);
}

// The compiler's form of the destructor: how > 0 frees the memory as well.
ObjHangar* HangarDelete(ObjHangar* hangar, s16 how) {
    if (hangar) {
        SetTable(hangar, 0x80, lbl_7FDDF140);
        WObjectDelete(hangar, 0);
        if (how > 0) WObjectFree(hangar);
    }
    return hangar;
}

bool HangarInit(ObjHangar* hangar, LevelObject* record) {
    hangar->mKind = reinterpret_cast<const LevelHangar*>(record)->mKind;
    hangar->mNearCraft = kNoHangarCraft;
    hangar->mNear = kNoObject;
    hangar->mLocked = true;
    WObjectAddKind(hangar, 4);
    WObjectAddKind(hangar, 43);
    WObjectAddKind(hangar, 9);
    hangar->mModel = ModelNew(record->mModel, 0);
    fn_7FC22824(&hangar->mPlace, record);
    if (hangar->mKind == kHangar19 && (CraftMask(hangar->mKind, gGame.mNextMission) & (1 << kHangarTie | 1 << kHangarVader)))
        ModelSetCallback(hangar->mModel, 0, 0, HangarCallback);
    ModelPoseFor(hangar, hangar->mModel);
    lbl_800957A8 = gHangarOfCraft = GetId(hangar);
    hangar->mRays = RaysAddObject(hangar);
    return true;
}

void HangarUpdateObject(ObjHangar* hangar) {
    if (!ObjectById(hangar->mNear)) return;
    if (!hangar->mLocked) {
        if (ControlsPressed(kButtonA)) {
            fn_7FD636EC(ObjectById(gHangarPilot));
            HangarChoose();
            fn_7FD5123C(kSoundChosen, 0x40);
            HangarCraftSetChosen(static_cast<ObjHangarCraft*>(ObjectById(hangar->mNear)), true);
        }
    } else if (ControlsPressed(kButtonA)) {
        fn_7FD5123C(kSoundRefused, 0x40);
    }
}

void HangarDrawObject(ObjHangar* hangar, s32 pass) {
    Mtx34 matrix;
    PlacementMatrix(&hangar->mPlace, &matrix);
    switch (pass) {
    case 1:
        fn_7FD2DED4(lbl_80096110);
        hangar->xdc_ = ModelDraw(hangar->mModel, 0, &matrix, 0, 0.0f);
        fn_7FD2DED4(1);
        break;
    }
}

void HangarCallback(void* hangar, ModelDrawPart* part) { HangarHidePart(static_cast<ObjHangar*>(hangar), part); }

bool HangarHidePart(ObjHangar*, ModelDrawPart* part) {
    if (part->x10_ == 0) {
        // Something that would be in the way of the two TIE fighters: far below, where nobody sees it
        fn_7FC8FF44(reinterpret_cast<Mtx34*>(part->x0c_), 0.0f, -10000.0f, 0.0f);
        return true;
    }
    return false;
}

void HangarSetNear(ObjHangar* hangar, s32 craft, ObjectId object, bool locked, s32 scene) {
    hangar->mLocked = locked;
    if (craft != kNoHangarCraft) {
        if (hangar->mNearCraft == kNoHangarCraft) {
            hangar->mNear = object;
            hangar->mNearCraft = craft;
            HangarNear(object, craft, locked, scene);
        }
    } else {
        hangar->mNear = kNoObject;
        hangar->mNearCraft = craft;
        HangarNear(-1, craft, locked, scene);
    }
}

bool HangarX44(ObjHangar*) { return true; }
