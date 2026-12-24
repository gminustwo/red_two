#include "Musyx/Emitters.hpp"

#include "Musyx/Hardware.hpp"
#include "Musyx/SndMath.hpp"
#include "Musyx/SoundData.hpp"
#include "Musyx/Synth.hpp"
#include "Musyx/Voices.hpp"
#include "System/Runtime.hpp"

enum {                              // SoundEmitter::mFlags, set here
    kEmitterIsUsed = 0x10000,       // it is in the list
    kEmitterStarts = 0x20000,       // it wants a voice
    kEmitterHasEnded = 0x40000,     // the next update removes it
    kEmitterIsPaused = 0x80000,     // it can't be heard, or has lost its voice
    kEmitterFadesIn = 0x100000
};

SoundEmitter gTempEmitter;
EmitterGroup gEmitterGroups[kMostEmitters];
EmitterStart gEmitterStarts[kMostEmitters];
EmitterRun gEmitterRuns[kMostEmitters];

u8 gEmitterWait;
SoundEmitter* gEmitters;
SoundListener* gListeners;
SoundRoom* gRooms;
SoundDoor* gDoors;
u32 gRoomStudios;
u8 gFirstRoomStudio;
u8 gRoomStudioCount;
u8 gEmitterLimits;
u8 gEmitterGroupCount;
u8 gEmitterStartCount;
u8 gEmitterRunCount;

// The squares of the distances, on average
void UpdateRoomDistances() {
    SoundListener* listener;
    SoundRoom* room;
    f32 distance;
    Vec3 away;
    u32 count = 0;
    for (listener = gListeners; listener != 0; listener = listener->mNext) {
        ++count;
    }
    if (count == 0) {
        return;
    }
    for (room = gRooms; room != 0; room = room->mNext) {
        if (room->mStudio != kNoStudio) {
            distance = 0.0f;
            for (listener = gListeners; listener != 0; listener = listener->mNext) {
                away.x = room->mPos.x - listener->mPos.x;
                away.y = room->mPos.y - listener->mPos.y;
                away.z = room->mPos.z - listener->mPos.z;
                distance += away.x * away.x + away.y * away.y + away.z * away.z;
            }
            room->mDistance = distance / f32(count);
        }
    }
}

static inline void StartRoomStudio(SoundRoom* room) {
    if (f32(room->mFade) * (1.0f / kFullFade) >= 0.5) {
        SynthStartStudio(room->mStudio, 1, 0);
    } else {
        SynthStartStudio(room->mStudio, 0, 0);
    }
}

