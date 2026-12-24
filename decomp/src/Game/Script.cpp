#include "Game/Script.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/Ai.hpp"
#include "Game/Atmosphere.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Effects.hpp"
#include "Game/Flock.hpp"
#include "Game/Game.hpp"
#include "Game/GameModes.hpp"
#include "Game/GameSetup.hpp"
#include "Game/Hud.hpp"
#include "Game/Level.hpp"
#include "Game/Music.hpp"
#include "Game/ObjStarDestroyer.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/PauseMenu.hpp"
#include "Game/Radar.hpp"
#include "Game/Scene.hpp"
#include "Game/ScriptActions.hpp"
#include "Game/SpeedLines.hpp"
#include "Game/Stats.hpp"
#include "Game/TargetingScreen.hpp"
#include "Game/Voice.hpp"
#include "Game/Weather.hpp"
#include "Game/WingOrders.hpp"
#include "Game/Wingmen.hpp"
#include "System/Log.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

enum {
    kLevelTitle = 22,
    kMaxTargets = 20,
    kMaxPerFrame = 32,
    kVTable = 0x80          // where a WObject has its table, for the casts
};

// The records of the smaller conditions and actions. The first two bytes are always the number and the size in words.
struct ScriptBytes {
    u8 mOp;
    u8 mSize;               // words
    u8 mFirst;              // +0x02
    u8 mSecond;             // +0x03
    union {
        s32 mInt;           // +0x04
        f32 mFloat;
    };
    f32 mFloat2;            // +0x08
};

struct ScriptWord : ScriptAction {
    union {
        f32 mFloat;         // +0x04
        u16 mShort;
        u8 mBytes[4];
    };
    f32 mFloat2;            // +0x08
};

// A condition that compares two counters
struct ScriptTwoCounters {
    u8 mOp;
    u8 mSize;
    u8 mCounter;            // +0x02
    u8 mHow;                // +0x03
    u8 mOther;              // +0x04
};

// A condition: whether two objects are close to each other.
struct ScriptNear : ScriptAction {
    f32 mDistance;          // +0x04
    u16 mOther;             // +0x08
    u8 mWanted;             // +0x0A: the answer asked for
};

struct ScriptLines : ScriptAction {
    u16 mMore[8];           // +0x04
    u8 x14_;
};

// An object of kind 3, as far as it is known here
struct ObjectOfKind3 : WObject {
    u8 xe0_[0x13C];
    bool x21c_;
};
CHECK_OFFSETOF(ObjectOfKind3, x21c_, 0x21C);

struct PerFrameScript {
    void* mScript;
    void* mObject;
    bool mAgain;
};

extern const TypeInfo lbl_80093C1C;     // WObject
extern const TypeInfo lbl_80093C24;     // AI
extern const TypeInfo lbl_80093C34;     // AIMOVE
extern const TypeInfo lbl_80093C44;     // OBJflock
extern const TypeInfo lbl_80093C9C;     // OBJstarDestroyer

extern u8 lbl_800962EF;                 // the front end's screen; 5 is the demo
extern u8 lbl_800962F3;

f32 lbl_80095F00;
u8 gNumPerFrame;
PerFrameScript gPerFrame[kMaxPerFrame];


LevelObject* fn_7FC96918(u32 number);
void fn_7FC96968(CraftManager* manager, LevelObject* home, f32 range);
s32 fn_7FC969D4(StateRef ref);
s32 fn_7FC96C94(LevelObject** out, s32 max, u32 number, s32 count);

// Stands for dynamic_cast.
#define CAST(T, object, to, from) reinterpret_cast<T*>(fn_8004DDF8(object, kVTable, &to, &from, 0))

static inline LevelObject* FindLevelObject(u32 number) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number & 0xFF0000) >> 16) return nullptr;
    return gLevel.mData->mObjects[(number & 0xFFFF) - 1];
}

// This one expects that a number has an object.
static inline LevelObject* FindLevelObject(u32 number, u8 type) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number & 0xFF0000) >> 16) return nullptr;
    LevelObject* const object = gLevel.mData->mObjects[(number & 0xFFFF) - 1];
    return object->mClass == type ? object : nullptr;
}

// Sets something of the targets and tells the ones that exist.
bool fn_7FC94224(const ScriptValue* action, u32, const ScriptContext* context) {
    LevelObject* targets[kMaxTargets];
    const s32 count = fn_7FC96C0C(targets, kMaxTargets, action->mTarget, context);
    for (s32 i = 0; i < count; i++) {
        LevelBehavior* const behavior = static_cast<LevelBehavior*>(fn_7FC21C18(targets[i]));
        if (behavior) {
            switch (action->mValue) {
            case 0: behavior->mBehavior = 0; break;
            case 1: behavior->mBehavior = 1; break;
            case 2: behavior->mBehavior = 2; break;
            case 3: behavior->mBehavior = 3; break;
            case 4:
            default: behavior->mBehavior = 4; break;
            }
        }
        LevelInstance* cursor;
        for (ObjectId id = LevelObjectFirst(targets[i], &cursor); id != kNoObject; id = LevelObjectNext(&cursor)) {
            WObject* const object = ObjectById(id);
            if (!object) continue;
            AiObject* const ai = CAST(AiObject, object, lbl_80093C24, lbl_80093C1C);
            if (!ai) continue;
            s32 value;
            switch (action->mValue) {
            case 0: value = 0; break;
            case 1: value = 1; break;
            case 2: value = 2; break;
            case 3: value = 3; break;
            case 4:
            default: value = 4; break;
            }
            AiObjectSetBehavior(ai, value);
        }
    }
    return false;
}

static inline bool IsPaused(const WObject* object) { return object->mPaused != 0; }

