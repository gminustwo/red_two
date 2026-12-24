#include "Musyx/Synth.hpp"

#include "Musyx/Adsr.hpp"
#include "Musyx/DspCtrl.hpp"
#include "Musyx/Hardware.hpp"
#include "Musyx/Macro.hpp"
#include "Musyx/MidiCtrl.hpp"
#include "Musyx/Pitch.hpp"
#include "Musyx/Seq.hpp"
#include "Musyx/Service.hpp"
#include "Musyx/SoundData.hpp"
#include "Musyx/VirtualSample.hpp"
#include "Musyx/Voices.hpp"

// The middle of the synthesizer: starts sounds (macros, keymaps, layers), works out the pitch, volume and panning of the
// voices that play, and moves the master volumes.

#define CLAMP(x, low, high) ((x) > (high) ? (high) : (x) < (low) ? (low) : (x))

enum { kObjectKind = 0xC000, kObjectMacro = 0, kObjectKeymap = 0x4000, kObjectLayer = 0x8000 };
enum { kKeyFx = 0x80, kPanSurround = 0x80 };
const u32 kNone = 0xFFFFFFFF;

u32 gSynthTicks[9][16];
SynthJobs gSynthJobs[kJobSteps];
SynthInfo gSynthInfo;
SynthFader gSynthFaders[kFaders];
u8 gSynthTrackVolume[64];
void* gSynthAuxAUser[kStudios];
SoundAuxCallback gSynthAuxACallback[kStudios];
void* gSynthAuxBUser[kStudios];
SoundAuxCallback gSynthAuxBCallback[kStudios];
s32 gSynthVariables[16];
extern u8 gSynthJobStep;
extern u32 gSynthFadersActive;
extern u32 gSynthPausesActive;
extern u32 gSynthMessageCallback;

void SynthSetTempo(u32 beats, u8 midiSet, u8 section) {
    if (midiSet == 0xFF) midiSet = 8;
    gSynthTicks[midiSet][section] = (beats << 3) * 0x600 / 240;
}

u32 SynthVoiceTicks(const SynthVoice* voice) {
    return gSynthTicks[voice->mMidiSet == 0xFF ? 8 : voice->mMidiSet][voice->mSection];
}

void SynthStartPortamento(SynthVoice* voice) {
    if ((voice->mFlags & kVoiceNewKey) == 0) {
        if (voice->mPortamentoType == 1) {
            if ((voice->mFlags & kVoicePortamentoKnown) == 0) voice->mPortamentoPos = 0;
            else voice->mPortamentoPos = voice->mPortamentoTime;
        } else {
            voice->mPortamentoPos = voice->mPortamentoTime;
        }
        voice->mCurKey = voice->mLastKey << 16;
    }
    if (voice->mMidi != 0xFF) fn_8002426C(voice->mMidi, voice->mMidiSet, 1);
}

u32 SynthGlide(u8 key, u8 midi, u8 midiSet) {
    u32 i;
    u32 id = kNone;
    u32 lastId;
    SynthVoice* voice = gSynthVoice;
    SynthVoice* last;
    for (i = 0; i < gSynthInfo.mVoices; i++, voice++) {
        if (voice->mId != kNone && voice->mMidi == midi && voice->mMidiSet == midiSet &&
            (voice->mFlags & kVoicePlays) != 0 && (voice->mFlags & (kVoicePedal | kVoiceKeyOff)) != kVoiceKeyOff &&
            fn_8002546C(i)) {
            last = voice;
            voice->mCurKey = (voice->mKey << 16) + (voice->mDetune << 16) / 100;
            voice->mLastKey = voice->mKey;
            voice->mKey = key + (u8(voice->mKey) - voice->mOrgKey);
            voice->mOrgKey = key;
            voice->mDetune = 0;
            voice->mPortamentoPos = 0;
            voice->mFlags |= kVoiceNewKey;
            SynthIdsRemove(&gSynthVoice[i]);
            if (id == kNone) {
                voice->mChild = kNone;
                voice->mParent = kNone;
                id = SynthIdNew(&gSynthVoice[i], 1);
                lastId = voice->mId;
            } else {
                gSynthVoice[u8(lastId)].mChild = voice->mId;
                voice->mParent = lastId;
                lastId = voice->mId;
                SynthIdNew(&gSynthVoice[i], 0);
            }
        }
    }
    if (id != kNone) {
        SynthVoiceSetLast(last);
        fn_800241E4(last->mMidi, last->mMidiSet, last->mKey);
    }
    return id;
}

// Where the portamento is on, a key goes to the voice that is there.
static s32 TryGlide(u8 key, u8 midi, u8 midiSet) {
    if (fn_800242B0(midi, midiSet)) {
        const u32 id = SynthGlide(key & 0x7F, midi, midiSet);
        if (id != kNone) return id;
    }
    return kNone;
}