void UpdateRooms() {
    SoundListener* listener;
    SoundRoom* farthest;
    SoundRoom* room;
    SoundRoom* other;
    SoundEmitter* emitter;
    u32 count;
    u32 i;
    u32 mask;
    f32 distance;
    f32 most;
    Vec3 away;
    bool isInside;

    UpdateRoomDistances();
    count = 0;
    for (listener = gListeners; listener != 0; listener = listener->mNext) {
        ++count;
    }
    if (count == 0) {
        return;
    }
    for (room = gRooms; room != 0; room = room->mNext) {
        if (room->mStudio == kNoStudio) {
            distance = 0.0f;
            for (listener = gListeners; listener != 0; listener = listener->mNext) {
                away.x = room->mPos.x - listener->mPos.x;
                away.y = room->mPos.y - listener->mPos.y;
                away.z = room->mPos.z - listener->mPos.z;
                distance += away.x * away.x + away.y * away.y + away.z * away.z;
            }
            distance /= f32(count);
            isInside = false;
            for (listener = gListeners; listener != 0; listener = listener->mNext) {
                if (listener->mRoom == room) {
                    isInside = true;
                    break;
                }
            }
            mask = ~(0xFFFFFFFF << gRoomStudioCount);
            if (mask != (gRoomStudios & mask)) {
                for (i = 0; i < gRoomStudioCount; ++i) {
                    if ((gRoomStudios & (1 << i)) == 0) {
                        break;
                    }
                }
                gRoomStudios |= 1 << i;
                room->mStudio = u8(i + gFirstRoomStudio);
            } else {
                // The farthest one gives its studio up, for one that is nearer or has a listener in it.
                most = -1.0f;
                for (other = gRooms; other != 0; other = other->mNext) {
                    if (other->mStudio != kNoStudio && most < other->mDistance) {
                        most = other->mDistance;
                        farthest = other;
                    }
                }
                if (!isInside && !(most > distance)) {
                    continue;
                }
                for (emitter = gEmitters; emitter != 0; emitter = emitter->mNext) {
                    if (emitter->mRoom == farthest) {
                        SynthKeyOff(emitter->mVoice);
                        emitter->mFlags |= kEmitterIsPaused;
                        emitter->mVoice = kNoVoiceId;
                    }
                }
                if (farthest->mStop != 0) {
                    farthest->mStop(farthest->mStudio);
                }
                SynthStopStudio(farthest->mStudio);
                room->mStudio = farthest->mStudio;
                farthest->mStudio = kNoStudio;
                farthest->mFlags = 0;
            }
            room->mDistance = distance;
            room->mFade = isInside ? kFullFade : 0;
            StartRoomStudio(room);
            if (room->mStart != 0) {
                room->mStart(room->mStudio, room->mUser);
            }
        } else {
            if ((room->mFlags & SoundRoom::kFadesIn) != 0) {
                room->mFade += kFadeStep;
                if (room->mFade >= kFullFade) {
                    room->mFade = kFullFade;
                    room->mFlags &= ~SoundRoom::kFadesIn;
                }
                StartRoomStudio(room);
            }
            if ((room->mFlags & SoundRoom::kFadesOut) != 0) {
                room->mFade -= kFadeStep;
                if (s32(room->mFade) >= 0) {                    // the wrong way round: this ends the fade at once
                    room->mFade = 0;
                    room->mFlags &= ~SoundRoom::kFadesOut;
                }
                StartRoomStudio(room);
            }
        }
    }
}

static inline void SetDoorVolumes(SoundDoor* door) {
    const f32 volume = door->mVolume;
    const f32 a = door->mAux * volume;
    door->mInput.mVolumeA = u8(a);
    door->mInput.mVolumeB = 0;
    door->mInput.mVolume = u8(127.0f * volume);
}

void UpdateDoors() {
    for (SoundDoor* door = gDoors; door != 0; door = door->mNext) {
        if ((door->mFlags & SoundDoor::kIsOpen) == 0) {
            if (door->mA->mStudio != kNoStudio && door->mB->mStudio != kNoStudio) {
                SetDoorVolumes(door);
                if ((door->mFlags & SoundDoor::kBackwards) != 0) {
                    door->mInput.mStudio = door->mB->mStudio;
                    SynthAddStudioInput(door->mA->mStudio, reinterpret_cast<StudioInput*>(&door->mInput));
                } else {
                    door->mInput.mStudio = door->mA->mStudio;
                    SynthAddStudioInput(door->mB->mStudio, reinterpret_cast<StudioInput*>(&door->mInput));
                }
                door->mFlags |= SoundDoor::kIsOpen;
            }
        } else if (door->mA->mStudio == kNoStudio || door->mB->mStudio == kNoStudio) {
            if ((door->mA->mStudio != kNoStudio && door->mA->mStudio == door->mStudio) ||
                (door->mB->mStudio != kNoStudio && door->mB->mStudio == door->mStudio)) {
                SynthRemoveStudioInput(door->mStudio, reinterpret_cast<StudioInput*>(&door->mInput));
            }
            door->mFlags &= ~SoundDoor::kIsOpen;
        } else {
            SetDoorVolumes(door);
        }
    }
}

