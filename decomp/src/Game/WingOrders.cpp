#include "Game/WingOrders.hpp"

#include "Engine/ModelExtras.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Video.hpp"
#include "Game/Controls.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftParts.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Flock.hpp"
#include "Game/Game.hpp"
#include "Game/GameModes.hpp"
#include "Game/HudTexts.hpp"
#include "Game/Level.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Script.hpp"
#include "Game/TargetingScreen.hpp"
#include "Game/Voice.hpp"
#include "Game/Wingmen.hpp"
#include "System/Log.hpp"
#include "System/Runtime.hpp"

// The first part of this source file, the rest of the HUD, comes before 0x7FCD0214.

enum { kAppears, kStands, kDisappears, kOrdered, kChangesPage, kHidden };       // Hud::mMenuState
enum { kNoOrder = 6 };
enum { kNoSymbol = 13, kSymbolAttack = 2 };
enum { kKindWingTarget = 0x2D, kKindTroopTarget = 0x2E };
enum { kPan = 0x40, kLines = 5 };           // the voice category of these lines
enum { kNoRef = 0xFFFF, kVTable = 0x80 };
enum { kLeft = 1, kRight = 2, kUp = 4, kDown = 8, kAll = 15 };          // OrderPage::mButtons

extern const TypeInfo lbl_80093E08;         // WObject
extern const TypeInfo lbl_80093E14;         // AI
extern const TypeInfo lbl_80093E24;         // OBJflock
extern const char lbl_7FDCC32C[0x80];       // "plSecondary"
extern const char lbl_7FDCC3AC[0x80];       // "plSecondary2"
extern u8 lbl_800962EE;
extern f32 lbl_80093DC0;                    // 10 seconds

f32 gAskTime = 20.0f;                       // seconds
f32 gAskTimeAfterAttack = 50.0f;

#ifdef __MWERKS__
u8 lbl_7FDCB600[0xEB0] = {0};               // the data of the rest of the file; what is in it doesn't matter here
#endif


static inline LevelObject* ObjectOfRef(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF || (ref >> 16 & 0xFF) != 0) return nullptr;
    LevelObject* object = gLevel.mData->mObjects[(ref & 0xFFFF) - 1];
    if (object->mClass == 0) return object;
    return nullptr;
}

// What a number stands for: 0 a level object, 9 nothing
static inline s32 RefClass(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF) return 9;
    switch (ref >> 16 & 0xFF) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8: return ref >> 16 & 0xFF;
    }
    return 9;
}

static inline void PageSet(OrderPage* page, s32 up, s32 right, s32 down, s32 left, bool hasTargets, u8 buttons) {
    page->mSymbols[0] = up;
    page->mSymbols[1] = right;
    page->mSymbols[2] = down;
    page->mSymbols[3] = left;
    page->mHasTargets = hasTargets;
    page->mWanted = false;
    page->mButtons = buttons;
}

