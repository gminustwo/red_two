#include "Game/Wingmen.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftSelect.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/Level.hpp"
#include "Game/ObjYWing.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Stats.hpp"
#include "Game/Voice.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

enum {
    kKindFollowsPlayer = 0x30,      // a guess: what is behind the player
    kKindWingman = 0x20
};
enum { kVTable = 0x80 };

extern const u32 lbl_7FDCD804[];    // AiWingmanMove
extern const TypeInfo lbl_800940CC; // AiGenericMovingObject
extern const TypeInfo lbl_800940D4; // AiGenericMovingFiringObject
extern const TypeInfo lbl_800940DC; // OBJsnowSpeeder
extern const TypeInfo lbl_800940E4; // OBJyWing

Wingmen gWingmen;

#define MovingFace(object) reinterpret_cast<AiMovingFace*>(object)

static inline AiWingmanMove* WingmanMoveOf(const WObject* object) {
    return static_cast<AiWingmanMove*>(static_cast<const AiMovingObject*>(object)->mMoving.mState->mMove);
}

static inline AiMovingObject* ObjectOf(const AiWingmanMove* move) { return move->mObject; }
static inline ObjectId IdOf(const WObject* object) { return object->mId; }

static inline void SetVelocity(Placement* place) {
    place->x30_.x = place->mAxis.z.x * place->x3c_;
    place->x30_.y = place->mAxis.z.y * place->x3c_;
    place->x30_.z = place->mAxis.z.z * place->x3c_;
}

// Degrees for this frame, of radians in a 60th of a second
#define DEGREES(rate, dt) (57.29578f * (59.94f * ((rate) * (dt))))

void WingmanMoveInit(AiWingmanMove* move, AiMovingObject* object, s32 xe0, u8 mode) {
    AiGenericMoveInit(move, object, xe0, mode);
    move->mFound = 0;
    move->mBankFactor = 2.0f;
    move->mCoverX = 0.0f;
    move->mCoverY = 0.0f;
    move->mCoverZ = 0.0f;
}

void WingmanMoveSetMode(AiWingmanMove* move, u8 mode) {
    if (move->mMode == AiWingmanMove::kRetreat) return;
    AiGenericMoveSetMode(move, mode);
    if (move->mMode == AiWingmanMove::kAttack) {
        WingmanSetState(move, kWingmanAttacks);
    } else if (move->mMode == AiWingmanMove::kTurn) {
        move->mStuckTime = 0.2f;
        if (move->mFormation.x < 0.0f)
            move->x60_ = -move->mMostTurn;
        else
            move->x60_ = move->mMostTurn;
    } else if (move->mMode == AiWingmanMove::kFormation) {
        move->mStuckTime = 0.0f;
        move->x60_ = 0.0f;
        WingmanSetState(move, kWingmanFollows);
    }
}

void WingmanMoveSetModeLater(AiWingmanMove* move, u8 mode, f32 seconds) {
    if (move->mMode == AiWingmanMove::kRetreat) return;
    AiGenericMoveSetModeLater(move, mode, seconds);
}

void WingmanSetState(AiWingmanMove* move, s32 state) {
    move->mState = state;
    switch (move->mState) {
    case kWingmanTurnsAway:
        move->mStuckTime = RandomFloatRange(2.0f, 3.0f);
        move->x60_ = RandomFloatRange(0.6f * move->mMostTurn, move->mMostTurn);
        {
            const f32 part = RandomFloatRange(0.0f, 1.0f);
            move->x64_ = move->x60_ * part;
            move->x60_ = move->x60_ * (1.0f - part);
        }
        if (Random() & 0x100) move->x60_ = -move->x60_;
        if (Random() & 0x100) move->x64_ = -move->x64_;
        break;
    case kWingmanSearches: move->mFound = kNoObject; break;
    case kWingmanCovers:
        move->mCoverX = 1.0f;
        move->mCoverY = 0.0f;
        move->mCoverZ = 0.0f;
        break;
    }
}

void WingmanMoveUpdate(AiWingmanMove* move, f32 dt) {
    if (0.0f != move->mModeTime) {
        move->mModeTime -= dt;
        if (move->mModeTime <= 0.0f) move->mTable->SetMode(move, move->mNextMode);
    }
    AiGenericMoveUpdate(move, dt);
}

void WingmanMoveDelete(AiWingmanMove* move) {
    WingmenRemove(&gWingmen, IdOf(ObjectOf(move)));
    AiGenericMoveDelete(move);
}

void WingmanMoveWobbleOff(AiWingmanMove* move, Placement* place) { VecSub(&place->mPos, &place->mPos, &move->mWobbleBy); }