// The volumes of all listeners add up, the direction is their average, and the pitch is that of the last one.
void HearEmitter(const SoundEmitter* emitter, f32* volume, f32* pitch, f32* x, f32* y, f32* z) {
    const SoundListener* listener;
    u32 count = 0;
    f32 sumZ;
    f32 sumY;
    f32 sumX;
    f32 distance;
    f32 f;
    f32 speed;
    f32 next;
    Vec3 away;
    Vec3 pos;
    Vec3 moving;
    Vec3 then;
    f32 step;

    *volume = 0.0f;
    sumX = sumY = sumZ = 0.0f;
    *pitch = 1.0f;
    for (listener = gListeners; listener != 0; listener = listener->mNext, ++count) {
        away.x = emitter->mPos.x - (listener->mPos.x + listener->mHeading.x * listener->mOffset);
        away.y = emitter->mPos.y - (listener->mPos.y + listener->mHeading.y * listener->mOffset);
        away.z = emitter->mPos.z - (listener->mPos.z + listener->mHeading.z * listener->mOffset);
        distance = Root(away.x * away.x + away.y * away.y + away.z * away.z);
        if (!(emitter->mFarthest >= distance)) {
            continue;
        }
        f = distance / emitter->mFarthest;
        if (emitter->mCurve >= 0.0f) {
            *volume += listener->mVolume *
                       (emitter->mLeast + (emitter->mVolume - emitter->mLeast) *
                                              (1.0f - ((1.0f - emitter->mCurve) * f + f * (emitter->mCurve * f))));
        } else {
            *volume += listener->mVolume *
                       (emitter->mLeast +
                        (emitter->mVolume - emitter->mLeast) *
                            (1.0f - ((1.0f + emitter->mCurve) * f -
                                     emitter->mCurve * (1.0f - (1.0f - f) * (1.0f - f)))));
        }
        if ((emitter->mFlags & kEmitterIsPaused) != 0) {
            continue;
        }
        if ((emitter->mFlags & kEmitterDoppler) != 0 || (listener->mFlags & 1) != 0) {
            moving.x = listener->mVelocity.x - emitter->mVelocity.x;
            moving.y = listener->mVelocity.y - emitter->mVelocity.y;
            moving.z = listener->mVelocity.z - emitter->mVelocity.z;
            speed = Root(moving.x * moving.x + moving.y * moving.y + moving.z * moving.z);
            if (speed > 0.0f) {
                // Whether it will be nearer a 60th of a second later
                step = 1.0f / 60.0f;
                then.x = (emitter->mPos.x + emitter->mVelocity.x * step) -
                     (listener->mPos.x + listener->mVelocity.x * step);
                then.y = (emitter->mPos.y + emitter->mVelocity.y * step) -
                     (listener->mPos.y + listener->mVelocity.y * step);
                then.z = (emitter->mPos.z + emitter->mVelocity.z * step) -
                     (listener->mPos.z + listener->mVelocity.z * step);
                next = Root(then.x * then.x + then.y * then.y + then.z * then.z);
                if (next < distance) {
                    *pitch = listener->mSoundSpeed / (listener->mSoundSpeed - speed);
                } else {
                    *pitch = listener->mSoundSpeed / (listener->mSoundSpeed + speed);
                }
            }
        }
        if (0.0f != distance) {
            salApplyMatrix(reinterpret_cast<const SndMatrix*>(listener->mMatrix), &emitter->mPos, &pos);
            if (pos.z <= 0.0f) {
                sumZ += -listener->mFront < pos.z ? -pos.z / listener->mFront : 1.0f;
            } else {
                sumZ += listener->mBack > pos.z ? -pos.z / listener->mBack : -1.0f;
            }
            if (0.0f != pos.x || 0.0f != pos.y || 0.0f != pos.z) {
                salNormalizeVector(&pos);
            }
            sumX += pos.x;
            sumY -= pos.y;
        }
    }
    if (count != 0) {
        *x = sumX / f32(count);
        *y = sumY / f32(count);
        *z = sumZ / f32(count);
    }
}

#ifdef __MWERKS__
#define BYTE(x) u8(x)
#else                               // clang's conversions stop at the type's limits
#define BYTE(x) u8(s32(x))
#endif

