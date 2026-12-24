#include "Game/TechUpgrade.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/AiMover.hpp"
#include "Game/AiObjects.hpp"
#include "Game/CraftParts.hpp"
#include "Game/IonSparks.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayCast.hpp"
#include "Sdk/GX.hpp"
#include "System/Random.hpp"

extern const u32 lbl_7FDCE00C[];    // OBJtechUpgrade's

enum { kRecordTaken = 0x200000 };   // LevelObject::mFlags, a guess

GXColor gTechUpgradeSparks = {255, 255, 255, 50};

struct NewTechUpgrade : NewSimple {
    TABLE(NewTechUpgrade)
    u8 x11c_[0xA0];

    NewTechUpgrade() { SET_TABLE(lbl_7FDCE00C); }
};
CHECK_SIZEOF(NewTechUpgrade, sizeof(ObjTechUpgrade));

WObject* ObjTechUpgradeNew() { return reinterpret_cast<WObject*>(new NewTechUpgrade); }

void ObjTechUpgradeDestroy(ObjTechUpgrade* upgrade) {
    fn_7FD8B2F0(upgrade);
    AiMoveDestroy(&upgrade->mMove);
    WObject* const object = upgrade;
    if (object) object->mTable->Delete(object, 1);
}

bool ObjTechUpgradeInit(WObject* object, LevelObject* record) {
    ObjTechUpgrade* const upgrade = static_cast<ObjTechUpgrade*>(object);
    AiMoveInit(&upgrade->mMove, upgrade, record);
    record->mFlags |= 0x10000;
    if (!fn_7FD8B35C(upgrade, record, nullptr)) return false;
    if (upgrade->mRays) {
        RaysRemoveObject(upgrade->mRays);
        upgrade->mRays = nullptr;
    }
    WObjectAddKind(upgrade, 0x34);
    WObjectAddKind(upgrade, 0x37);
    ModelSetShadow(upgrade->mModel, 0, 3);
    upgrade->mTaken = 0.0f;
    for (u32 i = 0; i < ObjTechUpgrade::kNumLayers; i++) {
        upgrade->mAngles[i].x = 360.0f / 255.0f * s32(Random() & 0xFF);
        upgrade->mAngles[i].y = 360.0f / 255.0f * s32(Random() & 0xFF);
        upgrade->mAngles[i].z = 360.0f / 255.0f * s32(Random() & 0xFF);
        upgrade->mSpeeds[i].x = 1000.0f / 255.0f * s32(Random() & 0xFF) - 500.0f;
        upgrade->mSpeeds[i].y = 1000.0f / 255.0f * s32(Random() & 0xFF) - 500.0f;
        upgrade->mSpeeds[i].z = 1000.0f / 255.0f * s32(Random() & 0xFF) - 500.0f;
    }
    return true;
}

ObjTechUpgrade* ObjTechUpgradeDelete(ObjTechUpgrade* upgrade, s16 how) {
    if (upgrade) {
        SetTable(upgrade, 0x80, lbl_7FDCE00C);
        CloseSimple(reinterpret_cast<ObjectFront*>(upgrade));
        if (how > 0) WObjectFree(upgrade);
    }
    return upgrade;
}

void ObjTechUpgradeUpdate(ObjTechUpgrade* upgrade) {
    if (upgrade->mTaken > 0.0f) {
        if ((upgrade->mTaken -= 2.0f * gObjectDelta) <= 0.0f) {
            upgrade->mRecord->mFlags |= kRecordTaken;
            ObjectDelete(upgrade);
            return;
        }
        upgrade->mPlace.mScale = (1.0f - fn_7FC8E78C(upgrade->mTaken * 3.1415927f)) / 2.0f;
        PlacementMatrix(&upgrade->mPlace, &upgrade->mMatrix);
    }
    AiMoveUpdate(&upgrade->mMove, gObjectDelta);
    ModelMoved(upgrade->mModel);
    PlacementMatrix(&upgrade->mPlace, &upgrade->mMatrix);
    for (u32 i = 0; i < ObjTechUpgrade::kNumLayers; i++)
        VecAddScaled(&upgrade->mAngles[i], &upgrade->mAngles[i], &upgrade->mSpeeds[i], gObjectDelta);
    upgrade->mScaleX = 0.7f + 0.2f / 255.0f * s32(Random() & 0xFF) - 0.1f;
    upgrade->mScaleY = 0.7f + 0.2f / 255.0f * s32(Random() & 0xFF) - 0.1f;
}

void ObjTechUpgradeTake(ObjTechUpgrade* upgrade) { upgrade->mTaken = 1.0f; }

void ObjTechUpgradeDraw(ObjTechUpgrade* upgrade, s32 pass) {
    switch (pass) {
    case 0: ModelShadow(upgrade->mModel, &upgrade->mMatrix, upgrade->xdc_, 1.0f); break;
    case 3: ModelDraw(upgrade->mModel, 0, &upgrade->mMatrix, 0x98, 0.0f); break;
    case 1: upgrade->xdc_ = ModelDraw(upgrade->mModel, 0, &upgrade->mMatrix, 0, 0.0f); break;
    case 5: ModelDraw(upgrade->mModel, 0, &upgrade->mMatrix, 0x4C0002, 0.0f); break;
    case 2: {
        Mtx34 matrix;
        Mtx34 larger;
        IonSparksSetUpDraw(upgrade->mAngles, upgrade->mScaleX, upgrade->mScaleY, kIonGreen);
        fn_800366EC(1, gTechUpgradeSparks);
        PlacementMatrix(&upgrade->mPlace, &matrix);
        fn_7FC8FEC4(&larger, 1.1f);
        fn_7FC90610(&matrix, &matrix, &larger);
        ModelDraw(upgrade->mModel, 0, &matrix, 0x800098, 0.0f);
        break;
    }
    }
}