// Takes the targets out of the mission (0), or puts them back.
bool fn_7FC943C0(const ScriptValue* action, u32, const ScriptContext* context) {
    LevelObject* targets[kMaxTargets];
    const s32 count = fn_7FC96C0C(targets, kMaxTargets, action->mTarget, context);
    for (s32 i = 0; i < count; i++) {
        LevelObjectDisable(targets[i], action->mValue == 0);
        LevelInstance* cursor;
        for (ObjectId id = LevelObjectFirst(targets[i], &cursor); id != kNoObject; id = LevelObjectNext(&cursor)) {
            WObject* const object = ObjectById(id);
            if (!object) continue;
            if (action->mValue == 0) {
                if (!IsPaused(object)) object->mPaused++;
            } else {
                if (IsPaused(object)) object->mPaused--;
            }
            ObjStarDestroyer* const ship = CAST(ObjStarDestroyer, object, lbl_80093C9C, lbl_80093C1C);
            if (ship) ObjStarDestroyerPauseParts(ship);
        }
    }
    return false;
}

// Conditions

// What the player did, as far as gStats knows.
static inline bool CheckStats(const ScriptBytes* condition) {
    switch (condition->mSecond) {
    case 0: return fn_7FC469DC(&gStats);
    case 1: return fn_7FC469A4(&gStats);
    case 2: return fn_7FC4696C(&gStats);
    case 3: return fn_7FC46940(&gStats);
    case 11: return gStats.x35_;
    case 4: return fn_7FC46A24(&gStats);
    case 5:
        return InCockpit();
    case 6: {
        const f32 value = gStats.x3c_;
        return value >= 0.4f && value <= 0.8f;
    }
    case 7: {
        const f32 value = gStats.x3c_;
        return value >= -0.8f && value <= -0.4f;
    }
    case 8: return gStats.x3c_ > 0.9f;
    case 9: return gStats.x3c_ < -0.9f;
    case 10: return fn_7FC46A08(&gStats);
    }
    return false;
}

bool fn_7FC944E8(const ScriptBytes* condition) { return CheckStats(condition); }

static inline bool CheckFlag(const ScriptBytes* condition) {
    bool set;
    const u8 flag = condition->mFirst;
    if (flag & 0x80)
        set = (lbl_7FDE8294[flag >> 5 & 3] & 1 << (flag & 31)) != 0;
    else
        set = false;
    if (condition->mSecond) return set;
    return !set;
}

static inline bool CheckCounter(const ScriptBytes* condition) {
    const s32 to = condition->mInt;
    const s32* const counter = &lbl_7FDE82A4[condition->mFirst & 0x7F];
    switch (condition->mSecond) {
    case 0: return *counter == to;
    case 1: return *counter != to;
    case 2: return *counter < to;
    case 3: return *counter <= to;
    case 4: return *counter > to;
    case 5: return *counter >= to;
    }
    return false;
}

static inline bool CheckCounters(const ScriptTwoCounters* condition) {
    s32 other;
    const s32 one = condition->mCounter & 0x7F;
    if (one == 0 || (other = condition->mOther & 0x7F) == 0) return false;
    const s32 a = lbl_7FDE82A4[one];
    const s32 b = lbl_7FDE82A4[other];
    switch (condition->mHow) {
    case 0: return a == b;
    case 1: return a != b;
    case 2: return a < b;
    case 3: return a <= b;
    case 4: return a > b;
    case 5: return a >= b;
    }
    return false;
}

static inline bool CheckTimer(const ScriptBytes* condition) {
    if (condition->mFirst < kNumTimers) {
        if (condition->mSecond) return (gTimersDone & u64(1) << condition->mFirst) != 0;
        return (gTimersDone & u64(1) << condition->mFirst) == 0;
    }
    return false;
}

static inline bool CheckNear(const ScriptNear* condition, const ScriptContext* context) {
    ObjectId id;
    const WObject* object;
    const WObject* other;
    if (fn_7FC96B84(&id, 1, condition->mTarget, context) != 1 || !(object = ObjectById(id))) return condition->mWanted == 0;
    if (fn_7FC96B84(&id, 1, condition->mOther, context) != 1 || !(other = ObjectById(id))) return condition->mWanted == 0;
    Vec3 between;
    VecSub(&between, &other->mPlace.mPos, &object->mPlace.mPos);
    if (fn_7FC90A9C(&between) > condition->mDistance) return condition->mWanted == 0;
    return condition->mWanted != 0;
}

// Whether the target's health, in percent, is below a number or not.
static inline bool CheckHealth(const ScriptWord* condition, const ScriptContext* context) {
    LevelObject* target;
    s32 percent;            // left unset for what isn't an AI
    if (fn_7FC96C0C(&target, 1, condition->mTarget, context) == 0) return false;
    if (target->mKind == 7) {
        percent = s32(100.0f * gCraftManager.mCraft->ShieldPart());
    } else {
        const ObjectId id = LevelObjectFirst(target, nullptr);
        WObject* object;
        if (id != kNoObject && (object = ObjectById(id)) != nullptr) {
            const LevelHealth* const health = LevelObjectHealthPart(target);
            if (!health) {
                if (condition->mBytes[0]) return false;
                return true;
            }
            const AiObject* const ai = CAST(AiObject, object, lbl_80093C24, lbl_80093C1C);
            if (ai) percent = ai->mHealth * 100 / health->mFull;
        } else {
            if (target->mFlags & 0x80000)
                percent = 0;
            else
                percent = 1;
            if (condition->mBytes[0]) return percent <= 0;
            return percent > 0;
        }
    }
    if (condition->mBytes[0]) return percent < condition->mBytes[1];
    return percent >= condition->mBytes[1];
}

