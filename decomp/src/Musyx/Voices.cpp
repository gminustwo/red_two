#include "Musyx/Voices.hpp"

#include "Musyx/Hardware.hpp"
#include "Musyx/Macro.hpp"
#include "Musyx/Stream.hpp"

#pragma bool off                        // MusyX was C: a comparison is an int

enum { kNoVoice = 0xFF, kNoPriority = 0xFFFF };
const u32 kNoId = 0xFFFFFFFF;

struct VoiceNode {                              // voices of the same priority
    u8 mPrev;
    u8 mNext;
    u16 mUsed;
};

struct PriorityNode {                           // priorities that voices have, the lowest first
    u16 mNext;
    u16 mPrev;
};

struct FreeNode {
    u8 mPrev;
    u8 mNext;
    u16 mFree;
};

SynthIdNode sIds[128];
u8 sLastOfChannel[8][16];
u8 sLastOfSound[64];
VoiceNode sNodes[64];
u8 sFirstOfPriority[256];
PriorityNode sPriorities[256];
FreeNode sFreeVoices[64];

u32 sNextId;
SynthIdNode* sFirstId;
SynthIdNode* sFreeId;
u16 sFirstPriority;
u8 sMusicVoices;
u8 sSoundVoices;
u8 sLastFree;
u8 sFirstFree;

void SynthIdsInit() {
    sFreeId = sIds;
    sNextId = 0;
    sFirstId = nullptr;
    u32 i;
    SynthIdNode* last = nullptr;
    for (i = 0; i < 128; i++) {
        sIds[i].mPrev = last;
        if (last) last->mNext = &sIds[i];
        last = &sIds[i];
    }
    last->mNext = nullptr;
}

SynthIdNode* SynthIdFind(u32 id) {
    SynthIdNode* node = sFirstId;
    while (node) {
        if (node->mId == id) return node;
        if (node->mId > id) break;
        node = node->mNext;
    }
    return nullptr;
}

#define FREE_ID(node)                            \
    if ((node)->mPrev) {                         \
        (node)->mPrev->mNext = (node)->mNext;    \
    } else {                                     \
        sFirstId = (node)->mNext;                \
    }                                            \
    if ((node)->mNext) {                         \
        (node)->mNext->mPrev = (node)->mPrev;    \
    }                                            \
    (node)->mNext = sFreeId;                     \
    if (sFreeId) {                               \
        sFreeId->mPrev = (node);                 \
    }                                            \
    (node)->mPrev = nullptr;                     \
    sFreeId = (node);                            \
    (node) = nullptr

void SynthIdsRemove(SynthVoice* voice) {
    if (voice->mId == kNoId) return;
    SynthVoiceResetLast(voice);
    if (voice->mParent != kNoId) {
        gSynthVoice[u8(voice->mParent)].mChild = voice->mChild;
        if (voice->mChild != kNoId) gSynthVoice[u8(voice->mChild)].mParent = voice->mParent;
        FREE_ID(voice->mIdNode);
    } else if (voice->mChild != kNoId) {
        voice->mIdNode->mVoice = voice->mChild;
        gSynthVoice[u8(voice->mChild)].mParent = kNoId;
        gSynthVoice[u8(voice->mChild)].mFirstIdNode = voice->mFirstIdNode;
        if (voice->mIdNode != voice->mFirstIdNode) {
            FREE_ID(voice->mIdNode);
        }
        voice->mIdNode = nullptr;
        voice->mFirstIdNode = nullptr;
    } else if (voice->mIdNode != voice->mFirstIdNode) {
        FREE_ID(voice->mIdNode);
        FREE_ID(voice->mFirstIdNode);
    } else {
        FREE_ID(voice->mIdNode);
        voice->mFirstIdNode = nullptr;
    }
}

u32 SynthIdMakeFirst(SynthVoice* voice) {
    voice->mFirstIdNode = voice->mIdNode;
    return voice->mIdNode->mId;
}

static inline u32 NextId() {
    u32 id;
    do {
        id = sNextId++;
    } while (id == kNoId);
    return id;
}

