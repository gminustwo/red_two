#include "Game/BWing.hpp"

#include "Engine/Vec.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftNumbers.hpp"
#include "Game/CraftParts.hpp"
#include "Game/CraftSend.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"

// The tables of virtual functions, and the type information behind lbl_80093168 and lbl_80093170.
extern const u32 lbl_7FDBFAB8[];    // the craft's, with the weapons' part inside
extern const u32 lbl_7FDC0008[];    // the data's
extern const u32 lbl_80093168[2];   // PLAYERcraft
extern const u32 lbl_80093170[2];   // PLAYERcraftBWing

CraftEngine kBWingEngines[] = {
    {0, 0x06, 0.38f, {0}, true},  {0, 0x07, 0.21f, {0}, true},  {0, 0x08, 0.25f, {0}, true},
    {0, 0x0B, 0.25f, {0}, true},  {0, 0x0C, 0.38f, {0}, true},  {0, 0x0D, 0.21f, {0}, true},
    {0, 0x15, 0.6f, {0}, true},   {0, 0x16, 1.3f, {0}, true},   {0, 0x17, 0.8f, {0}, true},
    {0, 0x18, 0.4f, {0}, true},   {0, 0x19, 0.4f, {0}, true},   {0, 0x1A, 0.4f, {0}, true},
    {0, 0x1B, 0.9f, {0}, true},   {0, 0x1C, 0.2f, {0}, true},   {0, 0x1D, 1.0f, {0}, true},
    {0, 0x1E, 1.0f, {0}, true},   {0, kNoBone, 0.0f, {0}, true},
};

const f32 kWingTime = 1.2f;

BWingData::BWingData() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDC0008);
#endif
    BWingLoadData(this);
}

BWingData* fn_7FC4BFEC(BWingData* data, s16 kind) {
    if (data) {
        SetTable(data, 0, lbl_7FDC0008);
        fn_7FC2F1AC(data, 0);
        if (kind > 0) MemDelete(data);
    }
    return data;
}

static inline f32 Half(f32 x) { return x / 2.0f; }
static inline f32 Quarter(f32 x) { return x / 4.0f; }

void BWingLoadData(BWingData* data) {
    SetMinSpeed(data, SpeedOf(data, 56.25f));
    SetMaxSpeed(data, SpeedOf(data, 101.25f));
    SetBoostSpeed(data, SpeedOf(data, 67.5f));
    SetX018(data, Half(data->GetMaxSpeed()));
    SetX01c(data, Quarter(GetX018(data)));
    SetX024(data, Half(-data->GetMaxSpeed()));
    SetX028(data, GetX024(data) / 4.0f);
    SetX020(data, -GetX024(data) / 4.0f);
    data->x02c_ = 40.0f;
    data->x034_ = 25.0f;
    data->x038_ = -360.0f;
    data->x03c_ = 360.0f;
    data->x044_ = 30.0f;
    data->x048_ = -40.0f;
    data->x04c_ = 40.0f;
    data->x0fc_ = 0;
    StrCopyN(data->mName, "bwing", sizeof(data->mName));
    data->mName[sizeof(data->mName) - 1] = 0;
    data->x0f4_ = 702.0f;
    data->x1d4_ = 18.28125f;
    data->x1d8_ = -40.0f;
    data->x1dc_ = 15.0f;
    data->x1e0_ = -50.0f;
    data->x1e4_ = 50.0f;
    data->x1e8_ = 100.0f;
    data->x1ec_ = 100.0f;
    fn_7FC684C0(data, kCraftBWing);
}

void fn_7FC4C194(Cockpit* cockpit) {
    if (cockpit) cockpit->Delete(1);
}

BWingCockpit* fn_7FC4C1CC(BWingCockpit* cockpit, s16 kind) {
    if (cockpit) {
        SetTable(cockpit, 0x80, lbl_7FDBFF48);
        cockpit->Close();
        fn_7FC2E090(cockpit, 0);
        if (kind > 0) WObjectFree(cockpit);
    }
    return cockpit;
}

bool BWingCockpitInit(BWingCockpit* cockpit) {
    fn_7FC2E0F4(cockpit);
    return true;
}

extern const Vec3 lbl_7FDBFA28;     // 0, 8.05, -0.85: where the pilot's eyes are

void BWingCockpitReset(BWingCockpit* cockpit) {
    fn_7FC2E27C(cockpit);
    VecScale(&cockpit->x104_, &lbl_7FDBFA28, 1.0f);
    cockpit->mWings = 1.0f;
    cockpit->PoseModel();
}