void SetEmitterControls(SoundEmitter* emitter, f32 volume, f32 x, f32 y, f32 z, f32 pitch) {
    const VoiceId voice = emitter->mVoice;
    u8 i;
    SoundParameter* parameter;
    u8 value;
    u16 bend;

    if ((emitter->mFlags & kEmitterFadesIn) != 0) {
        value = BYTE(127.0f * (emitter->mFade * volume));
        if (value > 127) {
            value = 127;
        }
        SynthSetControl(voice, 7, value);
    } else {
        if (BYTE(127.0f * volume) > 127) {
            value = 127;
        } else {
            value = BYTE(127.0f * volume);
        }
        SynthSetControl(voice, 7, value);
    }
    if (BYTE(64.0f * (1.0f + x)) > 127) {
        value = 127;
    } else {
        value = BYTE(64.0f * (1.0f + x));
    }
    SynthSetControl(voice, 10, value);
    if (BYTE(64.0f * (1.0f - z)) > 127) {
        value = 127;
    } else {
        value = BYTE(64.0f * (1.0f - z));
    }
    SynthSetControl(voice, kControlSpan, value);
    if (WHOLE(8192.0f * pitch) > 0x3FFF) {
        bend = 0x3FFF;
    } else {
        bend = u16(WHOLE(8192.0f * pitch));
    }
    SynthSetControl14(voice, 0x84, bend);
    if (emitter->mParameters != 0) {
        parameter = emitter->mParameters->mList;
        for (i = 0; i < emitter->mParameters->mCount; ++parameter, ++i) {
            if (parameter->mControl < 0x40 || parameter->mControl == 0x80 || parameter->mControl == 0x84) {
                SynthSetControl14(voice, parameter->mControl, parameter->mValue14);
            } else {
                SynthSetControl(voice, parameter->mControl, parameter->mValue7);
            }
        }
    }
}

void RemoveEmitter(SoundEmitter* emitter) {
    if (emitter->mNext != 0) {
        emitter->mNext->mPrev = emitter->mPrev;
    }
    if (emitter->mPrev != 0) {
        emitter->mPrev->mNext = emitter->mNext;
    } else {
        gEmitters = emitter->mNext;
    }
    emitter->mFlags &= 0xFFFF;
    if (emitter->mVoice != kNoVoiceId) {
        SynthKeyOff(emitter->mVoice);
    }
}

bool sndUpdateEmitter(SoundEmitter* emitter, const Vec3* pos, const Vec3* velocity, u8 volume, SoundRoom* room) {
    if (gSndActive != 0) {
        fn_80026DD8();
        emitter->mPos = *pos;
        emitter->mVelocity = *velocity;
        emitter->mVolume = volume / 127.0f;
        if (emitter->mLeast > emitter->mVolume) {
            emitter->mLeast = emitter->mVolume;
        }
        if (emitter->mRoom != room) {
            if (emitter->mVoice != kNoVoiceId) {
                if (room->mStudio != kNoStudio) {
                    const u32 voice = SynthIdVoice(emitter->mVoice);
                    if (voice != 0xFFFFFFFF) {
                        fn_80025DF8(voice & 0xFF, room->mStudio);
                    }
                } else {
                    SynthKeyOff(emitter->mVoice);
                    emitter->mFlags |= kEmitterIsPaused;
                    emitter->mVoice = kNoVoiceId;
                }
            }
            emitter->mRoom = room;
        }
        fn_80026DA0();
        return true;
    }
    return false;
}

bool sndCheckEmitter(const SoundEmitter* emitter) {
    if (gSndActive != 0) {
        return (emitter->mFlags & kEmitterIsUsed) != 0;
    }
    return false;
}

#ifdef __MWERKS__
#pragma bool off                     // the library is C: `!=` gives an int
#endif

static inline VoiceId StartVoice(SoundEmitter* emitter) {
    return emitter->mVoice = SynthStartFX(emitter->mSound, 0x7F, 0x40,
                                          emitter->mRoom != 0 ? emitter->mRoom->mStudio : emitter->mStudio,
                                          (emitter->mFlags & kEmitterDelay) != 0);
}