void OrdersUpdate(Hud* hud, f32 dt) {
    if (!hud->mPages[kPageWing].mHasTargets) OrdersFindTargets(hud);
    switch (hud->mMenuState) {
    case kAppears:
        if ((hud->mMenuTime += 2.0f * dt) >= 1.0f) {
            hud->mMenuState = kStands;
            hud->mMenuTime = 10.0f;
            hud->mMenuAlpha = 255;
            OrdersSetOpen(hud, true);
        } else {
            hud->mMenuAlpha = u8(255.0f * hud->mMenuTime);
        }
        break;
    case kStands:
        if (hud->mPage != kPageShield && hud->mPage != kPageLocked) {
            if ((hud->mMenuTime -= dt) <= 0.0f) {
                hud->x470_ = 0;
                hud->x474_ = hud->mPage == kPageWing ? 0 : hud->mPage == kPageTroops ? 1 : 2;
                OrdersShow(hud, kNoPage);
                OrdersForgetTroops(hud);
                OrdersRunScript(hud);
            }
        } else if (hud->mPage == kPageLocked) {
            u32 count = 1;
            ObjectId locked[1];
            PlayerWeapons()->GetLocked(locked, &count);
            if (!count) {
                OrdersShow(hud, kNoPage);
                OrdersOfferLocked(hud, false);
            }
        } else if (hud->mPage == kPageShield) {
            if (!gCraftManager.GetCraft()->x148_()) fn_7FCD0C30(hud, false);
        }
        break;
    case kDisappears:
        if ((hud->mMenuTime -= 2.0f * dt) <= 0.0f) {
            hud->mMenuState = kHidden;
            hud->mMenuTime = 0.0f;
            hud->mMenuAlpha = 0;
            hud->mNextPage = kNoPage;
            hud->mPage = kNoPage;
            hud->mAskedBy = kNoPage;
            for (s32 i = 0; i < kNumPages; i++) hud->mPages[i].mWanted = false;
            if (hud->mAskTime < gAskTime) hud->mAskTime = gAskTime;
        } else {
            hud->mMenuAlpha = u8(255.0f * hud->mMenuTime);
        }
        break;
    case kOrdered:
        if ((hud->mMenuTime -= 2.0f * dt) <= 0.0f) {
            if (hud->mAskedBy != kNoPage)
                OrdersShow(hud, kPageRetreat);
            else
                OrdersShow(hud, kNoPage);
        }
        break;
    case kChangesPage:
        if ((hud->mMenuTime += 4.0f * dt) >= 1.0f) {
            hud->mPage = hud->mNextPage;
            hud->mNextPage = kNoPage;
            hud->mMenuState = kStands;
            hud->mMenuTime = 10.0f;
            hud->mMenuFade = 1.0f;
            OrdersSetOpen(hud, true);
        } else {
            hud->mMenuFade = 1.0f - hud->mMenuTime;
        }
        break;
    case kHidden:
        if (!hud->x459_ && (hud->mPages[kPageWing].mButtons & kAll) && !gGame.mInScene &&
            gCraftManager.GetCraft()->mState == 0 && !gCraftManager.GetCraft()->IsTowing()) {
            if ((hud->mAskTime -= dt) <= 0.0f) {
                hud->mAskTime = gAskTime;
                hud->mCalled = false;
                fn_7FCD0BB4(hud, 0);
            }
            if (ControlsPressed(kPadLeft | kPadRight | kPadDown | kPadUp)) {
                hud->mCalled = true;
                fn_7FCD0BB4(hud, 0);
                hud->mCalled = false;
                hud->x45b_ = false;
            }
        }
        break;
    }

    if (fn_7FCD84A4(1) && (hud->mMenuState == kHidden || hud->mMenuState == kStands)) {
        u32 count = 1;
        ObjectId locked[1];
        PlayerWeapons()->GetLocked(locked, &count);
        if (hud->mPage != kPageLocked && count) {
            OrdersOfferLocked(hud, true);
            if (hud->mMenuState == kHidden) fn_7FCD0BB4(hud, 0);
        } else if (hud->mPage == kPageLocked && !count) {
            OrdersOfferLocked(hud, false);
        }
    }

    if (hud->mCanOrder && !gGame.x1d0_) {
        bool chosen = false;
        u8 direction;
        s32 order;
        if ((hud->mPages[hud->mPage].mButtons & kUp) && ControlsPressed(kPadUp)) {
            direction = 0;
            order = 1;
            chosen = true;
        } else if ((hud->mPages[hud->mPage].mButtons & kDown) && ControlsPressed(kPadDown)) {
            direction = 2;
            order = 3;
            chosen = true;
        } else if ((hud->mPages[hud->mPage].mButtons & kLeft) && ControlsPressed(kPadLeft)) {
            direction = 3;
            order = 4;
            chosen = true;
        } else if ((hud->mPages[hud->mPage].mButtons & kRight) && ControlsPressed(kPadRight)) {
            direction = 1;
            order = 2;
            chosen = true;
        }
        if (chosen) {
            switch (hud->mPage) {
            case kPageWing:
                switch (order) {
                case 1:
                    WingmenFormUp(&gWingmen);
                    OrdersSpeak(hud, 0, 0);
                    break;
                case 3:
                    hud->mAskedBy = kPageWing;
                    order = kNoOrder;
                    break;
                case 4:
                    OrdersMarkTargets(hud, true, true);
                    WingmenAttack(&gWingmen, kKindWingTarget);
                    OrdersSpeak(hud, 0, 3);
                    hud->mAskTime = gAskTimeAfterAttack;
                    break;
                case 2:
                    OrdersMarkTargets(hud, true, false);
                    WingmenAttack(&gWingmen, kKindWingTarget);
                    OrdersSpeak(hud, 0, 1);
                    hud->mAskTime = gAskTimeAfterAttack;
                    break;
                }
                hud->x474_ = 0;
                hud->mDirection = direction;
                hud->x470_ = order;
                if (order != kNoOrder) OrdersRunScript(hud);
                break;
            case kPageLocked:
                switch (order) {
                case 1:
                    WingmenFormUp(&gWingmen);
                    OrdersSpeak(hud, 0, 0);
                    break;
                case 3:
                    hud->mAskedBy = kPageWing;
                    order = kNoOrder;
                    break;
                case 4:
                case 2:
                    OrdersMarkLocked(hud);
                    WingmenAttack(&gWingmen, kKindWingTarget);
                    hud->mAskTime = gAskTimeAfterAttack;
                    order = kNoOrder;
                    break;
                }
                hud->mDirection = direction;
                hud->x470_ = order;
                hud->x474_ = 0;
                if (order != kNoOrder) OrdersRunScript(hud);
                break;
            case kPageTroops:
                switch (order) {
                case 1:
                    LogPrintf("Ground troops defend.\n");
                    OrdersTellTroops(hud, 0);
                    break;
                case 3:
                    hud->mAskedBy = kPageTroops;
                    order = kNoOrder;
                    break;
                case 4:
                    LogPrintf("Ground troops attack (left).\n");
                    OrdersTellTroops(hud, 3);
                    break;
                case 2:
                    LogPrintf("Ground troops attack (right).\n");
                    OrdersTellTroops(hud, 1);
                    break;
                }
                OrdersForgetTroops(hud);
                hud->mDirection = direction;
                hud->x470_ = order;
                hud->x474_ = 1;
                if (order != kNoOrder) OrdersRunScript(hud);
                break;
            case kPageShield: {
                // In the game this is one expression, which reads the part first; not every compiler would.
                Craft* const craft = gCraftManager.GetCraft();
                const f32 part = craft->ShieldPart();
                craft->SetShield(craft->GetShield() / part);
                gCraftManager.GetCraft()->x158_(0);
                hud->mDirection = direction;
                hud->x470_ = kNoOrder;
                hud->x474_ = 2;
                break;
            }
            case kPageRetreat:
                switch (order) {
                case 1:
                    order = kNoOrder;
                    if (hud->mAskedBy == kPageWing) {
                        WingmenRetreat(&gWingmen);
                        order = 3;
                        OrdersSpeak(hud, 0, 2);
                        hud->x459_ = true;
                    } else if (hud->mAskedBy == kPageTroops) {
                        LogPrintf("Ground troops retreat.\n");
                        OrdersTellTroops(hud, 2);
                    }
                    break;
                default: order = kNoOrder; break;
                }
                hud->mAskedBy = kNoPage;
                hud->mDirection = direction;
                hud->x470_ = order;
                OrdersRunScript(hud);
                break;
            }
        }
        if (chosen) {
            OrdersSetOpen(hud, false);
            if (hud->mMenuState != kAppears && hud->mMenuState != kDisappears) hud->mMenuTime = 1.0f;
            hud->mMenuState = kOrdered;
            fn_7FD5123C(0x1BC, kPan);
        }
    }
}

