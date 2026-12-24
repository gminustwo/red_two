#include "Engine/ModelPackage.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Scene.hpp"

Scene gScene;                                                   // Scene.cpp's: in the game the two are one file

s32 SceneGetTrack() { return gScene.mTrack; }

u32 SceneGetModel() { return gScene.mModel; }

static inline s32 RunCue(WObject* object, u32 how, const SceneTrackView& view, f32 time, s32 track) {
    return SceneCue(object, how, time, view.x00_, reinterpret_cast<u32>(view.mBase), view.x02_, track);
}

void SceneTracksUpdate(f32 dt, Camera* camera) {
    if ((!gScene.mActive || gScene.mOver) && camera) return;
    SceneTrackView view;
    WObject* object;
    for (s32 i = 0; i < gScene.mCues.mCount; i++) {
        if (gScene.mTracks[i].mDone) continue;
        for (s32 j = 0; j < gScene.mTracks[i].mCount; j++) {
            const SceneTime* const time = &gScene.mTracks[i].mTimes[j];
            if (!(gScene.mFrame >= time->mStart)) continue;
            if (gScene.mTracks[i].mStates[j] == SceneTrack::kOver) continue;
            const f32 seconds = (gScene.mFrame - time->mStart) / 24.0f;
            const bool ends = gScene.mFrame + dt >= time->mEnd;
            switch (gScene.mTracks[i].mStates[j]) {
            case SceneTrack::kWaits:
                if (gScene.mTracks[i].mObject != kNoObject) {
                    object = ObjectById(gScene.mTracks[i].mObject);
                    if (object) {
                        SceneTrackGet(&view, &gScene.mCues, i);
                        gScene.mTracks[i].mStates[j] = RunCue(object, 0, view, seconds, i);
                    } else {
                        gScene.mTracks[i].mDone = true;
                    }
                } else {
                    SceneTrackGet(&view, &gScene.mCues, i);
                    gScene.mTracks[i].mStates[j] = RunCue(nullptr, 0, view, seconds, i);
                }
                break;
            case 0:                 // SceneCue had nothing to do
                gScene.mTracks[i].mStates[j] = SceneTrack::kOver;
                break;
            case SceneTrack::kStarted:
                if (ends) {
                    if (gScene.mTracks[i].mObject != kNoObject) {
                        object = ObjectById(gScene.mTracks[i].mObject);
                        if (object) {
                            SceneTrackGet(&view, &gScene.mCues, i);
                            RunCue(object, 2, view, -seconds, i);
                            gScene.mTracks[i].mStates[j] = SceneTrack::kOver;
                        } else {
                            gScene.mTracks[i].mDone = true;
                        }
                    } else {
                        SceneTrackGet(&view, &gScene.mCues, i);
                        RunCue(nullptr, 2, view, -seconds, i);
                        gScene.mTracks[i].mStates[j] = SceneTrack::kOver;
                    }
                }
                break;
            case SceneTrack::kRuns:
                if (gScene.mTracks[i].mObject != kNoObject) {
                    object = ObjectById(gScene.mTracks[i].mObject);
                    if (object) {
                        SceneTrackGet(&view, &gScene.mCues, i);
                        s32 state = RunCue(object, ends ? 2 : 1, view, -seconds, i);
                        if (ends) state = SceneTrack::kOver;
                        gScene.mTracks[i].mStates[j] = state;
                    } else {
                        gScene.mTracks[i].mDone = true;
                    }
                } else {
                    SceneTrackGet(&view, &gScene.mCues, i);
                    s32 state = RunCue(nullptr, ends ? 2 : 1, view, -seconds, i);
                    if (ends) state = SceneTrack::kOver;
                    gScene.mTracks[i].mStates[j] = state;
                }
                break;
            case 4:                 // the whole track is over
                gScene.mTracks[i].mDone = true;
                break;
            }
        }
    }
}