VoiceId SynthStartLayer(u16 layer, s16 priority, u8 most, u16 sound, u8 key, u8 volume, u8 pan, u8 midi, u8 midiSet,
                        u8 section, u16 step, u16 track, u8 volGroup, u8 studio, u32 itd) {
    u16 count;
    u32 id = kNone;
    u32 last;
    LayerEntry* entry = DataLayer(layer, &count);
    if (entry) {
        const u8 played = key & 0x7F;
        for (; count != 0; entry++, count--) {
            if (entry->mObject != 0xFFFF && entry->mFirstKey <= played && entry->mLastKey >= played) {
                s32 newKey = played + entry->mTranspose;
                newKey = CLAMP(newKey, 0, 0x7F);
                if ((entry->mObject & kObjectKind) == kObjectMacro) {
                    u32 same;
                    if ((same = TryGlide(newKey, midi, midiSet)) != kNone) return same;
                }
                s32 newPan;
                if ((entry->mPan & kPanSurround) == 0) {
                    s32 p = entry->mPan - 0x40;
                    p += pan;
                    newPan = p < 0 ? 0 : p > 0x7F ? 0x7F : p;
                } else {
                    newPan = kPanSurround;
                }
                const u8 newVolume = volume * entry->mVolume / 0x7F;
                priority += entry->mPriority;
                priority = CLAMP(priority, 0, 0xFF);
                switch (entry->mObject & kObjectKind) {
                case kObjectMacro:
                    if (id == kNone) {
                        last = MacroStart(entry->mObject, priority, most, sound, newKey | (key & kKeyFx), newVolume, newPan, midi,
                                           midiSet, section, step, track, 0, volGroup, studio, itd);
                        if (last != kNone) id = SynthIdMakeFirst(&gSynthVoice[u8(last)]);
                    } else {
                        const u32 next = MacroStart(entry->mObject, priority, most, sound, newKey | (key & kKeyFx), newVolume,
                                                     newPan, midi, midiSet, section, step, track, 0, volGroup, studio, itd);
                        if (next != kNone) {
                            gSynthVoice[u8(last)].mChild = next;
                            gSynthVoice[u8(next)].mParent = last;
                            last = next;
                        }
                    }
                    break;
                case kObjectKeymap:
                    if (id == kNone) {
                        last = SynthStartKeymap(entry->mObject, priority, most, sound, newKey | (key & kKeyFx), newVolume, newPan,
                                                midi, midiSet, section, step, track, 0, volGroup, studio, itd);
                        if (last != kNone) id = SynthIdMakeFirst(&gSynthVoice[u8(last)]);
                    } else {
                        const u32 next = SynthStartKeymap(entry->mObject, priority, most, sound, newKey | (key & kKeyFx), newVolume,
                                                          newPan, midi, midiSet, section, step, track, 0, volGroup, studio,
                                                          itd);
                        if (next != kNone) {
                            gSynthVoice[u8(last)].mChild = next;
                            gSynthVoice[u8(next)].mParent = last;
                            last = next;
                        }
                    }
                    break;
                }
            }
        }
    }
    return id;
}

VoiceId SynthStartKeymap(u16 keymap, s16 priority, u8 most, u16 sound, u8 key, u8 volume, u8 pan, u8 midi, u8 midiSet,
                         u8 section, u16 step, u16 track, u32 isNew, u8 volGroup, u8 studio, u32 itd) {
    KeymapEntry* keys = DataKeymap(keymap);
    if (keys) {
        const u8 played = key & 0x7F;
        if (keys[played].mObject != 0xFFFF && (keys[played].mObject & kObjectKind) != kObjectKeymap) {
            if ((keys[played].mPan & kPanSurround) == 0) {
                s32 p = keys[key].mPan - 0x40;      // the game's mistake: key can be past the last one
                p += pan;
                if (p < 0) pan = 0;
                else if (p > 0x7F) pan = 0x7F;
                else pan = p;
            } else {
                pan = kPanSurround;
            }
            s32 newKey = (key & 0x7F) + keys[played].mTranspose;
            newKey = CLAMP(newKey, 0, 0x7F);
            priority += keys[played].mPriority;
            priority = CLAMP(priority, 0, 0xFF);
            if ((keys[played].mObject & kObjectKind) == kObjectMacro) {
                if (isNew) {
                    u32 same;
                    if ((same = TryGlide(newKey, midi, midiSet)) != kNone) return same;
                }
                return MacroStart(keys[played].mObject, priority, most, sound, newKey | (key & kKeyFx), volume, pan, midi,
                                   midiSet, section, step, track, isNew, volGroup, studio, itd);
            }
            if (isNew) {
                return SynthStartLayer(keys[played].mObject, priority, most, sound, newKey | (key & kKeyFx), volume, pan,
                                       midi, midiSet, section, step, track, volGroup, studio, itd);
            }
        }
    }
    return kNone;
}

VoiceId SynthStart(u16 object, u8 priority, u8 most, u8 key, u8 volume, u8 pan, u8 midi, u8 midiSet, u8 section,
                   u16 step, u16 track, u8 volGroup, s16 priorityChange, u8 studio, u32 itd) {
    priority += priorityChange;
    priority = priority > 0xFF ? 0xFF : priority;
    switch (object & kObjectKind) {
    case kObjectMacro: {
        u32 same;
        if ((same = TryGlide(key, midi, midiSet)) != kNone) return same;
        return MacroStart(object, priority, most, object, key, volume, pan, midi, midiSet, section, step, track, 1,
                           volGroup, studio, itd);
    }
    case kObjectKeymap:
        return SynthStartKeymap(object, priority, most, object, key, volume, pan, midi, midiSet, section, step, track, 1,
                                volGroup, studio, itd);
    case kObjectLayer:
        return SynthStartLayer(object, priority, most, object, key, volume, pan, midi, midiSet, section, step, track,
                               volGroup, studio, itd);
    }
    return kNone;
}