void WingmanMoveWobbleOn(AiWingmanMove* move, Placement* place, f32* turn, f32* pitch) {
    move->mWobbleWait -= gObjectDelta;
    if (move->mWobbleWait <= 0.0f) {
        move->mWobbleWait = RandomFloatRange(2.0f, 4.0f);
        move->mWobbleTo.x = RandomFloatRange(-move->mWobbleSize, move->mWobbleSize);
        move->mWobbleTo.y = RandomFloatRange(-move->mWobbleSize, move->mWobbleSize);
        move->mWobbleTo.z = RandomFloatRange(-move->mWobbleSize, move->mWobbleSize);
    }
    if (move->mWobbleBy.x > move->mWobbleSize || move->mWobbleBy.x < -move->mWobbleSize) move->mWobbleTo.x = 0.0f;
    if (move->mWobbleBy.y > move->mWobbleSize || move->mWobbleBy.y < -move->mWobbleSize) move->mWobbleTo.y = 0.0f;
    if (move->mWobbleBy.z > move->mWobbleSize || move->mWobbleBy.z < -move->mWobbleSize) move->mWobbleTo.z = 0.0f;
    Vec3 way;
    VecSub(&way, &move->mWobbleTo, &move->mWobbleBy);
    f32 length = fn_7FC90A9C(&way);
    if (0.0f != length) {
        VecScale(&way, &way, 1.0f / length);
        VecScale(&way, &way, 0.002f);
        VecScale(&move->mWobbleSpeed, &move->mWobbleSpeed, 0.998f);
        VecAdd(&move->mWobbleSpeed, &move->mWobbleSpeed, &way);
    }
    length = fn_7FC90A9C(&move->mWobbleSpeed);
    if (0.0f != length) {
        VecScale(&move->mWobbleSpeed, &move->mWobbleSpeed, 0.015f / length);
        VecAdd(&move->mWobbleBy, &move->mWobbleBy, &move->mWobbleSpeed);
    }
    VecAdd(&place->mPos, &place->mPos, &move->mWobbleBy);
    *pitch += 0.5f * move->mWobbleSpeed.y;
    *turn += 0.3f * move->mWobbleSpeed.x;
}

f32 WingmanMoveX24(AiWingmanMove* move) { return 20.0f * move->mWobbleSpeed.z; }

bool WingmanMovePause(AiWingmanMove* move, bool pause, bool leave) {
    if (pause && !leave) {
        move->mObject->mPaused++;
    } else if (!pause) {
        volatile s16& paused = move->mObject->mPaused;
        if (paused) paused--;
    }
    return true;
}

void WingmenOpen(s32) { WingmenInit(&gWingmen); }