// Without an emitter the sound plays once where it is now. The result is the voice then.
VoiceId AddEmitter(SoundEmitter* emitter, const Vec3* pos, const Vec3* velocity, f32 farthest, f32 curve, u32 flags,
                   u16 sound, u32 id, u8 volume, u8 least, SoundRoom* room, SoundParameters* parameters, u8 studio) {
    SoundEmitter* e;
    f32 x, y, z, heard, pitch;

    fn_80026DD8();
    e = emitter == 0 ? &gTempEmitter : emitter;
    e->mFlags = flags;
    e->mPos = *pos;
    e->mVelocity = *velocity;
    e->mFarthest = farthest;
    e->mSound = sound;
    e->mVolume = (1.0f / 127.0f) * volume;
    e->mLeast = (1.0f / 127.0f) * least;
    e->mCurve = curve;
    e->mGroup = id;
    e->mRoom = room;
    e->mStudio = studio;
    if (emitter == 0) {
        if (e->mRoom != 0 && e->mRoom->mStudio == kNoStudio) {
            fn_80026DA0();
            return kNoVoiceId;
        }
        HearEmitter(e, &heard, &pitch, &x, &y, &z);
        if (0.0f == heard) {
            fn_80026DA0();
            return kNoVoiceId;
        }
        StartVoice(e);
        if (e->mVoice == kNoVoiceId) {
            fn_80026DA0();
            return kNoVoiceId;
        }
        SetEmitterControls(e, heard, x, y, z, pitch);
        fn_80026DA0();
        return e->mVoice;
    }
    if ((e->mNext = gEmitters) != 0) {
        gEmitters->mPrev = e;
    }
    e->mPrev = 0;
    gEmitters = e;
    e->mParameters = parameters;
    e->mVoice = kNoVoiceId;
    e->mWaited = 0;
    e->mFlags |= kEmitterIsUsed | kEmitterStarts;
    e->mMostVoices = SynthMostVoices(e->mSound);
    fn_80026DA0();
    return kNoVoiceId;
}

#ifdef __MWERKS__
#pragma bool on
#endif

VoiceId sndAddEmitter(SoundEmitter* emitter, const Vec3* pos, const Vec3* velocity, f32 farthest, f32 curve, u32 flags,
                      u16 sound, u8 volume, u8 least, u8 studio) {
    if (gSndActive != 0) {
        return AddEmitter(emitter, pos, velocity, farthest, curve, flags, sound, sound | 0x80000000, volume, least, 0,
                          0, studio);
    }
    return kNoVoiceId;
}

VoiceId sndAddEmitterPara(SoundEmitter* emitter, const Vec3* pos, const Vec3* velocity, f32 farthest, f32 curve,
                          u32 flags, u16 sound, u8 volume, u8 least, u8 studio, SoundParameters* parameters) {
    if (gSndActive != 0) {
        return AddEmitter(emitter, pos, velocity, farthest, curve, flags, sound, sound | 0x80000000, volume, least, 0,
                          parameters, studio);
    }
    return kNoVoiceId;
}

bool sndRemoveEmitter(SoundEmitter* emitter) {
    if (gSndActive != 0) {
        fn_80026DD8();
        if ((emitter->mFlags & kEmitterIsUsed) != 0) {
            RemoveEmitter(emitter);
        }
        fn_80026DA0();
        return true;
    }
    return false;
}

void fn_800222DC(void* sounds, u32 count) {
    SoundEmitter* emitter;
    SoundEmitter* next;
    const FXEntry* sound;
    u32 i;

    for (emitter = gEmitters; emitter != 0; emitter = next) {
        next = emitter->mNext;
        sound = static_cast<const FXEntry*>(sounds);
        for (i = 0; i < count; ++i, ++sound) {
            if (emitter->mSound == sound->mId) {
                sndRemoveEmitter(emitter);
                break;
            }
        }
    }
}

static inline void SetListenerMatrix(SoundListener* listener) {
    SndMatrix axes;
    salCrossProduct(&listener->mRight, &listener->mHeading, &listener->mUp);
    axes.m[0][0] = listener->mRight.x;
    axes.m[1][0] = listener->mRight.y;
    axes.m[2][0] = listener->mRight.z;
    axes.m[0][1] = listener->mUp.x;
    axes.m[1][1] = listener->mUp.y;
    axes.m[2][1] = listener->mUp.z;
    axes.m[0][2] = -listener->mHeading.x;
    axes.m[1][2] = -listener->mHeading.y;
    axes.m[2][2] = -listener->mHeading.z;
    axes.t[0] = listener->mPos.x;
    axes.t[1] = listener->mPos.y;
    axes.t[2] = listener->mPos.z;
    salInvertMatrix(reinterpret_cast<SndMatrix*>(listener->mMatrix), &axes);
}

