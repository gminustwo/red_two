#include "Game/AiShared.hpp"

#include "Engine/Math.hpp"
#include "Game/Ai.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/MissionTables.hpp"
#include "Game/Wingmen.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"

AiShared gAiShared;

void AiSharedInit(AiShared* shared) {
    shared->mWingsHeld = 0;
    shared->mTanX = 1000000.0f;
    shared->mTanY = 1000000.0f;
    shared->mRightX = 1.0f;
    shared->mRightZ = 0.0f;
    shared->x24_ = 0;
    const s32 mission = gGame.mMission;
    if (mission == 0 || mission == 1 || mission == 3 || mission == 6 || mission == 7 || mission == 8 || mission == 10 ||
        mission == 15 || mission == 16 || mission == 17)
        shared->mGravity = 40.0f;
    else
        shared->mGravity = 0.0f;
    shared->mMostModels = 40;
    shared->mNumPlanes = 10;
    if (shared->mNumPlanes == 0)
        shared->mPlanes = nullptr;
    else
        shared->mPlanes = static_cast<AiPlane*>(HeapAlloc(shared->mNumPlanes * sizeof(AiPlane), 0));
}

void AiSharedUpdate(AiShared* shared) {
    shared->mTanX = fn_80053800(0.5f * gGame.mCamera.mFovX);
    shared->mTanY = fn_80053800(0.5f * 0.017453292f * gGame.mCamera.mFovY);
    Vec3 right;
    right.x = 1.0f;
    right.y = 0.0f;
    right.z = 0.0f;
    const Mtx34 view = gGame.mCamera.mView;
    fn_7FC8FBEC(&right, &view, &right);
    right.y = 0.0f;
    if (fn_7FC90D50(&right) < 0.5f) {
        right.x = 1.0f;
        right.z = 0.0f;
    }
    shared->mRightX = right.x;
    shared->mRightZ = right.z;
    Craft* const craft = gCraftManager.mCraft;
    shared->mWingsPressed = 0;
    if (craft) {
        const f32 wings = craft->mInput->Button(craft->GetInput()->mWingsMask);
        if (wings) {
            if (!shared->mWingsHeld) shared->mWingsPressed = 1;
            shared->mWingsHeld = 1;
        } else {
            shared->mWingsHeld = 0;
        }
    }
    shared->x24_ = 0;
}

bool AiSharedTakeModel(AiShared* shared) {
    if (shared->mNumModels < shared->mMostModels || gGame.mInScene) {
        shared->mNumModels++;
        return true;
    }
    return false;
}

void AiSharedGiveModel(AiShared* shared) { shared->mNumModels--; }

void AiSharedSetPlane(AiShared* shared, s32 plane, const Vec3* a, const Vec3* b, const Vec3* c, s32 r8) {
    if (plane < 0 || plane >= shared->mNumPlanes) {
        LogPrintf("Too many bloke planes Tony %d!\n", plane);
        return;
    }
    Vec3 normal;
    Vec3 side;
    VecSub(&normal, a, b);
    VecSub(&side, b, c);
    fn_7FC8FC40(&normal, &normal, &side);
    if (fn_7FC90D50(&normal) < 0.9f || normal.y == 0.0f) {
        normal.x = 0.0f;
        normal.y = 1.0f;
        normal.z = 0.0f;
    }
    shared->mPlanes[plane].mPoint = *a;
    shared->mPlanes[plane].mNormal = normal;
    shared->mPlanes[plane].x18_ = r8;
}

void AiSharedGetPlane(AiShared* shared, s32 plane, Vec3* point, Vec3* normal) {
    if (plane >= shared->mNumPlanes || plane < 0) {
        LogPrintf("dodgy ai ground plane %d\n", plane);
        point->x = 0.0f;
        point->y = 0.0f;
        point->z = 0.0f;
        normal->x = 0.0f;
        normal->y = 1.0f;
        normal->z = 0.0f;
        return;
    }
    *point = shared->mPlanes[plane].mPoint;
    *normal = shared->mPlanes[plane].mNormal;
}

s32 AiSharedHeight(AiShared* shared, s32 plane, const Vec3* pos, f32* height) {
    if (plane >= shared->mNumPlanes || plane < 0) return false;
    const AiPlane* const planes = shared->mPlanes;
    *height = planes[plane].mPoint.y - ((pos->x - planes[plane].mPoint.x) * planes[plane].mNormal.x +
                                        (pos->z - planes[plane].mPoint.z) * planes[plane].mNormal.z) /
                                           planes[plane].mNormal.y;

    return true;
}

s32 fn_7FCE52A4(AiShared* shared, ObjectId target) {
    if (target != gCraftManager.mCraft->mId) return true;
    if (shared->x24_) return false;
    shared->x24_ = 1;
    return true;
}

void AiLevelOpen(s32 r3) {
    AiSharedInit(&gAiShared);
    WingmenOpen(r3);
    AiSeekersReset();
    AiGunsReset();
}

void AiLevelUpdate(f32) { AiSharedUpdate(&gAiShared); }

void AiLevelClose() {
    if (gAiShared.mPlanes) {
        HeapFree(gAiShared.mPlanes);
        gAiShared.mPlanes = nullptr;
    }
}