void WingmanFormation(AiGenericMove* self) {
    Craft* craft;
    AiWingmanMove* const move = static_cast<AiWingmanMove*>(self);
    AiFiringObject* const object = static_cast<AiFiringObject*>(move->mObject);
    Vec3 goal;
    Mtx34 m;
    Vec3 at;
    move->mWobbleSize = 0.5f;
    craft = gCraftManager.GetCraft();
    if (move->GetState() == kWingmanJoins) {
        object->mPlace.mPos.x = craft->mPlace.mPos.x - 30.0f;
        object->mPlace.mAxis.z = craft->mPlace.mAxis.z;
        object->mPlace.mAxis.y = craft->mPlace.mAxis.y;
        object->mPlace.mAxis.x = craft->mPlace.mAxis.x;
        WingmanSetState(move, kWingmanFollows);
    }
    Craft* const player = craft;
    if (player->x2d8_() || craft->WingsOpen())
        MovingFace(object)->OpenWings(0, 0.5f);
    else if (craft->x2dc_() || craft->WingsClosed())
        MovingFace(object)->CloseWings(0, 0.5f);
    AiPlaceHeading(&object->mPlace);

    // Its place, further to the side the faster the player turns
    PlacementMatrix(&craft->mPlace, &m);
    const Vec3 turn = craft->mTurn;
    f32 most = FAbs(turn.y);
    if (FAbs(turn.z) > most) most = FAbs(turn.z);
    if (most > 2.0f) most = 2.0f;
    at.z = move->mFormation.z - 5.0f * most;
    if (move->mFormation.x < 0.0f) most = -most;
    at.x = move->mFormation.x;
    if (craft->mClass == kCraftSnowspeeder)
        at.x += 2.0f * most;
    else
        at.x += 4.0f * most;
    if (craft->mClass == kCraftBWing && 1.0f != craft->WingPosition()) {
        if (at.x > 0.0f)
            at.x += 5.0f * (1.0f - craft->WingPosition());
        else
            at.x -= 9.0f * (1.0f - craft->WingPosition());
    }
    at.y = move->mFormation.y;
    if (gWingmen.GetWide() == 1) {
        at.x -= 250.0f;
        at.y += 100.0f;
        at.z -= 250.0f;
    }
    if (move->GetState() == kWingmanCovers) {
        if (move->mCoverZ > -130.0f) {
            move->mCoverZ -= 40.0f * gObjectDelta;
            if (move->mCoverZ < -130.0f) move->mCoverZ = -130.0f;
            if (move->mCoverY > -20.0f) {
                move->mCoverY -= 40.0f * gObjectDelta;
                if (move->mCoverY < -20.0f) move->mCoverY = -20.0f;
            }
        } else {
            if (0.0f != move->mCoverX) {
                move->mCoverX -= gObjectDelta;
                if (move->mCoverX < 0.0f) move->mCoverX = 0.0f;
            }
            if (move->mCoverY < 0.0f) {
                move->mCoverY += 40.0f * gObjectDelta;
                if (move->mCoverY > 0.0f) move->mCoverY = 0.0f;
            }
        }
        at.x *= move->mCoverX;
        at.y += move->mCoverY;
        at.z += move->mCoverZ;
        const f32 most = 0.5f * object->mGun.mBurstWait;
        if (object->mGun.mFireWait > most) object->mGun.mFireWait = most;
    }

    s32 lost;
    if (craft->mState != kCraftExploding)
        lost = false;
    else
        lost = true;
    if (!lost) {
        fn_7FC8F9F0(&at, &m, &at);
        goal.x = at.x;
        goal.y = at.y;
        goal.z = at.z;
    } else {
        goal.x = object->mPlace.mPos.x;
        goal.y = object->mPlace.mPos.y;
        goal.z = object->mPlace.mPos.z - 100.0f;
    }
    if (craft->IsTowing()) {
        if (object->mPlace.mPos.y < 70.0f + craft->mPlace.mPos.y) goal.y = 10.0f + object->mPlace.mPos.y;
    }
    f32 away;
    bool avoided;
    s32 what;
    f32 speed;
    f32 ahead = AiSteer(move, &object->mPlace, &goal, &away, &avoided, false, &what, 0.0f, -123.0f);
    if (what == 3) avoided = false;

    // As fast as it takes to get there
    const f32 before = object->mPlace.x3c_;
    ahead += 200.0f * move->mWobbleSpeed.z;
    f32 more = ahead - 60.0f;
    if (more < -20.0f)
        more = -20.0f;
    else if (more > 20.0f)
        more = 20.0f;
    speed = craft->mPlace.x3c_ + 2.0f * more;
    if (avoided) move->mStuckTime = 1.0f;
    if (0.0f != move->mStuckTime) {
        move->mStuckTime -= gObjectDelta;
        if (move->mStuckTime < 0.0f) move->mStuckTime = 0.0f;
        if (ahead < 70.0f) speed -= 20.0f;
    }
    if (lost) speed = 150.0f;
    if (craft->IsTowing()) speed = 100.0f;
    if (avoided) speed -= 50.0f;
    f32 least = 60.0f;
    if (craft->mPlace.x3c_ - 5.0f < least) {
        least = craft->mPlace.x3c_ - 5.0f;
        if (least < 0.0f) least = 0.0f;
    }
    if (speed < least) speed = least;
    Vec3 between;
    VecSub(&between, &craft->mPlace.mPos, &object->mPlace.mPos);
    if (fn_7FC90A9C(&between) < 3.0f) speed = 300.0f;
    if (object->mPlace.x3c_ != speed) {
        if (object->mPlace.x3c_ > speed) {
            object->mPlace.x3c_ -= move->mAcceleration;
            if (object->mPlace.x3c_ < speed) object->mPlace.x3c_ = speed;
        } else if (object->mPlace.x3c_ < speed) {
            object->mPlace.x3c_ += move->mAcceleration;
            if (object->mPlace.x3c_ > speed) object->mPlace.x3c_ = speed;
        }
    }
    SetVelocity(&object->mPlace);
    object->mTable->Move(object);
    MovingFace(object)->x78_(speed - before);
    PlacementSquare(&object->mPlace);
}

void WingmanTurn(AiGenericMove* self) {
    AiWingmanMove* const move = static_cast<AiWingmanMove*>(self);
    AiMovingObject* const object = move->mObject;
    const f32 dt = gObjectDelta;
    f32 pitch;
    f32 heading;
    f32 roll;
    object->mPlace.x3c_ = 140.0f;
    PlacementEuler(&object->mPlace, &roll, &pitch, &heading);
    PlacementRotateAxis(&object->mPlace, kAxisY, DEGREES(move->x60_, dt));
    f32 turn = move->x60_;
    f32 up = 0.0f;
    AiAvoid(move, &object->mPlace, &turn, &up, nullptr, 0.0f);
    AiBank(move, &object->mPlace, turn, roll);
    move->mStuckTime -= dt;
    if (move->mStuckTime <= 0.0f) move->mTable->SetMode(move, AiWingmanMove::kAttack);
    SetVelocity(&object->mPlace);
    object->mTable->Move(object);
    AiMovingFace* const face = MovingFace(object);
    face->Turning(turn);
    face->x78_(0.0f);
    PlacementSquare(&object->mPlace);
}