void fn_7FCD0BB4(Hud* hud, s32 troops) { OrdersShow(hud, troops == 1 ? kPageTroops : kPageWing); }

void fn_7FCD0BE8(Hud* hud, s32 button, bool on) {
    if (button < 0) return;
    if (button > 3) return;
    if (on)
        hud->mPages[kPageWing].mButtons |= 1 << button;
    else
        hud->mPages[kPageWing].mButtons &= ~(1 << button);
}

bool fn_7FCD0C30(Hud* hud, bool on) {
    if (!on && (hud->mPage == kPageShield || hud->mNextPage == kPageShield))
        OrdersShow(hud, kNoPage);
    else if (on)
        OrdersShow(hud, kPageShield);
    return false;
}

void OrdersOfferLocked(Hud* hud, bool on) {
    OrdersShow(hud, on ? kPageLocked : kNoPage);
}

void OrdersSetOpen(Hud* hud, bool open) {
    if (open && !hud->mCanOrder)
        hud->mCanOrder = true;
    else if (!open && hud->mCanOrder)
        hud->mCanOrder = false;
}

void OrdersShow(Hud* hud, s32 page) {
    if (page == kNoPage && hud->mMenuState != kHidden) {
        if (hud->mMenuState == kDisappears) return;
        hud->mPages[hud->mPage].mWanted = false;
        switch (hud->mPage) {
        case kPageShield: page = hud->mPages[kPageTroops].mWanted ? kPageTroops : hud->mPages[kPageLocked].mWanted ? kPageLocked : kNoPage; break;
        case kPageLocked: page = hud->mPages[kPageTroops].mWanted ? kPageTroops : kNoPage; break;
        default: page = kNoPage; break;
        }
        if (page == kNoPage) {
            hud->mMenuState = kDisappears;
            hud->mMenuTime = 1.0f;
            hud->mNextPage = kNoPage;
            if (hud->mCanOrder) hud->mCanOrder = false;
            return;
        }
    }

    // A page only replaces less important ones.
    switch (page) {
    case kPageWing:
        if (hud->mPages[kPageWing].mWanted || hud->mPages[kPageShield].mWanted || hud->mPages[kPageLocked].mWanted ||
            hud->mPages[kPageTroops].mWanted || hud->mPages[kPageRetreat].mWanted)
            return;
        break;
    case kPageLocked:
        if (hud->mPages[kPageShield].mWanted || hud->mPages[kPageLocked].mWanted || hud->mPages[kPageTroops].mWanted ||
            hud->mPages[kPageRetreat].mWanted)
            return;
        break;
    case kPageTroops:
        if (hud->mPages[kPageShield].mWanted || hud->mPages[kPageTroops].mWanted || hud->mPages[kPageRetreat].mWanted) return;
        break;
    case kPageShield:
        if (hud->mPages[kPageShield].mWanted || hud->mPages[kPageTroops].mWanted || hud->mPages[kPageRetreat].mWanted) return;
        break;
    case kPageRetreat: break;
    default: return;
    }

    hud->mPages[page].mWanted = true;
    if (hud->mMenuState == kHidden) {
        hud->mMenuState = kAppears;
        hud->mMenuTime = 0.0f;
        hud->x470_ = 5;
        hud->mPage = page;
        hud->mNextPage = kNoPage;
        hud->mMenuAlpha = 0;
        fn_7FD5123C(0x1BB, kPan);
    } else {
        hud->mMenuState = kChangesPage;
        hud->mMenuTime = 0.0f;
        hud->mMenuAlpha = 255;
        hud->mNextPage = page;
        if (page != kPageRetreat) hud->mAskedBy = kNoPage;
        fn_7FD5123C(0x1BB, kPan);
    }

    u16 line = 0xFFFF;
    if (page == kPageWing && hud->mLines[0][0] >= 0) {
        if ((!hud->mCalled && !hud->x45e_) || hud->x45b_) line = *reinterpret_cast<const u32*>(&hud->mLines[0][0]);
        if (!hud->mCalled && !hud->x45e_) {
            hud->x45e_ = hud->x45f_;
            hud->x45f_++;
        }
    } else if (page == kPageTroops && hud->mLines[1][0] >= 0) {
        line = hud->mLines[1][0];
    }
    if (line != 0xFFFF) {
        if (page == kPageTroops && VoicePlayingCategory(kLines)) {
            VoiceUnqueueCategory(kLines);
            VoiceStopCategory(kLines);
            VoiceEnqueue(line, kPan, kLines);
        } else if (!VoicePlayingCategory(0) && !VoicePlayingCategory(kLines)) {
            VoiceEnqueue(line, kPan, kLines);
        }
    }
    if (hud->mCanOrder) hud->mCanOrder = false;
}

