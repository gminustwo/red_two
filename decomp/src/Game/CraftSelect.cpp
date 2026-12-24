#include "Game/CraftSelect.hpp"

#include "Engine/Geometry.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelExtras.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Vec.hpp"
#include "Engine/Video.hpp"
#include "Game/AiObjects.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Game.hpp"
#include "Game/Hud.hpp"
#include "Game/Level.hpp"
#include "Game/LevelPlace.hpp"
#include "Game/LevelKinds.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjShips.hpp"
#include "Game/ObjShuttle.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/Progress.hpp"
#include "Game/RayTests.hpp"
#include "Game/Script.hpp"
#include "Game/Stats.hpp"
#include "Game/Wingmen.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

enum { kNoSound = 0xFFFF };
enum { kKindCraftSelect = 0x27 };

#ifndef __MWERKS__              // operator new is MemNew, which may return null
void* operator new(unsigned long size) { return MemNew(size); }
#endif

extern const u32 lbl_7FDCF54C[];        // the tables of virtual functions: OBJcraftSelect,
extern const u32 lbl_7FDCF5A4[];        // OBJcraftSelectCraft
extern const u32 lbl_7FDC3AAC[];        // lights in general
extern const u32 lbl_7FDD15D0[];        // and the shuttle's
extern const u32 lbl_7FDBF3FC[];        // PLAYERcraftGlowFX,
extern const u32 lbl_7FDC7CC0[];        // and in pairs for each class: the player's craft and the object's
extern const u32 lbl_7FDD26A4[];
extern const u32 lbl_7FDC016C[];
extern const u32 lbl_7FDD2D64[];
extern const u32 lbl_7FDBF684[];
extern const u32 lbl_7FDD4854[];
extern const u32 lbl_7FDC0B50[];
extern const u32 lbl_7FDD523C[];
extern const u32 lbl_7FDC87BC[];
extern const u32 lbl_7FDD2A34[];
extern const u32 lbl_7FDC15B4[];
extern const u32 lbl_7FDD3108[];
extern const u32 lbl_7FDC3E60[];
extern const u32 lbl_7FDD131C[];
extern const TypeInfo lbl_800943E4;     // OBJcraftSelectCraft
extern const TypeInfo lbl_800943D4;     // WObject

extern ObjectSphere lbl_7FDF81A8;       // around the cone's model at scale 1,
extern bool lbl_8009603C;               // once it is known
extern f32 lbl_80096038;
extern u32 lbl_80096040;                // size of the package of the player's class, 0 if it was there already
extern f32 kCraftSelectRange;           // the player changes within this distance
extern f32 kConeRange;                  // where ObjCraftSelect::mRange and mRangeFactor start
extern f32 kConeRangeFactor;

struct CraftWeight {
    CraftClass mClass;
    u8 mWeight;                         // a guess: 0 the small ones to 3 the shuttle and the Falcon
};


struct CraftFile {
    CraftClass mClass;
    const char* mFile;
    const char* mPackage;
};

// The sounds of the engines
static const s32 kCraftLoops[kNumCraftClasses] = {0x01, 0x0E, 0x1C, 0x24, 0x28, 0x34, 0x3E, kNoSound,
                                           0x48, 0x4C, 0x52, 0x60, 0x6A, 0x74, 0x7A};

// The glows as their constructors see them, with the tables of the base classes first
struct NewPlayerGlow : NewGlow {
    bool x250_;
    u8 x251_[3];

    NewPlayerGlow() {
        mTable = lbl_7FDBF3FC;
        x250_ = true;
    }
};
#define SHIP_GLOW(name, first, second)      \
    struct name : NewPlayerGlow {           \
        u8 mKind;                           \
        name() {                            \
            mTable = first;                 \
            mTable = second;                \
            mKind = 0;                      \
        }                                   \
    }
SHIP_GLOW(NewXWingGlow, lbl_7FDC7CC0, lbl_7FDD26A4);
SHIP_GLOW(NewBWingGlow, lbl_7FDC016C, lbl_7FDD2D64);
SHIP_GLOW(NewAWingGlow, lbl_7FDBF684, lbl_7FDD4854);
SHIP_GLOW(NewCloudCarGlow, lbl_7FDC0B50, lbl_7FDD523C);
SHIP_GLOW(NewYWingGlow, lbl_7FDC87BC, lbl_7FDD2A34);
SHIP_GLOW(NewFalconGlow, lbl_7FDC15B4, lbl_7FDD3108);
SHIP_GLOW(NewShuttleGlow, lbl_7FDC3E60, lbl_7FDD131C);
CHECK_SIZEOF(NewXWingGlow, sizeof(ShipGlow));

#define SET_GLOW(name, kind)                                       \
    craft->mGlow = reinterpret_cast<CraftGlow*>(new name);         \
    fn_7FC3DA7C(craft->mGlow, craft->mModel, kind, true);          \
    break

void SelectCraftSetGlow(ObjSelectCraft* craft) {
    if (craft->mGlow) {
        fn_7FC3DAAC(craft->mGlow);
        MemDelete(craft->mGlow);
    }
    if (craft->mGlow2) {
        fn_7FC3DAAC(craft->mGlow2);
        MemDelete(craft->mGlow2);
    }
    craft->mGlow = nullptr;
    craft->mGlow2 = nullptr;
    switch (craft->mClass) {
    case kCraftAWing: SET_GLOW(NewAWingGlow, 2);
    case kCraftCloudCar: SET_GLOW(NewCloudCarGlow, 4);
    case kCraftShuttle: SET_GLOW(NewShuttleGlow, 16);
    case kCraftXWing: SET_GLOW(NewXWingGlow, 1);
    case kCraftYWing: SET_GLOW(NewYWingGlow, 5);
    case kCraftBWing: SET_GLOW(NewBWingGlow, 3);
    case kCraftFalcon: SET_GLOW(NewFalconGlow, 15);
    case kCraftRudi: break;
    }
}