void BWingCockpitSetCraft(BWingCockpit* cockpit, Craft* craft) {
    cockpit->mCraft = static_cast<BWing*>(fn_8004DDF8(craft, 0x80, lbl_80093170, lbl_80093168, 0));
}

void BWingCockpitPoseModel(BWingCockpit* cockpit) {
    fn_7FC99AC0(cockpit->mPose, 0, cockpit->mWings);
    fn_7FC99AC0(cockpit->mPose, 4, cockpit->mWings);
    fn_7FC99AE8(cockpit->mPose);
}

void BWingCockpitDraw(BWingCockpit* cockpit) {
    if (InCockpit()) {
        const f32 shown = cockpit->mWings;
        if (!fn_7FC8F99C(cockpit->mCraft->WingPosition(), shown, 1e-6f)) {
            cockpit->mWings = cockpit->mCraft->WingPosition();
            cockpit->PoseModel();
        }
    }
}

f32 BWingWingPosition(BWing* craft) { return craft->mWingPosition; }

BWing* fn_7FC4C428(BWing* craft, s16 kind) {
    if (craft) {
        SetCraftTables(craft, lbl_7FDBFAB8);
        craft->Shutdown();
        if (&craft->mLasers) LasersDelete(&craft->mLasers, 0);
        CraftDtor(craft, 0);
        if (kind > 0) WObjectFree(craft);
    }
    return craft;
}

extern const u32 lbl_7FDC0104[], lbl_7FDC016C[];        // the effects'
extern const u32 lbl_7FDC0210[];                        // the missiles'

// A B-wing as its constructor sees it. The craft comes first as a member: as a base class with virtual functions it would
// make this compiler set the tables by itself.
struct NewBWing {
    Craft mCraft;
    CraftGlow mGlow;
    CraftPlasma mPlasma;
    bool mWingsOpen;                // +0x9F0
    f32 mWingTime;
    f32 mWingPosition;
    BWingLasers mLasers;            // +0x9FC
    NewMissiles mMissiles;          // +0xA20
    u32 mChargeSound;               // +0xF4C

    // The base classes of the parts set their tables first.
    NewBWing() {
        SetCraftTables(&mCraft, lbl_7FDBFAB8);
        mGlow.mTable = lbl_7FDBF40C;
        mGlow.mTable = lbl_7FDBF3FC;
        mGlow.x250_ = true;
        mGlow.mTable = lbl_7FDC016C;
        mPlasma.mTable = lbl_7FDBF3C0;
        mPlasma.mTable = lbl_7FDBF3B0;
        mPlasma.mTable = lbl_7FDC0104;
        BWingLasers* lasers = &mLasers;
        LasersInit(lasers, &mCraft);
        mMissiles.mTable = lbl_7FDBE8D4;
        mMissiles.mTable = lbl_7FDC0210;
        mChargeSound = 0xFFFFFFFF;
        mCraft.mClass = kCraftBWing;
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }
#endif
};
CHECK_SIZEOF(NewBWing, sizeof(BWing));

Craft* BWingCreate() {
    NewBWing* craft = new NewBWing;
    craft->mCraft.Init();
    return &craft->mCraft;
}

void fn_7FC4C5BC(Craft* craft) {
    if (craft) craft->Delete(1);
}

void BWingSetEngines(BWing* craft) {
    craft->mEngines = kBWingEngines;
    const CraftEngine* engine = craft->mEngines;
    s32 count = 0;
    while (engine->mBone != kNoBone) {
        engine++;
        count++;
    }
    craft->mNumEngines = count;
}

void BWingEngineSound(BWing* craft) {
    fn_7FD4F1C0(&craft->mEngine, 0xF, 0xE, InCockpit(), craft->GetData()->GetMinSpeed(), craft->GetData()->GetMaxSpeed());
}

void BWingReset(BWing* craft, u32 what) {
    CraftReset(craft, what);
    if (what & 2) {
        craft->mWingsOpen = true;
        craft->mWingTime = 0.0f;
        craft->mWingPosition = 1.0f;
        craft->PoseModel();
    }
}

void BWingMakeCockpit(BWing* craft) {
    gObjectPriority = 15;
    BWingCockpit* cockpit = new BWingCockpit;
    cockpit->Init();
    craft->mCockpit = cockpit;
    craft->mCockpit->SetCraft(craft);
}

void BWingSetGlow(BWing* craft) {
    if (!craft->WingsMoving() || craft->mWingsOpen)
        fn_7FC31D30(craft);
    else
        craft->x6cc_ = 1.5f * craft->GetData()->GetMaxSpeed();
}