void WingmanAttack(AiGenericMove* self) {
    AiWingmanMove* const move = static_cast<AiWingmanMove*>(self);
    AiFiringObject* const object = static_cast<AiFiringObject*>(move->mObject);
    f32 dt = gObjectDelta;
    f32 pitch;
    f32 heading;
    f32 roll;
    f32 away;
    MovingFace(object)->OpenWings(0, 1.0f);
    object->mPlace.x3c_ = 120.0f;
    MovingFace(object)->x78_(0.0f);
    PlacementEuler(&object->mPlace, &roll, &pitch, &heading);
    switch (move->mState) {
    case kWingmanAttacks: {
        WObject* const target = ObjectResolve(object->mGun.mTarget.mObject);
        if (!target) {
            WingmanSetState(move, kWingmanSearches);
            break;
        }
        if (WObjectIs(target, kKindSide2Ground) && object->mPlace.mPos.y < 20.0f + target->mPlace.mPos.y &&
            gGame.mMission != kMissionHoth) {
            WingmanSetState(move, kWingmanClimbs);
            move->mStuckTime = 60.0f + target->mPlace.mPos.y;
            break;
        }
        Vec3 goal;
        Vec3 way;
        VecSub(&way, &target->mPlace.mPos, &object->mPlace.mPos);
        const f32 distance = fn_7FC8E954(way.x * way.x + way.y * way.y + way.z * way.z);
        Placement aim;
        Vec3 point;
        const Placement* from;
        if (AiSeekerPoint(&object->mGun, &point)) {
            aim = target->mPlace;
            from = &aim;
            aim.mPos = point;
        } else {
            from = &target->mPlace;
        }
        PlacementLead(from, &object->mPlace, &goal, 400.0f);
        bool avoided;
        AiSteer(move, &object->mPlace, &goal, &away, &avoided, false, nullptr, 0.0f, -123.0f);
        f32 angle;
        PlacementAngleTo(&object->mPlace, &angle, &target->mPlace.mAxis.z, kPlaneZX);
        if (distance < 90.0f + 0.0055555557f * angle * angle) WingmanSetState(move, kWingmanTurnsAway);
        break;
    }
    case kWingmanTurnsAway: {
        move->mStuckTime -= dt;
        if (move->mStuckTime <= 0.0f) WingmanSetState(move, kWingmanAttacks);
        PlacementRotateAxis(&object->mPlace, kAxisY, DEGREES(move->x60_, dt));
        move->x64_ = 0.2f * pitch;
        PlacementRotateAxis(&object->mPlace, kAxisX, DEGREES(move->x64_, dt));
        f32 turn = move->x60_;
        f32 up = move->x64_;
        AiAvoid(move, &object->mPlace, &turn, &up, nullptr, 0.0f);
        AiBank(move, &object->mPlace, turn, roll);
        MovingFace(object)->Turning(turn);
        break;
    }
    case kWingmanSearches:
        if (object->mGun.mTarget.mObject == kNoObject) {
            WObject* target = ObjectResolve(move->mFound);
            if (!target) {
                MissileTarget found;
                if (!AiSeekerNear(&object->mGun, &found)) found.mObject = kNoObject;
                move->mFound = found.mObject;
                if (move->mFound == kNoObject) {
                    move->mTable->SetMode(move, AiWingmanMove::kFormation);
                    break;
                }
                target = ObjectResolve(move->mFound);
            }
            bool avoided;
            AiSteer(move, &object->mPlace, &target->mPlace.mPos, &away, &avoided, false, nullptr, 0.0f, -123.0f);
        } else {
            move->mTable->SetMode(move, AiWingmanMove::kAttack);
        }
        break;
    case kWingmanClimbs: {
        Vec3 goal;
        Vec3 ahead;
        ahead.x = object->mPlace.mAxis.z.x;
        ahead.y = 0.0f;
        ahead.z = object->mPlace.mAxis.z.z;
        const f32 length = fn_7FC90A9C(&ahead);
        if (0.0f != length) {
            VecScale(&ahead, &ahead, 100.0f / length);
        } else {
            ahead.x = 0.0f;
            ahead.y = 0.0f;
            ahead.z = 100.0f;
        }
        goal.x = object->mPlace.mPos.x + ahead.x;
        goal.y = 50.0f + object->mPlace.mPos.y;
        goal.z = object->mPlace.mPos.z + ahead.z;
        bool avoided;
        AiSteer(move, &object->mPlace, &goal, &away, &avoided, false, nullptr, 0.0f, -123.0f);
        if (object->mPlace.mPos.y > move->mStuckTime) move->mTable->SetMode(move, AiWingmanMove::kAttack);
        break;
    }
    }
    SetVelocity(&object->mPlace);
    object->mTable->Move(object);
    PlacementSquare(&object->mPlace);
}

