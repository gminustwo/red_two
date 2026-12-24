#pragma once

#include "Game/WObject.hpp"
#include "types.h"

// What the mission scripts can do to objects. ScriptRun and fn_7FC95144 call these with the action's record from the
// script. "target" is always the number of a level object, or 0 for the script's own object.

// Whose script runs.
struct ScriptContext {
    u8 x00_[4];
    u16 mObject;            // +0x04: number of the level object
};

struct ScriptAction {
    u8 mOp;
    u8 mSize;               // words
    u16 mTarget;
};

struct ScriptAttack : ScriptAction {
    u16 mVictim;            // +0x04
};

struct ScriptFollowPath : ScriptAction {
    u16 mPath;              // +0x04
};

// A condition: whether the target sees another object.
struct ScriptSees : ScriptAction {
    u16 mOther;             // +0x04
    u8 mWanted;             // +0x06: the answer asked for
};

struct ScriptDestroy : ScriptAction {
    u8 mHow;                // +0x04
};

struct ScriptSetSide : ScriptAction {
    enum { kSide2, kSide1, kSide3 };

    u8 mSide;               // +0x04: one of these
};

struct ScriptHealth : ScriptAction {
    u16 mPercent;           // +0x04
    u8 mHeal;               // +0x06
    u8 mUpTo;               // +0x07: mPercent is where the health is to end, not what is added or taken
    u8 mCompute;            // +0x08: without it the amount is never set, which looks like a bug of the game
};
CHECK_OFFSETOF(ScriptHealth, mCompute, 0x8);

struct ScriptBlast : ScriptAction {
    f32 mRadius;            // +0x04
    f32 mHeight;            // +0x08: how far above or below it still reaches
    u32 mAmount;            // +0x0C
    u8 mConstant;           // +0x10: 1 for the same amount everywhere
    u8 mAll;                // +0x11: objects in lists 1 and 32 too
};
CHECK_OFFSETOF(ScriptBlast, mAll, 0x11);

struct ScriptValue : ScriptAction {
    u8 mValue;              // +0x04
};

struct ScriptAward : ScriptAction {
    u16 mVoice;             // +0x04: one more than the line's number, 0 for none
    u8 mUpgrade;            // +0x06
};

bool ScriptAttackTarget(const ScriptAttack* action, u32 unused, const ScriptContext* context);
bool ScriptSetPath(const ScriptFollowPath* action, u32 unused, const ScriptContext* context);
bool ScriptCanSee(const ScriptSees* condition, u32 unused, const ScriptContext* context);
bool ScriptDestroyObject(const ScriptDestroy* action, u32 unused, const ScriptContext* context);
bool ScriptChangeSide(const ScriptSetSide* action, u32 unused, const ScriptContext* context);
bool ScriptChangeHealth(const ScriptHealth* action, u32 unused, const ScriptContext* context);
bool ScriptMakeBlast(const ScriptBlast* action, u32 unused, const ScriptContext* context);
bool fn_7FC93640(const ScriptValue* action, u32 unused, const ScriptContext* context);
bool ScriptAllAttack(const ScriptAttack* action, u32 unused, const ScriptContext* context);
bool ScriptWalkPath(const ScriptFollowPath* action, u32 unused, const ScriptContext* context);
bool ScriptPathFlag(const ScriptValue* action, u32 unused, const ScriptContext* context);
bool fn_7FC93B1C(const ScriptValue* action, u32 unused, const ScriptContext* context);
bool fn_7FC93C84(const ScriptAction* action);
bool ScriptAwardUpgrade(const ScriptAward* action);
bool ScriptCraftSelect(const ScriptValue* action);