void fn_7FCD10B0(Hud* hud) {
    hud->mTargets[0][0].mCount = 0;
    hud->mTargets[0][1].mCount = 0;
    hud->mTargets[1][0].mCount = 0;
    hud->mTargets[1][1].mCount = 0;
    hud->mTroops[0] = kNoRef;
    PageSet(&hud->mPages[kPageWing], 0, 13, 1, 13, false, kUp | kDown);
    PageSet(&hud->mPages[kPageTroops], 3, 13, 4, 13, false, kUp | kDown);
    PageSet(&hud->mPages[kPageShield], 5, 5, 5, 5, true, kAll);
    PageSet(&hud->mPages[kPageLocked], 0, 2, 1, 2, true, kAll);
    PageSet(&hud->mPages[kPageRetreat], 6, 13, 7, 13, true, kUp | kDown);
}

static u16 sLeftKinds[] = {0x23, 0x26, 0x25, 0x27, 0xFFFF};
static u16 sRightKinds[] = {0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x34, 0x38, 0x41, 0xFFFF};

void OrdersFindTargets(Hud* hud) {
    s32 i;
    for (i = 0; sLeftKinds[i] != 0xFFFF; i++) {
        const StateRef target = LevelNextOfKind(sLeftKinds[i], 0);
        if (RefClass(target) == 0) fn_7FCD12F8(hud, true, target, false, true);
    }
    for (i = 0; sRightKinds[i] != 0xFFFF; i++) {
        const StateRef target = LevelNextOfKind(sRightKinds[i], 0);
        if (RefClass(target) == 0) fn_7FCD12F8(hud, true, target, true, true);
    }
    hud->mPages[kPageWing].mHasTargets = true;
}