// The pitch for a key (16.16), once the portamento and the envelope have had their say.
static inline u32 PitchFor(SynthVoice* voice, u32 now, u32 passed) {
    if (voice->mFlags & kVoiceGlides) {
        u32 old;
        const s32 left = (voice->mPortamentoTime - voice->mPortamentoPos) >> 8;
        if (left > 0) {
            old = voice->mCurKey;
            voice->mCurKey = old + s32(passed * (s32(now - old) >> 8)) / left;
            if ((old < now && voice->mCurKey < now) || (old > now && voice->mCurKey > now)) {
                now = voice->mCurKey;
                voice->mPortamentoPos += passed;
            } else {
                voice->mPortamentoPos = voice->mPortamentoTime;
            }
        }
    }
    if (voice->mFlags & kVoicePitchEnvelope) now += voice->mPitchEnvelopeRange * (voice->mPitchEnvelope.mVolume >> 16) >> 7;

    u32 pitch = PitchOfKey(now >> 16, voice->mSampleRate) << 16;
    const u32 part = now & 0xFFFF;
    if (part != 0) pitch += part * (PitchUpOne(pitch >> 16) - (pitch >> 16));
    return pitch;
}

void SynthUpdateSlow(u32 index) {
    u32 i;
    u32 passed;
    SynthVoice* voice = &gSynthVoice[index];
    if (fn_8002546C(index) || voice->mMacro) {
        passed = gSynthRealTime - voice->mSlowTime;
        voice->mSlowTime = gSynthRealTime;

        for (i = 0; i < 2; i++) {
            if (voice->mLfo[i].mPeriod != 0) {
                voice->mLfo[i].mTime += passed;
                voice->mLfo[i].mValue = fn_800250C8((voice->mLfo[i].mTime % voice->mLfo[i].mPeriod << 4) / (voice->mLfo[i].mPeriod >> 8));
                if (voice->mLfo[i].mValue != voice->mLfo[i].mLastValue) {
                    voice->mLfo[i].mLastValue = voice->mLfo[i].mValue;
                    if (voice->mLfoUsedByInput[i]) {
                        voice->mLfoUsedByInput[i] = 0;
                        voice->mMidiDirty |= 0x1FFF;
                    }
                }
            }
        }
        if (voice->mFlags & kVoiceVibrato) {
            voice->mVibratoTime += passed;
            voice->mVibratoValue = fn_800250C8((voice->mVibratoTime % voice->mVibratoPeriod << 4) / (voice->mVibratoPeriod >> 8));
        }
        if (voice->mSweepSteps[0] | voice->mSweepSteps[1]) {
            for (i = 0; i < 2; i++) {
                if (voice->mSweepSteps[i]) {
                    voice->mSweepLeft[i] -= (passed << 8) >> 4;
                    if (voice->mSweepLeft[i] <= 0) {
                        voice->mSweepLeft[i] = voice->mSweepSteps[i] << 16;
                        voice->mSweep[i] = 0;
                    } else {
                        voice->mSweep[i] += (voice->mSweepStep[i] >> 12) * ((passed << 4) >> 4);
                    }
                }
            }
        }
        for (i = 0; i < 2; i++) {
            if (voice->mPan[i] != voice->mPanTarget[i]) {
                voice->mPanTime[i] -= passed;
                if (voice->mPanTime[i] <= 0) {
                    voice->mPan[i] = voice->mPanTarget[i];
                    voice->mPanTime[i] = 0;
                } else {
                    voice->mPan[i] = voice->mPanTarget[i] - (u32(voice->mPanTime[i]) >> 8) * voice->mPanStep[i];
                    voice->mPan[i] = s32(voice->mPan[i]) < 0 ? 0 : voice->mPan[i] > 0x7F0000 ? 0x7F0000 : voice->mPan[i];
                }
                voice->mFlags |= kVoiceNewPan;
            }
        }
        if (voice->mFlags & kVoicePitchEnvelope) {
            u16 level, delta;
            if (fn_8001BCD4(&voice->mPitchEnvelope, &level, &delta)) voice->mFlags &= ~kVoicePitchEnvelope;
        }

        u32 key;
        u32 pitch;
        key = (voice->mKey << 16) + (voice->mDetune << 16) / 100;
        s32 bend;
        if (voice->mFlags & (kVoicePitchBends | kVoicePlays)) {
            if (voice->mMidi == 0xFF) goto bent;
            bend = fn_80024854(voice);
            voice->mPitchBend = bend;
        } else {
            bend = voice->mPitchBend;
        }
        if (bend != 0x2000) {
            if ((bend -= 0x2000) < 0) key += voice->mPitchBendLower * bend * 8;
            else key += voice->mPitchBendUpper * bend * 8;
        }
    bent:
        if (voice->mFlags & kVoiceVibrato) {
            const u16 wheel = fn_800248E4(voice);
            s32 range = (voice->mVibratoKeys << 8) + (voice->mVibratoCents << 8) / 100;
            if (voice->mVibratoModKeys != 0) range += voice->mVibratoModKeys * (wheel >> 7) >> 7;
            const s32 value = voice->mFlags & kVoiceVibratoByWheel ? voice->mVibratoValue * (wheel >> 7) >> 7
                                                                   : voice->mVibratoValue;
            key += range * value >> 4;
        }
        if ((voice->mFlags & kVoiceNoPortamento) == 0) {
            if (fn_80024974(voice) <= 0x1F80) {
                if (voice->mFlags & kVoiceGlides) {
                    voice->mFlags &= ~kVoiceGlides;
                    fn_8002426C(voice->mMidi, voice->mMidiSet, 0);
                }
            } else {
                if ((voice->mFlags & kVoiceGlides) == 0) SynthStartPortamento(voice);
                voice->mFlags |= kVoiceGlides;
            }
            voice->mFlags |= kVoicePortamentoKnown;
        }
        pitch = PitchFor(voice, key, passed);
        pitch += voice->mSweep[0] + voice->mSweep[1];
        fn_80025900(index, voice->mPitch = (pitch >> 16) * fn_8002489C(voice) >> 13);
        SynthAddJob(voice, kJobSlow, 15 * 0x100);
    }
    if (voice->mTimeUsedByInput) {
        voice->mTimeUsedByInput = 0;
        voice->mMidiDirty = 0x1FFF;
    }
}

