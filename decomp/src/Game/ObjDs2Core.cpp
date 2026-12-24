#include "Game/ObjDs2Core.hpp"

#include "Engine/Math.hpp"
#include "Engine/Movie.hpp"
#include "Engine/MoviePlayer.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/ScreenFade.hpp"
#include "Game/Ai.hpp"
#include "Game/AiMover.hpp"
#include "Game/AiObjects.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/IonSparks.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/Picture.hpp"
#include "Game/Sounds.hpp"
#include "Game/Tunnel.hpp"
#include "Game/Weapons.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDD54D4[];    // OBJds2Fire
extern const u32 lbl_7FDD555C[];    // OBJCutsceneShield
extern const u32 lbl_7FDD55FC[];    // OBJds2CoreTower
extern const u32 lbl_7FDD56A0[];    // OBJds2Core


enum { kPosition = 9, kColor = 0xB, kTexture0 = 0xD, kTexture1 = 0xE };         // GX's numbers for parts of a vertex
enum { kBallSteps = 32, kBallRings = 16, kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };

Vec3* sBallVertices;         // lbl_80096078: kBallRings + 1 rings of kBallSteps
GXColor* sBallColors;        // for each ring
void* sBallList;
u32 sBallListSize;
bool sSceneShield;           // there is one

static const Vec3 kShieldPos = {21.995f, -820.355f, -24.661f};      // where its middle is, from the object
static const Mtx34 kBeamTexture = {{{0.3f, 0.0f, 0.0f, 0.5f}, {0.0f, -0.9f, 0.0f, 0.5f}, {0.0f, 0.0f, 0.0f, 1.0f}}};
u32 sShieldLight = 0xC8FFC8FF;
GXColor sSparksColor = {0xFF, 0xFF, 0xFF, 0x3C};

struct NewDs2Core : NewSimpleAi {
    TABLE(NewDs2Core)
    u8 x140_[4];

    NewDs2Core() { SET_TABLE(lbl_7FDD56A0); }
};
CHECK_SIZEOF(NewDs2Core, sizeof(ObjDs2Core));

WObject* ObjDs2CoreNew() {
    NewDs2Core* const core = new NewDs2Core;
    return reinterpret_cast<WObject*>(core);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjDs2Core* ObjDs2CoreDelete(ObjDs2Core* core, s16 how) {
    if (core) {
        SetTable(core, 0x80, lbl_7FDD56A0);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(core));
        if (how > 0) WObjectFree(core);
    }
    return core;
}

static inline u16 TunnelPieceNow() {
    if (!gTunnel) return 0;
    return gTunnel->mCurrent;
}

void ObjDs2CoreUpdate(ObjDs2Core* core) {
    if (TunnelPieceNow() < 39)
        core->mShown = false;
    else
        core->mShown = true;
}

void ObjDs2CoreDraw(ObjDs2Core* core, s32 pass) {
    if (core->mShown || gGame.mInScene) ObjSimpleAiDraw(core, pass);
}

bool ObjDs2CoreWreck(ObjDs2Core* core, const HitInfo* hit) {
    AiFace(core)->DeathSound(hit);
    AiFace(core)->DeathEffect(hit);
    SetRecordFlag(core, 0x200000);
    ObjectDelete(core);
    return true;
}

void ObjDs2CoreDeathSound(ObjDs2Core* core, const HitInfo*) { fn_7FD512F8(0x19F, &core->mPlace, 0); }