static inline void EnterRoom(SoundRoom* room) {
    if ((room->mFlags & SoundRoom::kFadesIn) == 0 && room->mFade == 0) {
        room->mFlags |= SoundRoom::kFadesIn;
    }
}

static inline void LeaveRoom(SoundRoom* room) {
    u32 count = 0;
    SoundListener* listener;
    for (listener = gListeners; listener != 0; listener = listener->mNext) {
        if (listener->mRoom == room) {
            ++count;
        }
    }
    if (count == 1) {
        room->mFlags &= ~SoundRoom::kFadesIn;
        room->mFlags |= SoundRoom::kFadesOut;
    }
}

bool sndUpdateListener(SoundListener* listener, const Vec3* pos, const Vec3* velocity, const Vec3* heading,
                       const Vec3* up, u8 volume, SoundRoom* room) {
    if (gSndActive != 0) {
        fn_80026DD8();
        listener->mPos = *pos;
        listener->mVelocity = *velocity;
        listener->mHeading = *heading;
        listener->mUp = *up;
        SetListenerMatrix(listener);
        listener->mVolume = volume / 127.0f;
        if (room != listener->mRoom) {
            if (listener->mRoom != 0) {
                LeaveRoom(listener->mRoom);
            }
            if ((listener->mRoom = room) != 0) {
                EnterRoom(listener->mRoom);
            }
        }
        fn_80026DA0();
        return true;
    }
    return false;
}

bool sndAddListener(SoundListener* listener, const Vec3* pos, const Vec3* velocity, const Vec3* heading, const Vec3* up,
                    f32 front, f32 back, f32 soundSpeed, f32 offset, u32 flags, u8 volume, SoundRoom* room) {
    if (gSndActive != 0) {
        fn_80026DD8();
        if ((listener->mNext = gListeners) != 0) {
            gListeners->mPrev = listener;
        }
        listener->mPrev = 0;
        gListeners = listener;
        listener->mPos = *pos;
        listener->mVelocity = *velocity;
        listener->mHeading = *heading;
        listener->mUp = *up;
        listener->mFront = front;
        listener->mBack = back;
        listener->mSoundSpeed = soundSpeed;
        listener->mOffset = offset;
        SetListenerMatrix(listener);
        listener->mFlags = flags;
        listener->mVolume = volume / 127.0f;
        if ((listener->mRoom = room) != 0) {
            if ((room->mFlags & SoundRoom::kFadesIn) == 0 && room->mFade == 0) {
                room->mFlags |= SoundRoom::kFadesIn;
            }
        }
        fn_80026DA0();
        return true;
    }
    return false;
}

// Unlike AddEmitterStart it doesn't look whether there is room.
void AddEmitterRun(SoundEmitter* emitter, f32 volume) {
    s32 i;
    EmitterGroup* group;
    EmitterRun* run;
    EmitterRun* last;

    for (i = 0; i < gEmitterGroupCount; ++i) {
        if (emitter->mGroup == gEmitterGroups[i].mId) {
            break;
        }
    }
    if (i == gEmitterGroupCount) {
        gEmitterGroups[i].mStarts = 0;
        gEmitterGroups[i].mRuns = 0;
        gEmitterGroups[i].mRunCount = 0;
        gEmitterGroups[i].mId = emitter->mGroup;
        ++gEmitterGroupCount;
    }
    ++gEmitterGroups[i].mRunCount;
    last = 0;
    for (run = gEmitterGroups[i].mRuns; run != 0; run = run->mNext) {
        if (run->mVolume > volume) {
            break;
        }
        last = run;
    }
    if (last == 0) {
        gEmitterGroups[i].mRuns = &gEmitterRuns[gEmitterRunCount];
    } else {
        last->mNext = &gEmitterRuns[gEmitterRunCount];
    }
    gEmitterRuns[gEmitterRunCount].mNext = run;
    gEmitterRuns[gEmitterRunCount].mEmitter = emitter;
    gEmitterRuns[gEmitterRunCount++].mVolume = volume;
}