static inline bool CheckIsTarget(const ScriptAction* condition, const ScriptContext* context) {
    LevelObject* targets[kMaxTargets];
    s32 i = fn_7FC96C0C(targets, kMaxTargets, condition->mTarget, context);
    if (i <= 0) return false;
    for (i--; i >= 0; i--) {
        if (targets[i] == reinterpret_cast<const LevelObject*>(context)) return true;
    }
    return false;
}

static inline bool CheckChance(const ScriptBytes* condition) { return RandomUpTo(100) < condition->mSecond; }

static inline bool CheckCommand(const ScriptBytes* condition) {
    if (condition->mFirst == 0 && lbl_7FDF6310.x474_ != 0) return false;
    if (condition->mFirst == 1 && lbl_7FDF6310.x474_ != 1) return false;
    switch (lbl_7FDF6310.x470_) {
    case 1: return condition->mSecond == 0;
    case 2: return condition->mSecond == 1;
    case 3: return condition->mSecond == 2;
    case 4: return condition->mSecond == 3;
    case 0: return condition->mSecond == 4;
    }
    return false;
}

static inline bool CheckTargetingComputer(const ScriptBytes* condition) {
    if (fn_7FCD84A4(true) || fn_7FCD84E0()) return condition->mSecond == 1;
    return condition->mSecond == 0;
}

static inline bool Check4(const ScriptBytes* condition) {
    const bool now = fn_7FD553A4();
    return now == (condition->mSecond == 1);
}

static inline bool CheckCraft(const ScriptBytes* condition) {
    if (!gCraftManager.mCraft) return false;
    const CraftClass type = gCraftManager.mCraft->mClass;
    if (condition->mSecond == type) return true;
    return false;
}

static inline bool CheckCraftIs(const ScriptBytes* condition) {
    if (!gCraftManager.mCraft) return false;
    if (condition->mFirst == 0) {
        const CraftClass type = gCraftManager.mCraft->mClass;
        return condition->mSecond == type;
    }
    const CraftClass type = gCraftManager.mCraft->mClass;
    return condition->mSecond != type;
}

static inline bool CheckShots(const ScriptBytes* condition) {
    s32 value;              // left unset with 1
    switch (condition->mFirst) {
    case 0: {
        const s32 before = gStats.x08_;
        const s32 now = gCraftManager.mCraft->mHealth.x18_();
        value = now + before;
        break;
    }
    case 1: value = value; break;      // the game has an empty branch of its own here
    default: return false;
    }
    const s32 to = condition->mInt;
    switch (condition->mSecond) {
    case 0: return value == to;
    case 1: return value != to;
    case 2: return value < to;
    case 3: return value <= to;
    case 4: return value > to;
    case 5: return value >= to;
    }
    return false;
}

// A flock that the target number stands for
static inline ObjFlock* FindFlock(ObjectId* id, u16 target, const ScriptContext* context) {
    if (fn_7FC96B84(id, 1, target, context) != 1) return nullptr;
    return CAST(ObjFlock, ObjectById(*id), lbl_80093C44, lbl_80093C1C);
}

#define FLOCK(flock, target)                                                                        \
    ObjectId id;                                                                                    \
    if (fn_7FC96B84(&id, 1, target, context) != 1) return false;                                    \
    ObjFlock* const flock = CAST(ObjFlock, ObjectById(id), lbl_80093C44, lbl_80093C1C);             \
    if (!flock) return false

static inline bool CheckFlock(const ScriptWord* condition, const ScriptContext* context) {
    FLOCK(flock, condition->mTarget);
    const bool done = FlockIsStopped(flock);
    if (condition->mBytes[0]) return !done;
    return done;
}

// Actions

static inline void SetFlag(s32 flag, bool on) {
    if (on)
        lbl_7FDE8294[flag >> 5 & 3] |= 1 << (flag & 31);
    else
        lbl_7FDE8294[flag >> 5 & 3] &= ~(1 << (flag & 31));
}

static inline bool ActFlag(const ScriptBytes* action) {
    const s32 flag = action->mSecond & 0x7F;
    if (action->mFirst)
        lbl_7FDE8294[flag >> 5 & 3] |= 1 << (flag & 31);
    else
        lbl_7FDE8294[flag >> 5 & 3] &= ~(1 << (flag & 31));
    return false;
}

static inline bool ActKeepFlag(const ScriptBytes* action) {
    const s32 flag = action->mSecond & 0x7F;
    if (flag > 0) LevelSetFlag(flag, TestFlag(flag));
    return false;
}

static inline bool ActFetchFlag(const ScriptBytes* action) {
    const s32 flag = action->mFirst & 0x7F;
    if (flag > 0) {
        bool on;
        if (!LevelGetFlag(flag, &on)) on = action->mSecond != 0;
        SetFlag(flag, on);
    }
    return false;
}

static inline bool ActCounter(const ScriptBytes* action) {
    lbl_7FDE82A4[action->mSecond & 0x7F] = action->mInt;
    return false;
}

static inline bool ActCount(const ScriptWord* action) {
    if (action->mBytes[0] == 0)
        lbl_7FDE82A4[action->mBytes[1] & 0x7F] += action->mTarget;
    else
        lbl_7FDE82A4[action->mBytes[1] & 0x7F] -= action->mTarget;
    return false;
}

static inline bool ActKeepCounter(const ScriptBytes* action) {
    const s32 counter = action->mSecond & 0x7F;
    if (counter > 0) LevelSetCounter(counter, lbl_7FDE82A4[counter]);
    return false;
}

static inline bool ActFetchCounter(const ScriptBytes* action) {
    const s32 counter = action->mSecond & 0x7F;
    if (counter > 0) {
        s32 value;
        if (!LevelGetCounter(counter, &value)) value = action->mInt;
        lbl_7FDE82A4[action->mSecond & 0x7F] = value;
    }
    return false;
}

