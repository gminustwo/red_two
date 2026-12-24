#include "Game/ParticleEmitter.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/CraftParts.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Random.hpp"

extern const u32 gEmitterTable[];

const s32 kEmitterKind = 7;

struct NewEmitter : NewObject {
    TABLE(NewEmitter)
    u8 xe0_[0xD4];

    NewEmitter() { SET_TABLE(gEmitterTable); }
};
CHECK_SIZEOF(NewEmitter, sizeof(ParticleEmitter));

ParticleEmitter* EmitterNew() {
    ParticleEmitter* emitter = reinterpret_cast<ParticleEmitter*>(new NewEmitter);
    EmitterInit(emitter);
    return emitter;
}

void EmitterDestroy(WObject* object) {
    ParticleEmitter* emitter = static_cast<ParticleEmitter*>(object);
    if (emitter->mFlags & 8) {
        if (emitter) emitter->mTable->Delete(emitter, 1);
    } else if (emitter->mAlive) {
        emitter->mFlags &= ~kObjectDeleting;
        emitter->mEmitFlags |= kEmitEnding;
    } else if (emitter) {
        emitter->mTable->Delete(emitter, 1);
    }
}

WObject* EmitterDelete(WObject* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, gEmitterTable);
        WObjectDelete(object, 0);
        if (how > 0) WObjectFree(object);
    }
    return object;
}

bool EmitterInit(ParticleEmitter* emitter) {
    WObjectAddKind(emitter, kEmitterKind);
    PlacementReset(&emitter->mPlace);
    emitter->mLeft = 0;
    emitter->mAlive = 0;
    emitter->mMaker = nullptr;
    emitter->mEmitFlags = 0;
    EmitterReset(emitter);
    return true;
}

void EmitterReset(ParticleEmitter* emitter) {
    emitter->mAngleXTo = emitter->mAngleXFrom = emitter->mAngleZTo = emitter->mAngleZFrom = 0.0f;
    emitter->mSpeed = emitter->mSpeedRandom = 0.0f;
    emitter->mOutwards = false;
    emitter->mBothWays = true;
    emitter->mRate = emitter->mRateRandom = emitter->mRateLoss = emitter->mRateRandomLoss = emitter->mDue = 0.0f;
    emitter->mMost = -1;
    emitter->mShape = kEmitPoint;
    emitter->mAhead = 0.0f;
    emitter->mSize = emitter->mSize2 = 1.0f;
    emitter->mSizeRandom = emitter->mSize2Random = 0.0f;
    emitter->x190_ = emitter->x194_ = emitter->x198_ = 0.0f;
    emitter->x19c_ = false;
    emitter->mLife = emitter->mLifeRandom = 0.0f;
    emitter->mData[0] = emitter->mData[1] = 0;
}

void EmitterFollow(ParticleEmitter* emitter) {
    if (emitter->mEmitFlags & kEmitFollowsModel) {
        EmitterFollowModel(emitter);
    } else if (emitter->mEmitFlags & kEmitFollowsObject) {
        WObject* object = ObjectById(emitter->mFollowed);
        if (object) {
            Mtx34 m;
            const Placement* place = &object->mPlace;
            if (!(emitter->mEmitFlags & kEmitFollowsBone)) {
                PlacementMatrix(place, &m);
                fn_7FC8F9F0(&emitter->mPlace.mPos, &m, &emitter->mLocalPos);
                emitter->mPlace.x30_ = place->x30_;
                emitter->mPlace.x3c_ = place->x3c_;
                return;
            }
            if (object->mModel == emitter->mFollowedModel) {
                PlacementMatrix(place, &m);
                ModelBoneUnscaled(&m, emitter->mFollowedModel, &m, emitter->mBone);
                fn_7FC8F9F0(&emitter->mPlace.mPos, &m, &emitter->mLocalPos);
                emitter->mPlace.x30_ = place->x30_;
                emitter->mPlace.x3c_ = place->x3c_;
                return;
            }
        }
        if (emitter->mEmitFlags & kEmitOutlives)
            EmitterDetach(emitter);
        else
            ObjectDelete(emitter);
    } else {
        emitter->mTable->Move(emitter);
    }
}