bool BWingWingsMoving(BWing* craft) { return !craft->WingsOpen() && !craft->WingsClosed(); }

bool BWingWingsClosed(BWing* craft) { return !craft->mWingsOpen && 0.0f == craft->mWingTime; }

bool BWingWingsOpen(BWing* craft) { return craft->mWingsOpen && 0.0f == craft->mWingTime; }

// The wings open before the craft can fire.
void BWingCheckWings(BWing* craft) {
    if (craft->x19c_() || (craft->GetInput()->Button(craft->GetInput()->mWingsMask) && !craft->WingsMoving() && craft->WingsClosed()))
        BWingMoveWings(craft);
    if (!craft->WingsMoving() && craft->WingsClosed() && craft->GetInput()->Pressed(craft->GetInput()->x104_))
        BWingMoveWings(craft);
}

void BWingPoseModel(BWing* craft) {
    fn_7FC99AC0(craft->mPose, 0, craft->mWingPosition);
    fn_7FC99AC0(craft->mPose, 4, craft->mWingPosition);
    fn_7FC99AE8(craft->mPose);
}

// Opens or closes them.
void BWingMoveWings(BWing* craft) {
    craft->mWingsOpen = !craft->mWingsOpen;
    if (!craft->WingsMoving()) {
        if (!lbl_80095DC8->InCockpit())
            fn_7FD512F8(craft->mWingsOpen ? 0x14 : 0x16, &craft->mPlace, 0);
        else
            fn_7FD5123C(craft->mWingsOpen ? 0x15 : 0x17, 0x40);
        if (!craft->mWingsOpen) {
            if (!lbl_80095DC8->InCockpit())
                fn_7FD512F8(0x18, &craft->mPlace, 0);
            else
                fn_7FD5123C(0x19, 0x40);
            CraftRumble(craft, 8);
        }
        craft->mWingTime = kWingTime;
    } else {
        craft->mWingTime = kWingTime - craft->mWingTime;
    }
}

static inline f32 WingTimePart(const BWing* craft) { return craft->mWingTime / kWingTime; }
static inline bool Near(f32 a, f32 b, f32 most) { return fn_7FC8F99C(a, b, most); }

void BWingUpdate(BWing* craft) {
    if (craft->mState == kCraftExploding || craft->mState == kCraftDead) return;
    const f32 before = craft->GetWingPosition();
    if (craft->WingsMoving()) {
        f32 position;
        if (craft->mWingsOpen)
            position = 1.0f - WingTimePart(craft);
        else
            position = WingTimePart(craft);
        craft->x484_ = 1.0f + 0.5f * (1.0f - position);
        craft->mWingTime -= gObjectDelta;
        if (craft->mWingTime <= 0.0f) craft->mWingTime = 0.0f;
        craft->WeaponsDisable();
        craft->x6fb_ = false;
        craft->mWingPosition = position;
    } else if (craft->WingsOpen()) {
        craft->x484_ = 1.0f;
        craft->x6dc_ = craft->GetData()->X05c();
        craft->WeaponsEnable();
        craft->x6fb_ = true;
        craft->mWingPosition = 1.0f;
    } else {
        craft->x484_ = 1.5f;
        craft->x6dc_ = 0.8f * craft->GetData()->X05c();
        craft->WeaponsDisable();
        craft->x6fb_ = false;
        craft->mWingPosition = 0.0f;
    }
    if (!Near(craft->GetWingPosition(), before, 1e-6f)) craft->PoseModel();
}

void BWingCloseWings(BWing* craft) {
    craft->mHealth.x34_();
    if (craft->WingsOpen() || (craft->WingsMoving() && craft->mWingsOpen)) BWingMoveWings(craft);
}

void BWingSend(BWing* craft, u32 what, const Placement* to) {
    SendCraft(craft, what, to);
    craft->mWingsOpen = false;
    craft->mWingPosition = 0.0f;
    craft->PoseModel();
    BWingMoveWings(craft);
}

f32 fn_7FC4CF84(BWing* craft) { return craft->x484_; }

// Something of the camera's: more with the wings closed, less at low speed while the button for them is held.
f32 fn_7FC4CF8C(BWing* craft) {
    if (!craft->mInput->Button(craft->mInput->mWingsMask)) {
        return (craft->x484_ > 1.0f ? 2.0f * craft->X484() : craft->X484()) * craft->GetData()->X1d4();
    }
    f32 part = (craft->GetSpeed() - craft->GetData()->GetMinSpeed()) /
               (craft->GetData()->GetBoostSpeed() - craft->GetData()->GetMinSpeed());
    if (part < 0.3f) part = 0.3f;
    if (part > 1.0f) part = 1.0f;
    return part * craft->GetData()->X1d4();
}