void Ds2ShieldsOpen() {
    if (gGame.mMission != 10) return;
    int steps = kBallSteps;
    int rings = kBallRings;
    int perRing = steps * 2 + 2;
    u32 listSize = rings * (perRing * 3 + 32) + 128;
    sBallList = HeapAlloc(listSize, 0);
    DCInvalidateRange(reinterpret_cast<u32>(sBallList), listSize);
    sBallVertices = static_cast<Vec3*>(HeapAlloc((kBallRings + 1) * kBallSteps * sizeof(Vec3), 0));
    sBallColors = static_cast<GXColor*>(HeapAlloc((rings + 1) * sizeof(GXColor), 0));
    fn_80037410(sBallList, listSize);
    for (int ring = 0; ring < kBallRings; ring++) {
        fn_80033130(0x98, 0, perRing);
        for (int step = 0; step < kBallSteps; step++) {
            gGxFifo.mU16 = (ring + 1) * kBallSteps + step;
            gGxFifo.mU8 = ring + 1;
            gGxFifo.mU16 = ring * kBallSteps + step;
            gGxFifo.mU8 = ring;
        }
        gGxFifo.mU16 = (ring + 1) * kBallSteps;
        gGxFifo.mU8 = ring + 1;
        gGxFifo.mU16 = ring * kBallSteps;
        gGxFifo.mU8 = ring;
    }
    sBallListSize = fn_800374D8();
    Vec3* vertex = sBallVertices;
    for (int ring = 0; ring <= kBallRings; ring++) {
        f32 cosine;
        f32 radius;
        const f32 height = fn_7FC8E518(&radius, 3.14159265f / 32 * (ring - 8));
        for (int step = 0; step < kBallSteps; step++) {
            const f32 sine = fn_7FC8E518(&cosine, 3.14159265f / 16 * step);
            vertex->x = sine * radius;
            vertex->y = height;
            vertex->z = cosine * radius;
            vertex++;
        }
    }
    DCFlushRange(sBallVertices, (kBallRings + 1) * kBallSteps * sizeof(Vec3));
    MemSet(sBallColors, 0x6E, rings * sizeof(GXColor));
    sBallColors[0].a = 0;
    sBallColors[kBallRings].a = 0;
    DCFlushRange(sBallColors, rings * sizeof(GXColor));
}

void Ds2ShieldsClose() {
    if (gGame.mMission != 10) return;
    HeapFree(sBallList);
    HeapFree(sBallVertices);
    HeapFree(sBallColors);
}

void Ds2ShieldInit(Ds2Shield* shield, bool inScene) {
    for (u32 i = 0; i < Ds2Shield::kNumLayers; i++) {
        shield->mAngles[i].x = 360.0f / 255.0f * s32(Random() & 0xFF);
        shield->mAngles[i].y = 360.0f / 255.0f * s32(Random() & 0xFF);
        shield->mAngles[i].z = 360.0f / 255.0f * s32(Random() & 0xFF);
        shield->mSpeeds[i].x = 1000.0f / 255.0f * s32(Random() & 0xFF) - 500.0f;
        shield->mSpeeds[i].y = 1000.0f / 255.0f * s32(Random() & 0xFF) - 500.0f;
        shield->mSpeeds[i].z = 1000.0f / 255.0f * s32(Random() & 0xFF) - 500.0f;
    }
    shield->mBallAlpha = 1.0f;
    shield->mBeamAlpha = 1.0f;
    shield->mSize = 1.0f;
    shield->mInScene = inScene;
    shield->mOn = true;
}

void Ds2ShieldHurt(Ds2Shield* shield) {
    if (!gCraftManager.GetCraft()) return;
    Vec3 way;
    Vec3 middle = kShieldPos;
    Vec3 at;
    VecAdd(&at, &shield->mObject->mPlace.mPos, &middle);
    VecSub(&way, &gCraftManager.GetCraft()->mPlace.mPos, &at);
    if (fn_7FC90A9C(&way) > 200.0f) return;
    const f32 damage = 150.0f * gObjectDelta;
    HitInfo hit;
    HitClear(&hit);
    hit.mWhere = nullptr;
    hit.mShooter = kNoObject;
    hit.mSide = 2;
    hit.x00_ = -1;
    hit.mKind = 0;
    hit.mAmount = damage;
    hit.mDirection = nullptr;
    HitObjectId(&hit, gCraftManager.GetCraft()->mId);
}