void SynthUpdateFast(u32 index) {
    SynthVoice* voice = &gSynthVoice[index];
    if (fn_8002546C(index) || voice->mMacro) {
        const u32 passed = gSynthRealTime - voice->mFastTime;
        voice->mFastTime = gSynthRealTime;

        u32 changed;
        if (voice->mFlags & kVoiceFades) {
            voice->mFadeVolume += voice->mFadeStep * (passed >> 8);
            if (voice->mFadeStep < 0) {
                if (voice->mFadeTarget >= voice->mFadeVolume) {
                    voice->mFadeVolume = voice->mFadeTarget;
                    voice->mFlags &= ~kVoiceFades;
                }
            } else if (voice->mFadeTarget <= voice->mFadeVolume) {
                voice->mFadeVolume = voice->mFadeTarget;
                voice->mFlags &= ~kVoiceFades;
            }
            voice->mCurVolume = voice->mFadeVolume;
            changed = 1;
        } else {
            changed = (voice->mFlags & kVoiceNewVolume) != 0;
        }
        voice->mFlags &= ~kVoiceNewVolume;

        f32 level = gSynthFaders[voice->mVolGroup].mPauseVolume * gSynthFaders[voice->mVolGroup].mVolume *
                    gSynthFaders[voice->mIsSound ? kFaderAllSounds : kFaderAllMusic].mVolume;
        f32 volume;
        if (voice->mTrack != 0xFF) {
            volume = voice->mCurVolume * (1.0f / (127.0f * 65536.0f)) *
                     (level *= gSynthTrackVolume[voice->mTrack] * (1.0f / 127.0f));
        } else {
            volume = voice->mCurVolume * (1.0f / (127.0f * 65536.0f)) * level;
        }
        if (level != voice->mOutLevel) {
            voice->mOutLevel = level;
            changed = 1;
        }
        if (voice->mTremoloDepth | voice->mTremoloModDepth) {
            const u16 wheel = fn_800248E4(voice);
            const f32 value = 0.00012207031f * (0x2000 - (0x2000 - (s16(fn_80024ADC(voice)) - 0x2000) >> 1));
            const f32 target = 0.00024414062f * (voice->mTremoloDepth *
                                                 (1.0f - 1.4902071e-08f * (f32(wheel) * f32(0x1000 - voice->mTremoloModDepth))));
            if (voice->mTremolo < target) {
                if ((voice->mTremolo += 0.2f) > target) voice->mTremolo = target;
            } else if (voice->mTremolo > target) {
                if ((voice->mTremolo -= 0.2f) < target) voice->mTremolo = target;
            }
            volume *= 1.0f - value * (1.0f - voice->mTremolo);
            changed = 1;
        }
        if (!gSynthMono) {
            if ((voice->mFlags & kVoiceNewPan) || (voice->mMidiDirty & 6)) {
                voice->mFlags &= ~kVoiceNewPan;
                const s32 pan = voice->mPan[0] + (fn_800247C4(voice) - 0x2000) * 0x200;
                voice->mOutPan = pan < 0 ? 0 : pan > 0x7F0000 ? 0x7F0000 : pan;
                if (gSynthSurround) {
                    if ((voice->mOutSurroundPan = voice->mPan[1] + (fn_8002480C(voice) << 9)) > 0x7F0000) voice->mOutSurroundPan = 0x7F0000;
                } else {
                    voice->mOutSurroundPan = 0;
                }
                changed = 1;
            } else if (!gSynthSurround) {
                voice->mOutSurroundPan = 0;
            }
        } else {
            voice->mOutPan = 0x400000;
            voice->mOutSurroundPan = 0;
        }
        if (changed || (voice->mMidiDirty & 0xF01)) {
            volume *= 6.1038882e-05f * fn_8002477C(voice);
            const f32 auxA = 0.007874016f * voice->mReverbOffset + (6.1038882e-05f * fn_800249BC(voice) + 0.007874016f * (voice->mReverbScale * (6.1038882e-05f * (volume * fn_80024A04(voice)))));
            const f32 auxB = 6.1038882e-05f * fn_80024A4C(voice) + 6.1038882e-05f * (volume * fn_80024A94(voice));
            voice->mOutVolume = s32(32767.0f * volume);
            fn_80025A2C(index, voice->mVolumeTable, volume, voice->mOutPan, voice->mOutSurroundPan, auxA, auxB);
        }
        if (voice->mAge != 0) {
            if (s32(voice->mAge -= voice->mAgeSpeed * passed) < 0) voice->mAge = 0;
            fn_80025494(index, voice->mPriority << 24 | voice->mAge >> 15);
        }
        SynthAddJob(voice, kJobFast, (5 - fn_80025464()) << 8);
    }
    if (voice->mTimeUsedByInput) {
        voice->mTimeUsedByInput = 0;
        voice->mMidiDirty = 0x1FFF;
    }
}

