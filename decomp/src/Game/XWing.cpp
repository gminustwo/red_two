#include "Game/XWing.hpp"

#include "Engine/Vec.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftNumbers.hpp"
#include "Game/CraftParts.hpp"
#include "Game/CraftSend.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"

// The tables of virtual functions, and the type information behind the numbers for casts.
extern const u32 lbl_7FDC75B8[];    // the craft's, with the weapons' part inside
extern const u32 lbl_7FDC7AF8[];    // the data's
extern const u32 lbl_800938A8[2];   // PLAYERcraft
extern const u32 lbl_800938B0[2];   // PLAYERcraftXWing

const f32 kWingTime = 1.0f;

XWingData::XWingData() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDC7AF8);
#endif
    XWingLoadData(this);
}

XWingData* fn_7FC641C4(XWingData* data, s16 kind) {
    if (data) {
        SetTable(data, 0, lbl_7FDC7AF8);
        fn_7FC2F1AC(data, 0);
        if (kind > 0) MemDelete(data);
    }
    return data;
}

static inline f32 Minus(f32 x) { return -x; }
static inline f32 Third(f32 x) { return x / 3.0f; }
static inline f32 Quarter(f32 x) { return x / 4.0f; }

void XWingLoadData(XWingData* data) {
    SetMinSpeed(data, SpeedOf(data, 67.5f));
    SetMaxSpeed(data, SpeedOf(data, 168.75f));
    SetBoostSpeed(data, SpeedOf(data, 118.125f));
    SetX018(data, data->GetMaxSpeed());
    SetX01c(data, Third(GetX018(data)));
    SetX024(data, Minus(data->GetMaxSpeed()));
    SetX028(data, Quarter(GetX024(data)));
    SetX020(data, -GetX024(data));
    data->x02c_ = 40.0f;
    data->x034_ = 30.0f;
    data->x038_ = -360.0f;
    data->x03c_ = 360.0f;
    data->x044_ = 30.0f;
    data->x048_ = -60.0f;
    data->x04c_ = 60.0f;
    data->x0fc_ = 1;
    StrCopyN(data->mName, "xwing", sizeof(data->mName));
    data->mName[sizeof(data->mName) - 1] = 0;
    data->x0f4_ = 180.0f;
    data->x1d4_ = 50.0f;
    data->x1d8_ = -40.0f;
    data->x1dc_ = 15.0f;
    data->x1e0_ = -110.0f;
    data->x1e4_ = 110.0f;
    data->x1e8_ = 100.0f;
    data->x1ec_ = 100.0f;
    fn_7FC684C0(data, kCraftXWing);
}

void fn_7FC6435C(Cockpit* cockpit) {
    if (cockpit) cockpit->Delete(1);
}

XWingCockpit* fn_7FC64394(XWingCockpit* cockpit, s16 kind) {
    if (cockpit) {
        SetTable(cockpit, 0x80, lbl_7FDC7A38);
        cockpit->Close();
        fn_7FC2E090(cockpit, 0);
        if (kind > 0) WObjectFree(cockpit);
    }
    return cockpit;
}

bool XWingCockpitInit(XWingCockpit* cockpit) {
    fn_7FC2E0F4(cockpit);
    return true;
}

extern const Vec3 lbl_7FDC71E0;     // 0, 0.71, 3.2: where the pilot's eyes are

void XWingCockpitReset(XWingCockpit* cockpit) {
    fn_7FC2E27C(cockpit);
    VecScale(&cockpit->x104_, &lbl_7FDC71E0, 1.0f);
    cockpit->mWings = 1.0f;
    cockpit->PoseModel();
}

void XWingCockpitSetCraft(XWingCockpit* cockpit, Craft* craft) {
    cockpit->mCraft = static_cast<XWing*>(fn_8004DDF8(craft, 0x80, lbl_800938B0, lbl_800938A8, 0));
}

void XWingCockpitPoseModel(XWingCockpit* cockpit) {
    fn_7FC99AC0(cockpit->mPose, 0, cockpit->mWings);
    fn_7FC99AE8(cockpit->mPose);
}

void XWingCockpitDraw(XWingCockpit* cockpit) {
    if (InCockpit()) {
        const f32 shown = cockpit->mWings;
        if (!fn_7FC8F99C(cockpit->mCraft->WingPosition(), shown, 1e-6f)) {
            cockpit->mWings = cockpit->mCraft->WingPosition();
            cockpit->PoseModel();
        }
    }
}

f32 XWingWingPosition(XWing* craft) { return craft->mWingPosition; }

XWing* fn_7FC645E0(XWing* craft, s16 kind) {
    if (craft) {
        SetCraftTables(craft, lbl_7FDC75B8);
        craft->Shutdown();
        if (&craft->mLasers) LasersDelete(&craft->mLasers, 0);
        CraftDtor(craft, 0);
        if (kind > 0) WObjectFree(craft);
    }
    return craft;
}

