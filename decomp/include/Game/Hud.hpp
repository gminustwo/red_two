#pragma once

#include "Engine/ModelPackage.hpp"
#include "Engine/Vec.hpp"
#include "Game/Picture.hpp"
#include "types.h"

struct HudTexts;

struct HitInfo;
struct Placement;

// The heads-up display. Known so far: the menu with the orders for the wingmen and the ground troops (Game/WingOrders.cpp).

// The menu has five pages; a page has an order for each direction of the control pad.
enum OrderPageId {
    kPageWing,              // the wingmen
    kPageTroops,            // the ground troops
    kPageShield,            // R2 repairs the shield
    kPageLocked,            // what the missiles are locked on
    kPageRetreat,           // whether to retreat; asked by the first two
    kNumPages,
    kNoPage = 6
};

struct OrderPage {
    s32 mSymbols[4];        // what the menu shows up, to the right, down and to the left; 13 for nothing
    u8 mButtons;            // +0x10: which of them can be chosen: 1 left, 2 right, 4 up, 8 down
    bool mHasTargets;       // +0x11: OrdersFindTargets has been here, or a target was added
    bool mWanted;           // +0x12
    u8 x13_;
};
CHECK_SIZEOF(OrderPage, 0x14);

// What an order to attack to the left or to the right is about: numbers of level objects.
struct OrderTargets {
    enum { kMax = 10 };

    s32 mCount;
    u32 mObjects[kMax];
    bool mWholeKind[kMax];  // +0x2C: all objects of its kind
};
CHECK_SIZEOF(OrderTargets, 0x38);

// The model of the craft next to the shield, and how it stands in the cockpit; an index into the tables of Game/Hud.cpp.
enum HudCraft {
    kHudAWing,
    kHudBWing,
    kHudXWing,
    kHudCloudCar,
    kHudSnowspeeder,
    kHudShuttle,
    kHudTie,
    kHudYWing,
    kHudFalcon,
    kHudNsf,
    kHudSlave,
    kHudVader,
    kHudRudi,
    kHudSkyhopper,
    kNumHudCraft,
    kHudNoCraft
};

struct Hud {
    enum { kMaxTroops = 10, kNumLines = 9, kNumSymbols = 12, kNumHits = 4 };