void SynthUpdateKey(u32 index) {
    SynthVoice* voice = &gSynthVoice[index];
    if (fn_8002546C(index) || voice->mMacro) {
        MacroSetPedal(voice, fn_8002492C(voice) > 0x1F80);
        if (voice->mFlags & kVoiceHasSample) {
            voice->mFlags &= ~kVoiceHasSample;
            voice->mFlags |= kVoicePlays;
            fn_8002589C(index, voice->mStudio);
        }
        if ((voice->mFlags & (kVoicePedal | kVoiceEnds | kVoicePlays)) == (kVoiceEnds | kVoicePlays)) {
            voice->mFlags &= ~(kVoiceEnds | kVoicePlays);
            fn_800258D8(index);
            if (voice->mFlags & kVoicePitchEnvelope) {
                if (fn_8001BAF0(&voice->mPitchEnvelope)) voice->mFlags &= ~kVoicePitchEnvelope;
            }
        }
    }
    if (voice->mTimeUsedByInput) {
        voice->mTimeUsedByInput = 0;
        voice->mMidiDirty = 0x1FFF;
    }
}

void SynthAddJob(SynthVoice* voice, s32 kind, u32 delay) {
    SynthJob* job;
    SynthJob** list;
    const u8 slot = ((delay >> 8) + gSynthJobStep) & (kJobSteps - 1);
    SynthJobs* const jobs = &gSynthJobs[slot];
    switch (kind) {
    case kJobSlow:
        job = &voice->mSlowJob;
        if (job->mSlot != 0xFF) {
            if (job->mSlot == slot) return;
            if (job->mNext) job->mNext->mPrev = job->mPrev;
            if (job->mPrev) job->mPrev->mNext = job->mNext;
            else gSynthJobs[job->mSlot].mSlow = job->mNext;
        }
        list = &jobs->mSlow;
        break;
    case kJobFast:
        job = &voice->mFastJob;
        if (job->mSlot != 0xFF) {
            if (job->mSlot == slot) return;
            if (job->mNext) job->mNext->mPrev = job->mPrev;
            if (job->mPrev) job->mPrev->mNext = job->mNext;
            else gSynthJobs[job->mSlot].mFast = job->mNext;
        }
        list = &jobs->mFast;
        break;
    case kJobKey:
        job = &voice->mKeyJob;
        if (job->mSlot != 0xFF) return;
        list = &jobs->mKey;
        break;
    }
    job->mSlot = slot;
    if ((job->mNext = *list) != nullptr) (*list)->mPrev = job;
    job->mPrev = nullptr;
    *list = job;
}

void SynthStartJobs(SynthVoice* voice) {
    voice->mSlowTime = gSynthRealTime;
    voice->mFastTime = gSynthRealTime;
    SynthAddJob(voice, kJobSlow, 0);
    SynthAddJob(voice, kJobFast, 0);
}

void SynthUpdateNow(SynthVoice* voice) {
    SynthAddJob(voice, kJobSlow, 0);
    SynthAddJob(voice, kJobFast, 0);
}

void SynthKeyChanged(SynthVoice* voice) { SynthAddJob(voice, kJobKey, 0); }

#pragma auto_inline off
void SynthRunJobs(SynthJob** jobs, void (*update)(u32 voice)) {
    SynthJob* job;
    SynthJob* next;
    for (job = *jobs; job; job = next) {
        next = job->mNext;
        job->mSlot = 0xFF;
        if (!gSynthVoice[job->mVoice].mLocked) update(job->mVoice);
    }
    *jobs = nullptr;
}
#pragma auto_inline on

void SynthFaderDone(SynthFader* fader) {
    switch (fader->mAction) {
    case kSeqVolumeStop: SeqStop(fader->mSeq); break;
    case kSeqVolumePause: SeqPause(fader->mSeq); break;
    case 3: SeqSetTrackMute(fader->mSeq, 0, 0); break;
    }
}

static void RunStep() {
    SynthJobs* const jobs = &gSynthJobs[gSynthJobStep];
    SynthRunJobs(&jobs->mSlow, SynthUpdateSlow);
    SynthRunJobs(&jobs->mKey, SynthUpdateKey);
    SynthRunJobs(&jobs->mFast, SynthUpdateFast);
    gSynthJobStep = (gSynthJobStep + 1) & (kJobSteps - 1);
}