CraftClass SelectCraftClass(const LevelObject* record) {
    switch (record->mKind) {
    case kObjCraftSelectCraft: return kCraftCloudCar;
    case kObjCraftSelectCraft2: return kCraftAWing;
    case kObjCraftSelectCraft3: return kCraftXWing;
    case kObjCraftSelectCraft4: return kCraftSnowspeeder;
    case kObjCraftSelectCraft5: return kCraftYWing;
    case kObjCraftSelectCraft6: return kCraftTie;
    case kObjCraftSelectCraft7: return kCraftShuttle;
    case kObjCraftSelectCraft8: return kCraftBWing;
    case kObjCraftSelectCraft9: return kCraftFalcon;
    case kObjCraftSelectCraft10: return kCraftNsf;
    case kObjCraftSelectCraft11: return kCraftSlave;
    case kObjCraftSelectCraft12: return kCraftVader;
    case kObjCraftSelectCraft13: return kCraftRudi;
    default: return kCraftNone;
    }
}

// The models that the wingmen have too
static inline const char* ModelName(CraftClass type) {
    switch (type) {
    case kCraftAWing: return "awing_wm";
    case kCraftCloudCar: return "cloudcar_wm";
    case kCraftShuttle: return "ImperialShuttle_wm";
    case kCraftSnowspeeder: return "snowspeeder_wm";
    case kCraftTie: return "tieAI";
    case kCraftXWing: return "XWing_wm";
    case kCraftYWing: return "ywing_wm";
    case kCraftBWing: return "bwing_wm";
    case kCraftFalcon: return "MillenniumFalcon_wm";
    case kCraftNsf: return "NabooStarFighter_wm";
    case kCraftSlave: return "Slave1_wm";
    case kCraftVader: return "tie_vader_ai";
    case kCraftRudi: return "RudolfCar_wm";
    default: return nullptr;
    }
}

const char* SelectCraftModel(CraftClass type) { return ModelName(type); }

bool SelectCraftLoad(LevelObject* record) {
    reinterpret_cast<LevelHealth*>(reinterpret_cast<u8*>(record) + 0x50)->x00_ = 0;
    return false;
}

struct NewSelectSimple : NewObject {        // NewSimple with the first field of ObjSelectCraft
    TABLE(NewSelectSimple)
    u8 xe0_[0x38];
    u8 x118_[4];

    NewSelectSimple() { SET_TABLE(lbl_7FDCDAE4); }
};
struct NewSound : EngineSound {
    NewSound() { Init(); }
};
struct NewSelectCraft : NewSelectSimple, NewSound {       // a base class: it comes before the table
    TABLE(NewSelectCraft)
    u8 x1f0_[0x2C];

    NewSelectCraft() { SET_TABLE(lbl_7FDCF5A4); }
};
CHECK_SIZEOF(NewSelectCraft, sizeof(ObjSelectCraft));

WObject* SelectCraftNew() { return reinterpret_cast<WObject*>(new NewSelectCraft); }

static inline void Drop(WObject* object) {
    WObject* const it = object;
    if (it) it->mTable->Delete(it, 1);
}

void SelectCraftDestroy(ObjSelectCraft* craft) {
    fn_7FD4F068(&craft->mEngine);
    if (craft->mGlow) {
        fn_7FC3DAAC(craft->mGlow);
        MemDelete(craft->mGlow);
    }
    if (craft->mGlow2) {
        fn_7FC3DAAC(craft->mGlow2);
        MemDelete(craft->mGlow2);
    }
    if (craft->mLights) {
        GlowLightsClose(craft->mLights);
        MemDelete(craft->mLights);
    }
    if (craft->mPose) {
        fn_7FC99A08(reinterpret_cast<u32*>(craft->mPose), 1);
        craft->mPose = nullptr;
    }
    fn_7FD8B2F0(craft);
    Drop(craft);
}

static inline void StartSound(ObjSelectCraft* craft) {
    fn_7FD4F068(&craft->mEngine);
    if (kCraftLoops[craft->mClass] != kNoSound)
        fn_7FD4EFD4(&craft->mEngine, kCraftLoops[craft->mClass], kNoSound, 0x7F, false, 0.0f, 400.0f);
}

static inline void OpenWings(ObjSelectCraft* craft, const char* name) {
    craft->mPose = new BonePose(craft, craft->mModel);
    craft->mAnim = static_cast<const ModelAnim*>(LevelFindAnimation(name, nullptr));
    fn_7FC99A74(reinterpret_cast<u32*>(craft->mPose), craft->mAnim);
    fn_7FC99AE8(reinterpret_cast<u32*>(craft->mPose));
    fn_7FC99AC0(reinterpret_cast<u32*>(craft->mPose), 0, 0.0f);
    fn_7FC99AC0(reinterpret_cast<u32*>(craft->mPose), 4, 0.0f);
    fn_7FC99AE8(reinterpret_cast<u32*>(craft->mPose));
    ModelPoseFor(craft, craft->mModel);
}

static inline void SetLights(ObjSelectCraft* craft) {
    if (craft->mLights) {
        GlowLightsClose(craft->mLights);
        MemDelete(craft->mLights);
    }
    craft->mLights = nullptr;
    switch (craft->mClass) {
    case kCraftShuttle:
        craft->mLights = reinterpret_cast<GlowLights*>(new NewShuttleLights);
        GlowLightsOpen(craft->mLights);
        break;
    }
}