void WingmanRetreat(AiGenericMove* self) {
    AiWingmanMove* const move = static_cast<AiWingmanMove*>(self);
    AiMovingObject* const object = move->mObject;
    MovingFace(object)->CloseWings(0, 1.0f);
    Vec3 goal;
    goal.x = 10000.0f;
    goal.y = 100.0f;
    goal.z = 0.0f;
    f32 ahead;
    f32 away;
    bool avoided;
    ahead = AiSteer(move, &object->mPlace, &goal, &away, &avoided, false, nullptr, 0.0f, -123.0f);
    if (object->mPlace.x3c_ < 200.0f) object->mPlace.x3c_ += 0.5f * move->mAcceleration;
    SetVelocity(&object->mPlace);
    object->mTable->Move(object);
    PlacementSquare(&object->mPlace);
}

void WingmenInit(Wingmen* wingmen) {
    wingmen->mCount = 0;
    wingmen->x0d_ = 0;
    wingmen->mPaused = false;
    wingmen->mStart = LevelObjectByName("player_StartPosition");
    ObjectId* const ids = wingmen->mIds;
    ids[0] = kNoObject;
    ids[1] = kNoObject;
    wingmen->mBehind = kNoObject;
    wingmen->mSearchWait = 0.0f;
    wingmen->mWide = 0;
    wingmen->mState = 0;
    wingmen->mStateTime = 0.0f;
    wingmen->mVoiceWait = 0.0f;
}

static inline void SetTable(AiGenericMove* move, const u32* table) { reinterpret_cast<MoveFront*>(move)->mTable = table; }

static inline AiWingmanMove* NewWingmanMove() {
    AiWingmanMove* const move = static_cast<AiWingmanMove*>(MemNew(sizeof(AiWingmanMove)));
    if (move) {
        SetTable(move, lbl_7FDCD2F0);
        SetTable(move, lbl_7FDCD804);
    }
    return move;
}

void WingmenAdd(Wingmen* wingmen, AiFiringObject* object, AiGun* gun) {
    const CraftClass craft = gCraftManager.mCraft->mClass;
    object->mMoving.mState->x0c_ = kMoveFree;
    object->mMoving.mState->mMove = NewWingmanMove();
    AiWingmanMove* const move = static_cast<AiWingmanMove*>(object->mMoving.mState->mMove);
    move->mTable->Init(move, object, reinterpret_cast<s32>(gun), AiWingmanMove::kFormation);
    move->mMostTurn = 0.017453292f * 1.7f;
    move->mMostBank = 1.0f;
    move->mLowSpeed = 40.0f;
    move->mHighSpeed = 100.0f;
    move->mTurnSpeed = 80.0f;
    move->mAcceleration = 3.0f;
    move->mFlags |= kMoveAvoid;
    if (fn_8004DDF8(object, kVTable, &lbl_800940DC, &lbl_800940CC, 0)) {
        move->mFlags |= kMoveHover;
        move->mAcceleration = 4.5f;
    }
    object->mHealth = 100;
    move->mFullHealth = object->mHealth;
    if (wingmen->mRetreat) move->mTable->SetMode(move, AiWingmanMove::kRetreat);
    f32 side;
    f32 ahead;
    f32 up;
    if (craft == kCraftAWing)
        side = 11.0f;
    else if (craft == kCraftSnowspeeder)
        side = 9.0f;
    else
        side = 18.0f;
    ahead = 52.0f;
    up = 0.0f;
    if (wingmen->mIds[0] == kNoObject) {
        move->mFormation.x = -side;
        move->mFormation.y = up;
        move->mFormation.z = ahead;
        wingmen->mIds[0] = object->mId;
    } else if (wingmen->mIds[1] == kNoObject) {
        move->mFormation.x = side;
        move->mFormation.y = up;
        move->mFormation.z = ahead;
        wingmen->mIds[1] = object->mId;
    } else {
        return;
    }

    Mtx34 m;
    Vec3 at;
    fn_7FC8FF80(&m, wingmen->mStart->mAngles.x);
    fn_7FC908C0(&m, wingmen->mStart->mAngles.y);
    fn_7FC90960(&m, wingmen->mStart->mAngles.z);
    fn_7FC907C8(&m, &wingmen->mStart->mPos);
    PlacementFromScaledMatrix(&object->mPlace, &m);
    VecSubScaled(&object->mPlace.mPos, &object->mPlace.mPos, &object->mPlace.mAxis.z, 60.0f);
    m.m[0][3] = 0.0f;
    m.m[1][3] = 0.0f;
    m.m[2][3] = 0.0f;
    fn_7FC8F9F0(&at, &m, &move->mFormation);
    VecAdd(&object->mPlace.mPos, &object->mPlace.mPos, &at);
    WObjectAddKind(object, kKindWingman);
    if (wingmen->mPaused) MovingFace(object)->x44_(true, 0, 0, 0);
    wingmen->mCount++;
}