void EmitterFollowModel(ParticleEmitter* emitter) {
    if (!(emitter->mEmitFlags & kEmitFollowsModel)) return;
    WObject* object = ObjectById(emitter->mFollowed);
    if (object && object->mModel == emitter->mFollowedModel) {
        Mtx34 m;
        PlacementMatrix(&object->mPlace, &m);
        if (emitter->mBone != -1) ModelBoneUnscaled(&m, object->mModel, &m, emitter->mBone);
        fn_7FC8F9F0(&emitter->mPlace.mPos, &m, &emitter->mLocalPos);
        if (!emitter->mKeepAxes) {
            fn_7FC8FBEC(&emitter->mPlace.mAxis.y, &m, &emitter->mLocalY);
            fn_7FC8FBEC(&emitter->mPlace.mAxis.z, &m, &emitter->mLocalZ);
            fn_7FC8FC40(&emitter->mPlace.mAxis.x, &emitter->mPlace.mAxis.y, &emitter->mPlace.mAxis.z);
        }
    } else if (emitter->mEmitFlags & kEmitOutlives) {
        EmitterDetach(emitter);
    } else {
        ObjectDelete(emitter);
    }
}

void EmitterUpdate(ParticleEmitter* emitter) {
    emitter->mDelta = gObjectDelta;
    Vec3 before = emitter->mPlace.mPos;
    EmitterFollow(emitter);
    Vec3 back;
    VecSub(&back, &before, &emitter->mPlace.mPos);
    if (emitter->mEmitFlags & kEmitEnding) {
        if (emitter->mAlive == 0) ObjectDelete(emitter);
        return;
    }

    if (emitter->mMost < 0 || emitter->mAlive < emitter->mMost) {
        emitter->mDue += gObjectDelta * (emitter->mRate + RandomFloatUpTo(emitter->mRateRandom));
        if ((emitter->mRate -= emitter->mRateLoss * gObjectDelta) < 0.0f) emitter->mRate = 0.0f;
        if ((emitter->mRateRandom -= emitter->mRateRandomLoss * gObjectDelta) < 0.0f) emitter->mRateRandom = 0.0f;
    }
    int i;
    s32 count;
    f32 step, part;
    if (emitter->mDue >= 1.0f) {
        if (emitter->mLeft != 0) {
            // spread over the way it came
            count = fn_7FC8F94C(emitter->mDue);
            step = 1.0f / (1.0f + fn_7FC8F94C(emitter->mDue));
            part = step;
            for (i = 0; i < count; i++) {
                Vec3 offset;
                VecScale(&offset, &back, part);
                if (EmitterEmit(emitter, &offset, gObjectDelta * part)) emitter->mAlive++;
                if (emitter->mLeft > 0 && --emitter->mLeft == 0) {
                    emitter->mDue = 0.0f;
                    if (emitter->mEmitFlags & kEmitStays) return;
                ending:
                    if (emitter->mAlive > 0)
                        emitter->mEmitFlags |= kEmitEnding;
                    else
                        ObjectDelete(emitter);
                    return;
                }
                part += step;
            }
            emitter->mDue = fn_7FC8E9A8(emitter->mDue);
        } else {
            emitter->mDue = 0.0f;
        }
    } else if (0.0f == emitter->mRate && (emitter->mEmitFlags & kEmitOnce)) {
        goto ending;        // the game jumps into the loop, too
    }
}

void EmitterSetMaker(ParticleEmitter* emitter, ParticleMaker maker) { emitter->mMaker = maker; }

void EmitterSetFlags(ParticleEmitter* emitter, u16 set, u16 clear) {
    emitter->mEmitFlags &= ~u32(clear);
    emitter->mEmitFlags |= set;
}

static inline void AddFlags(ParticleEmitter* emitter, u32 flags) {
    const u32 now = emitter->mEmitFlags | flags;
    emitter->mEmitFlags = now;
}

bool EmitterAttach(ParticleEmitter* emitter, ObjectId object, const Placement* place, bool isLocal, bool unused) {
    const Placement* followed = ObjectPlace(object);
    if (followed) {
        AddFlags(emitter, kEmitFollowsObject);
        emitter->mFollowed = object;
        if (place) {
            Mtx34 m;
            PlacementMatrix(followed, &m);
            fn_7FC904DC(&m, &m);
            if (isLocal)
                fn_7FC8F9F0(&emitter->mLocalPos, &m, &place->mPos);
            else
                fn_7FC8FBEC(&emitter->mLocalPos, &m, &place->mPos);
        }
        EmitterFollow(emitter);
        return true;
    }
    return false;
}