u32 AddEmitterStart(SoundEmitter* emitter, f32 volume, f32 x, f32 y, f32 z, f32 pitch) {
    s32 i;
    EmitterStart* start;
    EmitterStart* next;
    EmitterStart* entry;

    for (i = 0; i < gEmitterGroupCount; ++i) {
        if (emitter->mGroup == gEmitterGroups[i].mId) {
            break;
        }
    }
    if (i == gEmitterGroupCount) {
        if (gEmitterGroupCount == kMostEmitters) {
            return 0;
        }
        gEmitterGroups[i].mStarts = 0;
        gEmitterGroups[i].mRuns = 0;
        gEmitterGroups[i].mRunCount = 0;
        gEmitterGroups[i].mId = emitter->mGroup;
        ++gEmitterGroupCount;
    }
    if (gEmitterStartCount == kMostEmitters) {
        return 0;
    }
    next = gEmitterGroups[i].mStarts;
    if ((start = next) != 0) {
        // It comes after the first quieter one, not before it.
        for (; (next = start->mNext) != 0; start = next) {
            if (start->mVolume < volume) {
                break;
            }
        }
        entry = &gEmitterStarts[gEmitterStartCount];
        entry->mNext = next;
        start->mNext = entry;
    } else {
        entry = &gEmitterStarts[gEmitterStartCount];
        entry->mNext = next;
        gEmitterGroups[i].mStarts = entry;
    }
    gEmitterStarts[gEmitterStartCount].mEmitter = emitter;
    gEmitterStarts[gEmitterStartCount].mPitch = pitch;
    gEmitterStarts[gEmitterStartCount].mX = x;
    gEmitterStarts[gEmitterStartCount].mY = y;
    gEmitterStarts[gEmitterStartCount].mZ = z;
    gEmitterStarts[gEmitterStartCount++].mVolume = volume;
    return 1;
}

#ifdef __MWERKS__
#pragma bool off
#endif

void StartEmitters() {
    s32 i;
    EmitterGroup* group;
    EmitterStart* start;
    SoundEmitter* emitter;
    f32 more;

    for (i = 0; i < gEmitterGroupCount; ++i) {
        group = &gEmitterGroups[i];
        for (start = group->mStarts; start != 0; start = start->mNext) {
            if (group->mRuns != 0 &&
                (gEmitterLimits == 0 || (group->mId & 0x80000000) == 0 ||
                 group->mRunCount >= group->mStarts->mEmitter->mMostVoices)) {
                // It takes the place of the quietest one, if it is louder by enough or has been for long enough.
                more = start->mVolume - group->mRuns->mVolume;
                if (more <= 0.08f) {
                    continue;
                }
                if (more <= 0.15f) {
                    if (++start->mEmitter->mWaited < 20) {
                        continue;
                    }
                } else {
                    start->mEmitter->mWaited = 0;
                }
            }
            emitter = start->mEmitter;
            if ((emitter->mRoom != 0 && emitter->mRoom->mStudio == kNoStudio) || StartVoice(emitter) == kNoVoiceId) {
                if ((emitter->mFlags & kEmitterRestarts) == 0) {
                    emitter->mFlags |= kEmitterHasEnded;
                    emitter->mFlags &= ~kEmitterStarts;
                }
                continue;
            }
            if ((emitter->mFlags & kEmitterHardStart) == 0) {
                emitter->mFlags |= kEmitterFadesIn;
                emitter->mFade = 0.0f;
            } else {
                emitter->mFade = 1.0f;
            }
            SetEmitterControls(emitter, start->mVolume, start->mX, start->mY, start->mZ, start->mPitch);
            emitter->mFlags &= ~kEmitterStarts;
            ++group->mRunCount;
            if (group->mRuns != 0) {
                group->mRuns = group->mRuns->mNext;
            }
        }
    }
}

