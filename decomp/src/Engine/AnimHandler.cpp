#include "Engine/AnimHandler.hpp"

#include "Engine/Math.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"

AnimSets* gAnimSets;

const f32 kFramesPerSecond = 24.0f;
const f32 kNoWeight = 0.000001f;

static inline void AnimGroupRemove(AnimGroup* group, s32 index) {
    AnimTrack* track = group->mTracks[index];
    if (track) {
        AnimTrackStop(track, true, true);
        group->mTracks[index] = nullptr;
        group->mCount--;
    }
}

static inline void AnimGroupClear(AnimGroup* group) {
    if (group->mCount > 0) {
        for (s32 i = 0; i < group->mMax && group->mCount > 0; i++) AnimGroupRemove(group, i);
    }
}

void AnimGroupUpdate(AnimGroup* group, f32 dt) {
    const f32 weight = GlideUpdate(&group->mWeight, dt);
    const f32 to = group->mWeight.mTo;
    if (weight > 0.0f || (weight == 0.0f && to != 0.0f)) {
        group->mTotal = 0.0f;
        for (s32 i = 0; i < group->mMax; i++) {
            if (group->mTracks[i]) {
                AnimTrack* track = group->mTracks[i];
                if (AnimTrackUpdate(track, dt)) {
                    track->mHandler->mOrder[track->mHandler->mNumActive++] = track->mSlot;
                    group->mTotal += track->mWeight.mValue;
                } else if (!track->mKeep) {
                    AnimGroupRemove(group, i);
                }
            }
        }
    } else {
        AnimGroupClear(group);
    }
}

AnimTrack* AnimGroupFind(AnimGroup* group, AnimId id, s32* index) {
    if (group->mCount > 0) {
        for (s32 i = 0; i < group->mMax; i++) {
            if (group->mTracks[i] && group->mTracks[i]->mId == id) {
                if (index) *index = i;
                return group->mTracks[i];
            }
        }
    }
    return nullptr;
}

static inline void FadeOut(AnimTrack* track, f32 seconds) {
    if (track && seconds > 0.0f) AnimTrackFade(track, 0, 0.0f, seconds);
}

AnimTrack* AnimGroupStart(AnimGroup* group, AnimTrack* track, AnimId old, AnimId id, s32 user, s32 index, AnimEventFn onEvent,
                          f32 from, f32 to, f32 seconds, f32 fadeOut, f32 start) {
    s32 place;
    FadeOut(AnimGroupFind(group, old, &place), fadeOut);
    if (index == -1) {
        if (group->mCount >= group->mMax) return nullptr;
        for (index = 0; index < group->mMax; index++) {
            if (!group->mTracks[index]) break;
        }
        group->mCount++;
        group->mTracks[index] = AnimTrackStart(track, group->mIndex, index, id, user, onEvent, start);
        AnimTrackSetWeight(track, 0, from, to, seconds);
    } else {
        AnimTrackStopped(track);
        group->mTracks[index] = AnimTrackRestart(track, user, onEvent, start);
        AnimTrackFade(track, 0, to, seconds);
    }
    return track;
}

AnimTrack* AnimPlay(AnimHandler* handler, s32 group, AnimId id, s32 user, AnimEventFn onEvent, f32 start) {
    AnimGroupClear(&handler->mGroups[group]);
    const s32 slot = AnimHandlerTakeSlot(handler, handler->mGroups[group].x34_);
    if (slot >= 0) {
        AnimTrack* track = &handler->mTracks[slot];
        AnimGroup* to = &handler->mGroups[group];
        to->mTracks[0] = AnimTrackStart(track, to->mIndex, 0, id, user, onEvent, start);
        to->mCount++;
        return to->mTracks[0];
    }
    return nullptr;
}