bool SelectCraftInit(WObject* object, LevelObject* place) {
    LevelObject* const record = place;
    ObjSelectCraft* const craft = static_cast<ObjSelectCraft*>(object);
    record->mFlags |= 0x10000;
    if (!fn_7FD8B35C(craft, record, nullptr)) return true;
    WObjectAddKind(craft, 0x35);
    WObjectAddKind(craft, 0x37);
    WObjectAddKind(craft, 0x34);
    ModelSetShadow(craft->mModel, 0, 3);
    craft->mHome = record;
    craft->mClass = SelectCraftClass(record);
    craft->mAnim = nullptr;
    craft->mPose = nullptr;
    if (craft->mClass == kCraftBWing) {
        const char* const name = ModelName(craft->mClass);
        OpenWings(craft, name);
    }
    craft->mAtHome = true;
    craft->mAt = nullptr;
    craft->mChanged = false;
    craft->mNewSound = false;
    craft->mMissiles = fn_7FC68E98(SelectCraftClass(record), 0, false);
    craft->mShield = u8(UpgradeLevel(&gProgress, gProgress.mPilot, 5)) ? 1.1f : 1.0f;
    StartSound(craft);
    craft->mGlow = nullptr;
    craft->mGlow2 = nullptr;
    SelectCraftSetGlow(craft);
    craft->mLights = nullptr;
    SetLights(craft);
    return true;
}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjSelectCraft* SelectCraftDelete(ObjSelectCraft* craft, s16 how) {
    if (craft) {
        SetTable(craft, 0x80, lbl_7FDCF5A4);
        CloseSimple(reinterpret_cast<ObjectFront*>(craft));
        if (how > 0) WObjectFree(craft);
    }
    return craft;
}

void SelectCraftUpdate(ObjSelectCraft* craft) {
    if (craft->mChanged) {
        if (!CameraSeesSphere(ModelSphereAt(&craft->mPlace, craft->mModel, nullptr), gObjectCamera)) {
            craft->mChanged = false;
            if (craft->mNewSound) {
                StartSound(craft);
                craft->mNewSound = false;
            }
        }
    } else if (craft->mLights) {
        GlowLightsUpdate(craft->mLights, craft);
    }
    fn_7FD4F0B8(&craft->mEngine, &craft->mPlace, 0x7F);
}

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess

void SelectCraftDraw(ObjSelectCraft* craft, s32 pass) {
    if (craft->mChanged) return;
    switch (pass) {
    case 0: ModelShadow(craft->mModel, &craft->mMatrix, craft->xdc_, 1.0f); break;
    case 3: ModelDraw(craft->mModel, 0, &craft->mMatrix, 0x98, 0.0f); break;
    case 1: craft->xdc_ = ModelDraw(craft->mModel, 0, &craft->mMatrix, 0, 0.0f); break;
    case 5: ModelDraw(craft->mModel, 0, &craft->mMatrix, kDrawMirrored, 0.0f); break;
    case 2:
        if (!craft->xdc_) break;
        if (craft->mGlow) fn_7FC3DACC(craft->mGlow, &craft->mPlace, pass);
        if (craft->mGlow2) fn_7FC3DACC(craft->mGlow2, &craft->mPlace, pass);
        break;
    }
}

#pragma auto_inline off         // CraftSelectUpdate calls it
void SelectCraftSet(ObjSelectCraft* craft, CraftClass type) {
    if (craft->mClass != type) {
        ModelDelete(craft->mModel);
        const char* const name = ModelName(type);
        craft->mModel = ModelNew(name, 0);
        ModelPoseFor(craft, craft->mModel);
        if (type == kCraftBWing) OpenWings(craft, name);
        ModelSetShadow(craft->mModel, 0, 3);
        craft->mClass = type;
        craft->mNewSound = true;
        SelectCraftSetGlow(craft);
        SetLights(craft);
    }
    craft->mChanged = true;
}
#pragma auto_inline on

void SelectCraftSetAt(ObjSelectCraft* craft, CraftClass type, LevelCraftPlace* place) {
    if (craft->mClass != type) {
        ModelDelete(craft->mModel);
        const char* const name = ModelName(type);
        craft->mModel = ModelNew(name, 0);
        ModelPoseFor(craft, craft->mModel);
        ModelSetShadow(craft->mModel, 0, 3);
        if (type == kCraftBWing) OpenWings(craft, name);
        craft->mClass = type;
        StartSound(craft);
        SelectCraftSetGlow(craft);
        SetLights(craft);
    }
    if (craft->mAt) craft->mAt->mTaken = 0;
    craft->mAt = nullptr;
    fn_7FC22824(&craft->mPlace, place ? reinterpret_cast<LevelObject*>(place) : craft->mHome);
    PlacementMatrix(&craft->mPlace, &craft->mMatrix);
    if (place) {
        craft->mAt = place;
        place->mTaken = 1;
        craft->mAtHome = false;
    } else {
        craft->mAtHome = true;
    }
}

// kCraftNone ends it.
static const CraftFile kCraftFiles[] = {
    {kCraftCloudCar, "plCraft/cloudcar_wm", "wm_cloudcar"},
    {kCraftAWing, "plCraft/awing_wm", "wm_awing"},
    {kCraftXWing, "plCraft/xwing_wm", "wm_xwing"},
    {kCraftSnowspeeder, "plCraft/snowspeeder_wm", "wm_snowspeeder"},
    {kCraftYWing, "plCraft/ywing_wm", "wm_ywing"},
    {kCraftTie, "plCraft/tie_wm", "wm_tie"},
    {kCraftShuttle, "plCraft/shuttle_wm", "wm_shuttle"},
    {kCraftBWing, "plCraft/bwing_wm", "wm_bwing"},
    {kCraftFalcon, "plCraft/falcon_wm", "wm_falcon"},
    {kCraftNsf, "plCraft/nsf_wm", "wm_nsf"},
    {kCraftSlave, "plCraft/slave_wm", "wm_slave"},
    {kCraftVader, "plCraft/vader_wm", "wm_vader"},
    {kCraftRudi, "plCraft/rudi_wm", "wm_rudi"},
    {kCraftNone, nullptr, nullptr},
};

