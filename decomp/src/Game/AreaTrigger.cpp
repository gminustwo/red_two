#include "Game/AreaTrigger.hpp"

#include "Engine/Math.hpp"
#include "Game/Level.hpp"
#include "Game/Script.hpp"

// An inline function would keep the address of the level state.
#define GetTrigger(number) reinterpret_cast<LevelTrigger*>(gLevel.mData->mObjects[((number) & 0xFFFF) - 1])

static inline s32 FlagNumber(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF) return 0;
    if ((ref >> 16 & 0xFF) == 3) return ref & 0xFFFF;
    if ((ref >> 16 & 0xFF) == 1) return (ref & 0xFFFF) + 0x80;
    return 0;
}

static inline s32 CounterNumber(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF || (ref >> 16 & 0xFF) != 4) return 0;
    return ref & 0xFFFF;
}

static inline void ChangeFlag(StateRef ref, s32 op) {
    const u16 number = ref;
    if (number == 0 || number == 0xFFFF || (ref >> 16 & 0xFF) != 3) return;
    switch (op) {
    case 0: lbl_7FDE8294[number >> 5 & 3] &= ~(1 << (number & 31)); break;
    case 1: lbl_7FDE8294[number >> 5 & 3] |= 1 << (number & 31); break;
    case 2: lbl_7FDE8294[number >> 5 & 3] ^= 1 << (number & 31); break;
    }
}

static inline void AddToCounter(StateRef ref, s32 amount) {
    const u16 number = ref;
    if (number == 0 || number == 0xFFFF || (ref >> 16 & 0xFF) != 4) return;
    lbl_7FDE82A4[number] += amount;
}

void AreaTriggerUpdate(TriggerUser* object, const Vec3* pos) {
    u32* entry;
    u32 number;
    LevelTrigger* record;
    AreaTrigger* area;
    if ((entry = object->mTriggers) == nullptr) return;
    for (number = *entry; number != 0xFFFFFFFF; number = *++entry) {
        record = GetTrigger(number);
        switch (record->mKind) {
        case LevelTrigger::kSphere: area = &record->mSphere.mTrigger; break;
        case LevelTrigger::kBox: area = &record->mBox.mTrigger; break;
        default: area = nullptr; break;
        }
        if (!area) continue;
        s32 flag, counter;
        bool inside;
        flag = FlagNumber(area->mSwitch);
        if (flag != 0 && !TestFlag(flag)) continue;
        counter = CounterNumber(area->mCounter);
        if (counter != 0 && lbl_7FDE82A4[counter & 0x7F] < area->mLeast) continue;

        inside = false;
        if (record->mClass == LevelTrigger::kClassSphere) {
            const f32 x = record->mPos.x - pos->x;
            const f32 z = record->mPos.z - pos->z;
            const f32 y = area->mAnyHeight ? 0.0f : record->mPos.y - pos->y;
            if (x * x + y * y + z * z <= record->mSphere.mRadius * record->mSphere.mRadius) inside = true;
        } else if (record->mClass == LevelTrigger::kClassBox) {
            const f32 x = pos->x - record->mPos.x;
            const f32 z = pos->z - record->mPos.z;
            if (x >= 0.0f && z >= 0.0f && x <= record->mBox.mSize.x && z <= record->mBox.mSize.z) {
                if (area->mAnyHeight) {
                    inside = true;
                } else {
                    const f32 y = pos->y - record->mPos.y;
                    if (y >= 0.0f && y <= record->mBox.mSize.y) inside = true;
                }
            }
        } else {
            continue;
        }

        if (inside && (number & kTriggerInside)) continue;
        if (!inside && !(number & kTriggerInside)) continue;
        *entry = number ^ kTriggerInside;
        const TriggerAction* action;
        if (inside)
            action = &area->mEnter;
        else
            action = &area->mLeave;
        ChangeFlag(action->mFlag, action->mFlagOp);
        AddToCounter(action->mCounter, action->mAmount);
        if (action->mScript)
            ScriptRun(reinterpret_cast<void*>(action->mScript + reinterpret_cast<u32>(record)), true, record, object);
    }
}

s32 AreaTriggerKind(const TriggerUser* object, s32 index) {
    if (!object->mTriggers) return -1;
    switch (GetTrigger(object->mTriggers[index])->mKind) {
    case LevelTrigger::kSphere: return 0;
    case LevelTrigger::kBox: return 1;
    case LevelTrigger::kTurnedBox: return 2;
    }
    return -1;
}

s32 AreaTriggerCount(const TriggerUser* object) {
    const u32* triggers = object->mTriggers;
    if (!triggers) return 0;
    s32 count = 0;
    s32 i = 0;
    for (u32 number = triggers[0]; number != 0xFFFFFFFF; number = triggers[++i]) count++;
    return count;
}

void AreaTriggerSphere(const TriggerUser* object, s32 index, Sphere* out) {
    const LevelTrigger* record = GetTrigger(object->mTriggers[index]);
    out->mCenter = record->mPos;
    out->mRadius = record->mSphere.mRadius;
}

void AreaTriggerBox(const TriggerUser* object, s32 index, Box* out) {
    const LevelTrigger* record = GetTrigger(object->mTriggers[index]);
    out->mMin = record->mPos;
    VecAdd(&out->mMax, &out->mMin, &record->mBox.mSize);
}

void AreaTriggerTurnedBox(const TriggerUser* object, s32 index, TurnedBox* out) {
    const LevelTrigger* record = GetTrigger(object->mTriggers[index]);
    Mtx34 m;
    fn_7FC8FF80(&m, record->mBox.mAngles.x);
    fn_7FC908C0(&m, record->mBox.mAngles.y);
    fn_7FC90960(&m, record->mBox.mAngles.z);
    fn_7FC8FCBC(&m, &out->mAxes[0], &out->mAxes[1], &out->mAxes[2]);
    VecScale(&out->mHalf, &record->mBox.mSize, 0.5f);
    out->mCenter.x = record->mPos.x + out->mAxes[0].x * out->mHalf.x + out->mAxes[1].x * out->mHalf.y +
                     out->mAxes[2].x * out->mHalf.z;
    out->mCenter.y = record->mPos.y + out->mAxes[0].y * out->mHalf.x + out->mAxes[1].y * out->mHalf.y +
                     out->mAxes[2].y * out->mHalf.z;
    out->mCenter.z = record->mPos.z + out->mAxes[0].z * out->mHalf.x + out->mAxes[1].z * out->mHalf.y +
                     out->mAxes[2].z * out->mHalf.z;
}
