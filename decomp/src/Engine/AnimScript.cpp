#include "Engine/AnimHandler.hpp"

#include "Engine/Math.hpp"
#include "Engine/Vec.hpp"

// What the commands work with.
struct AnimScriptRun {
    AnimHandler* mHandler;
    AnimTrack* mTrack;
    f32 mFrames;                    // since the last time; no command uses it
};

static inline const AnimOp* NextOp(const AnimState* state) {
    const u8* const next = state->mScript + state->mNext;
    return reinterpret_cast<const AnimOp*>(next);
}

bool AnimStateIf(AnimState* state, AnimScriptRun*) {
    const AnimOp* op = reinterpret_cast<const AnimOp*>(state->mScript + state->mNext);
    bool is;
    switch (op->mArg) {
        default:
        case kAnimAt: is = fn_7FC8F99C(state->mTime, op->mTimes[0], 0.00001f); break;
        case kAnimNotAt: is = !fn_7FC8F99C(state->mTime, op->mTimes[0], 0.00001f); break;
        case kAnimFrom: is = op->mTimes[0] <= state->mTime; break;
        case kAnimUntil: is = op->mTimes[0] >= state->mTime; break;
        case kAnimAfter: is = op->mTimes[0] < state->mTime; break;
        case kAnimBefore: is = op->mTimes[0] > state->mTime; break;
    }
    if (is)
        state->mNext = op->mTarget;
    else
        state->mNext += 8;
    return true;
}

bool AnimStateReset(AnimState* state) {
    state->mNext = 0;
    state->mCounters[0] = 0;
    state->mCounters[1] = 0;
    for (s32 i = 0; i < 4; i++) state->x30_[i].mOn = false;
    state->mDone = false;
    return true;
}

static inline void SetTime(AnimState* state, f32 time) {
    state->mTime = time;
    state->mPart = state->mTime / (state->mEnd - state->mStart);
}

static inline f32 Lower(f32 a, f32 b) { return a > b ? b : a; }

static inline void Set(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline bool Wait(AnimState* state, const AnimOp* op) {
    f32 time = op->mTimes[0];
    if (time < 0.0f) time = state->mLast;
    if (state->mTime >= time) {
        state->mNext += 8;
        return true;
    }
    return false;
}

static inline void Move(AnimHandler* handler, const AnimOp* op) {
    Vec3 way;
    Set(&way, op->mTimes[0], op->mTimes[1], op->mTimes[2]);
    WObject* object = handler->mObject;
    object->mTable->Shift(object, true, &way, true);
}

static inline void Cue(const AnimState* state, const AnimOp* op, AnimScriptRun* run) {
    if (run->mHandler->mOnCue) {
        AnimCue cue;
        cue.mTime = state->mTime;
        f32 time = op->mTimes[0];
        if (time == -2.0f) {
            cue.mSince = 0.0f;
        } else {
            if (time == -1.0f) time = state->mLast;
            cue.mSince = cue.mTime - time;
        }
        cue.mKind = op->mValue;
        cue.mTrack = run->mTrack;
        cue.mObject = run->mHandler->mObject;
        cue.mData = &op->mTimes[1];
        run->mHandler->mOnCue(&cue);
    }
}

s32 AnimStateRun(AnimState* state, AnimHandler* handler, AnimTrack* track, f32 frames) {
    AnimScriptRun run;
    run.mHandler = handler;
    run.mTrack = track;
    run.mFrames = frames;
    state->mNumActions = 0;
    bool more;                      // whether to go on with the next command
    do {
        const AnimOp* op = NextOp(state);
        switch (op->mKind) {
            case kAnimOpEnd:
                state->mDone = true;
                more = false;
                break;
            case kAnimOpRange:
                state->mNext += 12;
                state->mFirst = op->mTimes[0] < 0.0f ? state->mStart : Lower(op->mTimes[0], state->mEnd);
                state->mLast = op->mTimes[1] < 0.0f ? state->mEnd : Lower(op->mTimes[1], state->mEnd);
                SetTime(state, state->mFirst);
                more = true;
                break;
            case kAnimOpLoop:
                state->mNext += 4;
                state->mTime = state->mFirst + (state->mTime - state->mLast);
                SetTime(state, fn_7FC8E90C(state->mTime, state->mLast));
                more = true;
                break;
            case kAnimOpSetCounter:
                state->mNext += 4;
                state->mCounters[op->mArg] = op->mValue;
                more = true;
                break;
            case kAnimOpGoto:
                state->mNext = op->mTarget;
                more = true;
                break;
            case kAnimOpNone5: more = true; break;
            case kAnimOpNone6: more = true; break;
            case kAnimOpNextFrame:
                state->mNext += 4;
                more = false;
                break;
            case kAnimOpHold: more = false; break;
            case kAnimOpWait: more = Wait(state, op); break;
            case kAnimOpAction:
                state->mNext += 4;
                state->mActions[state->mNumActions++] = op->mArg;
                more = true;
                break;
            case kAnimOpCountUp:
                if (++state->mCounters[op->mArg] >= op->mValue)
                    state->mNext = op->mTarget2;
                else
                    state->mNext += 6;
                more = true;
                break;
            case kAnimOpCountDown:
                if (--state->mCounters[op->mArg] == 0)
                    state->mNext = op->mTarget;
                else
                    state->mNext += 4;
                more = true;
                break;
            case kAnimOpIf: more = AnimStateIf(state, &run); break;
            case kAnimOpMove:
                state->mNext += 16;
                Move(run.mHandler, op);
                more = true;
                break;
            case kAnimOpCue:
                state->mNext += 8 + op->mArg * 4;
                Cue(state, op, &run);
                more = true;
                break;
        }
    } while (more);
    for (s32 i = 0; i < state->mNumActions; i++) {
        switch (state->mActions[i]) {
            case 0: AnimTrackAction(track); break;
        }
    }
    return state->mDone ? 0 : 1;
}