void SynthHandle(u32 ticks) {
    struct Aux {                    // what the callbacks get
        u16 mParameters[4];
        u8 x08_[4];
    };

    u32 studio;
    u32 i;
    SynthFader* fader;
    u32 bit;
    if (gSynthInfo.mSamples != 0) {
        MacroHandle(ticks);
        RunStep();
        if (fn_80025464() == 0) {
            if (gSynthFadersActive | gSynthPausesActive) {
                for (i = 0, bit = 1, fader = gSynthFaders; i < kFaders; i++, bit <<= 1, fader++) {
                    if (gSynthFadersActive & bit) {
                        fader->mVolume = fader->mTarget - (fader->mTarget - fader->mStart) * fader->mLeft;
                        if ((fader->mLeft -= fader->mStep) <= 0.0f) {
                            fader->mVolume = fader->mTarget;
                            SynthFaderDone(fader);
                            if ((gSynthFadersActive &= ~bit) == 0 && gSynthPausesActive == 0) break;
                        }
                    }
                    if (gSynthPausesActive & bit) {
                        fader->mPauseVolume = fader->mPauseTarget - (fader->mPauseTarget - fader->mPauseStart) * fader->mPauseLeft;
                        if ((fader->mPauseLeft -= fader->mPauseStep) <= 0.0f) {
                            fader->mPauseVolume = fader->mPauseTarget;
                            if ((gSynthPausesActive &= ~bit) == 0 && gSynthFadersActive == 0) break;
                        }
                    }
                }
            }
            for (studio = 0; studio < kStudios; studio++) {
                if (gSynthAuxAMidi[studio] != 0xFF) {
                    Aux a;
                    for (i = 0; i < 4; i++) a.mParameters[i] = fn_80024B24(studio, i, gSynthAuxAMidi[studio], gSynthAuxAMidiSet[studio]);
                    gSynthAuxACallback[studio](1, &a, gSynthAuxAUser[studio]);
                }
                if (gSynthAuxBMidi[studio] != 0xFF) {
                    Aux b;
                    for (i = 0; i < 4; i++) b.mParameters[i] = fn_80024BE0(studio, i, gSynthAuxBMidi[studio], gSynthAuxBMidiSet[studio]);
                    gSynthAuxBCallback[studio](1, &b, gSynthAuxBUser[studio]);
                }
            }
        }
        fn_80026170();
        gSynthRealTime += ticks;
    }
}

u8 SynthMostVoices(u16 sound) {
    FXEntry* fx = DataSound(sound);
    if (fx) return fx->mMostVoices;
    return 0;
}

VoiceId SynthStartFX(u16 sound, u8 volume, u8 pan, u8 studio, u32 itd) {
    u32 id = kNone;
    FXEntry* fx = DataSound(sound);
    if (fx) {
        if (volume == 0xFF) volume = fx->mVolume;
        if (pan == 0xFF) pan = fx->mPan;
        id = SynthStart(fx->mObject, fx->mPriority, fx->mMostVoices, fx->mKey | kKeyFx, volume, pan, 0xFF, 0xFF, 0, 0, 0xFF,
                   fx->mVolGroup, 0, studio, itd);
    }
    return id;
}

u32 SynthSetControl(VoiceId voice, u8 control, u8 value) {
    u32 found = 0;
    u32 id = SynthIdVoice(voice);
    while (id != kNone) {
        const u8 i = id;
        if (id == gSynthVoice[i].mId) {
            if (gSynthVoice[i].mFlags & kVoiceIsNew) fn_80023524(control, i, gSynthVoice[i].mSetupMidiSet, value);
            else fn_80023524(control, i, gSynthVoice[i].mMidiSet, value);
            id = gSynthVoice[i].mChild;
            found = 1;
        } else {
            return found;
        }
    }
    return found;
}

u32 SynthSetControl14(VoiceId voice, u8 control, u16 value) {
    u32 found = 0;
    u32 id = SynthIdVoice(voice);
    while (id != kNone) {
        const u8 i = id;
        if (id == gSynthVoice[i].mId) {
            if (gSynthVoice[i].mFlags & kVoiceIsNew) fn_80023AF4(control, i, gSynthVoice[i].mSetupMidiSet, value);
            else fn_80023AF4(control, i, gSynthVoice[i].mMidiSet, value);
            id = gSynthVoice[i].mChild;
            found = 1;
        } else {
            return found;
        }
    }
    return found;
}

void SynthCopyControls(SynthVoice* to, SynthVoice* from) {
    fn_800240C8(7, to, from);
    fn_800240C8(10, to, from);
    fn_800240C8(0x5B, to, from);
    fn_800240C8(0x80, to, from);
    fn_800240C8(0x84, to, from);
}

u32 SynthKeyOff(VoiceId voice) {
    u8 i;
    u32 found = 0;
    if (gSndActive) {
        u32 id = SynthIdVoice(voice);
        while (id != kNone) {
            i = id;
            if (id == gSynthVoice[i].mId) {
                MacroKeyOff(&gSynthVoice[i]);
                found = 1;
            }
            id = gSynthVoice[i].mChild;
        }
    }
    return found;
}