AnimHandler::AnimHandler(WObject* object, s32 tracks, s32 groups, ModelHandle model) {
    mModel = model;
    mObject = object;
    mOnCue = nullptr;
    mNumTracks = tracks;
    mNumUsed = 0;
    mUsed = 0;
    VecZero(&mMove);
    if ((mWanted = tracks - 1) == 0) mWanted = 1;
    mCrowded = 0.5f;
    x0f_ = 1;
    for (s32 i = 0; i < kNumSlots; i++) mOrder[i] = i;
    mNumActive = 0;
    mTracks = static_cast<AnimTrack*>(HeapAlloc(mNumTracks * sizeof(AnimTrack), 0));
    for (s32 t = 0; t < mNumTracks; t++) {
        mTracks[t].mHandler = this;
        mTracks[t].mSlot = t;
    }
    mNumGroups = groups;
    u32 size = groups * sizeof(AnimGroup);
    size += groups * (mNumTracks * sizeof(AnimTrack*));
    mGroups = static_cast<AnimGroup*>(HeapAlloc(size, kHeapClear));
    s32 g;
    AnimTrack** places = reinterpret_cast<AnimTrack**>(mGroups + groups);
    for (g = 0; g < mNumGroups; g++) {
        mGroups[g].mTracks = places;
        places += mNumTracks;
    }
    for (s32 i = 0; i < mNumGroups; i++) {
        mGroups[i].mIndex = i;
        mGroups[i].mMax = mNumTracks;
        GlideStart(&mGroups[i].mWeight, 1.0f, 1.0f, 0.0f, 0, nullptr);
    }
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
AnimHandler* AnimHandlerDelete(AnimHandler* handler, s16 kind) {
    if (handler) {
        HeapFree(handler->mGroups);
        HeapFree(handler->mTracks);
        if (kind > 0) MemDelete(handler);
    }
    return handler;
}

s32 AnimSetNew(const char* name, s32 max) { return AnimSetsAdd(gAnimSets, name, max); }

bool AnimSetDelete(s32 set) { return AnimSetsRemove(gAnimSets, set); }

s32 AnimSetClear(s32 set) { return AnimSetsClear(gAnimSets, set); }

AnimId AnimSetAdd(s32 set, const AnimFile* file, u32 size) { return AnimSetsAddFile(gAnimSets, set, file, size); }

static inline void UpdatePart(AnimTrack* track) { track->mPart = track->mTime / (track->mEnd - track->mStart); }

void AnimTrackSetTime(AnimTrack* track, f32 time) {
    track->mTime = time;
    if (track->mTime < track->mFirst)
        track->mTime = track->mFirst;
    else if (track->mTime > track->mLast)
        track->mTime = track->mLast;
    UpdatePart(track);
}

s32 AnimTrackStopped(AnimTrack* track) {
    if (track->mOnEvent) {
        AnimEvent event;
        event.mKind = kAnimStopped;
        event.mObject = track->mHandler->mObject;
        event.mTime = track->mTime;
        event.mOver = track->mTime - track->mLast;
        return track->mOnEvent(track, &event);
    }
    return 1;
}

void AnimTrackAction(AnimTrack* track) {
    if (track->mOnEvent) {
        AnimEvent event;
        event.mKind = kAnimAction;
        event.mObject = track->mHandler->mObject;
        event.mTime = track->mTime;
        event.mOver = track->mTime - track->mLast;
        track->mOnEvent(track, &event);
    }
}

static inline void Load(AnimTrack* track, AnimId id) {
    AnimRange range;
    if (AnimHandlerLoad(track->mHandler, track, id))
        ModelPrepareAnim(track->mHandler->mModel, track->mAnim, &range);
    else
        ModelAnimRange(track->mHandler->mModel, track->mAnim, &range);
    track->mStart = range.mStart;
    track->mEnd = range.mEnd;
    track->mTime = track->mStart;
    track->mFirst = track->mStart;
    track->mLast = track->mEnd;
    UpdatePart(track);
    AnimStateReset(track);
    AnimStateRun(track, track->mHandler, track, 0.0f);
    range.mAnim = track->mAnim;
    ModelStartAnim(track->mHandler->mModel, &range, track->mSlot);
    ModelAnimMove(track->mHandler->mModel, track->mAnim, &track->mMove, kFramesPerSecond / (track->mEnd - track->mStart));
}

static inline void SetPart(AnimTrack* track, f32 part) {
    track->mPart = part;
    if (track->mPart < 0.0f) track->mPart = 0.0f;
    if (track->mPart >= 1.0f) track->mPart = 0.999999f;
    track->mTime = track->mPart * (track->mEnd - track->mStart);
}

AnimTrack* AnimTrackStart(AnimTrack* track, s32 group, s32 index, AnimId id, s32 user, AnimEventFn onEvent, f32 start) {
    track->mKeep = false;
    track->mId = id;
    track->mOnEvent = onEvent;
    track->mUser = user;
    track->mGroup = group;
    track->mIndex = index;
    track->mSpeed = 1.0f;
    GlideStart(&track->mWeight, 1.0f, 1.0f, 0.0f, 0, nullptr);
    track->mBlend = 1.0f;
    track->mAge = 0.0f;
    Load(track, id);
    SetPart(track, start);
    return track;
}

void AnimTrackFade(AnimTrack* track, s32 curve, f32 to, f32 seconds) {
    GlideStart(&track->mWeight, track->mWeight.mValue, to, seconds, curve, nullptr);
}

void AnimTrackSetWeight(AnimTrack* track, s32 curve, f32 from, f32 to, f32 seconds) {
    GlideStart(&track->mWeight, from, to, seconds, curve, nullptr);
}

void AnimTrackSetEnds(AnimTrack* track, bool ends) { track->mKeep = !ends; }

AnimTrack* AnimTrackRestart(AnimTrack* track, s32 user, AnimEventFn onEvent, f32 start) {
    track->mOnEvent = onEvent;
    track->mUser = user;
    AnimStateReset(track);
    AnimStateRun(track, track->mHandler, track, 0.0f);
    if (start >= 0.0f) SetPart(track, start);
    return track;
}

AnimTrack* AnimTrackChange(AnimTrack* track, AnimId id, s32 user, AnimEventFn onEvent) {
    f32 over;
    if ((over = track->mTime - track->mLast) < 0.0f) over = 0.0f;
    AnimTrackStop(track, false, true);
    track->mId = id;
    track->mOnEvent = onEvent;
    track->mUser = user;
    track->mAge = 0.0f;
    AnimRange range;
    if (AnimHandlerLoad(track->mHandler, track, id))
        ModelPrepareAnim(track->mHandler->mModel, track->mAnim, &range);
    else
        ModelAnimRange(track->mHandler->mModel, track->mAnim, &range);
    track->mStart = range.mStart;
    track->mEnd = range.mEnd;
    track->mTime = track->mStart;
    track->mFirst = track->mStart;
    track->mLast = track->mEnd;
    UpdatePart(track);
    AnimStateReset(track);
    AnimStateRun(track, track->mHandler, track, 0.0f);
    range.mAnim = track->mAnim;
    ModelStartAnim(track->mHandler->mModel, &range, track->mSlot);
    ModelAnimMove(track->mHandler->mModel, track->mAnim, &track->mMove, kFramesPerSecond / (track->mEnd - track->mStart));
    AnimTrackSetTime(track, track->mTime + over);
    return track;
}

void AnimTrackStop(AnimTrack* track, bool release, bool tell) {
    ModelStopAnim(track->mHandler->mModel, track->mSlot);
    if (release) AnimHandlerFreeSlot(track->mHandler, track);
    if (tell) AnimTrackStopped(track);
}

static inline f32 Rate(const AnimTrack* track) { return kFramesPerSecond * track->mSpeed; }

s32 AnimTrackUpdate(AnimTrack* track, f32 dt) {
    s32 running = 1;
    track->mAge += dt;
    const f32 frames = dt * Rate(track);
    track->mTime += frames;
    if (!AnimStateRun(track, track->mHandler, track, frames)) {
        if (track->mTime >= track->mLast) track->mTime = track->mLast;
        running = 0;
    }
    UpdatePart(track);
    const f32 weight = GlideUpdate(&track->mWeight, dt);
    if (!track->mKeep && fn_7FC8F99C(weight, 0.0f, kNoWeight)) running = 0;
    return running;
}

bool AnimHandlerLoad(AnimHandler*, AnimState* state, AnimId id) {
    const AnimFile* file = AnimSetsFind(gAnimSets, id);
    state->mScript = file->mScript;
    state->mAnim = reinterpret_cast<ModelAnim*>(u32(file) + file->mAnim);
    return true;
}

// The tracks, those to stop first at the front.
struct AnimRank {
    s8 mSlot;
    f32 mBlend;
    f32 mFaded;                     // how much of its weight's way is behind it
    f32 mAge;
};
struct AnimRanking {
    AnimRank mFading[AnimHandler::kNumSlots];       // to weight 0
    AnimRank mPlaying[AnimHandler::kNumSlots];
    s8 mPlayingOrder[AnimHandler::kNumSlots];       // +0x100
    s8 mFadingOrder[AnimHandler::kNumSlots];
    s8 mNumPlaying;                 // +0x110
    s8 mNumFading;
};
CHECK_SIZEOF(AnimRanking, 0x114);

void AnimRankingSort(AnimRanking* ranking, AnimRank* ranks, s8* order, s32 first, s32 last);

static inline void Swap(s8* order, s32 a, s32 b) {
    const s8 old = order[a];
    order[a] = order[b];
    order[b] = old;
}

static inline void Add(AnimRanking* ranking, const AnimTrack* track) {
    AnimRank* rank;
    if (track->mWeight.mTo <= kNoWeight) {
        rank = &ranking->mFading[ranking->mNumFading];
        ranking->mFadingOrder[ranking->mNumFading] = ranking->mNumFading;
        ranking->mNumFading++;
    } else {
        rank = &ranking->mPlaying[ranking->mNumPlaying];
        ranking->mPlayingOrder[ranking->mNumPlaying] = ranking->mNumPlaying;
        ranking->mNumPlaying++;
    }
    rank->mFaded = track->mWeight.mDone;
    rank->mSlot = track->mSlot;
    rank->mBlend = track->mBlend;
    rank->mAge = track->mAge;
}

static inline void Order(AnimRanking* ranking, AnimRank* ranks, s8* order, s8 count) {
    if (count > 2)
        AnimRankingSort(ranking, ranks, order, 0, count - 1);
    else if (count == 2 && ranks[0].mBlend > ranks[1].mBlend)
        Swap(order, 0, 1);
}

static inline s32 NumFading(const AnimRanking* ranking) { return ranking->mNumFading; }
static inline s32 NumPlaying(const AnimRanking* ranking) { return ranking->mNumPlaying; }

static inline AnimTrack* Track(AnimHandler* handler, s32 slot) { return &handler->mTracks[slot]; }

void AnimHandlerMakeRoom(AnimHandler* handler) {
    if (!handler->mNumUsed) return;
    AnimRanking ranking;
    ranking.mNumFading = 0;
    ranking.mNumPlaying = 0;
    for (s32 i = 0; i < handler->mNumTracks; i++) {
        if (!(handler->mUsed & 1 << i)) continue;
        AnimTrack* track = &handler->mTracks[i];
        if (!track->mKeep) Add(&ranking, track);
    }
    Order(&ranking, ranking.mFading, ranking.mFadingOrder, ranking.mNumFading);
    Order(&ranking, ranking.mPlaying, ranking.mPlayingOrder, ranking.mNumPlaying);

    s32 extra = handler->mNumUsed - fn_7FC8F974(handler->mNumTracks * handler->mCrowded);
    if (extra > 0) {
        const s32 count = NumFading(&ranking);
        for (s32 i = 0; i < count && i < extra; i++) {
            AnimTrack* track = Track(handler, ranking.mFading[ranking.mFadingOrder[i]].mSlot);
            const f32 left = GlideTimeLeft(&track->mWeight);
            const f32 rest = 1.0f - GlideWay(&track->mWeight);
            if (left > 0.1f) AnimTrackFade(track, 0, 0.0f, 0.1f * rest);
        }
    }
    extra = handler->mNumUsed - handler->mWanted;
    if (extra > 0) {
        const s32 count = NumFading(&ranking);
        for (s32 i = 0; i < count && i < extra; i++) {
            AnimTrack* track = Track(handler, ranking.mFading[ranking.mFadingOrder[i]].mSlot);
            AnimGroupRemove(&handler->mGroups[track->mGroup], track->mIndex);
        }
    }
    extra = handler->mNumUsed - handler->mWanted;
    if (extra > 0) {
        const s32 count = NumPlaying(&ranking);
        for (s32 i = 0; i < count && i < extra; i++) {
            AnimTrack* track = Track(handler, ranking.mPlaying[ranking.mPlayingOrder[i]].mSlot);
            AnimGroupRemove(&handler->mGroups[track->mGroup], track->mIndex);
        }
    }
}

// Quicksort, by how much of the pose they are.
void AnimRankingSort(AnimRanking* ranking, AnimRank* ranks, s8* order, s32 first, s32 last) {
    if (first >= last) return;
    Swap(order, first, (first + last) >> 1);
    s32 split = first;
    for (s32 i = first + 1; i <= last; i++) {
        if (ranks[order[i]].mBlend < ranks[order[first]].mBlend) Swap(order, ++split, i);
    }
    Swap(order, first, split);
    AnimRankingSort(ranking, ranks, order, first, split - 1);
    AnimRankingSort(ranking, ranks, order, split + 1, last);
}

static inline void TrackMove(const AnimTrack* track, Vec3* out) {
    Vec3 move;
    move.x = track->mMove.x * track->mSpeed;
    move.y = track->mMove.y * track->mSpeed;
    move.z = track->mMove.z * track->mSpeed;
    *out = move;
}

static inline void UpdateMove(AnimGroup* group) {
    VecZero(&group->mMove);
    for (s32 n = 0; n < group->mMax; n++) {
        if (group->mTracks[n]) {
            AnimTrack* track = group->mTracks[n];
            Vec3 move;
            TrackMove(track, &move);
            VecAddScaled(&group->mMove, &group->mMove, &move, track->mBlend);
        }
    }
}

void AnimHandlerUpdate(AnimHandler* handler, f32 dt) {
    handler->x0f_ = 0;
    handler->mNumActive = 0;
    f32 total = 0.0f;
    AnimHandlerMakeRoom(handler);
    s32 i;
    for (i = 0; i < handler->mNumGroups; i++) {
        AnimGroupUpdate(&handler->mGroups[i], dt);
        if (handler->mGroups[i].mCount > 0) total += handler->mGroups[i].mWeight.GetValue();
    }
    const s32 active = handler->mNumActive;
    for (i = 0; handler->mNumActive < AnimHandler::kNumSlots; i++) {
        if (!(handler->mUsed & 1 << i)) handler->mOrder[handler->mNumActive++] = i;
    }
    ModelSetX140(handler->mModel, handler->mOrder);
    if (active == 0) return;
    if (total > 0.0f) {
        const f32 scale = 1.0f / total;
        for (i = 0; i < active; i++) {
            AnimTrack* track = &handler->mTracks[handler->mOrder[i]];
            f32 blend;
            f32 part = handler->mGroups[track->mGroup].mTotal;
            if (part > 0.0f) {
                part = 1.0f / part;
                blend = part * track->mWeight.GetValue() * (scale * handler->mGroups[track->mGroup].mWeight.GetValue());
            } else {
                LogPrintf("Animation update for instance 0x%08x has zero track weight sum in group %d!\n", handler->mModel,
                          track->mGroup);
                blend = 0.0f;
            }
            track->mBlend = blend;
            ModelSetAnimWeight(handler->mModel, handler->mOrder[i], blend);
            ModelSetAnimTime(handler->mModel, track->mTime, handler->mOrder[i]);
        }
        VecZero(&handler->mMove);
        for (i = 0; i < handler->mNumGroups; i++) {
            if (handler->mGroups[i].mCount <= 0) continue;
            UpdateMove(&handler->mGroups[i]);
            const Vec3 all = handler->mGroups[i].mMove;
            VecAdd(&handler->mMove, &handler->mMove, &all);
        }
    } else {
        LogPrintf("Animation update for instance 0x%08x has all zero group weights!\n", handler->mModel);
    }
}

s32 AnimHandlerTakeSlot(AnimHandler* handler, s32) {
    if (handler->mUsed != 0xFF) {
        for (s32 i = 0; i < AnimHandler::kNumSlots; i++) {
            if (!(handler->mUsed & 1 << i)) {
                handler->mUsed |= 1 << i;
                handler->mNumUsed++;
                return i;
            }
        }
    } else {
        LogPrintf("ANIMhandler::_allocateTrack: Out of tracks!\n");
    }
    return -1;
}

void AnimHandlerFreeSlot(AnimHandler* handler, AnimTrack* track) {
    handler->mUsed &= ~(1 << track->mSlot);
    handler->mNumUsed--;
}

AnimTrack* AnimBlend(AnimHandler* handler, s32 group, AnimId old, AnimId id, s32 user, bool replace, AnimEventFn onEvent, f32 from,
                     f32 to, f32 seconds, f32 fadeOut, f32 start) {
    AnimTrack* track = nullptr;
    AnimGroup* in = &handler->mGroups[group];
    s32 slot;
    s32 index = -1;
    bool room = in->mCount < in->mMax;
    if (replace) {
        track = AnimGroupFind(in, id, &index);
        if (track) room = true;
    }
    if (room) {
        if (!track) {
            slot = AnimHandlerTakeSlot(handler, group);
            if (slot >= 0) track = &handler->mTracks[slot];
        }
        if (track) track = AnimGroupStart(in, track, old, id, user, index, onEvent, from, to, seconds, fadeOut, start);
    }
    return track;
}

static inline AnimTrack* Change(AnimTrack* track, AnimId id, s32 user, AnimEventFn onEvent) {
    AnimTrackChange(track, id, user, onEvent);
    return track;
}

AnimTrack* AnimSwitch(AnimHandler* handler, s32 group, AnimId old, AnimId id, s32 user, AnimEventFn onEvent) {
    s32 index;
    AnimTrack* track = AnimGroupFind(&handler->mGroups[group], old, &index);
    if (track) track = Change(track, id, user, onEvent);
    return track;
}

static inline void StopQuietly(AnimGroup* group) {
    if (group->mCount > 0) {
        for (s32 i = 0; i < group->mMax && group->mCount > 0; i++) {
            AnimTrack* track = group->mTracks[i];
            if (track) {
                ModelStopAnim(track->mHandler->mModel, track->mSlot);
                AnimHandlerFreeSlot(track->mHandler, track);
                group->mTracks[i] = nullptr;
                group->mCount--;
            }
        }
    }
}

void AnimHandlerStop(AnimHandler* handler, s32 group) { StopQuietly(&handler->mGroups[group]); }

void AnimHandlerSetFloat(AnimHandler* handler, u32 offset, f32 value) {
    for (s32 i = 0; i < AnimHandler::kNumSlots; i++) {
        if (handler->mUsed & 1 << i) ModelSetAnimFloat(handler->mModel, offset, i, value);
    }
}

bool AnimsInit() {
    gAnimSets = AnimSetsNew();
    return true;
}

void AnimsClose() {
    AnimSetsDelete(gAnimSets);
    gAnimSets = nullptr;
}
