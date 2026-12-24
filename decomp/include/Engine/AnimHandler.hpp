#pragma once

#include "Engine/Glide.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// Plays a model's animations, several at a time, blended by their weights. The game's own name is ANIMhandler, from one of
// its messages. The source file goes from 0x7FC96DDC (AnimGroupUpdate) to 0x7FC98C84; the parts it uses follow it.

struct AnimHandler;
struct AnimTrack;

// ---- The sets animations are kept in (Engine/AnimSets)

typedef u32 AnimId;                 // the set in the upper half, the place in it in the lower

// A file with one animation: where that is, then the commands that play it.
struct AnimFile {
    s32 mAnim;                      // from the start of the file
    u8 mScript[4];                  // as long as it needs to be
};

struct AnimSetEntry {
    const AnimFile* mFile;
    s32 mSize;                      // 0 for a free place
};
struct AnimSet {
    AnimSetEntry* mEntries;         // right behind this
    u32 mCrc;                       // of its name
    s16 mCount;                     // +0x08
    s16 mMax;
    s16 mNext;                      // +0x0C: the place to try first
};
CHECK_SIZEOF(AnimSet, 0x10);
struct AnimSets {
    enum { kMax = 256 };

    AnimSet* mSets[kMax];
};
CHECK_SIZEOF(AnimSets, 0x400);

AnimSets* AnimSetsNew();
void AnimSetsDelete(AnimSets* sets);
s32 AnimSetsAdd(AnimSets* sets, const char* name, s32 max);         // its number; -1 if there is one of that name
bool AnimSetsRemove(AnimSets* sets, s32 set);                       // false while there is something in it
s32 AnimSetsClear(AnimSets* sets, s32 set);                         // how many it had
AnimId AnimSetsAddFile(AnimSets* sets, s32 set, const AnimFile* file, u32 size);    // size 0: that of its memory
const AnimFile* AnimSetsFind(AnimSets* sets, AnimId id);

// ---- The commands (Engine/AnimScript)

enum AnimOpKind {
    kAnimOpEnd,                     // the track is done
    kAnimOpRange,                   // plays from one time to the other
    kAnimOpLoop,                    // back to the start of the range
    kAnimOpSetCounter,
    kAnimOpGoto,
    kAnimOpNone5,
    kAnimOpNone6,
    kAnimOpNextFrame,
    kAnimOpHold,                    // stays at this command
    kAnimOpWait,                    // until a time
    kAnimOpAction,
    kAnimOpCountUp,
    kAnimOpCountDown,
    kAnimOpIf,                      // compares the time
    kAnimOpMove,                    // the object
    kAnimOpCue                      // calls the handler's function
};

enum AnimCompare {
    kAnimAt,
    kAnimNotAt,
    kAnimFrom,
    kAnimUntil,
    kAnimAfter,
    kAnimBefore
};

struct AnimOp {
    u8 mKind;                       // AnimOpKind
    u8 mArg;                        // a counter, a comparison, an action, or how many words of data follow
    union {
        s16 mValue;                 // +0x02
        u16 mTarget;                // the offset of a command
    };
    union {
        f32 mTimes[3];              // +0x04: -1 for the end of the range, in a cue -2 for its start
        u16 mTarget2;
    };
};

// Where a track is in its animation and in the commands.
struct AnimState {
    ModelAnim* mAnim;
    const u8* mScript;
    f32 mStart;                     // +0x08: of the animation
    f32 mEnd;
    Vec3 mMove;                     // +0x10: in a frame, at 24 a second
    f32 mFirst;                     // +0x1C: the range that is played
    f32 mLast;
    f32 mTime;                      // +0x24
    f32 mPart;                      // +0x28: of the whole animation
    s16 mCounters[2];               // +0x2C
    struct {
        bool mOn;
        u8 x01_[3];
    } x30_[4];                      // cleared, nothing more is known
    u16 mNext;                      // +0x40: the offset of the next command
    bool mDone;
    s8 mNumActions;                 // +0x43: what the commands of this frame asked for
    u8 mActions[4];
};
CHECK_OFFSETOF(AnimState, mTime, 0x24);
CHECK_OFFSETOF(AnimState, mNext, 0x40);
CHECK_SIZEOF(AnimState, 0x48);

bool AnimStateReset(AnimState* state);
s32 AnimStateRun(AnimState* state, AnimHandler* handler, AnimTrack* track, f32 frames);    // 0 once it is over

// What the handler's function gets for a cue.
struct AnimCue {
    s32 mKind;
    f32 mTime;
    f32 mSince;                     // the time given in the command
    AnimTrack* mTrack;
    WObject* mObject;               // +0x10
    const void* mData;
};
typedef void (*AnimCueFn)(AnimCue* cue);

// ---- Tracks and groups

enum AnimEventKind {
    kAnimStopped,
    kAnimAction
};
struct AnimEvent {
    s32 mKind;                      // AnimEventKind
    WObject* mObject;
    f32 mTime;
    f32 mOver;                      // how far that is behind the end, below 0 before it
};
typedef s32 (*AnimEventFn)(AnimTrack* track, AnimEvent* event);