struct NewCraftSelect : NewObject {
    TABLE(NewCraftSelect)
    u8 xe0_[0x198];

    NewCraftSelect() { SET_TABLE(lbl_7FDCF54C); }
};
CHECK_SIZEOF(NewCraftSelect, sizeof(ObjCraftSelect));

ObjCraftSelect* CraftSelectNew() {
    NewCraftSelect* const select = new NewCraftSelect;
    return reinterpret_cast<ObjCraftSelect*>(select);
}

void CraftSelectDestroy(ObjCraftSelect* select) {
    ModelDelete(select->mModel);
    Drop(select);
}

bool CraftSelectLoad() {
    lbl_8009603C = false;
    lbl_80096038 = 0.0f;
    const CraftClass type = CraftChoose(&gCraftManager, static_cast<MissionId>(gGame.mMission));
    if (ModelName(type) && !PackageExists(ModelName(type))) {
        int i;
        for (i = 0; kCraftFiles[i].mClass != kCraftNone; i++) {
            if (type == kCraftFiles[i].mClass) break;
        }
        u32 position;
        fn_7FD5A6D8(kCraftFiles[i].mPackage, &position, &lbl_80096040);
        fn_7FD5A0B4(kCraftFiles[i].mFile, kCraftFiles[i].mPackage, 1, nullptr);
    } else {
        lbl_80096040 = 0;
    }
    return true;
}

void CraftSelectUnload() {
    for (int i = 0; kCraftFiles[i].mClass != kCraftNone; i++) {
        if (fn_7FD5A1EC(kCraftFiles[i].mPackage)) fn_7FD5A0F0(kCraftFiles[i].mPackage);
    }
    lbl_80096040 = 0;
}

static inline LevelObject* LevelObjectOf(u32 number) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF)) return nullptr;
    LevelObject* const object = gLevel.mData->mObjects[(number & 0xFFFF) - 1];
    return object->mClass == 0 ? object : nullptr;
}

static inline const LevelCraftSelect* RecordOf(const ObjCraftSelect* select) {
    return static_cast<const LevelCraftSelect*>(select->mRecord);
}

bool CraftSelectInit(ObjCraftSelect* select, LevelObject* record) {
    select->mRecord = record;
    WObjectAddKind(select, 0x2C);
    WObjectAddKind(select, 0);
    WObjectAddKind(select, 0x37);
    select->mModel = ModelNew("cSelCone", 0);
    select->mHasCraft = LevelObjectOf(static_cast<LevelCraftSelect*>(record)->GetPartner()) != nullptr;
    select->mGreen = false;
    select->mRange = kConeRange;
    select->mRangeFactor = kConeRangeFactor;
    if (gGame.mMission == kMissionTatooine && !select->mHasCraft) {
        select->mRange = 4000.0f;
        select->mRangeFactor = 1.1f;
    }
    ModelMakeWireFrame(select->mModel);
    if (!lbl_8009603C) {
        PlacementReset(&select->mPlace);
        WObjectFindSphere(select, &lbl_7FDF81A8);
        lbl_8009603C = true;
    }
    PlacementReset(&select->mPlace);
    fn_7FC22824(&select->mPlace, record);
    select->mCarrier = LevelObjectByNumber(u16(RecordOf(select)->mCarrier));
    if (select->mCarrier) {
        CraftSelectGetOffset(select, &select->mOffsets[0], RecordOf(select)->mNumber, select->mCarrier);
        CraftSelectGetOffset(select, &select->mOffsets[1], RecordOf(select)->mScript, select->mCarrier);
        CraftSelectGetOffset(select, &select->mOffsets[2], RecordOf(select)->mPlaces[0], select->mCarrier);
        CraftSelectGetOffset(select, &select->mOffsets[3], RecordOf(select)->mPlaces[1], select->mCarrier);
        CraftSelectGetOffset(select, &select->mOffsets[4], RecordOf(select)->mPlaces[2], select->mCarrier);
        CraftSelectGetOffset(select, &select->mOffsets[5], RecordOf(select)->mPlaces[3], select->mCarrier);
        CraftSelectGetOffset(select, &select->mOffsets[6], RecordOf(select)->mPlaces[4], select->mCarrier);
    }
    ModelPoseFor(select, select->mModel);
    select->mState = kSelectWaits;
    select->mTurnOff = false;
    select->mPlaceFor = nullptr;
    select->mNoPlace = false;
    select->mFadeState = kConeAway;
    select->mFade = 0.0f;
    select->mTurn = 0.0f;
    CraftSelectSetSphere(select);
    WObjectAddKind(select, kKindCraftSelect);
    select->mFlags |= 0x10000;
    select->mBlink = RandomUpTo(100) / 100.0f;
    return true;
}

ObjCraftSelect* CraftSelectDelete(ObjCraftSelect* select, s16 how) {
    if (select) {
        SetTable(select, 0x80, lbl_7FDCF54C);
        WObjectDelete(select, 0);
        if (how > 0) WObjectFree(select);
    }
    return select;
}