bool EmitterAttachModel(ParticleEmitter* emitter, ObjectId object, s32 bone, bool alongZ, const Placement* place,
                        const Vec3* offset, bool isLocal, s32 keepAxes) {
    WObject* followed = ObjectById(object);
    if (followed) {
        if (bone != -1 && !followed->mModel) return false;
        emitter->mEmitFlags |= kEmitFollowsModel;
        emitter->mFollowed = object;
        emitter->mBone = bone;
        emitter->mFollowedModel = followed->mModel;
        emitter->mKeepAxes = keepAxes;
        Mtx34 m, inverse;
        Vec3 local;
        PlacementMatrix(&followed->mPlace, &m);
        fn_7FC904DC(&inverse, &m);
        VecZero(&emitter->mLocalPos);
        if (offset) {
            if (isLocal) {
                fn_7FC8F9F0(&local, &inverse, offset);
                VecAdd(&emitter->mLocalPos, &emitter->mLocalPos, &local);
            } else {
                VecAdd(&emitter->mLocalPos, &emitter->mLocalPos, offset);
            }
        }
        if (place) {
            emitter->mLocalY = place->mAxis.y;
            emitter->mLocalZ = place->mAxis.z;
            if (isLocal) {
                fn_7FC8FBEC(&emitter->mLocalY, &inverse, &emitter->mLocalY);
                fn_7FC8FBEC(&emitter->mLocalZ, &inverse, &emitter->mLocalZ);
                fn_7FC8F9F0(&local, &inverse, &place->mPos);
                VecAdd(&emitter->mLocalPos, &emitter->mLocalPos, &local);
            } else {
                VecAdd(&emitter->mLocalPos, &emitter->mLocalPos, &place->mPos);
            }
        } else if (!alongZ) {
            emitter->mLocalY.x = 0.0f;
            emitter->mLocalY.y = 1.0f;
            emitter->mLocalY.z = 0.0f;
            emitter->mLocalZ.x = 0.0f;
            emitter->mLocalZ.y = 0.0f;
            emitter->mLocalZ.z = 1.0f;
        } else {
            emitter->mLocalY.x = 0.0f;
            emitter->mLocalY.y = 0.0f;
            emitter->mLocalY.z = 1.0f;
            emitter->mLocalZ.x = 0.0f;
            emitter->mLocalZ.y = 1.0f;
            emitter->mLocalZ.z = 0.0f;
        }
        EmitterFollow(emitter);
        return true;
    }
    return false;
}

void EmitterDetach(ParticleEmitter* emitter) {
    emitter->mEmitFlags &= kEmitFollowsObject;
    emitter->mFollowed = kNoObject;
}

void EmitterSetPos(ParticleEmitter* emitter, const Vec3* pos) { emitter->mPlace.mPos = *pos; }

void EmitterSetAxes(ParticleEmitter* emitter, const Placement* place, f32 ahead) {
    if (place) {
        emitter->mPlace.mAxis.x = place->mAxis.x;
        emitter->mPlace.mAxis.y = place->mAxis.y;
        emitter->mPlace.mAxis.z = place->mAxis.z;
    }
    emitter->mAhead = ahead;
}

void EmitterSetPoint(ParticleEmitter* emitter) { emitter->mShape = kEmitPoint; }

void EmitterSetBox(ParticleEmitter* emitter, f32 width, f32 depth) {
    emitter->mShape = kEmitBox;
    emitter->mWidth = width;
    emitter->mDepth = depth;
}

void EmitterSetRing(ParticleEmitter* emitter, f32 to, f32 from) {
    emitter->mShape = kEmitRing;
    emitter->mRadius = from;
    emitter->mWidth = to - from;
}

void EmitterSetTube(ParticleEmitter* emitter, f32 to, f32 from, f32 length) {
    emitter->mShape = kEmitTube;
    emitter->mRadius = from;
    emitter->mWidth = to - from;
    emitter->mDepth = length;
}