extern const u32 lbl_7FDC7C18[], lbl_7FDC7C84[], lbl_7FDC7CC0[];                    // the effects'
extern const u32 lbl_7FDC7D50[];                        // the missiles'

// An X-wing as its constructor sees it. The craft comes first as a member: as a base class with virtual functions it would
// make this compiler set the tables by itself, and only after the parts.
struct NewXWing {
    Craft mCraft;
    CraftGlow mGlow;
    CraftGlow mGlowInner;
    CraftPlasma mPlasma;
    bool mWingsOpen;
    f32 mWingTime;
    f32 mWingPosition;
    XWingLasers mLasers;
    NewMissiles mMissiles;

    // The base classes of the parts set their tables first.
    NewXWing() {
        SetCraftTables(&mCraft, lbl_7FDC75B8);
        mGlow.mTable = lbl_7FDBF40C;
        mGlow.mTable = lbl_7FDBF3FC;
        mGlow.x250_ = true;
        mGlow.mTable = lbl_7FDC7CC0;
        mGlowInner.mTable = lbl_7FDBF40C;
        mGlowInner.mTable = lbl_7FDBF3FC;
        mGlowInner.x250_ = true;
        mGlowInner.mTable = lbl_7FDC7C84;
        mPlasma.mTable = lbl_7FDBF3C0;
        mPlasma.mTable = lbl_7FDBF3B0;
        mPlasma.mTable = lbl_7FDC7C18;
        XWingLasers* lasers = &mLasers;
        LasersInit(lasers, &mCraft);
        mMissiles.mTable = lbl_7FDBE8D4;
        mMissiles.mTable = lbl_7FDC7D50;
        mCraft.mClass = kCraftXWing;
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }
#endif
};
CHECK_SIZEOF(NewXWing, sizeof(XWing));

Craft* XWingCreate() {
    NewXWing* craft = new NewXWing;
    craft->mCraft.Init();
    return &craft->mCraft;
}

void fn_7FC64780(Craft* craft) {
    if (craft) craft->Delete(1);
}

extern const CraftEngine lbl_7FDC71EC[];

void XWingSetEngines(XWing* craft) {
    craft->mEngines = lbl_7FDC71EC;
    const CraftEngine* engine = craft->mEngines;
    s32 count = 0;
    while (engine->mBone != kNoBone) {
        engine++;
        count++;
    }
    craft->mNumEngines = count;
}

void XWingEngineSound(XWing* craft) {
    fn_7FD4F1C0(&craft->mEngine, 2, 1, InCockpit(), craft->GetData()->GetMinSpeed(), craft->GetData()->GetMaxSpeed());
}

void XWingReset(XWing* craft, u32 what) {
    CraftReset(craft, what);
    if (what & 2) {
        craft->mWingsOpen = true;
        craft->mWingTime = 0.0f;
        craft->mWingPosition = 1.0f;
        craft->PoseModel();
    }
}

void XWingMakeCockpit(XWing* craft) {
    gObjectPriority = 15;
    XWingCockpit* cockpit = new XWingCockpit;
    cockpit->Init();
    craft->mCockpit = cockpit;
    craft->mCockpit->SetCraft(craft);
}

void XWingSetGlow(XWing* craft) {
    if (!craft->WingsMoving() || craft->mWingsOpen)
        fn_7FC31D30(craft);
    else
        craft->x6cc_ = 1.5f * craft->GetData()->GetMaxSpeed();
}

bool XWingWingsMoving(XWing* craft) { return !craft->WingsOpen() && !craft->WingsClosed(); }

bool XWingWingsClosed(XWing* craft) { return !craft->mWingsOpen && 0.0f == craft->mWingTime; }

bool XWingWingsOpen(XWing* craft) { return craft->mWingsOpen && 0.0f == craft->mWingTime; }

// The wings open before the craft can fire.
void XWingCheckWings(XWing* craft) {
    if (craft->x19c_() || (craft->GetInput()->Button(craft->GetInput()->mWingsMask) && !craft->WingsMoving() && craft->WingsClosed()))
        XWingMoveWings(craft);
    if (!craft->WingsMoving() && craft->WingsClosed() && craft->GetInput()->Pressed(craft->GetInput()->x104_))
        XWingMoveWings(craft);
}

void XWingPoseModel(XWing* craft) {
    fn_7FC99AC0(craft->mPose, 4, craft->mWingPosition);
    fn_7FC99AE8(craft->mPose);
}

// Opens or closes them.
void XWingMoveWings(XWing* craft) {
    craft->mWingsOpen = !craft->mWingsOpen;
    if (!craft->WingsMoving()) {
        if (!lbl_80095DC8->InCockpit())
            fn_7FD512F8(craft->mWingsOpen ? 7 : 9, &craft->mPlace, 0);
        else
            fn_7FD5123C(craft->mWingsOpen ? 8 : 0xA, 0x40);
        if (!craft->mWingsOpen) {
            if (!lbl_80095DC8->InCockpit())
                fn_7FD512F8(0xB, &craft->mPlace, 0);
            else
                fn_7FD5123C(0xC, 0x40);
            CraftRumble(craft, 8);
        }
        craft->mWingTime = kWingTime;
    } else {
        craft->mWingTime = kWingTime - craft->mWingTime;
    }
}

