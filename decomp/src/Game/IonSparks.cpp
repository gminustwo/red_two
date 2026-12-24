#include "Game/IonSparks.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Game/CraftParts.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Sdk/GX.hpp"
#include "System/Random.hpp"

extern const u32 gIonSparksTable[];

enum { kMostIonBeams = 32 };

HudSprite gIonLooks[kNumIonLooks];
IonBeam gIonBeams[kMostIonBeams];
u32 gNumIonBeams;

// The compiler's own, for the look at whether an object is an AI
struct TypeBase {
    const TypeInfo* mType;
    s32 mOffset;
};
extern const TypeInfo lbl_80093BCC;       // "WObject"
struct TypeBases {
    TypeBase mFirst;
    u32 mEnd;
};
TypeBases lbl_7FDC9DE8 = {{&lbl_80093BCC, 0}, 0};
extern const TypeInfo lbl_80093BD4;       // "AI"

static const char* kLookNames[kNumIonLooks] = {"weapons/ionSpark", "weapons/ionSparkGrn", "weapons/tieExploSpark"};

// Texture coordinates from the normals, or from places along the beam
Mtx34 gIonSparksTexture = {{{0.7f, 0.0f, 0.0f, 0.5f}, {0.0f, -0.7f, 0.0f, 0.5f}, {0.0f, 0.0f, 0.0f, 1.0f}}};
Mtx34 gIonBeamTexture = {{{0.8f, 0.0f, 0.0f, 0.5f}, {0.0f, 0.0f, -1.2f, 0.5f}, {0.0f, 0.0f, 0.0f, 1.0f}}};
Vec3 gIonBeamAngles[IonSparks::kNumLayers] = {
    {0.0f, 0.0f, 0.0f}, {100.0f, 80.0f, 0.0f}, {180.0f, 130.0f, 0.0f}, {80.0f, 270.0f, 0.0f}, {230.0f, 100.0f, 0.0f}};
GXColor gIonSparksColor = {255, 255, 255, 110};
GXColor gIonBeamColor = {255, 255, 255, 110};

static const u32 kLayerMatrices[IonSparks::kNumLayers] = {0x39, 0x36, 0x33, 0x30, 0x2D};
static const Vec3 kBeamSpeeds[IonSparks::kNumLayers] = {
    {300.0f, 80.0f, 0.0f}, {100.0f, 35.0f, 0.0f}, {-100.0f, -45.0f, 0.0f}, {50.0f, 60.0f, 0.0f}, {-200.0f, -70.0f, 0.0f}};

struct NewIonSparks : NewObject {
    TABLE(NewIonSparks)
    u8 xe0_[0x8C];

    NewIonSparks() { SET_TABLE(gIonSparksTable); }
};
CHECK_SIZEOF(NewIonSparks, sizeof(IonSparks));

ObjectId IonSparksAdd(ObjectId target, u32 look, bool untilDead) {
    gObjectPriority = 4;
    IonSparks* sparks = IonSparksNew();
    IonSparksInit(sparks, target, look, untilDead);
    return sparks->mId;
}

IonSparks* IonSparksNew() {
    IonSparks* sparks = reinterpret_cast<IonSparks*>(new NewIonSparks);
    return sparks;
}

void IonSparksDestroy(WObject* object) {
    if (object) object->mTable->Delete(object, 1);
}

WObject* IonSparksDelete(WObject* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, gIonSparksTable);
        WObjectDelete(object, 0);
        if (how > 0) WObjectFree(object);
    }
    return object;
}

bool IonSparksInit(IonSparks* sparks, ObjectId target, u32 look, bool untilDead) {
    sparks->mTarget = target;
    WObjectAddKind(sparks, 0);
    WObjectAddKind(sparks, IonSparks::kKind);
    sparks->mLook = look;
    sparks->mUntilDead = untilDead;
    for (u32 i = 0; i < IonSparks::kNumLayers; i++) {
        sparks->mAngles[i].x = 360.0f / 255.0f * s32(Random() & 0xFF);
        sparks->mAngles[i].y = 360.0f / 255.0f * s32(Random() & 0xFF);
        sparks->mAngles[i].z = 360.0f / 255.0f * s32(Random() & 0xFF);
        sparks->mSpeeds[i].x = 1000.0f / 255.0f * s32(Random() & 0xFF) - 500.0f;
        sparks->mSpeeds[i].y = 1000.0f / 255.0f * s32(Random() & 0xFF) - 500.0f;
        sparks->mSpeeds[i].z = 1000.0f / 255.0f * s32(Random() & 0xFF) - 500.0f;
    }
    return true;
}