f32 EmitterStart(const ParticleEmitter* emitter, Vec3* pos, Vec3* offset) {
    f32 x;
    f32 ahead = emitter->mAhead;
    f32 distance;
    switch (emitter->mShape) {
    case kEmitPoint:
        pos->x = emitter->mPlace.mPos.x + ahead * emitter->mPlace.mAxis.y.x;
        pos->y = emitter->mPlace.mPos.y + ahead * emitter->mPlace.mAxis.y.y;
        pos->z = emitter->mPlace.mPos.z + ahead * emitter->mPlace.mAxis.y.z;
        offset->x = 0.0f;
        offset->y = ahead;
        offset->z = 0.0f;
        distance = ahead;
        break;
    case kEmitBox: {
        x = RandomFloatAround(emitter->mWidth);
        const f32 z = RandomFloatAround(emitter->mDepth);
        pos->x = emitter->mPlace.mPos.x + x * emitter->mPlace.mAxis.x.x + ahead * emitter->mPlace.mAxis.y.x + z * emitter->mPlace.mAxis.z.x;
        pos->y = emitter->mPlace.mPos.y + x * emitter->mPlace.mAxis.x.y + ahead * emitter->mPlace.mAxis.y.y + z * emitter->mPlace.mAxis.z.y;
        pos->z = emitter->mPlace.mPos.z + x * emitter->mPlace.mAxis.x.z + ahead * emitter->mPlace.mAxis.y.z + z * emitter->mPlace.mAxis.z.z;
        offset->x = x;
        offset->y = ahead;
        offset->z = z;
        distance = fn_7FC90A9C(offset);
        break;
    }
    case kEmitTube:
        ahead += RandomFloatUpTo(emitter->mDepth);
        // on as a ring
    case kEmitRing: {
        x = emitter->mRadius + RandomFloatUpTo(emitter->mWidth);
        f32 z;
        const f32 side = x * fn_7FC8E3E8(RandomFloatAround(3.1415927f), &z);
        z *= x;
        offset->x = ahead * emitter->mPlace.mAxis.y.x + side * emitter->mPlace.mAxis.x.x + z * emitter->mPlace.mAxis.z.x;
        offset->y = ahead * emitter->mPlace.mAxis.y.y + side * emitter->mPlace.mAxis.x.y + z * emitter->mPlace.mAxis.z.y;
        offset->z = ahead * emitter->mPlace.mAxis.y.z + side * emitter->mPlace.mAxis.x.z + z * emitter->mPlace.mAxis.z.z;
        VecAdd(pos, &emitter->mPlace.mPos, offset);
        distance = fn_7FC90A9C(offset);
        break;
    }
    case kEmitSphere: {
        do {
            offset->x = RandomFloatAround(1.0f);
            offset->y = RandomFloatAround(1.0f);
            offset->z = RandomFloatAround(1.0f);
            distance = offset->x * offset->x + offset->y * offset->y + offset->z * offset->z;
        } while (0.0f == distance);
        distance = fn_7FC8E954(distance);
        x = (emitter->mRadius + RandomFloatUpTo(emitter->mWidth)) / distance;
        pos->x = emitter->mPlace.mPos.x + ahead * emitter->mPlace.mAxis.y.x + x * offset->x;
        pos->y = emitter->mPlace.mPos.y + ahead * emitter->mPlace.mAxis.y.y + x * offset->y;
        pos->z = emitter->mPlace.mPos.z + ahead * emitter->mPlace.mAxis.y.z + x * offset->z;
        break;
    }
    case kEmitNowhere:
        break;
    }
    return distance;
}

void EmitterAim(const ParticleEmitter* emitter, Vec3* dir, const Vec3* offset, f32 distance) {
    Vec4 turn;
    if (!emitter->mOutwards) {
        f32 x, z;
        if (emitter->mBothWays) {
            if (Random() & 1)
                x = RandomFloatRange(emitter->mAngleXFrom, emitter->mAngleXTo);
            else
                x = -RandomFloatRange(emitter->mAngleXFrom, emitter->mAngleXTo);
            if (Random() & 1)
                z = RandomFloatRange(emitter->mAngleZFrom, emitter->mAngleZTo);
            else
                z = -RandomFloatRange(emitter->mAngleZFrom, emitter->mAngleZTo);
        } else {
            x = RandomFloatRange(emitter->mAngleXFrom, emitter->mAngleXTo);
            z = RandomFloatRange(emitter->mAngleZFrom, emitter->mAngleZTo);
        }
        Vec4 turnZ;
        fn_7FC8EC8C(&turn, &emitter->mPlace.mAxis.x, x);
        fn_7FC8EC8C(&turnZ, &emitter->mPlace.mAxis.z, z);
        fn_7FC8EE7C(&turn, &turn, &turnZ);
        fn_7FC8E9E0(dir, &emitter->mPlace.mAxis.y, &turn);
    } else {
        Vec3 axis;
        fn_7FC8FC40(&axis, &emitter->mPlace.mAxis.y, offset);
        if (VecLengthSq(&axis) > 0.0f) {
            fn_7FC8EAD4(&turn, &axis, RandomFloatRange(emitter->mAngleXFrom, emitter->mAngleXTo));
            fn_7FC8E9E0(dir, &emitter->mPlace.mAxis.y, &turn);
        } else {
            *dir = emitter->mPlace.mAxis.y;
        }
    }
}