void WingmenRemove(Wingmen* wingmen, ObjectId id) {
    if (wingmen->mIds[0] == id)
        wingmen->mIds[0] = kNoObject;
    else if (wingmen->mIds[1] == id)
        wingmen->mIds[1] = kNoObject;
    wingmen->mCount--;
}

void WingmenFormUp(Wingmen* wingmen) {
    WingmenSetMode(wingmen, AiWingmanMove::kFormation);
    wingmen->mStateTime = 0.0f;
    wingmen->mState = 0;
}

void WingmenRetreat(Wingmen* wingmen) {
    wingmen->mRetreat = true;
    WingmenSetMode(wingmen, AiWingmanMove::kRetreat);
}

void WingmenAttack(Wingmen* wingmen, s32 kind) {
    for (s32 i = 0; i < Wingmen::kMost; i++) {
        AiFiringObject* const object = static_cast<AiFiringObject*>(ObjectById(wingmen->mIds[i]));
        if (object) {
            AiWingmanMove* const move = static_cast<AiWingmanMove*>(object->mMoving.mState->mMove);
            int mode = AiWingmanMove::kAttack;
            move->mTable->SetModeLater(move, mode, 0.1f * i);
            if (mode == move->GetNextMode()) {
                AiSeekerClear(&object->mGun);
                AiSeekerAddKind(&object->mGun, kind);
            }
        }
    }
}

void WingmenSetMode(Wingmen* wingmen, u8 mode) {
    for (s32 i = 0; i < Wingmen::kMost; i++) {
        WObject* const object = ObjectById(wingmen->mIds[i]);
        if (object) {
            AiWingmanMove* const move = WingmanMoveOf(object);
            move->mTable->SetMode(move, mode);
        }
    }
}

// How far the button of the lasers is pressed, or one of the sticks that fire them
static inline f32 Larger(f32 a, f32 b) { return a > b ? a : b; }
static inline f32 AxisOf(const CraftInput* input, u32 axis) {
    f32 value;
    if (axis == CraftInput::kNoAxis)
        value = 0.0f;
    else
        value = input->mAxes[axis];
    return value;
}
static inline f32 FirePressed(const CraftInput* input) {
    const f32 b = AxisOf(input, input->x114_[7]);
    const f32 a = AxisOf(input, input->x114_[6]);
    const f32 c = input->Button(input->mMasks[10]);
    return c > a ? Larger(c, b) : Larger(a, b);
}