u32 SynthIdNew(SynthVoice* voice, u32 isFirst) {
    u32 id = NextId();
    SynthIdNode* after;
    SynthIdNode* before = nullptr;
    after = sFirstId;
    while (after) {
        if (after->mId > id) break;
        if (after->mId == id) id = NextId();
        before = after;
        after = after->mNext;
    }
    SynthIdNode* node;
    if (!(node = sFreeId)) return kNoId;
    if ((sFreeId = sFreeId->mNext) != nullptr) sFreeId->mPrev = nullptr;
    if (!before) {
        sFirstId = node;
    } else {
        before->mNext = node;
    }
    node->mPrev = before;
    if ((node->mNext = after) != nullptr) after->mPrev = node;
    node->mId = id;
    node->mVoice = voice->mId;
    voice->mFirstIdNode = isFirst ? node : nullptr;
    voice->mIdNode = node;
    return isFirst ? id : voice->mId;
}

u32 SynthIdVoice(u32 id) {
    if (id != kNoId) {
        SynthIdNode* node = SynthIdFind(id);
        if (node) return node->mVoice;
    }
    return kNoId;
}

void SynthVoiceNoPriority(SynthVoice* voice) {
    VoiceNode* const node = &sNodes[u8(voice->mId)];
    if (node->mUsed != 1) return;
    if (node->mPrev != kNoVoice) {
        sNodes[node->mPrev].mNext = node->mNext;
    } else {
        sFirstOfPriority[voice->mPriority] = node->mNext;
    }
    if (node->mNext != kNoVoice) {
        sNodes[node->mNext].mPrev = node->mPrev;
    } else if (node->mPrev == kNoVoice) {
        PriorityNode* const priority = &sPriorities[voice->mPriority];
        if (priority->mPrev != kNoPriority) {
            sPriorities[priority->mPrev].mNext = priority->mNext;
        } else {
            sFirstPriority = priority->mNext;
        }
        if (priority->mNext != kNoPriority) sPriorities[priority->mNext].mPrev = priority->mPrev;
    }
    node->mUsed = 0;
}

static inline void TellPriority(u32 age, u32 priority, u32 id) {
    fn_80025494(id & 0xFF, priority << 24 | age >> 15);
}

void SynthVoiceSetPriority(SynthVoice* voice, u8 priority) {
    const u8 number = voice->mId;
    VoiceNode* const node = &sNodes[number];
    if (node->mUsed == 1) {
        if (voice->mPriority == priority) return;
        SynthVoiceNoPriority(voice);
    }
    node->mUsed = 1;
    node->mPrev = kNoVoice;
    if ((node->mNext = sFirstOfPriority[priority]) != kNoVoice) {
        sNodes[sFirstOfPriority[priority]].mPrev = number;
    } else if (sFirstPriority != kNoPriority) {
        if (priority >= sFirstPriority) {
            u16 last;
            u16 i = sFirstPriority;
            while (i != kNoPriority) {
                if (i > priority) break;
                last = i;
                i = sPriorities[i].mNext;
            }
            sPriorities[last].mNext = priority;
            sPriorities[priority].mPrev = last;
            sPriorities[priority].mNext = i;
            if (i != kNoPriority) sPriorities[i].mPrev = priority;
        } else {
            sPriorities[priority].mNext = sFirstPriority;
            sPriorities[priority].mPrev = kNoPriority;
            sPriorities[sFirstPriority].mPrev = priority;
            sFirstPriority = priority;
        }
    } else {
        sPriorities[priority].mNext = kNoPriority;
        sPriorities[priority].mPrev = kNoPriority;
        sFirstPriority = priority;
    }
    sFirstOfPriority[priority] = number;
    voice->mPriority = priority;
    TellPriority(voice->mAge, priority, voice->mId);
}