void Ds2ShieldDraw(Ds2Shield* shield) {
    if (!shield->mOn) return;
    if (sSceneShield && !shield->mInScene) return;
    IonSparksSetUpDraw(shield->mAngles, 0.6f + shield->mScaleX, 1.0f + shield->mScaleY, kIonBlue);
    fn_80036468(0, 15, 11, 8, 15);
    fn_80036AEC(0, 0, 0, 2);
    fn_80036468(1, 15, 11, 8, 0);
    fn_80036AEC(1, 1, 1, 2);
    fn_80036468(2, 15, 11, 8, 0);
    fn_80036AEC(2, 2, 2, 2);
    fn_80036468(3, 15, 11, 8, 0);
    fn_80036AEC(3, 3, 3, 2);
    fn_80036468(4, 15, 11, 8, 0);
    fn_80036AEC(4, 4, 4, 2);
    Mtx34 place;
    Mtx34 scale;
    Mtx34 matrix;
    GXColor color;
    color.a = 255.0f * shield->mBallAlpha;
    fn_800344AC(2, color);
    fn_800347C8(2, 1, 0, 1, 0, 2, 1);
    fn_8003477C(1);
    fn_800333A4(0);
    fn_800322F4();
    fn_80031E54(kPosition, 3);
    fn_80031E54(kColor, 2);
    fn_80032340(0, kPosition, 1, 4, 0);
    fn_80032340(0, kColor, 1, 5, 0);
    fn_8003785C(0);
    PlacementMatrix(&shield->mObject->mPlace, &place);
    fn_7FC90610(&place, &gObjectCamera->mWorld, &place);
    fn_7FC8FE8C(&scale, 200.0f * shield->mSize, 140.0f * (1.0f + 0.5f * (shield->mSize - 1.0f)), 200.0f * shield->mSize);
    if (!shield->mInScene)
        fn_7FC907F8(&scale, 21.995f, -820.355f, -24.661f);
    else
        fn_7FC907F8(&scale, 21.995f, -20.0f, -24.661f);
    fn_7FC90610(&matrix, &place, &scale);
    fn_8003777C(&matrix, 0);
    fn_80037BB4(0);
    fn_80032738(kPosition, sBallVertices, sizeof(Vec3));
    fn_80032738(kColor, sBallColors, sizeof(GXColor));
    fn_800375AC(sBallList, sBallListSize);
    color.a = 255.0f * shield->mBeamAlpha;
    fn_800344AC(2, color);
    fn_80037898(&kBeamTexture, 0x79, 0);
    fn_7FC8FE8C(&scale, 15.0f, 150.0f, 15.0f);
    if (!shield->mInScene) fn_7FC907F8(&scale, 21.995f, -800.355f, -24.661f);
    fn_7FC90610(&matrix, &place, &scale);
    fn_8003777C(&matrix, 0);
    fn_80037BB4(0);
    fn_80032738(kPosition, sBallVertices, sizeof(Vec3));
    fn_80032738(kColor, sBallColors, sizeof(GXColor));
    fn_800375AC(sBallList, sBallListSize);
}

ObjDs2CoreTower* ObjDs2CoreTowerDelete(ObjDs2CoreTower* tower, s16 how) {
    if (tower) {
        SetTable(tower, 0x80, lbl_7FDD55FC);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(tower));
        if (how > 0) WObjectFree(tower);
    }
    return tower;
}

bool ObjDs2CoreTowerWreck(ObjDs2CoreTower* tower, const HitInfo* hit) {
    AiFace(tower)->DeathSound(hit);
    AiFace(tower)->DeathEffect(hit);
    SetRecordFlag(tower, 0x200000);
    ObjectDelete(tower);
    return true;
}

static inline void ShieldUpdate(Ds2Shield* shield) {
    if (!shield->mOn) return;
    for (u32 i = 0; i < Ds2Shield::kNumLayers; i++)
        VecAddScaled(&shield->mAngles[i], &shield->mAngles[i], &shield->mSpeeds[i], gObjectDelta);
    shield->mScaleX = 0.2f / 65535.0f * s32(Random() & 0xFFFF) - 0.1f;
    shield->mScaleY = 0.2f / 65535.0f * s32(Random() & 0xFFFF) - 0.1f;
    Vec3 at;
    at.x = 21.995f + shield->mObject->mPlace.mPos.x;
    at.y = shield->mObject->mPlace.mPos.y - 820.0f;
    at.z = -24.661f + shield->mObject->mPlace.mPos.z;
    fn_7FD34238(lbl_80096200, lbl_8009611C, 0, &sShieldLight, &at, 400.0f);
    Ds2ShieldHurt(shield);
}

void ObjDs2CoreTowerUpdate(ObjDs2CoreTower* tower) {
    ObjSimpleAiUpdate(tower);
    ShieldUpdate(&tower->mShield);
    if (tower->mSparks.mOn) {
        for (u32 i = 0; i < Ds2Sparks::kNumLayers; i++)
            VecAddScaled(&tower->mSparks.mAngles[i], &tower->mSparks.mAngles[i], &tower->mSparks.mSpeeds[i], gObjectDelta);
        tower->mSparks.mScaleX = 0.7f + 0.2f / 255.0f * s32(Random() & 0xFF) - 0.1f;
        tower->mSparks.mScaleY = 0.7f + 0.2f / 255.0f * s32(Random() & 0xFF) - 0.1f;
    }
}

