#pragma once

#include "Game/WObject.hpp"
#include "types.h"

// While the player holds the button for it, the camera looks back at what flies behind the craft (view 11). This picks it.
struct ChaserView {
    bool mOn;
    f32 mTime;              // +0x04: seconds since the camera turned to it
    ObjectId mObject;       // +0x08
    ObjectId mLast;         // +0x0C: not picked again
    f32 mWait;              // +0x10: seconds until the next look around
    f32 mMinTime;           // +0x14: these come from the craft's data (Craft's function at 7FC3020C)
    f32 mStayTime;          // +0x18: more seconds to stay with one, 0 for none
    f32 mFindRange;         // +0x1C
    f32 mKeepRange;         // +0x20: to stay with it
    f32 mFindAngle;         // +0x24: degrees from straight behind
    f32 mKeepAngle;         // +0x28

    ChaserView();           // 7FC2D858
    ~ChaserView();

    void Stop() {
        mOn = false;
        mObject = kNoObject;
    }
    void Start(ObjectId object) {
        mOn = true;
        mObject = object;
        mLast = kNoObject;
    }
    bool IsOn() const { return mOn; }
    bool IsWaiting() const { return mWait > 0.0f; }
    f32 GetTime() const { return mTime; }
    f32 GetWait() const { return mWait; }
    f32 GetMinTime() const { return mMinTime; }
    f32 GetStayTime() const { return mStayTime; }
    ObjectId GetObject() const { return mObject; }
    ObjectId GetLast() const { return mLast; }
    bool HasObject() const { return mObject != kNoObject; }
    f32 GetFindRange() const { return mFindRange; }
    f32 GetKeepRange() const { return mKeepRange; }
    f32 GetFindAngle() const { return mFindAngle; }
    f32 GetKeepAngle() const { return mKeepAngle; }
    void SetFindRange(f32 range) { mFindRange = range; }
    void SetKeepRange(f32 range) { mKeepRange = range; }
    void SetFindAngle(f32 angle) { mFindAngle = angle; }
    void SetKeepAngle(f32 angle) { mKeepAngle = angle; }
    void SetMinTime(f32 time) { mMinTime = time; }
    void SetStayTime(f32 time) { mStayTime = time; }
};
CHECK_SIZEOF(ChaserView, 0x2C);

ChaserView* fn_7FC2D888(ChaserView* view, s16 kind);    // the destructor
void ChaserViewReset(ChaserView* view);
bool ChaserViewSees(ChaserView* view, ObjectId id, f32 range, f32 angle);
ObjectId ChaserViewFind(ChaserView* view);              // kNoObject for none
void ChaserViewEnd(ChaserView* view);
void ChaserViewUpdate(ChaserView* view, f32 dt);