u32 SynthVoiceAllocate(u8 priority, u8 most, u16 sound, u8 isSound) {
    if (lbl_800964A0) goto none;
    u16 at;
    s32 i;
    s32 count;
    s32 found;
    u32 sameKind;               // the voices for this kind are used up: only one of its own will do
    if (isSound) {
        sameKind = sSoundVoices >= gSynthInfo.mMaxSounds && gSynthInfo.mVoices > gSynthInfo.mMaxSounds;
        if (gSynthInfo.mMaxSounds <= most) goto any;
    } else {
        sameKind = sMusicVoices >= gSynthInfo.mMaxMusic && gSynthInfo.mVoices > gSynthInfo.mMaxMusic;
        if (gSynthInfo.mMaxMusic <= most) goto any;
    }
    {
        count = 0;
        found = -1;
        for (at = sFirstPriority; at != kNoPriority && priority >= at && found == -1; at = sPriorities[at].mNext) {
            for (i = sFirstOfPriority[at]; i != kNoVoice; i = sNodes[i].mNext) {
                if (gSynthVoice[i].mLocked || gSynthVoice[i].mSound != sound) continue;
                count++;
                if (sameKind && gSynthVoice[i].mIsSound != isSound) continue;
                if (gSynthVoice[i].mFlags & kVoiceIsNew) continue;
                if (found != -1) {
                    if (gSynthVoice[i].mAge < gSynthVoice[found].mAge) found = i;
                } else {
                    found = i;
                }
            }
        }
        if (count >= most) goto take;
        for (; at != kNoPriority && count < most; at = sPriorities[at].mNext) {
            for (i = sFirstOfPriority[at]; i != kNoVoice; i = sNodes[i].mNext) {
                if (!gSynthVoice[i].mLocked && gSynthVoice[i].mSound == sound) count++;
            }
        }
        if (count >= most) goto take;
    }
any:
    found = -1;
    if (sFirstFree != kNoVoice && !sameKind) {
        found = sFirstFree;
    } else {
        if (priority < sFirstPriority) return kNoId;
        for (at = sFirstPriority; at != kNoPriority && priority >= at && found == -1; at = sPriorities[at].mNext) {
            for (i = sFirstOfPriority[at]; i != kNoVoice; i = sNodes[i].mNext) {
                if (gSynthVoice[i].mLocked) continue;
                if (sameKind && gSynthVoice[i].mIsSound != isSound) continue;
                if (gSynthVoice[i].mFlags & kVoiceIsNew) continue;
                if (found != -1) {
                    if (gSynthVoice[found].mAge > gSynthVoice[i].mAge) found = i;
                } else {
                    found = i;
                }
            }
        }
        if (found == -1) return kNoId;
    }
    if (gSynthVoice[found].mPriority > priority) goto none;
take:
    if (found != -1) {
        if (sFreeVoices[found].mFree == 1) {
            FreeNode* const node = &sFreeVoices[found];
            if ((i = node->mPrev) != kNoVoice) {
                sFreeVoices[i].mNext = node->mNext;
            } else {
                sFirstFree = node->mNext;
            }
            if ((i = node->mNext) != kNoVoice) sFreeVoices[i].mPrev = node->mPrev;
            if (found == sLastFree) sLastFree = node->mPrev;
            node->mFree = 0;
        } else if (gSynthVoice[found].mIsSound) {
            sSoundVoices--;
        } else {
            sMusicVoices--;
        }
        if (isSound) {
            sSoundVoices++;
        } else {
            sMusicVoices++;
        }
        return found;
    }
none:
    return kNoId;
}

void SynthVoiceFree(SynthVoice* voice) {
    MacroDeactivate(voice, kVoiceStopped);
    SynthVoiceNoPriority(voice);
    voice->mMacro = nullptr;
    voice->mPriority = 0;
    const u32 number = u8(voice->mId);
    FreeNode* const node = &sFreeVoices[number];
    if (node->mFree == 0) {
        node->mFree = 1;
        if (sFirstFree != kNoVoice) {
            node->mNext = kNoVoice;
            node->mPrev = sLastFree;
            sFreeVoices[sLastFree].mNext = number;
        } else {
            node->mNext = kNoVoice;
            node->mPrev = kNoVoice;
            sFirstFree = number;
        }
        sLastFree = number;
        if (voice->mIsSound) {
            sSoundVoices--;
        } else {
            sMusicVoices--;
        }
    }
    voice->mId = kNoId;
}

static inline void InitFree() {
    u32 i;
    for (i = 0; i < gSynthInfo.mVoices; i++) {
        sFreeVoices[i].mPrev = i - 1;
        sFreeVoices[i].mNext = i + 1;
        sFreeVoices[i].mFree = 1;
    }
    sFreeVoices[0].mPrev = kNoVoice;
    sFreeVoices[gSynthInfo.mVoices - 1].mNext = kNoVoice;
    sFirstFree = 0;
    sLastFree = gSynthInfo.mVoices - 1;
}

static inline void InitNodes() {
    for (u32 i = 0; i < gSynthInfo.mVoices; i++) sNodes[i].mUsed = 0;
}

void SynthVoicesInit() {
    u32 i;
    InitFree();
    InitNodes();
    for (i = 0; i < 256; i++) sFirstOfPriority[i] = kNoVoice;
    sFirstPriority = kNoPriority;
    sSoundVoices = 0;
    sMusicVoices = 0;
}