static inline bool ActTimer(const ScriptBytes* action) {
    if (action->mSecond < kNumTimers) {
        gTimers[action->mSecond] = action->mFloat;
        gTimersRunning |= u64(1) << action->mSecond;
        gTimersDone &= ~(u64(1) << action->mSecond);
    }
    return false;
}

static inline bool ActTimerStop(const ScriptBytes* action) {
    if (action->mSecond < kNumTimers) {
        gTimersRunning &= ~(u64(1) << action->mSecond);
        gTimersDone &= ~(u64(1) << action->mSecond);
    }
    return false;
}

static inline bool ActGroup(const ScriptValue* action) {
    LevelObject* const group = FindLevelObject(action->mTarget);
    if (!group) return false;
    LevelGroupSpawn(reinterpret_cast<LevelGroup*>(group), action->mValue - 1);
    return false;
}

static inline bool ActFlockFormation(const ScriptWord* action, const ScriptContext* context) {
    FLOCK(flock, action->mTarget);
    FlockSetFormation(flock, action->mBytes[0]);
    return false;
}

static inline bool ActFlockWings(const ScriptWord* action, const ScriptContext* context) {
    FLOCK(flock, action->mTarget);
    FlockSetWings(flock, action->mBytes[0]);
    return false;
}

static inline bool ActFlockVolume(const ScriptWord* action, const ScriptContext* context) {
    FLOCK(flock, action->mTarget);
    FlockSetVolume(flock, FindLevelObject(action->mShort));
    return false;
}

static inline bool ActFlockPathSpeed(const ScriptWord* action, const ScriptContext* context) {
    FLOCK(flock, action->mTarget);
    FlockSetPathSpeed(flock, action->mFloat, action->mFloat2);
    return false;
}

static inline bool ActFlockTurnSpeed(const ScriptWord* action, const ScriptContext* context) {
    FLOCK(flock, action->mTarget);
    FlockSetTurnSpeed(flock, action->mFloat);
    FlockSetPathSpeed(flock, action->mFloat, 2.0f);
    return false;
}

static inline bool ActFlockLowSpeed(const ScriptWord* action, const ScriptContext* context) {
    FLOCK(flock, action->mTarget);
    FlockSetLowSpeed(flock, action->mFloat);
    return false;
}

static inline bool ActFlockHighSpeed(const ScriptWord* action, const ScriptContext* context) {
    FLOCK(flock, action->mTarget);
    FlockSetHighSpeed(flock, action->mFloat);
    return false;
}

static inline bool ActFlockTakeOff(const ScriptWord* action, const ScriptContext* context) {
    FLOCK(flock, action->mTarget);
    FlockTakeOff(flock, 0.0f);
    return false;
}

static inline bool ActFlockTakeOffLater(const ScriptWord* action, const ScriptContext* context) {
    FLOCK(flock, action->mTarget);
    FlockTakeOff(flock, action->mFloat);
    return false;
}

static inline bool ActFlocks(const ScriptWord* action, const ScriptContext* context) {
    FLOCK(flock, action->mTarget);
    if (fn_7FC96B84(&id, 1, action->mShort, context) != 1) return false;
    ObjFlock* const other = CAST(ObjFlock, ObjectById(id), lbl_80093C44, lbl_80093C1C);
    if (!other) return false;
    FlockJoin(flock, other);
    return false;
}

static inline bool ActMove(const ScriptWord* action, const ScriptContext* context) {
    ObjectId id;
    if (fn_7FC96B84(&id, 1, action->mTarget, context) != 1) return false;
    AiMove* const move = CAST(AiMove, ObjectById(id), lbl_80093C34, lbl_80093C1C);
    if (!move) return false;
    AiMover* const mover = move->mState->mMover;
    if (mover) AiMoverSetSpeed(mover, 0, action->mFloat, action->mFloat2);
    return false;
}

static inline bool ActE913C(const ScriptValue* action) {
    WingmenReplaceOne(&gWingmen, action->mTarget, action->mValue);
    return false;
}

static inline bool ActFlockWaitFor(const ScriptWord* action, const ScriptContext* context) {
    FLOCK(flock, action->mTarget);
    FlockWaitFor(flock, action->mBytes[0]);
    return false;
}

static inline bool ActNoAttack(const ScriptAction* action, const ScriptContext* context) {
    LevelObject* targets[kMaxTargets];
    const s32 count = fn_7FC96C0C(targets, kMaxTargets, action->mTarget, context);
    for (s32 i = 0; i < count; i++) {
        LevelInstance* cursor;
        for (ObjectId id = LevelObjectFirst(targets[i], &cursor); id != kNoObject; id = LevelObjectNext(&cursor)) {
            WObject* const object = ObjectById(id);
            if (!object) continue;
            AiObject* const ai = CAST(AiObject, object, lbl_80093C24, lbl_80093C1C);
            if (ai) ai->mTable->x54_(ai, 0, kNoObject);
        }
    }
    return false;
}

static inline bool ActVoice(const ScriptAction* action) {
    if (action->mTarget == 0) return false;
    VoiceEnqueue(action->mTarget - 1, 0x40, 0);
    return false;
}

static inline bool ActMusic(const ScriptBytes* action) {
    if (action->mFirst == 0) return false;
    MusicScriptMission(action->mFirst - 1, action->mSecond, action->mFloat);
    return false;
}

static inline bool ActMusicFade(const ScriptBytes* action) {
    if (action->mFirst == 0) return false;
    MusicScriptPlay(action->mFirst - 1, action->mSecond, action->mFloat2, action->mFloat);
    return false;
}

static inline bool ActMusicStop(const ScriptBytes* action) {
    MusicScriptStop(action->mFloat);
    return false;
}

static inline bool ActMusicNext(const ScriptBytes* action) {
    if (action->mFirst == 0) return false;
    MusicScriptEvent(action->mFirst - 1, action->mSecond);
    return false;
}