static inline void SetFader(SynthFader* fader, u8 volume, u32 time, u8 action, SeqId seq) {
    fader->mAction = action;
    fader->mSeq = seq;
    if (time != 0) {
        fader->mStart = fader->mVolume;
        fader->mTarget = volume * (1.0f / 127.0f);
        fader->mLeft = 1.0f;
        fader->mStep = 1280.0f / time;
    } else {
        fader->mVolume = fader->mTarget = volume * (1.0f / 127.0f);
        if (fader->mSeq != kNoSeq) SynthFaderDone(fader);
    }
}

void SynthVolume(u8 volume, u16 time, u8 group, u8 action, SeqId seq) {
    u8 kind;
    u32 ticks = time;
    if (time != 0) fn_800251CC(&ticks);
    switch (group) {
    case 0xFF: {
        u32 i;
        SynthFader* fader;
        for (i = 0, fader = gSynthFaders; i < kFaders; i++, fader++) {
            if (fader->mKind == SynthFader::kMusic1 || fader->mKind == SynthFader::kSounds1) {
                SetFader(fader, volume, ticks, action, kNoSeq);
                gSynthFadersActive |= 1 << i;
            }
        }
        break;
    }
    case 0xFC: {
        SynthFader* fader;
        u32 i;
        for (i = 0, fader = gSynthFaders; i < kFaders; i++, fader++) {
            if (fader->mKind == SynthFader::kMusic || fader->mKind == SynthFader::kSounds) {
                SetFader(fader, volume, ticks, action, kNoSeq);
                gSynthFadersActive |= 1 << i;
            }
        }
        break;
    }
    case 0xFA: kind = SynthFader::kMusic; goto all;
    case 0xFB: kind = SynthFader::kSounds; goto all;
    case 0xFD: kind = SynthFader::kMusic1; goto all;
    case 0xFE: kind = SynthFader::kSounds1;
    all: {
        SynthFader* fader;
        u32 i;
        for (i = 0, fader = gSynthFaders; i < kFaders; i++, fader++) {
            if (fader->mKind == kind) {
                SetFader(fader, volume, ticks, action, kNoSeq);
                gSynthFadersActive |= 1 << i;
            }
        }
        break;
    }
    default:
        SetFader(&gSynthFaders[group], volume, ticks, action, seq);
        gSynthFadersActive |= 1 << group;
        break;
    }
}

bool SynthFadesOut(u8 group) {
    if (gSynthFaders[group].mKind != SynthFader::kNoKind && (gSynthFadersActive & 1 << group) != 0 &&
        gSynthFaders[group].mStart > gSynthFaders[group].mTarget)
        return true;
    return false;
}

void SynthPauseVolume(u8 volume, u16 time, u8 group) {
    u8 kind;
    if (time == 0) time++;
    u32 ticks = time;
    fn_800251CC(&ticks);
    switch (group) {
    case 0xFF: {
        u32 i;
        SynthFader* fader;
        for (i = 0, fader = gSynthFaders; i < kFaders; i++, fader++) {
            if (gSynthFaders[i].mKind == SynthFader::kMusic1 || gSynthFaders[i].mKind == SynthFader::kSounds1) {
                fader->mPauseStart = fader->mPauseVolume;
                fader->mPauseTarget = volume * (1.0f / 127.0f);
                fader->mPauseLeft = 1.0f;
                fader->mPauseStep = 1280.0f / ticks;
                gSynthPausesActive |= 1 << i;
            }
        }
        break;
    }
    case 0xFC: {
        SynthFader* fader;
        u32 i;
        for (i = 0, fader = gSynthFaders; i < kFaders; i++, fader++) {
            if (gSynthFaders[i].mKind == SynthFader::kMusic || gSynthFaders[i].mKind == SynthFader::kSounds) {
                fader->mPauseStart = fader->mPauseVolume;
                fader->mPauseTarget = volume * (1.0f / 127.0f);
                fader->mPauseLeft = 1.0f;
                fader->mPauseStep = 1280.0f / ticks;
                gSynthPausesActive |= 1 << i;
            }
        }
        break;
    }
    case 0xFA: kind = SynthFader::kMusic; goto all;
    case 0xFB: kind = SynthFader::kSounds; goto all;
    case 0xFD: kind = SynthFader::kMusic1; goto all;
    case 0xFE: kind = SynthFader::kSounds1;
    all: {
        SynthFader* fader;
        u32 i;
        for (i = 0, fader = gSynthFaders; i < kFaders; i++, fader++) {
            if (gSynthFaders[i].mKind == kind) {
                fader->mPauseStart = fader->mPauseVolume;
                fader->mPauseTarget = volume * (1.0f / 127.0f);
                fader->mPauseLeft = 1.0f;
                fader->mPauseStep = 1280.0f / ticks;
                gSynthPausesActive |= 1 << i;
            }
        }
        break;
    }
    default:
        gSynthFaders[group].mPauseStart = gSynthFaders[group].mPauseVolume;
        gSynthFaders[group].mPauseTarget = volume * (1.0f / 127.0f);
        gSynthFaders[group].mPauseLeft = 1.0f;
        gSynthFaders[group].mPauseStep = 1280.0f / ticks;
        gSynthPausesActive |= 1 << group;
        break;
    }
}