void ObjDs2CoreTowerDraw(ObjDs2CoreTower* tower, s32 pass) {
    switch (pass) {
    case 1: tower->xdc_ = ModelDraw(tower->mModel, 0, &tower->mMatrix, 0, 0.0f); break;
    case 5: ModelDraw(tower->mModel, 0, &tower->mMatrix, kDrawMirrored, 0.0f); break;
    case 2:
        if (tower->mSparks.mOn) {
            IonSparksSetUpDraw(tower->mSparks.mAngles, tower->mSparks.mScaleX, tower->mSparks.mScaleY, kIonBlue);
            fn_800366EC(1, sSparksColor);
            Mtx34 matrix;
            PlacementMatrix(&tower->mPlace, &matrix);
            ModelDraw(tower->mModel, 0, &matrix, 0x800098, 0.0f);
        }
        Ds2ShieldDraw(&tower->mShield);
        break;
    }
}

void ObjDs2CoreTowerDeathSound(ObjDs2CoreTower* tower, const HitInfo*) { fn_7FD512F8(0x19F, &tower->mPlace, 0); }

struct NewShield {
    bool mOn;
    WObject* mObject;               // +0x04
    u8 x08_[0x8C];

    NewShield(WObject* object) {
        mObject = object;
        mOn = false;
    }
};
struct NewCutsceneShield : NewObject {
    TABLE(NewCutsceneShield)
    NewShield mShield;              // +0xE0
    u8 x174_[0x14];

    CALLED NewCutsceneShield() : mShield(reinterpret_cast<WObject*>(this)) { SET_TABLE(lbl_7FDD555C); }
};
CHECK_SIZEOF(NewCutsceneShield, sizeof(ObjCutsceneShield));

ObjCutsceneShield* ObjCutsceneShieldNew() {
    NewCutsceneShield* const object = new NewCutsceneShield;
    return reinterpret_cast<ObjCutsceneShield*>(object);
}

void ObjCutsceneShieldDestroy(ObjCutsceneShield* object) {
    if (object->mActive && !(object->mFlags & 0x8)) {
        object->mActive = false;
        object->mFlags &= ~(kObjectDelete | kObjectDeleting);
    } else {
        sSceneShield = false;
        if (object) object->mTable->Delete(object, 1);
    }
}

ObjCutsceneShield* ObjCutsceneShieldDelete(ObjCutsceneShield* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDD555C);
        WObjectDelete(object, 0);
        if (how > 0) WObjectFree(object);
    }
    return object;
}

bool ObjCutsceneShieldInit(ObjCutsceneShield* object, const Placement* place, f32 size, f32 time) {
    WObjectAddKind(object, 0);
    WObjectAddKind(object, 0x37);
    object->mPlace = *place;
    object->mPlace.x3c_ = 0.0f;
    VecZero(&object->mPlace.x30_);
    object->mGrowth = (size - 1.0f) / time;
    object->mBallFade = 1.0f / (object->mFadeWait = 0.5f * time);
    object->mBeamFade = 6.0f;
    Ds2ShieldInit(&object->mShield, true);
    sSceneShield = true;
    object->mFramesLeft = 6;
    object->mActive = true;
    return true;
}

void ObjCutsceneShieldUpdate(ObjCutsceneShield* object) {
    if (object->mActive) {
        object->mShield.mSize += object->mGrowth * gObjectDelta;
        if (object->mFadeWait <= 0.0f)
            object->mShield.mBallAlpha =
                FClamp(object->mShield.mBallAlpha - object->mBallFade * gObjectDelta, 0.0f, 1.0f);
        else
            object->mFadeWait -= gObjectDelta;
        object->mShield.mBeamAlpha = FClamp(object->mShield.mBeamAlpha - object->mBeamFade * gObjectDelta, 0.0f, 1.0f);
        if (object->mShield.mBallAlpha == 0.0f && object->mShield.mBeamAlpha == 0.0f)
            ObjectDelete(object);
        else
            ShieldUpdate(&object->mShield);
    } else {
        if (--object->mFramesLeft == 0) ObjectDelete(object);
    }
}

void ObjCutsceneShieldDraw(ObjCutsceneShield* object, s32 pass) {
    if (object->mActive && pass == 2) Ds2ShieldDraw(&object->mShield);
}