static inline bool ActGameComm() {
    LogPrintf("\x1b[1mcPunch ERROR:\x1b[0m gameCommShow action is not supported any more!\n");
    return false;
}

static inline bool ActHudTarget(const ScriptWord* action) {
    const u32 target = action->mTarget;
    if (fn_7FC969D4(target)) return false;
    u8 last, other;
    if (action->mBytes[1] == 0) {
        last = action->mBytes[0];
        other = action->mBytes[2];
        const bool noLast = last == 0;
        const bool noOther = other == 0;
        fn_7FCD12F8(&lbl_7FDF6310, true, target, noOther, noLast);
    } else {
        last = action->mBytes[0];
        other = action->mBytes[2];
        const bool noLast = last == 0;
        const bool noOther = other == 0;
        fn_7FCD12F8(&lbl_7FDF6310, false, target, noOther, noLast);
    }
    return false;
}

static inline bool ActHudTargetOff(const ScriptAction* action) {
    const u16 target = action->mTarget;
    fn_7FCD14F0(&lbl_7FDF6310, target);
    return false;
}

static inline bool ActHudTargetsOff() {
    fn_7FCD10B0(&lbl_7FDF6310);
    return false;
}

static inline bool ActHudCommand(const ScriptBytes* action) {
    fn_7FCD0BE8(&lbl_7FDF6310, action->mSecond, action->mFirst != 0);
    return false;
}

static inline s32 LineNumber(u16 line) {
    if (line == 0) return -1;
    return line - 1;
}

static inline bool ActHudLines(const ScriptLines* action) {
    s32 lines[9];
    lines[0] = LineNumber(action->mTarget);
    lines[1] = LineNumber(action->mMore[0]);
    lines[2] = LineNumber(action->mMore[1]);
    lines[3] = LineNumber(action->mMore[2]);
    lines[4] = LineNumber(action->mMore[3]);
    lines[5] = LineNumber(action->mMore[4]);
    lines[6] = LineNumber(action->mMore[5]);
    lines[7] = LineNumber(action->mMore[6]);
    lines[8] = LineNumber(action->mMore[7]);
    if (action->x14_ == 0)
        fn_7FCD1A94(&lbl_7FDF6310, 0, lines);
    else
        fn_7FCD1A94(&lbl_7FDF6310, 1, lines);
    return false;
}

static inline bool ActHud0BB4(const ScriptBytes* action) {
    s32 troops;
    if (action->mSecond == 0)
        troops = 0;
    else
        troops = 1;
    fn_7FCD0BB4(&lbl_7FDF6310, troops);
    return false;
}

static inline bool ActHud459(const ScriptBytes* action) {
    lbl_7FDF6310.x459_ = action->mFirst == 1;
    return false;
}

static inline bool ActGoal(const ScriptBytes* action) {
    RadarJam(&lbl_7FDF6F20, action->mSecond == 1);
    return false;
}

static inline bool ActMissionOver(const ScriptBytes* action) {
    if (!gGame.x21a_) {
        gGame.mWon = action->mFirst == 0 ? true : false;
        gGame.mLostReason = action->mSecond + 1;
        gGame.x21a_ = true;
    }
    return false;
}

static inline bool ActMark(const ScriptAction* action, const ScriptContext* context) {
    LevelObject* targets[kMaxTargets];
    s32 i = fn_7FC96C0C(targets, kMaxTargets, action->mTarget, context);
    if (i <= 0) return false;
    for (i--; i >= 0; i--) targets[i]->mFlags |= 0x40000;
    return false;
}

static inline bool ActDA51C(const ScriptBytes* action) {
    s32 how;
    switch (action->mSecond) {
    case 0: how = 0; break;
    case 1: how = 1; break;
    case 2: how = 2; break;
    default: how = 0; break;
    }
    fn_7FCDA51C(action->mFirst, how);
    return false;
}

static inline bool ActStart(const ScriptAction* action) {
    CraftSetStart(&gCraftManager, FindLevelObject(action->mTarget));
    return false;
}

// Puts the craft at its start, with what it had if it is still the same one.
static inline bool ActRespawn(const ScriptBytes* action) {
    if (!gCraftManager.mCraft) return false;
    CraftSave save;
    CraftStore(&gCraftManager, &save);
    const CraftClass type = gCraftManager.mCraft->mClass;
    CraftRespawn(&gCraftManager, action->mSecond == 1);
    if (!gCraftManager.mPaused && gCraftManager.mCraft && type == gCraftManager.mCraft->mClass)
        CraftRestore(&gCraftManager, &save, 8);
    return false;
}

static inline bool ActHome(const ScriptAction* action) {
    fn_7FC96968(&gCraftManager, FindLevelObject(action->mTarget), 0.0f);
    return false;
}

static inline bool ActHomeRange(const ScriptWord* action) {
    fn_7FC96968(&gCraftManager, FindLevelObject(action->mTarget), action->mFloat);
    return false;
}

static inline bool ActCraftObject(const ScriptAction* action) {
    fn_7FC45D8C(&gCraftManager, fn_7FC96918(action->mTarget));
    return false;
}

static inline bool ActCraft6d6(const ScriptBytes* action) {
    gCraftManager.x6d6_ = action->mSecond == 1;
    return false;
}

static inline bool ActCraft6d7(const ScriptBytes* action) {
    gCraftManager.x6d7_ = action->mSecond == 1;
    return false;
}

static inline bool ActCraftSet(const ScriptBytes* action) {
    fn_7FC44144(&gCraftManager, action->mSecond, true);
    return false;
}

static inline bool ActHud1C4C(const ScriptAction* action) {
    fn_7FCD1C4C(&lbl_7FDF6310, action);
    return false;
}

static inline bool ActCamera(const ScriptAction* action) {
    CameraScript(lbl_80095DC8, fn_7FC96918(action->mTarget));
    return false;
}