void CraftSelectCarry(ObjCraftSelect* select) {
    ObjectId id;
    const WObject* carrier;
    if (!select->mCarrier || (id = LevelObjectFirst(select->mCarrier, nullptr)) == kNoObject || !(carrier = ObjectById(id)))
        return;
    Mtx34 matrix;
    PlacementMatrix(&carrier->mPlace, &matrix);
    CraftSelectPutPart(select, &select->mOffsets[0], RecordOf(select)->mNumber, &matrix);
    CraftSelectPutPart(select, &select->mOffsets[1], RecordOf(select)->GetPartner(), &matrix);
    CraftSelectPutPart(select, &select->mOffsets[2], RecordOf(select)->mPlaces[0], &matrix);
    CraftSelectPutPart(select, &select->mOffsets[3], RecordOf(select)->mPlaces[1], &matrix);
    CraftSelectPutPart(select, &select->mOffsets[4], RecordOf(select)->mPlaces[2], &matrix);
    CraftSelectPutPart(select, &select->mOffsets[5], RecordOf(select)->mPlaces[3], &matrix);
    CraftSelectPutPart(select, &select->mOffsets[6], RecordOf(select)->mPlaces[4], &matrix);
    ObjSelectCraft* const craft = CraftSelectCraft(select);
    if (craft) {
        fn_7FC22824(&craft->mPlace, craft->mAt ? reinterpret_cast<LevelObject*>(craft->mAt) : craft->mHome);
        PlacementMatrix(&craft->mPlace, &craft->mMatrix);
        RaysMoveObject(craft, craft->mRays);
    }
    CraftSelectSetSphere(select);
}

void CraftSelectGetOffset(ObjCraftSelect*, Mtx34* out, u32 number, const LevelObject* carrier) {
    const LevelObject* object;
    if ((object = LevelObjectOf(number)) != nullptr) {
        Placement place;
        Mtx34 from, to;
        fn_7FC22824(&place, carrier);
        PlacementMatrix(&place, &from);
        fn_7FC9025C(&from, &from);
        fn_7FC22824(&place, object);
        PlacementMatrix(&place, &to);
        fn_7FC90610(out, &from, &to);
    }
}

void CraftSelectPutPart(ObjCraftSelect*, const Mtx34* offset, u32 number, const Mtx34* carrier) {
    LevelObject* const object = LevelObjectOf(number);
    if (!object) return;
    Placement place;
    Mtx34 matrix;
    fn_7FC90610(&matrix, carrier, offset);
    PlacementFromScaledMatrix(&place, &matrix);
    PlacementAngles(&place, &object->mAngles);
    object->mPos = place.mPos;
    const ObjectId id = LevelObjectFirst(object, nullptr);
    WObject* made;
    if (id == kNoObject || !(made = ObjectById(id))) return;
    made->mPlace = place;
}

static inline f32 FullShield(const Craft* craft) { return craft->mData->x0f4_; }
static inline CraftClass GetClass(const ObjSelectCraft* craft) { return craft->mClass; }
static inline void RunScript(ObjCraftSelect* select) {
    const LevelCraftSelect* const record = RecordOf(select);
    if (record->mChangedScript)
        ScriptRun(reinterpret_cast<void*>(record->mChangedScript + u32(record)), true, const_cast<LevelCraftSelect*>(record),
                  const_cast<LevelCraftSelect*>(record));
}

