#include "Game/Sounds.hpp"

#include "Engine/Math.hpp"
#include "Game/CameraView.hpp"
#include "Game/Atmosphere.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/Game.hpp"
#include "Game/Listener.hpp"
#include "Game/Music.hpp"
#include "Game/Progress.hpp"
#include "Game/SoundGroups.hpp"
#include "Game/SoundPool.hpp"
#include "Game/Stats.hpp"
#include "Game/Voice.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/WObject.hpp"
#include "System/Random.hpp"

SoundEntry* gSoundTable;
u8 gCommentary;
SoundListener gListener;
Camera gEar;

extern SoundEntry kSoundTable[];
extern const u32 kTurretSounds[4][3];   // by the distance
extern const u16 kCommentaries[];       // for VoiceEnqueue, by the mission

void SoundTableSet() { gSoundTable = kSoundTable; }

void SoundsUpdate(f32 dt) {
    CameraGet(&gEar);
    ListenerUpdate();
    SoundPoolUpdate();
    AtmosphereUpdate(dt);
    VolumeUpdate(dt);
    MusicUpdate(dt);
}

s32 fn_7FD50AFC(const HitInfo* hit) {
    if (hit->mWhere) {
        bool mine = false;
        if (gCraftManager.mCraft && hit->mShooter == gCraftManager.mCraft->GetId()) mine = true;
        Placement place;
        place.mPos = hit->mWhere->mSpot;
        switch (hit->mWhere->mWhat) {
        case 0: {
            const WObject* object = ObjectById(hit->mWhere->mObject);
            if (object)
                place.x30_ = object->mPlace.x30_;
            else
                VecZero(&place.x30_);
            fn_7FD512F8(mine ? 0x1B1 : 0x1B2, &place, false);
            break;
        }
        case 1:
            VecZero(&place.x30_);
            fn_7FD512F8(mine ? 0x1B3 : 0x1B4, &place, false);
            break;
        case 2:
            VecZero(&place.x30_);
            fn_7FD512F8(mine ? 0x1B7 : 0x1B8, &place, false);
            break;
        case 3:
            VecZero(&place.x30_);
            fn_7FD512F8(mine ? 0x1B3 : 0x1B4, &place, false);
            break;
        case 4:
            VecZero(&place.x30_);
            fn_7FD512F8(mine ? 0x1B5 : 0x1B6, &place, false);
            break;
        }
    }
    return -1;
}

void fn_7FD50CD8(const HitInfo* hit, s32) { fn_7FD50AFC(hit); }

static inline void PlayNearOrFar(const Placement* place, u32 sound, s32 nearSound) {
    Vec3 way;
    VecSub(&way, &place->mPos, &gEar.mPlace.mPos);
    const f32 distanceSq = VecLengthSq(&way);
    if (distanceSq > 202500.0f) {
        fn_7FD512F8(sound, place, false);
    } else if (nearSound == 0xFFFF || distanceSq > 22500.0f) {
    pooled:
        if (0.0f != place->x3c_)
            fn_7FD4EA9C(sound, place, true, PooledSound::kMoves, 2);
        else
            fn_7FD4EA9C(sound, place, true, 0, 2);
    } else {
        if (gSoundTable[nearSound].mSound == 0xFFFF) goto pooled;
        fn_7FD5123C(nearSound, 0x40);
    }
}

void fn_7FD50CF8(const Placement* place, u32 sound, s32 nearSound) { PlayNearOrFar(place, sound, nearSound); }

void fn_7FD50E00(const Vec3* pos, s32 sound, s32 nearSound) {
    Placement place;
    place.mPos = *pos;
    VecZero(&place.x30_);
    PlayNearOrFar(&place, sound, nearSound);
}

void fn_7FD50F2C(const Placement* place, u32 sound, s32 nearSound) {
    const u32 kind = SoundMissionKind();
    if (nearSound != 0xFFFF) nearSound += kind;
    PlayNearOrFar(place, sound + kind, nearSound);
}

u32 fn_7FD51068(const Placement* place) {
    static const f32 kDistances[] = {150.0f, 400.0f};
    const u32 voice = fn_7FD4ED5C(place, 3, kTurretSounds[Random() & 3], kDistances);
    if (voice != kNoVoiceId && gGame.mMission == kMissionDs1 && gGame.mMissionPart == 2 && place->mPos.y < 0.0f) {
        Vec3 way;
        VecSub(&way, &place->mPos, &gEar.mPlace.mPos);
        VecAddScaled(&way, &gEar.mPlace.mPos, &gEar.mPlace.mAxis.z, fn_7FC90A9C(&way));
        fn_7FD51370(0x132, &way, true);
    }
    return voice;
}

void CommentaryStart() {
    if (!gCommentary && !gMusicOff && (gGame.mMode == 0 || gGame.mMode == 4) && gProgress.mUnlocks & 0x100) {
        const u32 voice = kCommentaries[gGame.mMission];
        if (voice != 0xFFFF) {
            VoiceEnqueue(voice, 0x40, 6);
            gCommentary = true;
        }
    }
}

bool CommentaryRuns() { return gCommentary; }

u32 fn_7FD5123C(u32 sound, u8 pan) {
    if (gSoundTable[sound].mSound != 0xFFFF)
        return sndFXStartEx(gSoundTable[sound].mSound, gSoundTable[sound].mVolume, pan, 0);
    return kNoVoiceId;
}

u32 SoundPlayPanned(u32 sound, u8 pan, u8 span, u8 volume) {
    if (gSoundTable[sound].mSound != 0xFFFF)
        return sndFXStartPara(gSoundTable[sound].mSound, gSoundTable[sound].mVolume, pan, 0, 2, kControlSpan, span,
                              kControlVolume, volume << 7);
    return kNoVoiceId;
}

u32 fn_7FD512F8(u32 sound, const Placement* place, bool noDelay) {
    if (gSoundTable[sound].mSound != 0xFFFF)
        return sndAddEmitter(nullptr, &place->mPos, &place->x30_, gSoundTable[sound].mFarthest, gSoundTable[sound].mCurve,
                             noDelay ? 0 : kEmitterDelay, gSoundTable[sound].mSound, gSoundTable[sound].mVolume,
                             gSoundTable[sound].mLeast, 0);
    return kNoVoiceId;
}

u32 fn_7FD51370(u32 sound, const Vec3* pos, bool noDelay) {
    Placement place;
    place.mPos = *pos;
    VecZero(&place.x30_);
    return fn_7FD512F8(sound, &place, noDelay);
}

u32 fn_7FD51418(u32 sound, const Placement* place, bool noDelay) {
    return fn_7FD512F8(sound + SoundMissionKind(), place, noDelay);
}

u32 SoundMissionKind() {
    switch (gGame.mMission) {
    case kMissionRazor:
    case kMissionAsteroids:
        return 1;
    case kMissionKothlis:
    case kMissionEndor:
        return 2;
    }
    return 0;
}