void fn_7FCD12F8(Hud* hud, bool wing, StateRef target, bool left, bool wholeKind) {
    const LevelObject* object = ObjectOfRef(target);
    if (!object) return;
    OrderTargets* targets;
    s32 page;
    if (wing) {
        targets = &hud->mTargets[0][left ? 0 : 1];
        page = kPageWing;
    } else {
        targets = &hud->mTargets[1][left ? 0 : 1];
        page = kPageTroops;
    }
    const s32 direction = left ? 3 : 1;
    const s32 button = left ? kLeft : kRight;
    hud->mPages[page].mButtons |= button;
    if (hud->mPages[page].mSymbols[direction] == kNoSymbol || hud->mPages[page].mSymbols[direction] == kSymbolAttack) {
        s32 now;
        switch (object->mKind) {
        case 0x9C: now = 10; break;
        case 0x9D: now = 11; break;
        case 0x23:
        case 0x25:
        case 0x26:
        case 0x27: now = 8; break;
        case 0x2C:
        case 0x2D:
        case 0x2E:
        case 0x2F:
        case 0x30:
        case 0x34:
        case 0x38:
        case 0x41:
        case 0x56:
        case 0x57: now = 9; break;
        default: now = kSymbolAttack; break;
        }
        hud->mPages[page].mSymbols[direction] = now;
    }
    if (targets->mCount < OrderTargets::kMax) {
        targets->mObjects[targets->mCount] = target;
        targets->mWholeKind[targets->mCount] = wholeKind;
        targets->mCount++;
    }
    hud->mPages[page].mHasTargets = true;
}

void fn_7FCD14F0(Hud* hud, StateRef troops) {
    if (RefClass(troops) != 0) return;
    for (s32 i = 0; i < Hud::kMaxTroops; i++) {
        if (hud->mTroops[i] == kNoRef) {
            hud->mTroops[i] = troops;
            hud->mTroops[i + 1] = kNoRef;
            return;
        }
    }
}

void OrdersForgetTroops(Hud* hud) { hud->mTroops[0] = kNoRef; }

void OrdersTellTroops(Hud* hud, s32 order) {
    if (order == 3)
        OrdersMarkTargets(hud, false, true);
    else if (order == 1)
        OrdersMarkTargets(hud, false, false);
    for (s32 k = 0; hud->mTroops[k] != kNoRef; k++) {
        ObjectId troops[20];
        for (s32 i = fn_7FC96CFC(troops, 20, hud->mTroops[k], 0) - 1; i >= 0; i--) {
            WObject* object = ObjectById(troops[i]);
            if (!object) continue;
            switch (order) {
            case 0: {
                ObjFlock* flock = reinterpret_cast<ObjFlock*>(fn_8004DDF8(object, kVTable, &lbl_80093E24, &lbl_80093E08, 0));
                if (flock) FlockDefend(flock);
                break;
            }
            case 2: {
                ObjFlock* flock = reinterpret_cast<ObjFlock*>(fn_8004DDF8(object, kVTable, &lbl_80093E24, &lbl_80093E08, 0));
                if (flock) FlockRetreat(flock);
                break;
            }
            case 1:
            case 3: {
                WObject* ai = static_cast<WObject*>(fn_8004DDF8(object, kVTable, &lbl_80093E14, &lbl_80093E08, 0));
                if (ai) ai->mTable->x58_(ai, 0, kKindTroopTarget);
                break;
            }
            }
        }
    }
    OrdersSpeak(hud, 1, order);
}