static inline bool Near(f32 a, f32 b, f32 most) { return fn_7FC8F99C(a, b, most); }
static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

void XWingUpdate(XWing* craft) {
    const f32 before = craft->GetWingPosition();
    if (craft->WingsMoving()) {
        f32 position;
        if (craft->mWingsOpen)
            position = 1.0f - craft->mWingTime;
        else
            position = craft->mWingTime;
        craft->x484_ = 1.0f + 0.5f * (1.0f - position);
        craft->x6dc_ = Lerp(0.8f * craft->GetData()->X05c(), craft->GetData()->X05c(), position);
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

void XWingCloseWings(XWing* craft) {
    craft->mHealth.x34_();
    if (craft->WingsOpen() || (craft->WingsMoving() && craft->mWingsOpen)) XWingMoveWings(craft);
}

void XWingSend(XWing* craft, u32 what, const Placement* to) {
    SendCraft(craft, what, to);
    craft->mWingsOpen = false;
    craft->mWingPosition = 0.0f;
    craft->PoseModel();
    XWingMoveWings(craft);
}

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}
static inline f32 Raised(f32 y, f32 by) { return y + by; }

void XWingView1(XWing* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&out->mPos, 0.0f, Raised(Scaled(2.53125f), Scaled(0.2109375f)), Scaled(-3.9375f));
    out->x1c_ = 312.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void XWingView2(XWing* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 3.0f, 31.0f);
    SetVec(&out->mPos, 0.0f, 5.0f, -10.0f);
    out->x1c_ = 312.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void XWingView3(XWing* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, Scaled(1.0546875f), Scaled(56.25f));
    SetVec(&out->mPos, 0.0f, Scaled(4.921875f), Scaled(-42.1875f));
    out->x1c_ = 273.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

bool fn_7FC6528C(XWing*) { return false; }

bool XWingWingsOpening(XWing* craft) { return craft->WingsMoving() && craft->mWingsOpen; }

bool XWingWingsClosing(XWing* craft) { return craft->WingsMoving() && !craft->mWingsOpen; }

// The table of the weapons' part leads here: the compiler's steps from that part to the whole craft. The functions
// themselves are in Game/XWingWeapons.cpp.
static inline XWing* Whole(CraftHealth* weapons) {
    return reinterpret_cast<XWing*>(reinterpret_cast<u8*>(weapons) - 0xE0);
}

void fn_7FC65354(CraftHealth* weapons) { XWingForgetTargets(Whole(weapons)); }
bool fn_7FC6535C(CraftHealth* weapons, u32* targets, u32* count) { return XWingTargets(Whole(weapons), targets, count); }
f32 fn_7FC65364(CraftHealth* weapons) { return XWingLaserCharge(Whole(weapons)); }
void fn_7FC6536C(CraftHealth* weapons, u32 r4) { XWingDrawMarks(Whole(weapons), r4); }
bool fn_7FC65374(CraftHealth* weapons) { return XWingWeaponsEnable(Whole(weapons)); }
bool fn_7FC6537C(CraftHealth* weapons) { return XWingWeaponsDisable(Whole(weapons)); }
void fn_7FC65384(CraftHealth* weapons, f32 dt) { XWingWeaponsUpdate(Whole(weapons), dt); }
void fn_7FC6538C(CraftHealth* weapons, u32 slot, u8 link) { XWingWeaponsReset(Whole(weapons), slot, link); }
void fn_7FC65394(CraftHealth* weapons) { XWingWeaponsLock(Whole(weapons)); }
void fn_7FC6539C(CraftHealth* weapons) { XWingWeaponsUnlock(Whole(weapons)); }
s32 fn_7FC653A4(CraftHealth* weapons) { return XWingGetSlot(Whole(weapons)); }
void fn_7FC653AC(CraftHealth* weapons, u32 slot) { XWingSetSlot(Whole(weapons), slot); }
s32 fn_7FC653B4(CraftHealth* weapons) { return XWingGetAmmo(Whole(weapons)); }
void fn_7FC653BC(CraftHealth* weapons, s32 count) { XWingSetAmmo(Whole(weapons), count); }
void fn_7FC653C4(CraftHealth* weapons, s32 count) { XWingFillAmmo(Whole(weapons), count); }
void fn_7FC653CC(CraftHealth* weapons) { XWingWeaponsClose(Whole(weapons)); }
void fn_7FC653D4(CraftHealth* weapons, u32 slot, u8 link) { XWingWeaponsInit(Whole(weapons), slot, link); }

void fn_7FC653DC(CraftGlow* glow) { fn_7FC3DAAC(glow); }