static inline bool ActSpeedLines(const ScriptBytes* action) {
    if (action->mSecond)
        SpeedLinesSetStrength(1.0f);
    else
        SpeedLinesSetStrength(0.0f);
    return false;
}

static inline bool Act2CF2C(const ScriptWord* action) {
    fn_7FD2CF2C(action->mFloat, action->mFloat2);
    return false;
}

static inline bool ActEffect(const ScriptAction* action, const ScriptContext* context) {
    LevelObject* target;
    if (fn_7FC96C0C(&target, 1, action->mTarget, context)) EffectObjectStart(reinterpret_cast<const EffectObject*>(target));
    return false;
}

static inline bool ActScene(const ScriptBytes* action) {
    if (gGame.mMission != kLevelTitle && lbl_800962EF == 5 && lbl_800962F3 != 1) return false;
    if (gGame.mInScene) return false;
    fn_7FD56AD8();
    SceneBegin(action->mSecond, nullptr);
    return false;
}

static inline bool ActNextScene(const ScriptBytes* action) {
    if (gGame.mMission != kLevelTitle && lbl_800962EF == 5 && lbl_800962F3 != 1) return false;
    if (!gGame.x21a_) SceneSetNext(action->mSecond);
    return false;
}

static inline bool ActKind3(const ScriptBytes* action) {
    KindWalk walk;
    for (ObjectId id = ObjectsFirst(3, &walk); id != kNoObject; id = ObjectsNext(&walk)) {
        ObjectOfKind3* const object = static_cast<ObjectOfKind3*>(ObjectById(id));
        if (object) object->x21c_ = action->mSecond == 0;
    }
    return false;
}

static inline bool ActMark22(const ScriptAction* action, const ScriptContext* context) {
    LevelObject* targets[kMaxTargets];
    const s32 count = fn_7FC96C0C(targets, kMaxTargets, action->mTarget, context);
    for (s32 i = 0; i < count; i++) {
        targets[i]->mFlags |= 0x400000;
        LevelInstance* cursor;
        for (ObjectId id = LevelObjectFirst(targets[i], &cursor); id != kNoObject; id = LevelObjectNext(&cursor)) {
            WObject* const object = ObjectById(id);
            if (object) CAST(AiObject, object, lbl_80093C24, lbl_80093C1C);     // for nothing
        }
    }
    return false;
}

static inline bool ActRecordCounter(const ScriptBytes* action) {
    const s32 value = lbl_7FDE82A4[action->mSecond & 0x7F];
    switch (action->mFirst) {
    case 0: StatsRecordMost(&gStats, 0, value); break;
    case 1: StatsRecordMost(&gStats, 1, value); break;
    case 2: StatsRecordMost(&gStats, 2, value); break;
    case 3: StatsRecordMost(&gStats, 3, value); break;
    }
    return false;
}

// The time since a timer was started with so many seconds. 1 and 2 are the other way round here.
static inline bool ActRecordTime(const ScriptBytes* action) {
    f32 time = gTimers[action->mSecond & 0x3F];
    time = action->mFloat - time;
    if (time < 0.0f) time = 0.0f;
    switch (action->mFirst) {
    case 0: StatsRecordLeast(&gStats, 0, time); break;
    case 2: StatsRecordLeast(&gStats, 1, time); break;
    case 1: StatsRecordLeast(&gStats, 2, time); break;
    case 3: StatsRecordLeast(&gStats, 3, time); break;
    }
    return false;
}

static inline bool Act4FDC4(const ScriptBytes* action) {
    switch (action->mInt) {
    case 1: AtmosphereTell(0); break;
    }
    return false;
}

// Macros, as inline functions would count against what the compiler expands in ScriptRun.
#define AS(T, record) reinterpret_cast<const T*>(record)
#define NEXT(record) reinterpret_cast<const ScriptAction*>(reinterpret_cast<const u32*>(record) + (record)->mSize)