ObjDs2Fire* ObjDs2FireDelete(ObjDs2Fire* fire, s16 how) {
    if (fire) {
        SetTable(fire, 0x80, lbl_7FDD54D4);
        CloseAi(reinterpret_cast<ObjectFront*>(fire));
        if (how > 0) WObjectFree(fire);
    }
    return fire;
}

void ObjDs2FireUpdate(ObjDs2Fire* fire) {
    AiObjectUpdate(fire);
    AiMoveUpdate(&fire->mMoving, gObjectDelta);
    fire->mAngle += 3.14159265f * gObjectDelta * 0.7f;
    if (fire->mAngle >= 6.2831853f) fire->mAngle -= 6.2831853f;
    Vec3 way;
    const Camera* const camera = gObjectCamera;
    VecSub(&way, &fire->mPlace.mPos, &camera->mPlace.mPos);
    const f32 distance = fn_7FC90A9C(&way);
    const f32 near = 1.0f - FClamp(1.0f / 650.0f * (distance - 30.0f), 0.0f, 1.0f);
    fire->mSpan = 127.0f - 75.0f * near;
    fire->mVolume = s32(27.0f * near) + 100;
    fire->mSound = sndFXCheck(fire->mSound);
    if (fire->mSound == kNoVoiceId) {
        fire->mSound = SoundPlayPanned(0x1A0, 0x40, fire->mSpan, fire->mVolume);
    } else {
        sndFXCtrl(fire->mSound, kControlVolume, fire->mVolume);
        sndFXCtrl(fire->mSound, kControlSpan, fire->mSpan);
    }
}

void ObjDs2FireDraw(ObjDs2Fire* fire, s32 pass) {
    if (fire->mModel) {
        Mtx34 matrix;
        PlacementMatrix(&fire->mPlace, &matrix);
        switch (pass) {
        case 3: break;
        case 1: fire->xdc_ = ModelDraw(fire->mModel, 0, &matrix, 0, 0.0f); break;
        case 2: ObjDs2FireDrawMovie(fire); break;
        case 5: break;
        }
    }
}