void CraftSelectUpdate(ObjCraftSelect* select) {
    if (!gCraftManager.mCraft || gGame.mInScene || gCraftManager.mCraft->mState == kCraftInScene) return;
    Vec3 way;
    VecSub(&way, &select->mPlace.mPos, &gCraftManager.mCraft->mPlace.mPos);
    const f32 distance = fn_7FC90D50(&way);
    VecDot(&way, &gCraftManager.mCraft->mPlace.mAxis.z);        // the game drops this one
    CraftSelectCarry(select);
    Placement place;
    ObjSelectCraft* craft;
    CraftClass now;
    switch (select->mState) {
    case kSelectOff: select->mHidden = true; break;
    case kSelectWaits: {
        if (select->mTurnOff) {
            CraftSelectSetState(select, kSelectOff);
            select->mHidden = true;
            break;
        }
        if (gCraftManager.mCraft && gCraftManager.mCraft->mState != kCraftFlying) {
            select->mHidden = true;
            break;
        }
        select->mHidden = false;
        if (distance <= kCraftSelectRange &&
            VecDot(&select->mPlace.mAxis.y, &gCraftManager.mCraft->mPlace.mPos) >
                VecDot(&select->mPlace.mAxis.y, &select->mPlace.mPos)) {
            if (!select->mHasCraft) {
                RunScript(select);
                CraftSelectSetState(select, kSelectOnlyScript);
            } else {
                PlacementReset(&place);
                if (!CraftSelectFindPlace(select, &place)) select->mNoPlace = true;
                gCraftManager.mCraft->SendOnto(select->mId, &place);
                CraftSelectSetState(select, kSelectComing);
                CraftSelectStartView(select);
                WingmenStartWide(&gWingmen, select);
            }
        }
        break;
    }
    case kSelectComing: {
        select->mHidden = true;
        if (gCraftManager.mCraft->mState == kCraftHeld) {
            craft = CraftSelectCraft(select);
            now = GetClass(craft);
            CraftReadAhead(&gCraftManager, now);
            CraftSelectSetView(select, GetId(craft));
            CraftSelectSetState(select, kSelectReading);
        } else if (gCraftManager.mCraft->mState != kCraftGoing) {
            CraftSelectSetState(select, kSelectWaits);
            break;
        }
        PlacementReset(&place);
        CraftSelectFindPlace(select, &place);
        gCraftManager.mCraft->SetGoTo(&place);
        break;
    }
    case kSelectReading: {
        CraftSelectFindPlace(select, &place);
        gCraftManager.mCraft->SetGoTo(&place);
        if (!CraftReadAheadDone(&gCraftManager)) break;
        select->mHidden = true;
        if (gCraftManager.mCraft->mState != kCraftHeld) {
            CraftSelectSetState(select, kSelectWaits);
            break;
        }
        craft = CraftSelectCraft(select);
        now = GetClass(craft);
        const CraftClass before = gCraftManager.mCraft->mClass;
        const u32 missiles = gCraftManager.mCraft->mHealth.x18_();
        const f32 shield = gCraftManager.mCraft->ShieldPart();
        CraftChange(&gCraftManager, now, false);
        WingmenReplace(&gWingmen);
        if (now == kCraftTie && gGame.mMission == 7) gStats.x36_ = 1;
        place = craft->mPlace;
        gCraftManager.mCraft->mHealth.x38_();
        Mtx34 matrix;
        PlacementMatrix(&place, &matrix);
        gCraftManager.mCraft->SetRotation(&matrix);
        gCraftManager.mCraft->MoveToMatrix(&matrix);
        gCraftManager.mCraft->mTable->x1ec_(gCraftManager.mCraft, select->mId, &place);
        gCraftManager.mCraft->SetShield(craft->mShield * FullShield(gCraftManager.mCraft));
        gCraftManager.mCraft->mHealth.x14_(craft->mMissiles);
        craft->mShield = shield;
        craft->mMissiles = missiles;
        if (select->mNoPlace)
            SelectCraftSet(craft, before);
        else
            SelectCraftSetAt(craft, before, select->mPlaceFor);
        CraftSelectSetState(select, kSelectChanged);
        RunScript(select);
        CraftSelectSetView(select, kNoObject);
        select->mNoPlace = false;
        break;
    }
    case kSelectChanged:
        select->mHidden = true;
        if (distance > kCraftSelectRange && gCraftManager.mCraft->mState != kCraftTurning) {
            CameraStartView(lbl_80095DC8, static_cast<CameraView::Mode>(lbl_80095DC8->mOutside), 0.0f);
            VideoSetWide(false);
            fn_7FCCDAAC(&lbl_7FDF6310, true);
            CameraSetAspect(lbl_80095DC8->GetView()->mAspect);
            CraftSelectSetState(select, kSelectWaits);
        }
        CraftSelectTurnView(select);
        break;
    case kSelectOnlyScript:
        if (distance > 2.0f * kCraftSelectRange) CraftSelectSetState(select, kSelectWaits);
        break;
    }

    switch (select->mFadeState) {
    case kConeAway:
        if (distance < select->mRange && select->mState == kSelectWaits) {
            select->mFadeState = kConeComes;
            select->mFade = 0.0f;
        }
        break;
    case kConeThere:
        if (distance > select->mRange * select->mRangeFactor || select->mState != kSelectWaits) select->mFadeState = kConeGoes;
        break;
    case kConeComes:
        if ((select->mFade += 0.75f * gObjectDelta) >= 1.0f) {
            select->mFadeState = kConeThere;
            select->mFade = 1.0f;
        }
        break;
    case kConeGoes:
        if ((select->mFade -= 0.75f * gObjectDelta) <= 0.0f) {
            select->mFadeState = kConeAway;
            select->mFade = 0.0f;
        }
        break;
    }
    if (select->mFade > 0.0f) select->mTurn = fn_7FC8E90C(select->mTurn - 35.0f * (select->mFade * gObjectDelta), 360.0f);

    if (select->mState == kSelectOff) {
        if (WObjectIs(select, kKindCraftSelect)) WObjectRemoveKind(select, kKindCraftSelect);
        return;
    }
    if (!WObjectIs(select, kKindCraftSelect)) WObjectAddKind(select, kKindCraftSelect);
    if (distance < 1000.0f) {
        if ((select->mBlink += 2.0f * gObjectDelta) > 1.0f) {
            select->mBlink -= 1.0f;
            select->mFlags ^= 0x20000;
        }
    } else {
        select->mFlags &= ~0x20000;
    }
}

static inline void SetColor(ModelColor* color, u8 r, u8 g, u8 b, u8 a) {
    color->r = r;
    color->g = g;
    color->b = b;
    color->a = a;
}