void WingmenUpdate(Wingmen* wingmen) {
    Craft* const craft = gCraftManager.mCraft;
    if (!wingmen->mCount) return;
    if (0.0f != wingmen->mVoiceWait) {
        wingmen->mVoiceWait -= gObjectDelta;
        if (wingmen->mVoiceWait < 0.0f) wingmen->mVoiceWait = 0.0f;
    }
    s32 i;
    u8 mode;
    u8 found;
    s32 hurt;
    f32 wait;
    found = 0;
    hurt = 0;
    mode = 0;
    for (i = 0; i < Wingmen::kMost; i++) {
        AiFiringObject* const object = static_cast<AiFiringObject*>(ObjectById(wingmen->mIds[i]));
        if (!object) continue;
        const AiWingmanMove* const move = WingmanMoveOf(object);
        const s32 health = object->mHealth;
        s32 much;
        if (health < move->mFullHealth >> 2)
            much = 2;
        else if (health < move->mFullHealth >> 1)
            much = 1;
        else
            much = 0;
        if (much > hurt) hurt = much;
        mode = move->mMode;
        wait = object->mGun.mBurstWait;
        if (gGame.mMission == kMissionMaw && gGame.mMissionPart == 1 && craft->mClass != kCraftYWing) {
            if (FirePressed(craft->mInput)) {
                WObject* const bomber = static_cast<WObject*>(fn_8004DDF8(object, kVTable, &lbl_800940E4, &lbl_800940D4, 0));
                if (bomber) {
                    if (!found) {
                        ObjectSearch search;
                        ObjectId id;
                        const s32 kinds[2] = {9, kNumObjectKinds};
                        search.mHow = kSearchCone;
                        search.mNear = 10.0f;
                        search.mWidth = 1.0f;
                        search.mCosine = 0.9f;
                        Vec3 dir = craft->mPlace.mAxis.z;
                        VecScale(&dir, &dir, 0.5f);
                        dir.y = -0.8f;
                        fn_7FC90D50(&dir);
                        VecScale(&dir, &dir, 1000.0f);
                        if (ObjectsFind(&id, 1, &bomber->mPlace, &dir, &search, kinds)) {
                            found = 2;
                            ObjectById(id);
                        } else {
                            found = 1;
                        }
                    }
                    if (found == 2) ObjYWingDropBomb(bomber);
                }
            }
        }
    }
    switch (wingmen->mWide) {
    case 1: WingmenEndWide(wingmen); break;
    }
    if (mode == AiWingmanMove::kFormation) {
        if (FirePressed(craft->mInput)) {
            if (wingmen->mSearchWait > 0.5f * wait) wingmen->mSearchWait = 0.5f * wait;
        }
        wingmen->mSearchWait -= gObjectDelta;
        if (wingmen->mSearchWait <= 0.0f) {
            wingmen->mSearchWait = wait;
            Vec3 dir;
            ObjectId id;
            const s32 empire[4] = {kKindSide2Air, kKindSide2Ground, kKindSide2Third, kNumObjectKinds};
            const s32 rebels[4] = {kKindSide1Air, kKindSide1Ground, kKindSide1Third, kNumObjectKinds};
            VecScale(&dir, &craft->mPlace.mAxis.z, 1500.0f);
            ObjectSearch search;
            search.mHow = kSearchCone;
            search.mNear = 0.0f;
            search.mWidth = 1.0f;
            search.mCosine = 0.95f;
            if (ObjectsFind(&id, 1, &craft->mPlace, &dir, &search, craft->mSide == kSideEmpire ? rebels : empire)) {
                for (i = 0; i < Wingmen::kMost; i++) {
                    AiFiringObject* const object = static_cast<AiFiringObject*>(ObjectById(wingmen->mIds[i]));
                    if (object) {
                        object->mGun.mFireWait = 0.0f;
                        object->mGun.mShots = 1;
                    }
                }
                wingmen->mBehind = id;
            } else {
                wingmen->mBehind = kNoObject;
            }
        }
        WingmenUpdateState(wingmen);
    } else if (wingmen->mState) {
        wingmen->mState = 1;
        wingmen->mStateTime = 0.0f;
    }
}

void WingmenUpdateState(Wingmen* wingmen) {
    switch (wingmen->mState) {
    case 2: {
        WObject* const object = ObjectById(wingmen->mIds[wingmen->mCovers]);
        if (!object) {
            wingmen->mState = 1;
            break;
        }
        if (!WingmenIsFollowed(wingmen)) {
            wingmen->mStateTime += gObjectDelta;
            if (wingmen->mStateTime > 3.0f) {
                AiWingmanMove* const move = WingmanMoveOf(object);
                if (move->GetMode() == AiWingmanMove::kFormation) WingmanSetState(move, kWingmanFollows);
                wingmen->mState = 1;
                wingmen->mStateTime = 0.0f;
            }
        } else {
            wingmen->mStateTime = 0.0f;
        }
        break;
    }
    case 1:
        if (WingmenIsFollowed(wingmen)) {
            wingmen->mStateTime += gObjectDelta;
            if (wingmen->mStateTime > 0.5f) {
                if (s32(Random() & 0xFF) < 178) {
                    wingmen->mState = 2;
                    wingmen->mStateTime = 0.0f;
                    WObject* object;
                    if (wingmen->mCount == 2) {
                        wingmen->mCovers = RandomUpTo(1);
                        object = ObjectById(wingmen->mIds[wingmen->mCovers]);
                    } else {
                        object = ObjectById(wingmen->mIds[0]);
                        if (object) {
                            wingmen->mCovers = 0;
                        } else {
                            wingmen->mCovers = 1;
                            object = ObjectById(wingmen->mIds[1]);
                        }
                    }
                    AiWingmanMove* const move = WingmanMoveOf(object);
                    WingmanSetState(move, kWingmanCovers);
                } else {
                    wingmen->mState = 0;
                    wingmen->mStateTime = 0.0f;
                }
            }
        } else {
            wingmen->mStateTime = 0.0f;
        }
        break;
    case 0:
    default:
        wingmen->mStateTime += gObjectDelta;
        if (wingmen->mStateTime > 5.0f) {
            wingmen->mState = 1;
            wingmen->mStateTime = 0.0f;
        }
        break;
    }
}