u32 SynthVoiceLock(u8 priority) {
    const u32 number = SynthVoiceAllocate(priority, 0xFF, 0xFFFF, 1);
    if (number != kNoId) {
        gSynthVoice[number].mLocked = 1;
        gSynthVoice[number].mIsSound = 1;
        SynthIdsRemove(&gSynthVoice[number]);
        gSynthVoice[number].mId = number | 0xFFFFFF00;
        if (fn_8002546C(number)) fn_80025654(number);
        MacroDeactivate(&gSynthVoice[number], kVoiceStopped);
        gSynthVoice[number].mMacro = nullptr;
        SynthVoiceSetPriority(&gSynthVoice[number], priority);
    }
    return number;
}

void SynthVoiceUnlock(u32 number) {
    if (number == kNoId) return;
    if (fn_8002546C(number)) fn_80025654(number);
    gSynthVoice[number].mId = number;
    SynthVoiceFree(&gSynthVoice[number]);
    gSynthVoice[number].mLocked = 0;
}

void SynthVoiceKill(u32 number) {
    SynthVoice* const voice = &gSynthVoice[number];
    if (voice->mMacro) {
        SynthIdsRemove(voice);
        voice->mFlags &= ~(kVoiceSounds | kVoiceIsNew);
        voice->mAge = 0;
        SynthVoiceFree(voice);
    }
    if (voice->mLocked) StreamKill(number);
    fn_80025654(number);
}

s32 SynthVoiceKillId(u32 id) {
    s32 result = -1;
    if (gSndActive) {
        u32 next;
        for (id = SynthIdVoice(id); id != kNoId; id = next) {
            const u32 number = u8(id);
            next = gSynthVoice[number].mChild;
            if (id == gSynthVoice[number].mId) {
                SynthVoiceKill(number);
                result = 0;
            }
        }
    }
    return result;
}

void SynthVoicesKillMacros(const u16* macros) {
    u32 i;
    for (i = 0; i < gSynthInfo.mVoices; i++) {
        if (!gSynthVoice[i].mMacro && !gSynthVoice[i].mLocked) SynthVoiceKill(i);
    }
    while (*macros != 0xFFFF) {
        if (*macros & 0x8000) {
            for (u16 id = *macros & 0x3FFF; id <= macros[1]; id++) {
                for (i = 0; i < gSynthInfo.mVoices; i++) {
                    if (gSynthVoice[i].mMacro && id == gSynthVoice[i].mMacroId) SynthVoiceKill(i);
                }
            }
            macros += 2;
        } else {
            for (i = 0; i < gSynthInfo.mVoices; i++) {
                if (gSynthVoice[i].mMacro && *macros == gSynthVoice[i].mMacroId) SynthVoiceKill(i);
            }
            macros++;
        }
    }
}

u32 SynthVoiceIsLast(const SynthVoice* voice) {
    if (voice->mId != kNoId && voice->mMidi != 0xFF) {
        const u8 number = voice->mId;
        if (voice->mMidiSet == 0xFF) {
            if (sLastOfSound[number] == number) return 1;
        } else {
            if (number == sLastOfChannel[voice->mMidiSet][voice->mMidi]) return 1;
        }
    }
    return 0;
}

void SynthVoiceSetLast(const SynthVoice* voice) {
    if (voice->mId != kNoId && voice->mMidi != 0xFF) {
        const u8 number = voice->mId;
        if (voice->mMidiSet == 0xFF) {
            sLastOfSound[number] = number;
        } else {
            sLastOfChannel[voice->mMidiSet][voice->mMidi] = number;
        }
    }
}

void SynthVoiceResetLast(const SynthVoice* voice) {
    if (voice->mId != kNoId && voice->mMidi != 0xFF) {
        const u8 number = voice->mId;
        if (voice->mMidiSet == 0xFF) {
            u8* const last = &sLastOfSound[number];
            if (*last == number) *last = kNoVoice;
        } else {
            u8* const last = &sLastOfChannel[voice->mMidiSet][voice->mMidi];
            if (number == *last) *last = kNoVoice;
        }
    }
}

void SynthVoiceLastInit() {
    u32 i, j;
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 16; j++) sLastOfChannel[i][j] = kNoVoice;
    }
    for (i = 0; i < 64; i++) sLastOfSound[i] = kNoVoice;
}