void IonSparksUpdate(IonSparks* sparks) {
    Placement unused;       // the game keeps room for one
    bool done = false;
    WObject* target = ObjectById(sparks->mTarget);
    if (!target) done = true;
    if (sparks->mUntilDead) {
        const AiObject* ai =
            static_cast<const AiObject*>(fn_8004DDF8(target, 0x80, &lbl_80093BD4, &lbl_80093BCC, 0));
        if (!ai || !(ai->mStunTime > 0.0f)) done = true;
    }
    if (done) {
        ObjectDelete(sparks);
        return;
    }
    for (u32 i = 0; i < IonSparks::kNumLayers; i++)
        VecAddScaled(&sparks->mAngles[i], &sparks->mAngles[i], &sparks->mSpeeds[i], gObjectDelta);
    sparks->mScaleX = 0.7f + 0.2f / 255.0f * s32(Random() & 0xFF) - 0.1f;
    sparks->mScaleY = 0.7f + 0.2f / 255.0f * s32(Random() & 0xFF) - 0.1f;
}

void IonSparksLoad() {
    for (u32 i = 0; i < kNumIonLooks; i++) {
        fn_7FC6910C(&gIonLooks[i], fn_7FD5A8A4(kLookNames[i], nullptr), true, 0);
        gIonLooks[i].mFlags |= HudSprite::kKeepPixels;
    }
}

void IonSparksUnload() {
    for (u32 i = 0; i < kNumIonLooks; i++) fn_7FC69254(&gIonLooks[i]);
}

// The first layer sets the color, the others multiply it with theirs.
static inline void LayerMix(s32 stage, s32 color, s32 a, s32 b, s32 c, s32 d) {
    fn_80036468(stage, 15, 3, 8, color);
    fn_8003656C(stage, 0, 0, 0, 1, 0);
    fn_800364E8(stage, a, b, c, d);
    fn_8003662C(stage, 0, 0, 0, 1, 0);
    fn_80036AEC(stage, stage, stage, 255);
}
static inline void FirstLayer() { LayerMix(0, 15, 7, 7, 7, 6); }
static inline void NextLayer(s32 stage) { LayerMix(stage, 0, 7, 6, 7, 0); }

static inline void SetUpBlend() {
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 1, 1, 0);
    fn_800370F8(1, 3, 0);
    fn_80037170(1);
    fn_800333A4(2);
    fn_8003477C(0);
    fn_80036C8C(IonSparks::kNumLayers);
    fn_80032AA4(IonSparks::kNumLayers);
}

void IonSparksSetUpDraw(const Vec3* angles, f32 scaleX, f32 scaleY, u32 look) {
    HudSprite* texture;
    Mtx34 turns[IonSparks::kNumLayers];
    for (u32 i = 0; i < IonSparks::kNumLayers; i++) {
        fn_7FC8FF80(&turns[i], angles[i].x);
        fn_7FC908C0(&turns[i], angles[i].y);
    }
    gIonSparksTexture.m[0][0] = scaleX;
    gIonSparksTexture.m[1][1] = scaleY;
    fn_7FD33BDC(lbl_80096200);
    fn_80037898(&gIonSparksTexture, 0x79, 0);
    FirstLayer();
    fn_800327D4(0, 0, 0, 0x39, 1, 0x79);
    fn_80037898(&turns[0], 0x39, 0);
    NextLayer(1);
    fn_800327D4(1, 0, 0, 0x36, 1, 0x79);
    fn_80037898(&turns[1], 0x36, 0);
    NextLayer(2);
    fn_800327D4(2, 0, 0, 0x33, 1, 0x79);
    fn_80037898(&turns[2], 0x33, 0);
    NextLayer(3);
    fn_800327D4(3, 0, 0, 0x33, 1, 0x79);
    fn_80037898(&turns[3], 0x33, 0);
    NextLayer(4);
    fn_800327D4(4, 0, 0, 0x30, 1, 0x79);
    fn_80037898(&turns[4], 0x30, 0);
    SetUpBlend();
    fn_800366EC(1, gIonSparksColor);
    texture = &gIonLooks[look];
    fn_80035284(&texture->mTexture, 0);
    fn_80035284(&texture->mTexture, 1);
    fn_80035284(&texture->mTexture, 2);
    fn_80035284(&texture->mTexture, 3);
    fn_80035284(&texture->mTexture, 4);
}