struct AnimTrack : AnimState {
    AnimHandler* mHandler;          // +0x48
    s32 mUser;                      // +0x4C: for the caller
    AnimEventFn mOnEvent;           // +0x50: or null
    AnimId mId;                     // +0x54
    s8 mSlot;                       // +0x58: its number, for the model too
    s8 mGroup;
    s8 mIndex;                      // +0x5A: in the group
    bool mKeep;                     // +0x5B: also at weight 0
    f32 mAge;                       // +0x5C: seconds
    Glide mWeight;                  // +0x60
    f32 mSpeed;                     // +0x80
    f32 mBlend;                     // +0x84: its part of the pose
};
CHECK_OFFSETOF(AnimTrack, mWeight, 0x60);
CHECK_SIZEOF(AnimTrack, 0x88);

struct AnimGroup {
    AnimTrack** mTracks;            // null for a free place
    Glide mWeight;                  // +0x04
    Vec3 mMove;                     // +0x24
    f32 mTotal;                     // +0x30: of the tracks' weights
    u8 x34_;
    s8 mIndex;                      // +0x35
    s8 mMax;
    s8 mCount;
};
CHECK_OFFSETOF(AnimGroup, mTotal, 0x30);
CHECK_SIZEOF(AnimGroup, 0x38);

struct AnimHandler {
    enum { kNumSlots = 8 };         // as many as a model has: Model::kNumAnims

    AnimTrack* mTracks;
    s32 mWanted;                    // +0x04: with more tracks than this the least important are stopped
    f32 mCrowded;                   // +0x08: from this part of the tracks on, those that fade out do it faster
    s8 mNumTracks;                  // +0x0C
    u8 mUsed;                       // a bit for each
    s8 mNumUsed;
    u8 x0f_;                        // 1, 0 from the first update on
    s8 mNumActive;                  // +0x10
    u8 mOrder[kNumSlots];           // +0x11: the active ones first
    Vec3 mMove;                     // +0x1C: of the model, by its animations
    AnimGroup* mGroups;             // +0x28
    u8 mNumGroups;
    ModelHandle mModel;             // +0x30
    WObject* mObject;
    AnimCueFn mOnCue;               // +0x38: or null

    AnimHandler(WObject* object, s32 tracks, s32 groups, ModelHandle model);
};
CHECK_OFFSETOF(AnimHandler, mMove, 0x1C);
CHECK_OFFSETOF(AnimHandler, mNumGroups, 0x2C);
CHECK_SIZEOF(AnimHandler, 0x3C);

void AnimGroupUpdate(AnimGroup* group, f32 dt);
AnimTrack* AnimGroupFind(AnimGroup* group, AnimId id, s32* index);  // index: null, or gets the place
AnimTrack* AnimGroupStart(AnimGroup* group, AnimTrack* track, AnimId old, AnimId id, s32 user, s32 index, AnimEventFn onEvent,
                          f32 from, f32 to, f32 seconds, f32 fadeOut, f32 start);

// Stops all of a group and starts one animation at `start` (0 to 1). Null without a free track.
AnimTrack* AnimPlay(AnimHandler* handler, s32 group, AnimId id, s32 user, AnimEventFn onEvent, f32 start);
AnimHandler* AnimHandlerDelete(AnimHandler* handler, s16 kind);     // the destructor

s32 AnimSetNew(const char* name, s32 max);
bool AnimSetDelete(s32 set);
s32 AnimSetClear(s32 set);
AnimId AnimSetAdd(s32 set, const AnimFile* file, u32 size);

void AnimTrackSetTime(AnimTrack* track, f32 time);
s32 AnimTrackStopped(AnimTrack* track);                             // tells the caller; 1 without a function
void AnimTrackAction(AnimTrack* track);                             // the same for an action
AnimTrack* AnimTrackStart(AnimTrack* track, s32 group, s32 index, AnimId id, s32 user, AnimEventFn onEvent, f32 start);
void AnimTrackFade(AnimTrack* track, s32 curve, f32 to, f32 seconds);
void AnimTrackSetWeight(AnimTrack* track, s32 curve, f32 from, f32 to, f32 seconds);
void AnimTrackSetEnds(AnimTrack* track, bool ends);                 // whether it stops at weight 0
AnimTrack* AnimTrackRestart(AnimTrack* track, s32 user, AnimEventFn onEvent, f32 start);    // start below 0: goes on from there
AnimTrack* AnimTrackChange(AnimTrack* track, AnimId id, s32 user, AnimEventFn onEvent);     // to another animation, by the time over
void AnimTrackStop(AnimTrack* track, bool release, bool tell);
s32 AnimTrackUpdate(AnimTrack* track, f32 dt);                      // 0 once it is over
bool AnimHandlerLoad(AnimHandler* handler, AnimState* state, AnimId id);

void AnimHandlerMakeRoom(AnimHandler* handler);
void AnimHandlerUpdate(AnimHandler* handler, f32 dt);
s32 AnimHandlerTakeSlot(AnimHandler* handler, s32 group);           // -1 without a free one
void AnimHandlerFreeSlot(AnimHandler* handler, AnimTrack* track);

// Fades an animation in. With `replace` a track of the group that plays `old` is used again; else, or without one, a new track
// if the group has room.
AnimTrack* AnimBlend(AnimHandler* handler, s32 group, AnimId old, AnimId id, s32 user, bool replace, AnimEventFn onEvent, f32 from,
                     f32 to, f32 seconds, f32 fadeOut, f32 start);
AnimTrack* AnimSwitch(AnimHandler* handler, s32 group, AnimId old, AnimId id, s32 user, AnimEventFn onEvent);
void AnimHandlerStop(AnimHandler* handler, s32 group);              // without telling anybody
void AnimHandlerSetFloat(AnimHandler* handler, u32 offset, f32 value);      // in every track's animation

bool AnimsInit();
void AnimsClose();