void SynthSetGroupKind(u8 group, u8 kind) {
    if (gSndActive) gSynthFaders[group].mKind = kind;
}

u32 SynthHandleMessage(u32 message, u32 id) {
    u8 i;
    u32 result = 0;
    switch (message) {
    case 0:
        i = id;
        VirtualSampleStop(fn_80026194(i));
        if (id == gSynthVoice[i].mId) MacroSampleEnded(&gSynthVoice[i]);
        break;
    case 1: SynthVoiceKill(u8(id)); break;
    case 2: result = VirtualSampleStart(id); break;
    case 3: VirtualSampleStop(fn_80026194(u8(id))); break;
    }
    return result;
}

static void ClearJobs() {
    for (u8 k = 0; k < kJobSteps; k++) {
        gSynthJobs[k].mSlow = nullptr;
        gSynthJobs[k].mKey = nullptr;
        gSynthJobs[k].mFast = nullptr;
    }
    gSynthJobStep = 0;
}

void SynthInit(u32 mixFrequency, u32 voices) {
    gSynthRealTime = 0;
    gSynthInfo.mMixFrequency = mixFrequency;
    gSynthTicks[8][0] = 0x1800;
    gSynthMono = false;
    gSynthSurround = false;
    gSynthMessageCallback = 0;
    const u32 size = voices * sizeof(SynthVoice);
    gSynthVoice = static_cast<SynthVoice*>(fn_80026E50(size));
    fn_80005298(gSynthVoice, 0, size);
    u32 i;
    for (i = 0; i < voices; i++) {
        gSynthVoice[i].mId = kNone;
        gSynthVoice[i].mFlags = 0;
        gSynthVoice[i].mAge = 0;
        gSynthVoice[i].mPriority = 0;
        gSynthVoice[i].mMidi = 0xFF;
        gSynthVoice[i].mCurVolume = 0;
        gSynthVoice[i].mVolumeTable = 0;
        gSynthVoice[i].mReverbScale = 0x80;
        gSynthVoice[i].mReverbOffset = 0;
        gSynthVoice[i].mPan[0] = gSynthVoice[i].mPanTarget[0] = 0x400000;
        gSynthVoice[i].mPan[1] = gSynthVoice[i].mPanTarget[1] = 0;
        gSynthVoice[i].mSweep[0] = 0;
        gSynthVoice[i].mSweep[1] = 0;
        gSynthVoice[i].mSweepSteps[0] = 0;
        gSynthVoice[i].mSweepSteps[1] = 0;
        gSynthVoice[i].mLocked = 0;
        gSynthVoice[i].mVolGroup = kFaderSongs;
        gSynthVoice[i].mKeyGroup = 0;
        gSynthVoice[i].mItd = 1;
        gSynthVoice[i].mLfo[0].mPeriod = 0;
        gSynthVoice[i].mLfo[0].mValue = 0;
        gSynthVoice[i].mLfo[0].mLastValue = 0x7FFF;
        gSynthVoice[i].mLfo[1].mPeriod = 0;
        gSynthVoice[i].mLfo[1].mValue = 0;
        gSynthVoice[i].mLfo[1].mLastValue = 0x7FFF;
        gSynthVoice[i].mPortamentoPos = 100;
        gSynthVoice[i].mPortamentoType = 0;
        gSynthVoice[i].mStudio = 0;
        gSynthVoice[i].mSlowJob.mVoice = i;
        gSynthVoice[i].mSlowJob.mSlot = 0xFF;
        gSynthVoice[i].mFastJob.mVoice = i;
        gSynthVoice[i].mFastJob.mSlot = 0xFF;
        gSynthVoice[i].mKeyJob.mVoice = i;
        gSynthVoice[i].mKeyJob.mSlot = 0xFF;
    }
    for (i = 0; i < kFaders; i++) {
        gSynthFaders[i].mVolume = 0.0f;
        gSynthFaders[i].mPauseVolume = 1.0f;
        gSynthFaders[i].mKind = SynthFader::kNoKind;
    }
    gSynthFadersActive = 0;
    gSynthPausesActive = 0;
    gSynthFaders[kFaderSounds].mKind = SynthFader::kSounds1;
    for (i = 0; i < 8; i++) gSynthFaders[kFaderSongs + i].mKind = SynthFader::kMusic1;
    gSynthFaders[kFaderAllMusic].mVolume = 1.0f;
    gSynthFaders[kFaderAllSounds].mVolume = 1.0f;
    fn_80024C9C(nullptr);
    for (i = 0; i < kStudios; i++) {
        gSynthAuxACallback[i] = nullptr;
        gSynthAuxAMidi[i] = 0xFF;
        gSynthAuxBCallback[i] = nullptr;
        gSynthAuxBMidi[i] = 0xFF;
        gSynthItdDefault[i].mSounds = 0;
        gSynthItdDefault[i].mMusic = 0;
    }
    MacrosInit();
    SynthIdsInit();
    SynthVoicesInit();
    for (i = 0; i < 16; i++) gSynthVariables[i] = 0;
    SynthVoiceLastInit();
    ClearJobs();
    fn_8002548C(SynthHandleMessage);
}