bool WingmenIsFollowed(Wingmen*) {
    Vec3 dir;
    ObjectSearch search;
    ObjectId id;
    const s32 kinds[2] = {kKindFollowsPlayer, kNumObjectKinds};
    const Craft* const craft = gCraftManager.mCraft;
    if (craft->mSide == kSideEmpire) return false;
    VecScale(&dir, &craft->mPlace.mAxis.z, -100.0f);
    search.mHow = kSearchCone;
    search.mNear = 0.0f;
    search.mWidth = 1.0f;
    search.mCosine = 0.9f;
    return ObjectsFind(&id, 1, &craft->mPlace, &dir, &search, kinds) != 0;
}

void WingmenEndWide(Wingmen* wingmen) {
    if (wingmen->mSelect->mState == kSelectChanged) wingmen->mWide = 0;
}

void WingmenStartWide(Wingmen* wingmen, const ObjCraftSelect* select) {
    wingmen->mSelect = select;
    wingmen->mWide = 1;
}

static inline u32 WingmanFor(const Wingmen* wingmen) {
    const LevelCraftSelect* const record = static_cast<const LevelCraftSelect*>(wingmen->mSelect->mRecord);
    return record->mWingman;
}

void WingmenReplace(Wingmen* wingmen) {
    WingmenReplaceOne(wingmen, WingmanFor(wingmen), 0);
    WingmenReplaceOne(wingmen, WingmanFor(wingmen), 1);
}

static inline LevelObject* ObjectOfRef(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF || (ref >> 16 & 0xFF)) return nullptr;
    LevelObject* const object = gLevel.mData->mObjects[(ref & 0xFFFF) - 1];
    if (object->mClass == 0) return object;
    return nullptr;
}

void WingmenReplaceOne(Wingmen* wingmen, u32 number, s32 which) {
    LevelObject* const record = ObjectOfRef(number);
    if (!record) return;
    WObject* object = ObjectById(wingmen->mIds[which]);
    if (!object) return;
    const Placement place = object->mPlace;
    ObjectDelete(object);
    const ObjectId id = LevelObjectSpawn(record);
    if (id == kNoObject) return;
    object = ObjectById(id);
    object->mPlace = place;
}

void WingmenSetPaused(Wingmen* wingmen, bool paused) { wingmen->mPaused = paused; }

void WingmenAim(Wingmen* wingmen, const WObject* object, Placement* muzzle) {
    if (wingmen->mBehind == kNoObject) return;
    if (object->mId != wingmen->mIds[0] && object->mId != wingmen->mIds[1]) return;
    WObject* const target = ObjectById(wingmen->mBehind);
    if (!target) {
        wingmen->mBehind = kNoObject;
        return;
    }
    const Vec3* middle;
    Placement at;
    if (!target->mTable->GetPoint(target, 0, &at.mPos)) {
        middle = &target->mPlace.mPos;
        at.mPos = *middle;
    }
    PlacementTurnTo(muzzle, &at, 0.034906585f);
}

void WingmenEndRetreat(Wingmen* wingmen) { wingmen->mRetreat = false; }

bool WingmenHas(const Wingmen* wingmen, ObjectId id) {
    if (id == wingmen->mIds[0] || id == wingmen->mIds[1]) return true;
    return false;
}

static inline ObjectId CraftId(const Craft* craft) { return craft->mId; }
static inline s32 X36c(const Craft* craft) { return craft->x36c_; }
static inline ObjectId Shooter(const HitInfo* hit) { return hit->mShooter; }

void WingmenHit(Wingmen* wingmen, const WObject* object, const HitInfo* hit) {
    if (0.0f != wingmen->mVoiceWait) return;
    wingmen->mVoiceWait = 3.0f + RandomFloatUpTo(3.0f);
    const Craft* const craft = gCraftManager.mCraft;
    if (Shooter(hit) != CraftId(craft)) return;
    const s32 mission = gGame.mMission;
    u16 voice;
    if (mission == kMission16 || mission == kMission17) {
        const u16 voices[4] = {0x2BB, 0x33A, 0x33C, 0x340};
        voice = voices[RandomUpTo(3)];
    } else {
        const u16 first[6] = {0xA48, 0x8C2, 0xA5B, 0x917, 0x918, 0x87B};
        const u16 second[3] = {0xF5C, 0xF5E, 0xF5D};
        u8 which;
        if (wingmen->mIds[0] == object->mId)
            which = 0;
        else
            which = 1;
        if (mission == kMissionDs1 || mission == kMissionIson) {
            if (which == 1)
                voice = second[RandomUpTo(2)];
            else
                voice = first[RandomUpTo(5)];
        } else if (mission == kMissionHoth) {
            if (which == 1 && X36c(craft) != 1)
                voice = second[RandomUpTo(2)];
            else
                voice = first[RandomUpTo(5)];
        } else {
            voice = first[RandomUpTo(5)];
        }
    }
    VoiceEnqueue(voice, 64, 2);
}