bool ScriptRun(void* script, bool again, void* a, void* b) {
    const u32 unused = u32(a);
    const ScriptContext* const context = static_cast<const ScriptContext*>(b);
    ScriptTrigger* trigger = static_cast<ScriptTrigger*>(script);
    while (trigger->mNumConditions || trigger->mNumActions) {
        if (trigger->mEnabled) {
            s32 left = trigger->mNumConditions;
            const ScriptAction* record = reinterpret_cast<const ScriptAction*>(reinterpret_cast<u8*>(trigger) + 8);
            bool ok = true;
            for (; left > 0; left--, record = NEXT(record)) {
                if (!ok && record->mOp != 0x10) continue;
                switch (record->mOp) {
                case 0x14: ok = CheckFlag(AS(ScriptBytes, record)); break;
                case 0x13: ok = CheckCounter(AS(ScriptBytes, record)); break;
                case 0x12: ok = CheckCounters(AS(ScriptTwoCounters, record)); break;
                case 0x11: ok = CheckTimer(AS(ScriptBytes, record)); break;
                case 0x0C: ok = ScriptCanSee(AS(ScriptSees, record), unused, context); break;
                case 0x0B: ok = CheckNear(AS(ScriptNear, record), context); break;
                case 0x0F: ok = CheckHealth(AS(ScriptWord, record), context); break;
                case 0x0E: ok = CheckIsTarget(record, context); break;
                case 0x06: ok = CheckChance(AS(ScriptBytes, record)); break;
                case 0x09: ok = false; break;
                case 0x08: ok = false; break;
                case 0x07: ok = CheckCommand(AS(ScriptBytes, record)); break;
                case 0x05: ok = CheckTargetingComputer(AS(ScriptBytes, record)); break;
                case 0x04: ok = Check4(AS(ScriptBytes, record)); break;
                case 0x03: ok = CheckCraft(AS(ScriptBytes, record)); break;
                case 0x02: ok = CheckCraftIs(AS(ScriptBytes, record)); break;
                case 0x01: ok = CheckStats(AS(ScriptBytes, record)); break;
                case 0x00: ok = CheckShots(AS(ScriptBytes, record)); break;
                case 0x0D: ok = CheckFlock(AS(ScriptWord, record), context); break;
                case 0x10:                  // "or": the rest counts only if what was before doesn't hold
                    if (ok) {
                        while (left > 1) {
                            record = NEXT(record);
                            left--;
                        }
                    } else {
                        ok = left > 1;
                    }
                    break;
                default: ok = false; break;
                }
            }
            if (ok) {
                lbl_80095F00 = 0.0f;
                trigger->mEnabled = again;
                for (left = trigger->mNumActions; left > 0; left--, record = NEXT(record)) {
                    bool stays;
                    switch (record->mOp) {
                    case 0x54: stays = ActFlag(AS(ScriptBytes, record)); break;
                    case 0x53: stays = ActKeepFlag(AS(ScriptBytes, record)); break;
                    case 0x52: stays = ActFetchFlag(AS(ScriptBytes, record)); break;
                    case 0x50: stays = ActCounter(AS(ScriptBytes, record)); break;
                    case 0x51: stays = ActCount(AS(ScriptWord, record)); break;
                    case 0x4F: stays = ActKeepCounter(AS(ScriptBytes, record)); break;
                    case 0x4E: stays = ActFetchCounter(AS(ScriptBytes, record)); break;
                    case 0x4D: stays = ActTimer(AS(ScriptBytes, record)); break;
                    case 0x4C: stays = ActTimerStop(AS(ScriptBytes, record)); break;
                    case 0x48: stays = ScriptChangeHealth(AS(ScriptHealth, record), unused, context); break;
                    case 0x47: stays = ScriptMakeBlast(AS(ScriptBlast, record), unused, context); break;
                    case 0x46: stays = ActGroup(AS(ScriptValue, record)); break;
                    case 0x41: stays = ScriptAttackTarget(AS(ScriptAttack, record), unused, context); break;
                    case 0x40: stays = ActFlockFormation(AS(ScriptWord, record), context); break;
                    case 0x3F: stays = ActFlockWings(AS(ScriptWord, record), context); break;
                    case 0x3E: stays = ActFlockVolume(AS(ScriptWord, record), context); break;
                    case 0x3D: stays = ActFlockPathSpeed(AS(ScriptWord, record), context); break;
                    case 0x3C: stays = ActFlockTurnSpeed(AS(ScriptWord, record), context); break;
                    case 0x3B: stays = ActFlockLowSpeed(AS(ScriptWord, record), context); break;
                    case 0x3A: stays = ActFlockHighSpeed(AS(ScriptWord, record), context); break;
                    case 0x38: stays = ActFlockTakeOff(AS(ScriptWord, record), context); break;
                    case 0x37: stays = ActFlockTakeOffLater(AS(ScriptWord, record), context); break;
                    case 0x36: stays = ActFlocks(AS(ScriptWord, record), context); break;
                    case 0x35: stays = ActMove(AS(ScriptWord, record), context); break;
                    case 0x33: stays = ScriptSetPath(AS(ScriptFollowPath, record), unused, context); break;
                    case 0x34: stays = ActE913C(AS(ScriptValue, record)); break;
                    case 0x32: stays = ActFlockWaitFor(AS(ScriptWord, record), context); break;
                    case 0x31: stays = ScriptDestroyObject(AS(ScriptDestroy, record), unused, context); break;
                    case 0x30: stays = ScriptChangeSide(AS(ScriptSetSide, record), unused, context); break;
                    case 0x45: stays = ActNoAttack(record, context); break;
                    case 0x44: stays = fn_7FC93640(AS(ScriptValue, record), unused, context); break;
                    case 0x43: stays = ScriptAllAttack(AS(ScriptAttack, record), unused, context); break;
                    case 0x42: stays = ScriptWalkPath(AS(ScriptFollowPath, record), unused, context); break;
                    case 0x1A: stays = ActVoice(record); break;
                    case 0x19: stays = ActMusic(AS(ScriptBytes, record)); break;
                    case 0x18: stays = ActMusicFade(AS(ScriptBytes, record)); break;
                    case 0x17: stays = ActMusicStop(AS(ScriptBytes, record)); break;
                    case 0x16: stays = ActMusicNext(AS(ScriptBytes, record)); break;
                    case 0x2A: stays = ActGameComm(); break;
                    case 0x2B: stays = ActHudTarget(AS(ScriptWord, record)); break;
                    case 0x29: stays = ActHudTargetOff(record); break;
                    case 0x2C: stays = ActHudTargetsOff(); break;
                    case 0x28: stays = ActHudCommand(AS(ScriptBytes, record)); break;
                    case 0x27: stays = ActHudLines(AS(ScriptLines, record)); break;
                    case 0x25: stays = ActHud0BB4(AS(ScriptBytes, record)); break;
                    case 0x26: stays = ActHud459(AS(ScriptBytes, record)); break;
                    case 0x24: stays = fn_7FC93B1C(AS(ScriptValue, record), unused, context); break;
                    case 0x23: stays = fn_7FC94224(AS(ScriptValue, record), unused, context); break;
                    case 0x22: stays = ActGoal(AS(ScriptBytes, record)); break;
                    case 0x21: stays = fn_7FC943C0(AS(ScriptValue, record), unused, context); break;
                    case 0x2F: stays = ActMissionOver(AS(ScriptBytes, record)); break;
                    case 0x20: stays = fn_7FC93C84(record); break;
                    case 0x2D: stays = ActMark(record, context); break;
                    case 0x2E: stays = ActDA51C(AS(ScriptBytes, record)); break;
                    case 0x1F: stays = ScriptAwardUpgrade(AS(ScriptAward, record)); break;
                    case 0x15: stays = ScriptPathFlag(AS(ScriptValue, record), unused, context); break;
                    case 0x12: stays = ActStart(record); break;
                    case 0x11: stays = ActRespawn(AS(ScriptBytes, record)); break;
                    case 0x14: stays = ActHome(record); break;
                    case 0x13: stays = ActHomeRange(AS(ScriptWord, record)); break;
                    case 0x10: stays = ActCraftObject(record); break;
                    case 0x0F: stays = ScriptCraftSelect(AS(ScriptValue, record)); break;
                    case 0x0E: stays = ActCraft6d6(AS(ScriptBytes, record)); break;
                    case 0x0D: stays = ActCraft6d7(AS(ScriptBytes, record)); break;
                    case 0x0C: stays = ActCraftSet(AS(ScriptBytes, record)); break;
                    case 0x09: stays = ActHud1C4C(record); break;
                    case 0x0A: stays = ActHud1C4C(record); break;
                    case 0x0B: stays = ActCamera(record); break;
                    case 0x08: stays = ActSpeedLines(AS(ScriptBytes, record)); break;
                    case 0x07: stays = Act2CF2C(AS(ScriptWord, record)); break;
                    case 0x06: stays = ActEffect(record, context); break;
                    case 0x1E: stays = ActScene(AS(ScriptBytes, record)); break;
                    case 0x1D: stays = ActNextScene(AS(ScriptBytes, record)); break;
                    case 0x1C: stays = ActKind3(AS(ScriptBytes, record)); break;
                    case 0x1B: stays = ActMark22(record, context); break;
                    case 0x05: stays = ActHud1C4C(record); break;
                    case 0x04: stays = ActHud1C4C(record); break;
                    case 0x03: stays = ActHud1C4C(record); break;
                    case 0x02: stays = ActRecordCounter(AS(ScriptBytes, record)); break;
                    case 0x01: stays = ActRecordTime(AS(ScriptBytes, record)); break;
                    case 0x00: stays = Act4FDC4(AS(ScriptBytes, record)); break;
                    case 0x4B: stays = true; break;         // the trigger stays enabled
                    default: stays = false; break;
                    }
                    if (stays) trigger->mEnabled = true;
                }
            }
        }
        trigger = reinterpret_cast<ScriptTrigger*>(reinterpret_cast<u32*>(trigger) + trigger->mSize + 2);
    }
    return true;
}