void IonSparksDraw(IonSparks* sparks, s32 pass) {
    if (pass != 6) return;
    WObject* target = ObjectById(sparks->mTarget);
    if (target && target->mModel && ModelExists(target->mModel)) {
        IonSparksSetUpDraw(sparks->mAngles, sparks->mScaleX, sparks->mScaleY, sparks->mLook);
        Mtx34 place;
        Mtx34 larger;
        PlacementMatrix(&target->mPlace, &place);
        fn_7FC8FEC4(&larger, 1.1f);
        fn_7FC90610(&place, &place, &larger);
        ModelDraw(target->mModel, 0, &place, 0x800098, 0.0f);
    }
}

void IonBeamAdd(const Vec3* from, const Vec3* to, u8 alpha) {
    if (gNumIonBeams >= kMostIonBeams) return;
    Vec3 middle;
    VecScaledSum(&middle, from, to, 0.5f);
    Vec3 way;
    VecSub(&way, from, to);
    if (CameraSeesPoint(0.5f * fn_7FC90A9C(&way), &middle, gObjectCamera)) {
        IonBeam* beam = &gIonBeams[gNumIonBeams++];
        beam->mFrom = *from;
        beam->mTo = *to;
        beam->mAlpha = alpha;
    }
}

void IonBeamsDraw() {
    if (gNumIonBeams == 0) return;
    for (u32 i = 0; i < IonSparks::kNumLayers; i++) {
        Mtx34 turn;
        fn_7FC8FF80(&turn, gIonBeamAngles[i].x);
        fn_7FC90960(&turn, gIonBeamAngles[i].y);
        fn_80037898(&turn, kLayerMatrices[i], 0);
        gIonBeamAngles[i].x += gObjectDelta * kBeamSpeeds[i].x;
        gIonBeamAngles[i].y += gObjectDelta * kBeamSpeeds[i].y;
    }
    fn_7FD33BDC(lbl_80096200);
    fn_80037898(&gIonBeamTexture, 0x79, 0);
    FirstLayer();
    fn_800327D4(0, 0, 1, 0x39, 1, 0x79);
    NextLayer(1);
    fn_800327D4(1, 0, 1, 0x36, 1, 0x79);
    NextLayer(2);
    fn_800327D4(2, 0, 1, 0x33, 1, 0x79);
    NextLayer(3);
    fn_800327D4(3, 0, 1, 0x33, 1, 0x79);
    NextLayer(4);
    fn_800327D4(4, 0, 1, 0x30, 1, 0x79);
    fn_80035284(&gIonLooks[kIonBlue].mTexture, 0);
    fn_80035284(&gIonLooks[kIonBlue].mTexture, 1);
    fn_80035284(&gIonLooks[kIonBlue].mTexture, 2);
    fn_80035284(&gIonLooks[kIonBlue].mTexture, 3);
    fn_80035284(&gIonLooks[kIonBlue].mTexture, 4);
    SetUpBlend();
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(10, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 10, 0, 4, 0);
    fn_8003785C(0);
    for (u32 i = 0; i < gNumIonBeams; i++) {
        Vec3 toCamera;
        Vec3 way;
        VecSub(&way, &gIonBeams[i].mTo, &gIonBeams[i].mFrom);
        const f32 length = fn_7FC90D50(&way);
        VecSub(&toCamera, &gObjectCamera->mPlace.mPos, &gIonBeams[i].mFrom);
        Vec3 side;
        fn_7FC8FC40(&side, &toCamera, &way);
        fn_7FC90D24(&side);
        Vec3 up;
        fn_7FC8FC40(&up, &side, &way);
        fn_7FC90D24(&up);
        Mtx34 place;
        fn_7FC8FDE4(&place, &side, &up, &way, &gIonBeams[i].mFrom);
        Mtx34 view;
        fn_7FC90610(&view, &gObjectCamera->mWorld, &place);
        gIonBeamColor.a = gIonBeams[i].mAlpha * 110 / 255;
        fn_800366EC(1, gIonBeamColor);
        fn_8003777C(&view, 0);
        fn_80037BB4(0);
        fn_80033130(0x80, 0, 4);
        GXPosition3f32(4.7f, 0.0f, 0.0f);
        GXPosition3f32(0.5773503f, 0.5773503f, -0.5773503f);
        GXPosition3f32(4.7f, 0.0f, length);
        GXPosition3f32(0.5773503f, 0.5773503f, 0.5773503f);
        GXPosition3f32(-4.7f, 0.0f, length);
        GXPosition3f32(-0.5773503f, 0.5773503f, 0.5773503f);
        GXPosition3f32(-4.7f, 0.0f, 0.0f);
        GXPosition3f32(-0.5773503f, 0.5773503f, -0.5773503f);
    }
    gNumIonBeams = 0;
}
