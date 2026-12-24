#pragma once

#include "Game/Craft.hpp"

// Places of a level that do something when an object enters or leaves them: a flag, a counter, a script.

// Names a flag or a counter: the number in the low half, the type above it.
typedef u32 StateRef;

struct TriggerAction {
    StateRef mFlag;
    s32 mFlagOp;            // +0x04: 0 clears, 1 sets, 2 toggles
    StateRef mCounter;      // +0x08
    s32 mAmount;            // +0x0C: added to the counter
    u32 mScript;            // +0x10: distance from the level object to the script, 0 for none
};
CHECK_SIZEOF(TriggerAction, 0x14);

struct AreaTrigger {
    StateRef mSwitch;       // the flag that has to be set
    StateRef mCounter;      // +0x04: and the counter
    s32 mLeast;             // +0x08: with its least value
    s32 mAnyHeight;         // +0x0C: only x and z count
    TriggerAction mEnter;   // +0x10
    TriggerAction mLeave;   // +0x24
};
CHECK_SIZEOF(AreaTrigger, 0x38);

struct LevelTrigger {
    enum { kSphere = 0x1E, kBox = 0x1F, kTurnedBox = 0x98 };        // kinds
    enum { kClassBox = 6, kClassSphere = 7 };

    u16 mKind;
    u8 mClass;
    u8 x03_[0xD];
    Vec3 mPos;              // +0x10
    union {
        struct {
            f32 mRadius;    // +0x1C
            u8 x20_[8];
            AreaTrigger mTrigger;   // +0x28
        } mSphere;
        struct {
            Vec3 mAngles;   // +0x1C
            Vec3 mSize;     // +0x28: the box starts at mPos; that corner is the turned one's too
            u8 x34_[8];
            AreaTrigger mTrigger;   // +0x3C
        } mBox;
    };
};
CHECK_OFFSETOF(LevelTrigger, mSphere.mTrigger, 0x28);
CHECK_OFFSETOF(LevelTrigger, mBox.mTrigger, 0x3C);

// The object's list: level object numbers in the low half, ending with 0xFFFFFFFF.
enum { kTriggerInside = 0x80000000 };

// The part of an object that AreaTriggerUpdate needs.
struct TriggerUser {
    u8 x00_[0x34];
    u32* mTriggers;         // +0x34
};
CHECK_OFFSETOF(TriggerUser, mTriggers, 0x34);

struct Sphere {
    Vec3 mCenter;
    f32 mRadius;
};
struct Box {
    Vec3 mMin;
    Vec3 mMax;
};
struct TurnedBox {
    Vec3 mAxes[3];
    Vec3 mCenter;           // +0x24
    Vec3 mHalf;             // +0x30
};
CHECK_SIZEOF(TurnedBox, 0x3C);

void AreaTriggerUpdate(TriggerUser* object, const Vec3* pos);

// What shapes an object's triggers have, for something that shows them
s32 AreaTriggerKind(const TriggerUser* object, s32 index);          // 0 sphere, 1 box, 2 turned box, or -1
s32 AreaTriggerCount(const TriggerUser* object);
void AreaTriggerSphere(const TriggerUser* object, s32 index, Sphere* out);
void AreaTriggerBox(const TriggerUser* object, s32 index, Box* out);
void AreaTriggerTurnedBox(const TriggerUser* object, s32 index, TurnedBox* out);