LevelObject* fn_7FC96918(u32 number) { return FindLevelObject(number, 0); }

// Sets what the craft may not fly away from: with a range of 0 it only is what counts as level.
void fn_7FC96968(CraftManager* manager, LevelObject* home, f32 range) {
    manager->mHome = home;
    manager->mHomeRange = range;
    if (Craft* const craft = manager->mCraft) {
        craft->mHome = home;
        craft->mHomeRange = range;
        if (home) {
            fn_7FC317B0(craft);
        } else {
            Placement level;
            PlacementReset(&level);
            fn_7FC315E8(craft, &level, true);
        }
    }
}

// What a number stands for: 0 is a level object, 9 nothing.
s32 fn_7FC969D4(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF) return 9;
    s32 type;
    switch (type = ref >> 16 & 0xFF) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8: return type;
    }
    return 9;
}

// Runs a script for the level object that an object was made from.
void fn_7FC96A1C(void* script, bool again, void* a, ObjectId id) {
    const LevelObject* record = nullptr;
    WObject* const object = ObjectById(id);
    if (object) {
        const AiObject* const ai = CAST(AiObject, object, lbl_80093C24, lbl_80093C1C);
        if (ai && ai->mRecord) record = ai->mRecord;
    }
    ScriptRun(script, again, a, const_cast<LevelObject*>(record));
}

bool fn_7FC96AB8(void* script, u8 again, void* object) {
    if (gNumPerFrame >= kMaxPerFrame) return false;
    gPerFrame[gNumPerFrame].mScript = script;
    gPerFrame[gNumPerFrame].mObject = object;
    gPerFrame[gNumPerFrame].mAgain = again;
    gNumPerFrame++;
    return true;
}

void ScriptRunPerFrame() {
    for (u32 i = 0; i < gNumPerFrame; i++)
        ScriptRun(gPerFrame[i].mScript, gPerFrame[i].mAgain, gPerFrame[i].mObject, gPerFrame[i].mObject);
}

void fn_7FC96B78() { gNumPerFrame = 0; }

s32 fn_7FC96B84(ObjectId* out, s32 max, u16 target, const ScriptContext* context) {
    if (FindLevelObject(target)) return fn_7FC96CFC(out, max, target, 0);
    if (context) return fn_7FC96CFC(out, max, context->mObject, 0);
    return 0;
}

s32 fn_7FC96C0C(LevelObject** out, s32 max, u16 target, const ScriptContext* context) {
    if (FindLevelObject(target)) return fn_7FC96C94(out, max, target, 0);
    if (context) return fn_7FC96C94(out, max, context->mObject, 0);
    return 0;
}

s32 fn_7FC96C94(LevelObject** out, s32 max, u32 number, s32 count) {
    LevelObject* object;
    if (count >= max || !(object = FindLevelObject(number))) return count;
    out[count++] = object;
    return count;
}

s32 fn_7FC96CFC(ObjectId* out, s32 max, u32 number, s32 count) {
    LevelObject* object;
    if (count >= max || !(object = FindLevelObject(number, 0))) return count;
    LevelInstance* cursor;
    for (ObjectId id = LevelObjectFirst(object, &cursor); id != kNoObject && count < max; id = LevelObjectNext(&cursor))
        out[count++] = id;
    return count;
}