// A movie of flames over the whole picture. How strong it is at each place comes from a texture, which turns three times over.
void ObjDs2FireDrawMovie(ObjDs2Fire* fire) {
    const f32 distance = fn_7FC90B08(&gObjectCamera->mPlace.mPos, &fire->mPlace.mPos);
    if (distance > fire->mFar) return;
    f32 scale;
    if (distance < fire->mNear)
        scale = 1.0f;
    else
        scale = 1.0f - (distance - fire->mNear) / (fire->mFar - fire->mNear);
    scale *= 1.5f;
    if (!lbl_800961E0->mMovie || !fn_7FD839D4(lbl_800961E0->mMovie, nullptr)) return;
    fn_7FD33BDC(lbl_80096200);
    fn_8003785C(0x3C);
    Mtx34 half, forward, back, twice;
    Mtx44 projection;
    fn_8002FF74(&projection, 0.5f * gGame.mHeight, 0.5f * -gGame.mHeight, 0.5f * -gGame.mWidth, 0.5f * gGame.mWidth, 0.0f,
                1000.0f);
    fn_8003761C(&projection, 1);
    const f32 sine = fn_80053A18(fire->mAngle);
    const f32 cosine = fn_80053884(fire->mAngle);
    fn_7FC8FE8C(&half, 0.5f, 0.5f, 0.0f);
    forward.m[0][0] = scale * cosine;
    forward.m[0][1] = scale * -sine;
    forward.m[0][2] = 0.0f;
    forward.m[0][3] = 0.5f;
    forward.m[1][0] = scale * sine;
    forward.m[1][1] = scale * cosine;
    forward.m[1][2] = 0.0f;
    forward.m[1][3] = 0.5f;
    back.m[0][0] = scale * cosine;
    back.m[0][1] = scale * sine;
    back.m[0][2] = 0.0f;
    back.m[0][3] = 0.5f;
    back.m[1][0] = scale * -sine;
    back.m[1][1] = scale * cosine;
    back.m[1][2] = 0.0f;
    back.m[1][3] = 0.5f;
    twice.m[0][0] = scale * fn_80053884(2.0f * fire->mAngle);
    twice.m[0][1] = scale * -fn_80053A18(2.0f * fire->mAngle);
    twice.m[0][2] = 0.0f;
    twice.m[0][3] = 0.5f;
    twice.m[1][0] = scale * fn_80053A18(2.0f * fire->mAngle);
    twice.m[1][1] = scale * fn_80053884(2.0f * fire->mAngle);
    twice.m[1][2] = 0.0f;
    twice.m[1][3] = 0.5f;
    fn_8003477C(0);
    fn_80036C8C(7);
    fn_80032AA4(5);
    fn_80037898(&half, 0x1E, 1);
    fn_80037898(&forward, 0x21, 1);
    fn_80037898(&back, 0x24, 1);
    fn_80037898(&twice, 0x27, 1);
    fn_800327D4(0, 1, 4, 0x1E, 0, 0x7D);
    fn_800327D4(1, 1, 4, 0x1E, 0, 0x7D);
    fn_800327D4(2, 1, 5, 0x21, 0, 0x7D);
    fn_800327D4(3, 1, 5, 0x24, 0, 0x7D);
    fn_800327D4(4, 1, 5, 0x27, 0, 0x7D);
    fn_7FD836E4();
    fn_80035284(&fire->mTexture, 3);
    fn_80036AEC(4, 2, 3, 5);
    fn_80036AEC(5, 3, 3, 5);
    fn_80036AEC(6, 4, 3, 5);
    fn_80036468(4, 15, 15, 15, 0);
    fn_8003656C(4, 0, 0, 0, 1, 0);
    fn_80036468(5, 15, 15, 15, 0);
    fn_8003656C(5, 0, 0, 0, 1, 0);
    fn_80036468(6, 15, 15, 15, 0);
    fn_8003656C(6, 0, 0, 0, 1, 0);
    fn_800364E8(4, 7, 7, 7, 4);
    fn_8003662C(4, 0, 0, 0, 1, 0);
    fn_800364E8(5, 7, 0, 4, 7);
    fn_8003662C(5, 0, 0, 0, 1, 0);
    fn_800364E8(6, 7, 0, 4, 7);
    fn_8003662C(6, 0, 0, 0, 1, 0);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80037170(1);
    fn_80036F74(1, 4, 5, 5);
    fn_800370F8(0, 7, 0);
    fn_800333A4(0);
    fn_800322F4();
    fn_80031E54(kPosition, 1);
    fn_80031E54(kTexture0, 1);
    fn_80031E54(kTexture1, 1);
    fn_80032340(0, kPosition, 0, 4, 0);
    fn_80032340(0, kTexture0, 1, 4, 0);
    fn_80032340(0, kTexture1, 1, 4, 0);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    GXPosition2f32(-0.5f * gGame.mWidth, 0.5f * gGame.mWidth);
    GXPosition2f32(0.0f, 1.0f);
    GXPosition2f32(-0.5f, 0.5f);
    GXPosition2f32(0.5f * gGame.mWidth, 0.5f * gGame.mWidth);
    GXPosition2f32(1.0f, 1.0f);
    GXPosition2f32(0.5f, 0.5f);
    GXPosition2f32(0.5f * gGame.mWidth, -0.5f * gGame.mWidth);
    GXPosition2f32(1.0f, 0.0f);
    GXPosition2f32(0.5f, -0.5f);
    GXPosition2f32(-0.5f * gGame.mWidth, -0.5f * gGame.mWidth);
    GXPosition2f32(0.0f, 0.0f);
    GXPosition2f32(-0.5f, -0.5f);
    RestoreLens();
    MovieEndDraw();
}

// ---- What makes them and takes them away

void ObjDs2CoreDestroy(ObjDs2Core* core) {
    fn_7FD8B464(core);
    DeleteObject(core);
}

bool ObjDs2CoreInit(ObjDs2Core* core, const LevelObject* record) {
    if (!fn_7FD8B4C4(core, record, 0, false, nullptr)) return false;
    core->mShown = false;
    return true;
}

struct NewDs2Shield {
    bool mOn;
    bool mInScene;
    void* mObject;
    u8 x08_[0x8C];

    NewDs2Shield(void* object) {
        mObject = object;
        mOn = false;
    }
};
CHECK_SIZEOF(NewDs2Shield, sizeof(Ds2Shield));

struct NewDs2CoreTower : NewSimpleAi {
    TABLE(NewDs2CoreTower)
    NewDs2Shield mShield;
    u8 mSparks[sizeof(Ds2Sparks)];