    f32 mShown;             // 0 or 1
    f32 mAlpha;             // +0x004
    Picture mSymbols[kNumSymbols];      // +0x008: of the orders
    bool mCanOrder;         // +0x458: the menu takes orders now
    bool x459_;             // set by the scripts, and by a retreat: the menu can't be opened
    bool mCalled;           // +0x45A: the player opened it; for a moment
    bool x45b_;
    u8 mMenuAlpha;          // +0x45C
    u8 mDirection;          // +0x45D: of the last order, an index into mSymbols
    u8 x45e_;               // nonzero once the wingmen have asked for orders
    u8 x45f_;               // the number x45e_ gets next
    f32 mAskTime;           // +0x460: seconds until the wingmen ask by themselves
    f32 mMenuTime;          // +0x464: of mMenuState: 0 to 1, or the seconds the menu stays
    f32 mMenuFade;          // +0x468: of the old page while the pages change
    s32 mMenuState;         // +0x46C: 0 appears, 1 stands, 2 disappears, 3 an order was given, 4 changes the page, 5 is hidden
    s32 x470_;              // the order the player gave last, asked by the scripts: 1 up, 2 right, 3 down, 4 left; 0, 5 and 6 none
    s32 x474_;              // whom it was for: 0 wingmen, 1 ground troops, 2 R2
    OrderPage mPages[kNumPages];        // +0x478
    s32 mPage;              // +0x4DC: an OrderPageId
    s32 mNextPage;          // +0x4E0
    s32 mAskedBy;           // +0x4E4: the page that kPageRetreat belongs to
    OrderTargets mTargets[2][2];        // +0x4E8: of the wingmen and the troops, each to the left and to the right
    u32 mTroops[kMaxTroops + 1];        // +0x5C8: numbers of the level objects that take the troops' orders, up to a 0xFFFF
    s32 mLines[2][kNumLines];           // +0x5F4: voice lines, -1 for none: the question, then two answers to each direction
    ModelHandle mCraftModel;            // +0x63C: a wireframe
    f32 mCraftPitch;        // +0x640: degrees: it leans into the craft's turns
    f32 mCraftYaw;
    f32 mCraftRoll;
    f32 mHits[kNumHits];    // +0x64C: 1 to 0, how fresh the marks around the shield are
    f32 mHitPlaces[kNumHits];           // +0x65C: where on the ring, 0 to 255
    f32 mShield;            // +0x66C: what the bar shows
    f32 mPulse;             // +0x670: 0 to 1, of the craft's color when the shield is low
    f32 x674_;              // seconds the number of lives still shows
    Vec3 x678_;             // where the craft pointed in the last frame, without the part along the world's y
    Vec3 x684_;             // and with it
    Picture mRadar;         // +0x690
    Picture mRadarMark;     // +0x6EC: it blinks while the craft is out of bounds
    Picture mShieldBar;     // +0x748
    Picture mShieldFrame;   // +0x7A4
    Picture mHitRing;       // +0x800
    Picture mNumbers;       // +0x85C: 1 to 9, then 0
    Picture mWeaponFrame;   // +0x8B8
    Picture mHoming;        // +0x914
    Picture mImpact;        // +0x970
    Picture mPowerLine;     // +0x9CC
    Picture mPower;         // +0xA28
    Picture mMenu;          // +0xA84: a quarter of the cross
    Picture mMenuR2;        // +0xAE0
    Picture mMenuTroops;    // +0xB3C
    s32 mCraftKind;         // +0xB98: a HudCraft, these three; kHudNoCraft without the model
    s32 mWeaponKind;        // +0xB9C
    s32 mPanelKind;         // +0xBA0: where things are in the cockpit
    u32 mSecondary;         // +0xBA4: handle of the wireframe of the second weapon
    f32 mSecondaryTurn;     // +0xBA8: degrees, it turns all the time
    f32 mOutTime;           // +0xBAC: 0 to 1 while the craft is out of bounds
    f32 mOutPulse;          // +0xBB0: radians
    bool mOutOfBounds;      // +0xBB4
    bool mInCockpit;        // +0xBB5: and the cockpit is loaded: everything is drawn on its panels
    bool mSecondary2;       // +0xBB6: it is the other one of the skyhopper, "plSecondary2"
    u8 xbb7_;
    HudTexts* mTexts;       // +0xBB8: what the script shows, only on Tatooine and Yavin
};
CHECK_OFFSETOF(Hud, mCanOrder, 0x458);
CHECK_OFFSETOF(Hud, x470_, 0x470);
CHECK_OFFSETOF(Hud, mPage, 0x4DC);
CHECK_OFFSETOF(Hud, mTroops, 0x5C8);
CHECK_OFFSETOF(Hud, mLines, 0x5F4);
CHECK_OFFSETOF(Hud, x674_, 0x674);
CHECK_OFFSETOF(Hud, mSecondary, 0xBA4);
CHECK_OFFSETOF(Hud, mTexts, 0xBB8);
CHECK_OFFSETOF(Hud, mCraftModel, 0x63C);
CHECK_OFFSETOF(Hud, mRadar, 0x690);
CHECK_OFFSETOF(Hud, mCraftKind, 0xB98);
CHECK_SIZEOF(Hud, 0xBBC);

extern Hud lbl_7FDF6310;

// Game/Hud.cpp
void fn_7FCCA824(Hud* hud);                                 // loads it
void fn_7FCCABD4(Hud* hud);                                 // frees it
void fn_7FCCB1FC(Hud* hud, f32 dt);                         // once a frame
void fn_7FCCB418(Hud* hud);                                 // draws it
void fn_7FCCB704(Hud* hud);                                 // the radar's frame
void fn_7FCCB7F8(Hud* hud, Mtx44* projection);              // moves the projection for the radar's map
void fn_7FCCB8FC(Hud* hud, Mtx34* out, f32 z);              // in the cockpit: from the map to the camera
void HudCraftSymbols(Hud* hud);
void HudCraftSymbolsDrop(Hud* hud);
void fn_7FCCBECC(Hud* hud);                                 // shows the number of lives
void fn_7FCCBED8(Hud* hud);                                 // draws the shield with the craft and the lives
void fn_7FCCC7AC(GXColor* out, f32 x, const f32* steps, const GXColor* colors, s32 count);
void fn_7FCCC940(u16* palette, const f32* hits, const f32* places);
void fn_7FCCCDF0(u16* palette, const GXColor* from, const GXColor* to, s32 full, s32 empty, bool backwards);
void fn_7FCCD32C(Hud* hud, f32 dt);                         // the shield, the marks of the hits and how the craft leans
void fn_7FCCD8E4(Hud* hud, const Placement* place, const HitInfo* hit);
void fn_7FCCDAAC(Hud* hud, bool on);                        // shows or hides it
void fn_7FCCDAC8(Hud* hud);                                 // draws the second weapon and the two bars
void fn_7FCCF048(Hud* hud, s32 page, u8 chosen, f32 opacity);
void fn_7FCCF65C(Hud* hud);                                 // draws the menu with the orders