// Where the camera sits and where it looks in the views 2 and 3, with the wings open and closed. The numbers with a flag are
// variables inside functions, so they are set when they are used first.
Vec3 lbl_7FDBF9E0 = {0.0f, 0.0f, 0.0f};
Vec3 lbl_7FDBF9EC = {0.0f, 0.0f, 0.0f};
Vec3 lbl_7FDBF9F8 = {0.0f, -8.0f, 0.0f};
Vec3 lbl_7FDBFA04 = {0.0f, 10.0f, 0.0f};
Vec3 lbl_7FDBFA10 = {0.0f, 10.12f, -14.729f};
Vec3 lbl_7FDBFA1C = {0.0f, 0.0f, 0.0f};
extern s8 lbl_80095E58, lbl_80095E59, lbl_80095E5A, lbl_80095E5B, lbl_80095E5C;

static inline const Vec3& Pos3Open() {
    if (!lbl_80095E58) {
        lbl_7FDBF9E0.y = Scaled(9.4921875f);
        lbl_7FDBF9E0.z = Scaled(-21.9375f);
        lbl_80095E58 = 1;
    }
    return lbl_7FDBF9E0;
}
static inline const Vec3& Pos3Closed() {
    if (!lbl_80095E59) {
        lbl_7FDBF9EC.y = Scaled(7.91015625f);
        lbl_7FDBF9EC.z = Scaled(-10.96875f);
        lbl_80095E59 = 1;
    }
    return lbl_7FDBF9EC;
}
static inline const Vec3& Pos2Closed() {
    if (!lbl_80095E5C) {
        lbl_7FDBFA1C.y = Scaled(8.2265625f);
        lbl_7FDBFA1C.z = Scaled(-7.3828125f);
        lbl_80095E5C = 1;
    }
    return lbl_7FDBFA1C;
}
static inline const Vec3& Target3Open() {
    if (!lbl_80095E5A) {
        lbl_7FDBF9F8.z = Scaled(50.44921875f);
        lbl_80095E5A = 1;
    }
    return lbl_7FDBF9F8;
}
static inline const Vec3& Target3Closed() {
    if (!lbl_80095E5B) {
        lbl_7FDBFA04.z = Scaled(21.62109375f);
        lbl_80095E5B = 1;
    }
    return lbl_7FDBFA04;
}

bool BWingViewPos(BWing* craft, Vec3* out, s32 view) {
    if (lbl_80095DC8->IsActive() && (view == 3 || view == 2)) {
        Vec3 open, closed;
        switch (view) {
        case 3:
            open = Pos3Open();
            closed = Pos3Closed();
            break;
        case 2:
            open = lbl_7FDBFA10;
            closed = Pos2Closed();
            break;
        }
        if (!craft->WingsMoving()) {
            if (craft->WingsOpen())
                *out = open;
            else
                *out = closed;
        } else {
            VecSub(out, &open, &closed);
            VecAddScaled(out, &closed, out, craft->WingPosition());
        }
        return true;
    }
    return false;
}

bool BWingViewTarget(BWing* craft, Vec3* out, s32 view) {
    if (lbl_80095DC8->IsActive() && view == 3) {
        if (!craft->WingsMoving()) {
            if (craft->WingsOpen())
                *out = Target3Open();
            else
                *out = Target3Closed();
        } else {
            VecSub(out, &Target3Open(), &Target3Closed());
            const f32 position = craft->WingPosition();
            VecAddScaled(out, &Target3Closed(), out, position);
        }
        return true;
    }
    return false;
}

// That the number is a sum shows in its last digit and in the stack frame; the two parts are a guess.
static inline f32 Raised(f32 y, f32 by) { return y + by; }

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

void BWingView1(BWing* craft, ViewOffset* out) {
    Vec3 pos;
    SetVec(&out->mTarget, 0.0f, 0.0f, 0.0f);
    if (craft->ViewPos(&pos, 2))
        out->mPos = pos;
    else
        SetVec(&out->mPos, 0.0f, Raised(Scaled(5.0625f), Scaled(0.421875f)), Scaled(-9.84375f));
    out->x1c_ = 208.0f;
    out->x20_ = lbl_7FDBFA28;
    out->x30_ = craft->x30c_();
    out->mKind = 0x37;
}