void EmitterSetRate(ParticleEmitter* emitter, s32 count, s32 most, f32 rate, f32 random, f32 loss, f32 randomLoss) {
    if (rate <= 0.0f) rate = 1e37f;             // all at once
    emitter->mRate = rate;
    emitter->mRateRandom = random;
    emitter->mRateLoss = loss;
    emitter->mRateRandomLoss = randomLoss;
    emitter->mDue = 0.0f;
    emitter->mMost = most;
    emitter->mLeft = count;
}

void EmitterSetRateLoss(ParticleEmitter* emitter, f32 loss, f32 randomLoss) {
    emitter->mRateLoss = loss;
    emitter->mRateRandomLoss = randomLoss;
}

void EmitterSetAngles(ParticleEmitter* emitter, f32 xFrom, f32 xTo, f32 zFrom, f32 zTo) {
    emitter->mAngleXFrom = xFrom;
    emitter->mAngleXTo = xTo;
    emitter->mAngleZFrom = zFrom;
    emitter->mAngleZTo = zTo;
    emitter->mOutwards = false;
}

void EmitterSetBothWays(ParticleEmitter* emitter, bool both) { emitter->mBothWays = both; }

void EmitterSetOutwards(ParticleEmitter* emitter, f32 from, f32 to) {
    emitter->mAngleXFrom = from;
    emitter->mAngleXTo = to;
    emitter->mAngleZTo = 0.0f;
    emitter->mAngleZFrom = 0.0f;
    emitter->mOutwards = true;
}

void EmitterSetSpeed(ParticleEmitter* emitter, f32 speed, f32 random) {
    emitter->mSpeed = speed;
    emitter->mSpeedRandom = random;
}

void EmitterSetSizes(ParticleEmitter* emitter, f32 size, f32 random, f32 size2, f32 random2) {
    emitter->mSize = size;
    emitter->mSizeRandom = random;
    emitter->mSize2 = size2;
    emitter->mSize2Random = random2;
}

void EmitterSetLife(ParticleEmitter* emitter, f32 life, f32 random) {
    emitter->mLife = life;
    if (life <= 0.0f) emitter->mLife = 0.0001f;
    emitter->mLifeRandom = random;
    if (random < 0.0f) emitter->mLifeRandom = 0.0f;
}

void EmitterSetExtra(ParticleEmitter* emitter, const Vec4* extra) {
    if (extra) {
        emitter->mEmitFlags |= kEmitExtra;
        emitter->mExtra = *extra;
    } else {
        emitter->mEmitFlags &= ~kEmitExtra;
    }
}

bool EmitterEmit(ParticleEmitter* emitter, const Vec3* offset, f32 dt) {
    NewParticle particle;
    particle.mEmitter = emitter;
    particle.mDistance = EmitterStart(emitter, &particle.mPos, &particle.mOffset);
    if (offset) VecAdd(&particle.mPos, &particle.mPos, offset);
    if (!(emitter->mEmitFlags & kEmitNoDir)) {
        EmitterAim(emitter, &particle.mDir, &particle.mOffset, particle.mDistance);
        if (!(emitter->mEmitFlags & kEmitDirOnly)) {
            const f32 speed = emitter->mSpeed + RandomFloatUpTo(emitter->mSpeedRandom);
            VecScale(&particle.mDir, &particle.mDir, speed);
            particle.mSpeed = speed;
        }
    }
    if (!(emitter->mEmitFlags & kEmitNoLife)) particle.mLife = emitter->mLife + RandomFloatUpTo(emitter->mLifeRandom);
    if (!(emitter->mEmitFlags & kEmitNoSize)) {
        particle.mSize = emitter->mSize + RandomFloatUpTo(emitter->mSizeRandom);
        particle.mSize2 = emitter->mSize2 + RandomFloatUpTo(emitter->mSize2Random);
    }
    if (emitter->mEmitFlags & kEmitExtra)
        particle.mExtra = &emitter->mExtra;
    else
        particle.mExtra = nullptr;
    particle.mData[0] = emitter->mData[0];
    particle.mData[1] = emitter->mData[1];
    return emitter->mMaker(&particle, dt);
}

void EmitterRun(ParticleEmitter* emitter, f32 seconds, f32 step) {
    const f32 delta = gObjectDelta;
    gObjectDelta = step;
    while (seconds > 0.0f) {
        emitter->mTable->Update(emitter);
        seconds -= step;
    }
    gObjectDelta = delta;
}