    NewDs2CoreTower() : mShield(this) { SET_TABLE(lbl_7FDD55FC); }
};
CHECK_SIZEOF(NewDs2CoreTower, sizeof(ObjDs2CoreTower));

WObject* ObjDs2CoreTowerNew() {
    NewDs2CoreTower* const tower = new NewDs2CoreTower;
    return reinterpret_cast<WObject*>(tower);
}

void ObjDs2CoreTowerDestroy(ObjDs2CoreTower* tower) {
    fn_7FD8B464(tower);
    DeleteObject(tower);
}

bool ObjDs2CoreTowerInit(ObjDs2CoreTower* tower, const LevelObject* record) {
    if (!fn_7FD8B4C4(tower, record, 2, false, nullptr)) return false;
    WObjectAddKind(tower, 0x29);
    WObjectAddKind(tower, 0x37);
    tower->mSparks.mOn = false;
    if (StrCompareNoCase(record->mModel, "gfxds2coreinteriorcore") == 0 ||
        StrCompareNoCase(record->mModel, "gfxds2coreinteriortowerbent_") == 0) {
        Ds2ShieldInit(&tower->mShield, false);
    } else if (StrCompareNoCase(record->mModel, "gfxds2coreinteriortowerbent") == 0) {
        if (gGame.mMissionPart == 1) {
            for (u32 i = 0; i < Ds2Sparks::kNumLayers; i++) {
                tower->mSparks.mAngles[i].x = 360.0f / 255.0f * s32(Random() & 0xFF);
                tower->mSparks.mAngles[i].y = 360.0f / 255.0f * s32(Random() & 0xFF);
                tower->mSparks.mAngles[i].z = 360.0f / 255.0f * s32(Random() & 0xFF);
                tower->mSparks.mSpeeds[i].x = 1000.0f / 255.0f * s32(Random() & 0xFF) - 500.0f;
                tower->mSparks.mSpeeds[i].y = 1000.0f / 255.0f * s32(Random() & 0xFF) - 500.0f;
                tower->mSparks.mSpeeds[i].z = 1000.0f / 255.0f * s32(Random() & 0xFF) - 500.0f;
            }
            tower->mSparks.mOn = true;
        }
    }
    return true;
}

struct NewDs2Fire : NewAi {
    TABLE(NewDs2Fire)
    AiMove mMoving;
    u8 x128_[0x3C];

    NewDs2Fire() { SET_TABLE(lbl_7FDD54D4); }
};
CHECK_SIZEOF(NewDs2Fire, sizeof(ObjDs2Fire));

WObject* ObjDs2FireNew() {
    NewDs2Fire* const fire = new NewDs2Fire;
    return reinterpret_cast<WObject*>(fire);
}

bool ObjDs2FireInit(ObjDs2Fire* fire, const LevelObject* record) {
    PlacementReset(&fire->mPlace);
    fire->mModel = ModelNew(record->mModel, 0);
    AiObjectInit(fire, fire, record);
    AiMoveInit(&fire->mMoving, fire, record);
    WObjectAddKind(fire, 0x33);
    WObjectAddKind(fire, 0);
    WObjectAddKind(fire, 0x37);
    if (fire->mModel) ModelPoseFor(fire, fire->mModel);
    fn_7FD308BC("rogue2/NewFire.movie", 1);
    fire->mModelTexture = ModelFindTexture(fire->mModel, "lambert2");
    const PictureFile* const mask = static_cast<const PictureFile*>(fn_7FD5A93C("circleFireMask", nullptr));
    fn_7FCC9840(&fire->mTexture, nullptr, mask, mask->mColors, true);
    fire->mFar = static_cast<const LevelDs2Fire*>(record)->mFar;
    fire->mNear = static_cast<const LevelDs2Fire*>(record)->mNear;
    fire->mAngle = 0.0f;
    fire->x160_ = false;
    fire->mSpan = 0x7F;
    fire->mVolume = 100;
    fire->mSound = SoundPlayPanned(0x1A0, 0x40, fire->mSpan, fire->mVolume);
    return true;
}

void ObjDs2FireDestroy(ObjDs2Fire* fire) {
    AiObjectDestroy(fire);
    AiMoveDestroy(&fire->mMoving);
    if (fire->mModel) ModelDelete(fire->mModel);
    sndFXKeyOff(fire->mSound);
    DeleteObject(fire);
}