void BWingView2(BWing* craft, ViewOffset* out) {
    Vec3 v;
    if (craft->ViewTarget(&v, 3))
        out->mTarget = v;
    else
        SetVec(&out->mTarget, 0.0f, -2.0f, Scaled(21.62109375f));
    if (craft->ViewPos(&v, 3))
        out->mPos = v;
    else
        SetVec(&out->mPos, 0.0f, Scaled(11.865234375f), Scaled(-21.9375f));
    out->x1c_ = 182.0f;
    out->x20_ = lbl_7FDBFA28;
    out->x30_ = craft->x30c_();
    out->mKind = 0x37;
}

void BWingView3(BWing* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, Scaled(2.109375f), Scaled(56.25f));
    SetVec(&out->mPos, 0.0f, Scaled(9.84375f), Scaled(-63.28125f));
    out->x1c_ = 182.0f;
    out->x20_ = lbl_7FDBFA28;
    out->x30_ = craft->x30c_();
    out->mKind = 0x37;
}

bool fn_7FC4D6C0(BWing* craft) {
    if (craft->WingsClosed() || craft->WingsMoving()) return false;
    return true;
}

bool fn_7FC4D728(BWing*) { return false; }

bool BWingWingsOpening(BWing* craft) { return craft->WingsMoving() && craft->mWingsOpen; }

bool BWingWingsClosing(BWing* craft) { return craft->WingsMoving() && !craft->mWingsOpen; }

// The table of the weapons' part leads here: the compiler's steps from that part to the whole craft. The functions
// themselves are in Game/BWingWeapons.cpp.
static inline BWing* Whole(CraftHealth* weapons) {
    return reinterpret_cast<BWing*>(reinterpret_cast<u8*>(weapons) - 0xE0);
}

void fn_7FC4D7F0(CraftHealth* weapons, f32 time) { BWingHold(Whole(weapons), time); }
void fn_7FC4D7F8(CraftHealth* weapons, bool fired) { BWingHoldEnd(Whole(weapons), fired); }
void fn_7FC4D800(CraftHealth* weapons) { BWingHoldStart(Whole(weapons)); }
void fn_7FC4D808(CraftHealth* weapons) { BWingForgetTargets(Whole(weapons)); }
bool fn_7FC4D810(CraftHealth* weapons, u32* targets, u32* count) { return BWingTargets(Whole(weapons), targets, count); }
f32 fn_7FC4D818(CraftHealth* weapons) { return BWingIonCharge(Whole(weapons)); }
f32 fn_7FC4D820(CraftHealth* weapons) { return BWingLaserCharge(Whole(weapons)); }
void fn_7FC4D828(CraftHealth* weapons, u32 pass) { BWingWeaponsDraw(Whole(weapons), pass); }
bool fn_7FC4D830(CraftHealth* weapons) { return BWingWeaponsEnable(Whole(weapons)); }
bool fn_7FC4D838(CraftHealth* weapons) { return BWingWeaponsDisable(Whole(weapons)); }
void fn_7FC4D840(CraftHealth* weapons, f32 dt) { BWingWeaponsUpdate(Whole(weapons), dt); }
void fn_7FC4D848(CraftHealth* weapons, u32 slot, bool link) { BWingWeaponsReset(Whole(weapons), slot, link); }
void fn_7FC4D850(CraftHealth* weapons) { BWingWeaponsLock(Whole(weapons)); }
void fn_7FC4D858(CraftHealth* weapons) { BWingWeaponsUnlock(Whole(weapons)); }
s32 fn_7FC4D860(CraftHealth* weapons) { return BWingMissileSlot(Whole(weapons)); }
void fn_7FC4D868(CraftHealth* weapons, u32 slot) { BWingSetMissileSlot(Whole(weapons), slot); }
s32 fn_7FC4D870(CraftHealth* weapons) { return BWingMissilesLeft(Whole(weapons)); }
void fn_7FC4D878(CraftHealth* weapons, s32 count) { BWingSetMissilesLeft(Whole(weapons), count); }
void fn_7FC4D880(CraftHealth* weapons, s32 count) { BWingSetMissiles(Whole(weapons), count); }
void fn_7FC4D888(CraftHealth* weapons) { BWingWeaponsDrop(Whole(weapons)); }
void fn_7FC4D890(CraftHealth* weapons, u32 slot, bool link) { BWingWeaponsLoad(Whole(weapons), slot, link); }

void fn_7FC4D898(CraftGlow* glow) { fn_7FC3DAAC(glow); }