void CraftSelectDraw(ObjCraftSelect* select, s32) {
    if (select->mHidden) return;
    u8 alpha = 255.0f * select->mFade;
    if (!alpha) return;
    Mtx34 matrix, turn;
    PlacementMatrix(&select->mPlace, &matrix);
    select->xdc_ = CameraSeesSphere(select->GetSphere(), gObjectCamera);
    if (!select->xdc_) return;
    matrix = *fn_7FD33C48(lbl_80096200);
    Vec3 pos;
    VecAddScaled(&pos, &select->mPlace.mPos, &select->mPlace.mAxis.y, 25.0f);
    const f32 distance = fn_7FC90B08(&pos, fn_7FD33C50(lbl_80096200));
    if (distance < 300.0f) {
        const f32 part = distance / 300.0f;
        const f32 scale = FClamp(part, 0.5f, 1.0f);
        fn_7FC9077C(&matrix, scale);
        if (select->mHasCraft) pos.y -= 27.5f * ((1.0f - scale) * (select->mPlace.mAxis.y.y < 0.0f ? -1.0f : 1.0f));
        if (part < 0.1f) alpha = alpha * EaseInOut(10.0f * part);
    }
    fn_7FC8FD64(&matrix, &pos, 3);
    fn_7FC90014(&turn, 5.0f * select->mTurn);
    fn_7FC90730(&turn, 1.0f, EaseInOut(select->mFade), 1.0f);
    fn_7FC90610(&matrix, &matrix, &turn);
    ModelColor bright, dark, second;
    if (select->mHasCraft) {
        SetColor(&bright, 0x50, 0x50, 0xFF, 0xFF);
        SetColor(&dark, 0x0A, 0x0A, 0x64, 0xFF);
        SetColor(&second, 0xD2, 0xD2, 0xFA, 0xFF);
    } else if (!select->mHasCraft && select->mGreen) {
        SetColor(&bright, 0x50, 0xFF, 0x50, 0xFF);
        SetColor(&dark, 0x0A, 0x64, 0x0A, 0xFF);
        SetColor(&second, 0xD2, 0xFA, 0xD2, 0xFF);
    } else {
        SetColor(&bright, 0xFF, 0x8F, 0x20, 0xFF);
        SetColor(&dark, 0xE9, 0xA4, 0x20, 0xFF);
        SetColor(&second, 0xFA, 0xD2, 0xD2, 0xFF);
    }
    const f32 wave = fn_80053A18(0.017453292f * fn_7FC8E90C(FAbs(2.5f * select->mTurn), 180.0f));
    const f32 rest = 1.0f - wave;
    const u8 r = bright.r * wave + dark.r * rest;
    const u8 g = bright.g * wave + dark.g * rest;
    const u8 b = bright.b * wave + dark.b * rest;
    ModelSetColor(select->mModel, r, g, b, alpha);
    ModelDrawWireFrame(select->mModel, &matrix, u8(select->mFade * (30.0f + 15.0f * wave)), 0);
    ModelSetColor(select->mModel, second.r, second.g, second.b, alpha);
    ModelDrawWireFrame(select->mModel, &matrix, u8(select->mFade * (9.0f + 3.0f * wave)), 0);
}

static inline bool IsAtHome(const ObjSelectCraft* craft, CraftClass type) {
    const CraftClass home = SelectCraftClass(craft->mHome);
    return home == type;
}

bool CraftSelectFindPlace(ObjCraftSelect* select, Placement* out) {
    f32 most = 0.0f;
    LevelCraftPlace* best;
    const LevelCraftSelect* const record = RecordOf(select);
    const u32* places = record->mPlaces;
    for (int i = 0; i < 5; i++) {
        LevelCraftPlace* object;
        if ((object = reinterpret_cast<LevelCraftPlace*>(LevelObjectOf(places[i]))) != nullptr) {
            const f32 fit = CraftSelectFit(select, object);
            if (fit > most) {
                best = object;
                if ((most = fit) >= 1.0f) break;
            }
        }
    }
    if (most < 1.0f) {
        ObjSelectCraft* const craft = CraftSelectCraft(select);
        if (craft && !craft->mAtHome) {
            if (IsAtHome(craft, gCraftManager.mCraft->mClass)) {
                select->mPlaceFor = nullptr;
                fn_7FC22824(out, craft->mHome);
                return true;
            }
        }
    }
    if (most <= 0.0f) {
        *out = select->mPlace;
        select->mPlaceFor = nullptr;
        return false;
    }
    select->mPlaceFor = best;
    fn_7FC22824(out, reinterpret_cast<LevelObject*>(best));
    return true;
}

static const CraftWeight kCraftWeights[] = {
    {kCraftXWing, 1},   {kCraftBWing, 2},  {kCraftAWing, 1}, {kCraftCloudCar, 0}, {kCraftSnowspeeder, 0},
    {kCraftYWing, 1},   {kCraftFalcon, 3}, {kCraftTie, 1},   {kCraftVader, 1},    {kCraftSkyhopper, 0},
    {kCraftShuttle, 3}, {kCraftSlave, 2},  {kCraftNsf, 1},   {kCraftRudi, 1},     {kCraftNone, 0},
};

static inline u8 WeightOf(const CraftClass type) {
    int i = 0;
    while (kCraftWeights[i].mClass != kCraftNone && type != kCraftWeights[i].mClass) i++;
    return kCraftWeights[i].mWeight;
}

static inline CraftClass ClassOf(s32 number) {
    switch (number) {
    case kLevelCraftXWing: return kCraftXWing;
    case kLevelCraftBWing: return kCraftBWing;
    case kLevelCraftAWing: return kCraftAWing;
    case kLevelCraftCloudCar: return kCraftCloudCar;
    case kLevelCraftSnowspeeder: return kCraftSnowspeeder;
    case kLevelCraftYWing: return kCraftYWing;
    case kLevelCraftFalcon: return kCraftFalcon;
    case kLevelCraftTie: return kCraftTie;
    case kLevelCraftVader: return kCraftVader;
    case kLevelCraftSkyhopper: return kCraftSkyhopper;
    case kLevelCraftShuttle: return kCraftShuttle;
    case kLevelCraftSlave: return kCraftSlave;
    case kLevelCraftNsf: return kCraftNsf;
    case kLevelCraftRudi: return kCraftRudi;
    }
    return kCraftNone;
}

f32 CraftSelectFit(ObjCraftSelect*, const LevelCraftPlace* place) {
    f32 fit = 0.0f;
    int i;
    const s32* craft = place->mCraft;
    if (place->mTaken) return fit;
    const CraftClass own = gCraftManager.mCraft->mClass;
    const s32 weight = WeightOf(own);
    for (i = 0; i < LevelCraftPlace::kMostCraft; i++, craft++) {
        const CraftClass type = ClassOf(*craft);
        if (type == kCraftNone) continue;
        if (type == own) return 1.0f;
        const s32 other = WeightOf(type);
        if (weight == other) fit = 0.5f;
        if (weight < other && fit < 0.25f) fit = 0.25f;
    }
    return fit;
}