bool OrdersMarkTargets(Hud* hud, bool wing, bool left) {
    s32 kind;
    const OrderTargets* targets;
    if (wing) {
        kind = kKindWingTarget;
        targets = &hud->mTargets[0][left ? 0 : 1];
    } else {
        kind = kKindTroopTarget;
        targets = &hud->mTargets[1][left ? 0 : 1];
    }
    KindWalk walk;
    ObjectId id;
    for (id = ObjectsFirst(kind, &walk); id != kNoObject; id = ObjectsFirst(kind, &walk)) {
        WObject* object = ObjectById(id);
        if (object) WObjectRemoveKind(object, kind);
    }
    s32 i = 0;
    s32 found = 0;
    for (; i < targets->mCount; i++) {
        LevelInstance* next;
        const LevelObject* record = ObjectOfRef(targets->mObjects[i]);
        if (!record) continue;
        if (targets->mWholeKind[i]) {
            const u16 like = record->mKind;
            StateRef ref = LevelNextOfKind(like, 0);
            for (;;) {
                record = ObjectOfRef(ref);
                if (!record) break;
                for (id = LevelObjectFirst(record, &next); id != kNoObject; id = LevelObjectNext(&next)) {
                    WObject* object = ObjectById(id);
                    if (object && !WObjectIs(object, kind)) {
                        WObjectAddKind(object, kind);
                        found++;
                    }
                }
                ref = LevelNextOfKind(like, ref);
            }
        } else {
            for (id = LevelObjectFirst(record, &next); id != kNoObject; id = LevelObjectNext(&next)) {
                WObject* object = ObjectById(id);
                if (object) {
                    WObjectAddKind(object, kind);
                    found++;
                }
            }
        }
    }
    return found > 0;
}

bool OrdersMarkLocked(Hud*) {
    KindWalk walk;
    for (ObjectId id = ObjectsFirst(kKindWingTarget, &walk); id != kNoObject; id = ObjectsNext(&walk)) {
        WObject* object = ObjectById(id);
        if (object) WObjectRemoveKind(object, kKindWingTarget);
    }
    ObjectId locked[4];
    u32 count = 4;
    gCraftManager.GetCraft()->mHealth.GetLocked(locked, &count);
    if (!count) return false;
    WObject* object;
    for (u32 i = 0; i < count; i++) {
        object = ObjectById(locked[i]);
        if (object && !WObjectIs(object, kKindWingTarget)) WObjectAddKind(object, kKindWingTarget);
    }
    gCraftManager.GetCraft()->mHealth.DropLocked();
    return true;
}

void fn_7FCD1A94(Hud* hud, s32 troops, const s32* lines) {
    for (long i = 0; i < Hud::kNumLines; i++) hud->mLines[troops][i] = lines[i];
}

void OrdersSpeak(Hud* hud, s32 troops, s32 answer) {
    s32 first, second;
    switch (answer) {
    case 0:
        first = hud->mLines[troops][1];
        second = hud->mLines[troops][5];
        break;
    case 1:
        first = hud->mLines[troops][2];
        second = hud->mLines[troops][6];
        break;
    case 2:
        first = hud->mLines[troops][3];
        second = hud->mLines[troops][7];
        break;
    case 3:
        first = hud->mLines[troops][4];
        second = hud->mLines[troops][8];
        break;
    default: first = second = -1; break;
    }
    if (first >= 0) VoiceEnqueue(first, kPan, kLines);
    if (second >= 0) VoiceEnqueue(second, kPan, kLines);
}

static inline LevelStart* Start() { return gCraftManager.mStart; }

void OrdersRunScript(Hud*) {
    LevelStart* start;
    if ((start = Start()) != nullptr && start->mOrderScript)
        ScriptRun(reinterpret_cast<void*>(start->mOrderScript + reinterpret_cast<u32>(start)), true, start, start);
}

void fn_7FCD1C4C(Hud* hud, const void* action) {
    const u8* bytes = static_cast<const u8*>(action);
    if (bytes[0] == 10) {
        if (gCraftManager.GetCraft()->mClass == kCraftSkyhopper) {
            if (bytes[3] == 1 && !hud->mSecondary2) {
                hud->mSecondary2 = true;
                VideoWait(false);
                ModelDelete(hud->mSecondary);
                hud->mSecondary = ModelNew(lbl_7FDCC3AC, 0);
                ModelMakeWireFrame(hud->mSecondary);
                PlayerWeapons()->x64_(true);
            } else if (bytes[3] == 0 && hud->mSecondary2) {
                hud->mSecondary2 = false;
                VideoWait(false);
                ModelDelete(hud->mSecondary);
                hud->mSecondary = ModelNew(lbl_7FDCC32C, 0);
                ModelMakeWireFrame(hud->mSecondary);
                PlayerWeapons()->x64_(false);
            }
        }
    } else if (bytes[0] == 9) {
        lbl_800962EE++;
        hud->x674_ = lbl_80093DC0;
    } else if (hud->mTexts) {
        HudTextsAction(hud->mTexts, static_cast<const HudTextAction*>(action));
    }
}