// Every fourth frame. An emitter that isn't continuous is not heard again after its start: its voice then gets what the one
// before it in the list got.
void fn_80022BFC() {
    SoundEmitter* emitter;
    SoundEmitter* next;
    f32 volume, x, y, z, pitch;

    if (gEmitterWait != 0) {
        --gEmitterWait;
        return;
    }
    gEmitterWait = 3;
    gEmitterGroupCount = 0;
    gEmitterStartCount = 0;
    gEmitterRunCount = 0;
    for (emitter = gEmitters; emitter != 0; emitter = next) {
        next = emitter->mNext;
        if ((emitter->mFlags & kEmitterHasEnded) != 0) {
            RemoveEmitter(emitter);
            continue;
        }
        if ((emitter->mFlags & (kEmitterStarts | kEmitterContinuous)) != 0) {
            HearEmitter(emitter, &volume, &pitch, &x, &y, &z);
        }
        if ((emitter->mFlags & kEmitterIsPaused) == 0) {
            if ((emitter->mFlags & kEmitterStarts) != 0) {
                if (0.0f == volume && (emitter->mFlags & kEmitterPauses) != 0) {
                    emitter->mFlags |= kEmitterIsPaused;
                    emitter->mFlags &= ~kEmitterStarts;
                } else if (0.0f == volume && (emitter->mFlags & kEmitterMustBeHeard) != 0) {
                    RemoveEmitter(emitter);
                    continue;
                } else if ((emitter->mFlags & kEmitterContinuous) != 0) {
                    if (AddEmitterStart(emitter, volume, x, y, z, pitch) != 0) {
                        continue;
                    }
                } else if ((emitter->mRoom != 0 && emitter->mRoom->mStudio == kNoStudio) ||
                           StartVoice(emitter) == kNoVoiceId) {
                    if ((emitter->mFlags & kEmitterRestarts) != 0) {
                        continue;
                    }
                    emitter->mFlags |= kEmitterHasEnded;
                    emitter->mFlags &= ~kEmitterStarts;
                }
            } else if ((emitter->mVoice = sndFXCheck(emitter->mVoice)) == kNoVoiceId) {
                if ((emitter->mFlags & kEmitterRestarts) != 0) {
                    emitter->mFlags |= kEmitterStarts;
                } else {
                    emitter->mFlags |= kEmitterHasEnded;
                }
            }
            if (emitter->mVoice != kNoVoiceId) {
                if ((emitter->mFlags & kEmitterContinuous) != 0) {
                    AddEmitterRun(emitter, volume);
                }
                if (0.0f == volume && (emitter->mFlags & kEmitterPauses) != 0) {
                    SynthKeyOff(emitter->mVoice);
                    emitter->mVoice = kNoVoiceId;
                    if ((emitter->mFlags & kEmitterRestarts) != 0) {
                        emitter->mFlags |= kEmitterIsPaused;
                    } else {
                        emitter->mFlags |= kEmitterHasEnded;
                    }
                } else {
                    SetEmitterControls(emitter, volume, x, y, z, pitch);
                }
            }
            if ((emitter->mFlags & kEmitterFadesIn) != 0) {
                emitter->mFade += 0.3f;
                if (emitter->mFade >= 1.0f) {
                    emitter->mFlags &= ~kEmitterFadesIn;
                }
            }
        } else if (emitter->mRoom == 0 || (emitter->mRoom != 0 && emitter->mRoom->mStudio != kNoStudio)) {
            if (0.0f != volume) {
                emitter->mFlags &= ~kEmitterIsPaused;
                emitter->mFlags |= kEmitterStarts;
            }
        }
    }
    StartEmitters();
    UpdateRooms();
    UpdateDoors();
}

void fn_80022FC8(u32 flags) {
    gEmitters = 0;
    gListeners = 0;
    gRooms = 0;
    gDoors = 0;
    gRoomStudios = 0;
    gFirstRoomStudio = 1;
    gRoomStudioCount = 3;
    gEmitterWait = 0;
    gEmitterLimits = (flags & 2) != 0;
}