ObjSelectCraft* CraftSelectCraft(ObjCraftSelect* select) {
    const LevelObject* const record = LevelObjectOf(RecordOf(select)->GetPartner());
    if (!record) return nullptr;
    const ObjectId id = LevelObjectFirst(record, nullptr);
    if (id == kNoObject) return nullptr;
    WObject* const object = ObjectById(id);
    ObjSelectCraft* craft;
    if (!object || !(craft = static_cast<ObjSelectCraft*>(fn_8004DDF8(object, 0x80, &lbl_800943E4, &lbl_800943D4, 0))))
        return nullptr;
    return craft;
}

bool CraftSelectFindSphere(ObjCraftSelect* select, ObjectSphere* out) {
    *out = select->mSphere;
    return true;
}

const ObjectSphere* CraftSelectGetSphere(ObjCraftSelect* select) { return &select->mSphere; }

void CraftSelectSetSphere(ObjCraftSelect* select) {
    Mtx34 matrix;
    PlacementMatrixScaled(&select->mPlace, &matrix, 4.0f);
    fn_7FC8F9F0(&select->mSphere.mCenter, &matrix, &lbl_7FDF81A8.mCenter);
    select->mSphere.mRadius = 4.0f * lbl_7FDF81A8.mRadius;
}

void CraftSelectStartView(ObjCraftSelect* select) {
    CameraView view;
    fn_7FC150B0(&view);
    fn_7FC15468(&view, gCraftManager.mCraft->mId, nullptr, -1);
    view.mFlags |= CameraView::kFlag400;
    view.mFovY = 40.0f;
    view.mAspect = 2.1f;
    view.mMode = CameraView::kNoMode;
    Vec3 offset;
    offset.x = 0.0f;
    offset.y = kCraftSelectRange;
    offset.z = -kCraftSelectRange / 2.0f;
    fn_7FC90F94(&offset, &offset, &lbl_7FDCA040, 90.0f * RandomUpTo(4) - 45.0f);
    Vec3 way;
    VecSub(&way, &gCraftManager.mCraft->mPlace.mPos, &select->mPlace.mPos);
    const f32 ahead = VecDot(&way, &select->mPlace.mAxis.z);
    view.mPlace = select->mPlace;
    Mtx34 matrix;
    PlacementMatrix(&select->mPlace, &matrix);
    fn_7FC8F9F0(&view.mPlace.mPos, &matrix, &offset);
    fn_7FC33714(&view.mPlace.mPos, nullptr);
    fn_7FC9025C(&matrix, &matrix);
    fn_7FC8F9F0(&offset, &matrix, &view.mPlace.mPos);
    fn_7FC154D0(&view, select->mId, 0.1f, &offset, -1);
    view.mFlags |= CameraView::kFlag100;
    view.mTargetPos = gCraftManager.mCraft->mPlace.mPos;
    fn_7FC15F1C(&view, 1.0f);
    view.mSpeed = 1.5f * gCraftManager.mCraft->x234_();
    view.mFullSpeed = view.mSpeed;
    view.mPlace.x3c_ = view.mSpeed;
    CameraSetView(lbl_80095DC8, &view, 0.0f, false, 2, 5);
    VideoSetWide(true);
    fn_7FCCDAAC(&lbl_7FDF6310, false);
}

void CraftSelectSetView(ObjCraftSelect* select, ObjectId id) {
    if (id == kNoObject) {
        if (select->mState != kSelectChanged || !gCraftManager.mCraft) return;
    } else {
        CameraView view;
        fn_7FC150B0(&view);
        view = *lbl_80095DC8->GetView();
        fn_7FC15468(&view, id, nullptr, -1);
        CameraSetView(lbl_80095DC8, &view, 1.0f, false, 2, 5);
        return;
    }
    CameraView view;
    fn_7FC150B0(&view);
    view = *lbl_80095DC8->GetView();
    Mtx34 matrix, inverse;
    Vec3 offset;
    PlacementMatrix(&gCraftManager.mCraft->mPlace, &matrix);
    fn_7FC9025C(&inverse, &matrix);
    fn_7FC8F9F0(&offset, &inverse, &view.mPlace.mPos);
    if (id == kNoObject) id = gCraftManager.mCraft->mId;
    fn_7FC15468(&view, id, nullptr, -1);
    fn_7FC154D0(&view, id, 5.0f, &offset, -1);
    view.mFlags |= CameraView::kFlag40;
    view.mFlags &= ~CameraView::kFlag100;
    view.mSpeed = 2.0f * gCraftManager.mCraft->mData->mMinSpeed;
    view.mFullSpeed = view.mSpeed;
    view.mPlace.x3c_ = 0.0f;
    CameraSetView(lbl_80095DC8, &view, 0.5f, false, 0, 5);
}

void CraftSelectTurnView(ObjCraftSelect* select) {
    const Craft* craft;
    CameraView* view;
    if (select->mState != kSelectChanged || !(craft = gCraftManager.mCraft) || craft->mState != kCraftTurning ||
        !lbl_80095DC8->IsActive() || !((view = lbl_80095DC8->GetView(0))->mFlags & CameraView::kFollow) ||
        view->mSeat != craft->mId)
        return;
    fn_7FC90F94(&view->mSeatOffset, &view->mSeatOffset, &lbl_7FDCA040, 45.0f * gObjectDelta);
    CameraView* const now = lbl_80095DC8->GetView(0);
    now->mSeatOffsetNow = now->mSeatOffset;
}

// Only kSelectWaits ends at once.
void CraftSelectSetState(ObjCraftSelect* select, s32 state) {
    if (state == select->mState) return;
    if (state == kSelectOff && select->mState != kSelectWaits) {
        select->mTurnOff = true;
        return;
    }
    if (state == kSelectOff) select->mTurnOff = false;
    select->mState = state;
}
