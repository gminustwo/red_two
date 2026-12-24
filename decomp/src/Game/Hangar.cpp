#include "Game/Hangar.hpp"

#include "Engine/ScreenFade.hpp"
#include "Engine/TextBox.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Vec.hpp"
#include "Engine/Video.hpp"
#include "Game/CameraView.hpp"
#include "Game/Controls.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/Level.hpp"
#include "Game/LevelKinds.hpp"
#include "Game/Listener.hpp"
#include "Game/MissionTables.hpp"
#include "Game/Music.hpp"
#include "Game/Packages.hpp"
#include "Game/Picture.hpp"
#include "Game/Progress.hpp"
#include "Game/Scene.hpp"
#include "Game/Voice.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

#ifndef __MWERKS__
void* operator new(unsigned long size) { return MemNew(size); }
#endif

HangarText gHangarTitle = {324.0f, 78.0f, "Hangar/selectCraft", nullptr};
HangarText gHangarHint = {325.0f, 107.0f, "Hangar/craftDescription", nullptr};
HangarText gHangarNames[kNumHangarCraft] = {
    {320.0f, 384.0f, "Hangar/craftNames/XWING", nullptr},
    {320.0f, 384.0f, "Hangar/craftNames/YWING", nullptr},
    {320.0f, 384.0f, "Hangar/craftNames/AWING", nullptr},
    {320.0f, 384.0f, "Hangar/craftNames/BWING", nullptr},
    {320.0f, 384.0f, "Hangar/craftNames/SPEEDER", nullptr},
    {320.0f, 384.0f, "Hangar/craftNames/FALCON", nullptr},
    {320.0f, 384.0f, "Hangar/craftNames/TIEFIGHTER", nullptr},
    {320.0f, 384.0f, "Hangar/craftNames/TIEADVANCED", nullptr},
    {320.0f, 384.0f, "Hangar/craftNames/CLOUDCAR", nullptr},
    {320.0f, 384.0f, "Hangar/craftNames/NSF", nullptr},
    {320.0f, 384.0f, "Hangar/craftNames/SLAVE1", nullptr},
    {320.0f, 384.0f, nullptr, nullptr},
    {320.0f, 384.0f, "Hangar/craftNames/T16", nullptr},
    {320.0f, 384.0f, "Hangar/craftNames/SHUTTLE", nullptr},
};
HangarText gHangarWeaponTexts[kNumHangarCraft] = {
    {323.0f, 410.0f, nullptr, nullptr}, {323.0f, 410.0f, nullptr, nullptr}, {323.0f, 410.0f, nullptr, nullptr},
    {323.0f, 410.0f, nullptr, nullptr}, {323.0f, 410.0f, nullptr, nullptr}, {323.0f, 410.0f, nullptr, nullptr},
    {323.0f, 410.0f, nullptr, nullptr}, {323.0f, 410.0f, nullptr, nullptr}, {323.0f, 410.0f, nullptr, nullptr},
    {323.0f, 410.0f, nullptr, nullptr}, {323.0f, 410.0f, nullptr, nullptr}, {323.0f, 410.0f, nullptr, nullptr},
    {323.0f, 410.0f, nullptr, nullptr}, {323.0f, 410.0f, nullptr, nullptr},
};

// Indexes into kMissileNames
s32 gHangarWeapons0[kNumHangarCraft] = {0, 3, 1, 0, 4, 1, -1, 2, -1, 0, 2, -1, -1, -1};
s32 gHangarWeapons20[kNumHangarCraft] = {0, 0, 1, 0, 4, 1, -1, 2, -1, 0, 2, -1, -1, -1};
extern const char* const kMissileNames[6];

const char* const kHelpPicture = "hangarCrftHelp";

HangarSound gHangar19Sounds[HangarSounds::kNumLoops] = {
    {0x1BF, {-640.0f, 4.0f, -600.0f}},
    {0x1C0, {640.0f, 4.0f, -600.0f}},
    {0x1C1, {640.0f, 4.0f, 600.0f}},
    {0x1C2, {-640.0f, 4.0f, 600.0f}},
};
HangarSound gHangar20Sounds[HangarSounds::kNumLoops] = {
    {0x1C7, {-640.0f, 4.0f, -600.0f}},
    {0x1C8, {640.0f, 4.0f, -600.0f}},
    {0x1C9, {640.0f, 4.0f, 600.0f}},
    {0x1CA, {-640.0f, 4.0f, 600.0f}},
};
HangarSound gHangar18Sounds[HangarSounds::kNumLoops] = {
    {0x1CE, {-640.0f, 4.0f, -600.0f}},
    {0x1CF, {640.0f, 4.0f, -600.0f}},
    {0x1D0, {640.0f, 4.0f, 600.0f}},
    {0x1D1, {-640.0f, 4.0f, 600.0f}},
};
HangarSound gHangar21Sounds[HangarSounds::kNumLoops] = {
    {0x1D6, {-640.0f, 4.0f, -600.0f}},
    {0x1D7, {640.0f, 4.0f, -600.0f}},
    {0x1D8, {640.0f, 4.0f, 600.0f}},
    {0x1D9, {-640.0f, 4.0f, 600.0f}},
};

// What is said about the craft
s32 gLinesAWing[] = {0x769, 0x76A, 0x76B, -1};
s32 gLinesXWing[] = {0x76C, 0x76D, -1};
s32 gLinesYWing[] = {0x76E, 0x76F, 0x770, -1};
s32 gLinesSnowspeeder[] = {0x771, 0x772, -1};
s32 gLinesFalcon[] = {0x77C, 0x77D, 0x77E, -1};
s32 gLinesBWing[] = {0x77A, 0x77B, -1};
s32 gLinesVader[] = {0x77F, 0x780, -1};
s32 gLinesSlave[] = {0x781, 0x782, -1};
s32 gLinesNsf[] = {0x784, 0x785, -1};
s32 gLinesShuttle[2] = {0x797, -1};
s32 gLinesTie[2] = {0x796, -1};
const s32* gHangarLines[kNumHangarCraft] = {
    gLinesXWing, gLinesYWing, gLinesAWing, gLinesBWing, gLinesSnowspeeder, gLinesFalcon, gLinesTie,
    gLinesVader, nullptr,     gLinesNsf,   gLinesSlave, nullptr,           nullptr,      gLinesShuttle,
};

const s32* gHangarWeapons;
Hangar* gHangar;
s32 gHangarChoice;
u32 gHangarCodes;

static inline const u16* NamedText(const char* name) { return TextGetByName(name)->mText; }

bool HangarLoad() {
    fn_7FCC9A64(&gHangar->mHelp, kHelpPicture, true);
    void* info = fn_7FD5A8A4("extra/FranklinGotCdITC_24_400_N/info", nullptr);
    void* map = fn_7FD5A8A4("extra/FranklinGotCdITC_24_400_N/map", nullptr);
    gHangar->mBigFont = FontLoadStyle("FranklinGotCdITC", 24, 400, false, info, map);
    info = fn_7FD5A8A4("extra/FranklinGothicNo2_24_400_N/info", nullptr);
    map = fn_7FD5A8A4("extra/FranklinGothicNo2_24_400_N/map", nullptr);
    gHangar->mSmallFont = FontLoadStyle("FranklinGothicNo2", 24, 400, false, info, map);

    gHangarTitle.mText = NamedText(gHangarTitle.mName);
    gHangarHint.mText = TextGetByName(gHangarHint.mName)->mText;
    for (int i = 0; i < kNumHangarCraft; i++) {
        if (gHangarNames[i].mName)
            gHangarNames[i].mText = TextGetByName(gHangarNames[i].mName)->mText;
        else
            gHangarNames[i].mText = nullptr;
        if (gHangarWeapons[i] != -1) {
            char name[64];
            int level;
            bool levels = true;
            switch (gHangarWeapons[i]) {
                case 0:
                    level = UpgradeLevel(&gProgress, gProgress.mPilot, 2) & 0xFF;
                    break;
                case 1:
                    level = UpgradeLevel(&gProgress, gProgress.mPilot, 0) & 0xFF;
                    break;
                case 2:
                    level = UpgradeLevel(&gProgress, gProgress.mPilot, 1) & 0xFF;
                    break;
                case 3:
                    level = UpgradeLevel(&gProgress, gProgress.mPilot, 3) & 0xFF;
                    break;
                default:
                    levels = false;
                    break;
            }
            if (levels)
                fn_80051498(name, "Hangar/wpn/%s%d", kMissileNames[gHangarWeapons[i]], level + 1);
            else
                fn_80051498(name, "Hangar/wpn/%s", kMissileNames[gHangarWeapons[i]]);
            gHangarWeaponTexts[i].mText = TextGetByName(name)->mText;
        } else {
            gHangarWeaponTexts[i].mText = nullptr;
        }
    }

    TextBox* box = new TextBox;
    gHangar->mTitleBox = box;
    fn_7FD3EA2C(box, gHangar->mBigFont);
    fn_7FD3E9A4(box, gHangarTitle.mX, gHangarTitle.mY);
    fn_7FD3E9C0(box, 2);
    fn_7FD3EA00(box, 0, 251, 227, 81, 255);
    fn_7FD3E454(box, gHangarTitle.mText);

    box = gHangar->mNameBox = new TextBox;
    fn_7FD3EA2C(box, gHangar->mBigFont);
    fn_7FD3E9A4(box, 320.0f, 384.0f);
    fn_7FD3E9C0(box, 2);
    fn_7FD3EA00(box, 0, 251, 227, 81, 255);
    fn_7FD3E9D4(box, true, 1.5f, 1.5f, 1.0f);

    box = gHangar->mHintBox = new TextBox;
    fn_7FD3EA2C(box, gHangar->mSmallFont);
    fn_7FD3E9A4(box, gHangarHint.mX, gHangarHint.mY);
    fn_7FD3E9C0(box, 2);
    fn_7FD3EA00(box, 0, 255, 255, 255, 255);
    fn_7FD3E9D4(box, true, 1.5f, 1.5f, 1.0f);
    fn_7FD3EA1C(box, 0.27f);
    fn_7FD3E454(box, gHangarHint.mText);

    fn_7FCC9A64(&gHangar->mButton, "yButton", true);
    Picture* const button = &gHangar->mButton;
    fn_7FD2C284(gHangar->mSmallFont, 0x10, &button->mTexture, 18, 18, -3, 0, 25.0f / 9.0f);
    box = gHangar->mWeaponBox = new TextBox;
    fn_7FD3EA2C(box, gHangar->mSmallFont);
    fn_7FD3E9A4(box, 320.0f, 420.0f);
    fn_7FD3E9C0(box, 2);
    fn_7FD3EA00(box, 0, 255, 255, 255, 255);
    fn_7FD3EA1C(box, 0.35f);
    return true;
}

s32 HangarChoice() { return gHangarChoice; }

static inline void TellCraft() {
    const s32* lines = gHangarLines[gHangar->mTold];
    if (lines) {
        VoiceClearQueue();
        VoiceStopAll();
        // Each number is read again on purpose: the game does so too.
        for (int i = 0; lines[i] >= 0; i++) VoiceEnqueue(*static_cast<const volatile s32*>(&lines[i]), 0x40, 4);
    }
}

void HangarTell(f32 dt) {
    if (gHangar->mNear != kNoHangarCraft) {
        bool pressed;
        if (gHangar->mButtonWait > 0.0f) {
            if ((gHangar->mButtonWait -= dt) <= 0.0f) gHangar->mButtonWait = 0.0f;
            pressed = false;
        } else {
            pressed = ControlsPressed(0x800);
        }
        if (gHangar->mTold == kNoHangarCraft) {
            if ((gHangar->mTellWait -= dt) <= 0.0f || pressed) {
                gHangar->mTellWait = 30.0f;
                gHangar->mTold = gHangar->mNear;
                TellCraft();
                gHangar->mButtonWait = 2.0f;
            }
        } else if (pressed) {
            gHangar->mTold = gHangar->mNear;
            TellCraft();
            gHangar->mButtonWait = 2.0f;
        }
    }
    const bool queued = VoiceQueuedCategory(4);
    const bool playing = VoicePlayingCategory(4);
    if (!queued && !playing) {
        if (gHangar->mTold != kNoHangarCraft) gHangar->mTellWait = 30.0f;
        gHangar->mTold = kNoHangarCraft;
    }
}

struct HangarLoop : LoopSound {
    HangarLoop() {
        mParameters.mCount = 2;
        mParameters.mList = &mVolumeControl;
        mVolumeControl.mControl = kControlVolume;
        mPitchControl.mControl = kControlPitch;
        mPitchControl.mValue14 = 0x2000;
        mFlags = 0;
    }
};

static inline void StartLoop(LoopSound* loop, s32 sound, const Placement* place) {
    fn_7FD4DFC8(loop, sound, 127, false, true);
    fn_7FD4E088(loop, place, 127);
}

#define START_LOOPS(table)                                                              \
    for (i = 0; i < HangarSounds::kNumLoops; i++) {                                     \
        PlacementReset(&sounds->mPlaces[i]);                                            \
        sounds->mPlaces[i].mPos = table[i].mPos;                                        \
        sounds->mLoops[i] = new HangarLoop;                                             \
        StartLoop(sounds->mLoops[i], table[i].mSound, &sounds->mPlaces[i]);             \
    }

void HangarSoundsStart() {
    HangarSounds* sounds = &gHangar->mSounds;
    int i;
    switch (gHangar->mKind) {
        case kHangar21:
            START_LOOPS(gHangar21Sounds)
            sounds->mSounds[0] = fn_7FD5123C(0x1DA, 0x40);
            break;
        case kHangar18:
            START_LOOPS(gHangar18Sounds)
            sounds->mSounds[0] = fn_7FD5123C(0x1D2, 0x40);
            sounds->mSounds[1] = fn_7FD5123C(0x1D3, 0x40);
            break;
        case kHangar19:
            START_LOOPS(gHangar19Sounds)
            sounds->mSounds[0] = fn_7FD5123C(0x1C3, 0x40);
            sounds->mSounds[1] = fn_7FD5123C(0x1C4, 0x40);
            break;
        case kHangar20:
            START_LOOPS(gHangar20Sounds)
            sounds->mSounds[0] = fn_7FD5123C(0x1CB, 0x40);
            break;
    }
}

#define STOP_LOOPS                                                                      \
    for (i = 0; i < HangarSounds::kNumLoops; i++) {                                     \
        fn_7FD4E02C(sounds->mLoops[i]);                                                 \
        MemDelete(sounds->mLoops[i]);                                                   \
    }

void HangarSoundsStop() {
    HangarSounds* sounds = &gHangar->mSounds;
    int i;
    switch (gHangar->mKind) {
        case kHangar21:
            STOP_LOOPS
            sndFXKeyOff(sounds->mSounds[0]);
            break;
        case kHangar18:
            STOP_LOOPS
            sndFXKeyOff(sounds->mSounds[0]);
            sndFXKeyOff(sounds->mSounds[1]);
            break;
        case kHangar19:
            STOP_LOOPS
            sndFXKeyOff(sounds->mSounds[0]);
            sndFXKeyOff(sounds->mSounds[1]);
            break;
        case kHangar20:
            STOP_LOOPS
            sndFXKeyOff(sounds->mSounds[0]);
            break;
    }
}

static inline LevelObject* ObjectAt(u32 number) { return gLevel.mData->mObjects[(number & 0xFFFF) - 1]; }

bool HangarOpen(s32 kind, s32 place, s32, s32) {
    if ((gHangar = static_cast<Hangar*>(HeapAlloc(sizeof(Hangar), 0x100)))) {
        gHangar->mKind = kind;
        gHangarWeapons = kind == kHangar20 ? gHangarWeapons20 : gHangarWeapons0;
        gHangar->mOffered = CraftMask(kind, gGame.mNextMission);
        gHangar->mUsable = HangarMask(kind, gGame.mNextMission);
        gHangar->mTold = kNoHangarCraft;
        gHangar->mChoice = kNoHangarCraft;
        gHangarChoice = kNoHangarCraft;
        gHangar->mPlace = place;
        gHangar->mNear = kNoHangarCraft;
        GlideStart(&gHangar->mNameFade, 0.0f, 0.0f, 0.0f, kGlideLinear, nullptr);
        GlideStart(&gHangar->mWeaponFade, 0.0f, 0.0f, 0.0f, kGlideLinear, nullptr);
        GlideStart(&gHangar->mHintFade, 0.0f, 0.0f, 0.0f, kGlideLinear, nullptr);
        GlideStart(&gHangar->mTitleFade, 255.0f, 255.0f, 0.0f, kGlideLinear, nullptr);
        GlideStart(&gHangar->mHelpFade, 255.0f, 255.0f, 0.0f, kGlideLinear, nullptr);
        GlideStart(&gHangar->mBrightness, 255.0f, 255.0f, 0.0f, kGlideLinear, nullptr);
        HangarLoad();

        // The picture is small; bars above and below hold the texts
        VideoSetSize(640, 264, true, 0);
        CameraSetAspect(2.1052632f);
        gHangar->mPixels = HeapAlloc(fn_80034A10(640, 264, 4, false, 1), 0x20000);
        fn_80034C34(&gHangar->mPicture, gHangar->mPixels, 640, 264, 4, 0, 0, 0);

        // Only the pilot at this place is made
        s32 count = 0;
        u32 number;
        for (number = LevelNextOfKind(kObjHangarPilot, 0); number != 0xFFFF; number = LevelNextOfKind(kObjHangarPilot, number)) {
            LevelObject* object;        // null for one of another class
            if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF) != 0)
                object = nullptr;
            else
                object = ObjectAt(number);
            if (object) {
                LevelHealth* part = LevelObjectHealthPart(object);
                if (part) {
                    if (reinterpret_cast<HangarPilotObject*>(object)->mPlace != place ||
                        (reinterpret_cast<HangarPilotObject*>(object)->mPlace == place && count > 0))
                        part->x00_ = 1;
                    else
                        count++;
                }
            }
        }

        HangarSoundsStart();
        switch (gHangar->mKind) {
            case kHangar19:
                MusicPlay(0x58, 0x28, 0x74, 0, 0.0f);
                break;
            case kHangar18:
                MusicPlay(0x58, 0x2A, 0x79, 0, 0.0f);
                break;
            case kHangar20:
                MusicPlay(0x58, 0x2C, 0x67, 0, 0.0f);
                break;
            case kHangar21:
                MusicPlay(0x58, 0x2D, 0x7F, 0, 0.0f);
                break;
        }
        return true;
    }
    return false;
}

void HangarClose() {
    if (!gHangar) return;
    if (gHangar->mGettingIn) SceneStop();
    HangarSoundsStop();
    fn_7FD345A8(lbl_80096200);
    gHangarChoice = gHangar->mChoice;
    HeapFree(gHangar->mPixels);
    fn_7FD3E1F8(gHangar->mWeaponBox, true);
    fn_7FD3E1F8(gHangar->mHintBox, true);
    fn_7FD3E1F8(gHangar->mTitleBox, true);
    fn_7FD3E1F8(gHangar->mNameBox, true);
    FontRelease(gHangar->mBigFont);
    FontRelease(gHangar->mSmallFont);
    fn_7FCC9E20(&gHangar->mHelp);
    fn_7FCC9E20(&gHangar->mButton);
    VideoSetSize(640, 480, false, 0);
    CameraSetAspect(4.0f / 3.0f);
    HeapFree(gHangar);
    gHangar = nullptr;
}

s32 HangarSceneDone() {
    gGame.mInScene = false;
    gGame.mSceneOver = true;
    return 1;
}

bool HangarUpdate(f32 dt, Camera*) {
    GlideUpdate(&gHangar->mNameFade, dt);
    GlideUpdate(&gHangar->mWeaponFade, dt);
    GlideUpdate(&gHangar->mHintFade, dt);
    GlideUpdate(&gHangar->mTitleFade, dt);
    GlideUpdate(&gHangar->mHelpFade, dt);
    GlideUpdate(&gHangar->mBrightness, dt);
    if (!gHangar->mGettingIn && !gHangar->mLeaving) {
        HangarTell(dt);
        if (!gHangar->mLeaving && ControlsPressed(0x200)) {
            gHangar->mLeaving = true;
            VoiceClearQueue();
            VoiceStopAll();
            gGame.mInScene = false;
            gGame.mSceneOver = true;
        }
        if (gHangar->mNear != kNoHangarCraft) {
            gHangar->mName = &gHangarNames[gHangar->mNear];
            gHangar->mWeapon = &gHangarWeaponTexts[gHangar->mNear];
        }
        if (gHangar->mChoice != kNoHangarCraft) {
            Game* const game = &gGame;
            gHangar->mGettingIn = true;
            VoiceClearQueue();
            VoiceStopAll();
            if (SceneExists(gHangar->mScene)) {
                SceneBegin(gHangar->mScene, HangarSceneDone);
            } else {
                game->mInScene = false;
                game->mSceneOver = true;
            }
            switch (gHangar->mKind) {
                case kHangar19:
                    MusicPlay(0x58, 0x29, 0x7F, 0, 0.0f);
                    break;
                case kHangar20:
                    MusicPlay(0x58, 0x29, 0x7F, 0, 0.0f);
                    break;
                case kHangar18:
                    MusicPlay(0x58, 0x2B, 0x7F, 0, 0.0f);
                    break;
                case kHangar21:
                    MusicPlay(0x58, 0x29, 0x7F, 0, 0.0f);
                    break;
            }
            ListenerCut();
            const f32 name = gHangar->mNameFade.GetValue();
            const f32 weapon = gHangar->mWeaponFade.GetValue();
            const f32 hint = gHangar->mHintFade.GetValue();
            // What is left of each fade, unused here; HangarNear needs it.
            const f32 nameLeft = 255.0f - name;
            const f32 weaponLeft = 255.0f - weapon;
            const f32 hintLeft = 255.0f - hint;
            GlideStart(&gHangar->mNameFade, name, 0.0f, 0.5f * name / 255.0f, kGlideSine, nullptr);
            const f32 seconds = 0.5f * weapon / 255.0f;     // used for the hint as well
            GlideStart(&gHangar->mWeaponFade, weapon, 0.0f, seconds, kGlideSine, nullptr);
            GlideStart(&gHangar->mHintFade, hint, 0.0f, seconds, kGlideSine, nullptr);
            const f32 title = gHangar->mTitleFade.GetValue();
            const f32 titleLeft = 255.0f - title;
            GlideStart(&gHangar->mTitleFade, title, 0.0f, 0.5f, kGlideSine, nullptr);
            const f32 help = gHangar->mHelpFade.GetValue();
            const f32 helpLeft = 255.0f - help;
            GlideStart(&gHangar->mHelpFade, help, 0.0f, 0.5f, kGlideSine, nullptr);
        }
    } else {
        if (gGame.mSceneOver) {
            VideoKeep();
            return true;
        }
        if (0.0f == gHangar->mBrightness.GetValue()) {
            if (gHangar->mGettingIn) SceneStop();
            return true;
        }
    }
    return false;
}

static inline void PictureSetColor(Picture* picture, u8 red, u8 green, u8 blue, u8 alpha) {
    picture->mRed = red;
    picture->mGreen = green;
    picture->mBlue = blue;
    picture->mAlpha = alpha;
}

void HangarDraw(Camera* camera, bool begin) {
    if (begin) {
        VideoSetSizeInFrame(true, 264, 1.0f);
        CameraSetAspect(2.1052632f);
        fn_7FC153C0();
        CameraGet(camera);
        ModelsSetProjection();
        return;
    }

    // Keep the picture
    Mtx34 place;
    Mtx44 view;
    fn_7FD33BDC(lbl_80096200);
    fn_7FC8FC80(&place);
    fn_8003777C(&place, 0);
    fn_8003785C(0);
    fn_800370F8(true, 3, true);
    fn_8003351C(0, 0, 640, 264);
    fn_80033620(640, 264, 4, false);
    fn_8003395C(lbl_800667A4.mAntialias, lbl_800667A4.mPattern, false, nullptr);
    fn_80033D10(gHangar->mPixels, true);
    fn_80032D4C();

    // And draw it in the middle of an empty screen
    VideoSetSizeInFrame(false, 480, 1.0f);
    fn_8002FF74(&view, 0.0f, 480.0f, 0.0f, gGame.mWidth, 0.0f, 1.0f);
    fn_8003761C(&view, 1);
    fn_7FD34560(lbl_80096200, &gHangar->mPicture);
    fn_80036468(0, 15, 12, 8, 15);
    fn_8003656C(0, 0, 0, 0, true, 0);
    fn_800364E8(0, 7, 6, 6, 7);
    fn_8003662C(0, 0, 0, 0, true, 0);
    fn_80036AEC(0, 0, 0, 255);
    fn_800327D4(0, 1, 4, 60, false, 125);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(0, 1, 0, 0);
    fn_800370F8(false, 7, false);
    fn_80037170(true);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80036C8C(1);
    fn_80032AA4(1);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 0, 4, 0);
    fn_80032340(0, 13, 1, 0, 0);
    fn_80035284(&gHangar->mPicture, 0);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    GXPosition2f32(0.0f, 88.0f);
    GXTexCoord2u8(0, 0);
    GXPosition2f32(640.0f, 88.0f);
    GXTexCoord2u8(1, 0);
    GXPosition2f32(640.0f, 392.0f);
    GXTexCoord2u8(1, 1);
    GXPosition2f32(0.0f, 392.0f);
    GXTexCoord2u8(0, 1);

    fn_7FD3E9F8(gHangar->mTitleBox, FClamp(gHangar->mTitleFade.GetValue() / 255.0f, 0.0f, 1.0f));
    PictureSetColor(&gHangar->mHelp, 255, 255, 255, gHangar->mHelpFade.mValue);
    fn_7FCC9EA8(&gHangar->mHelp);
    fn_7FCCA630(&gHangar->mHelp, 16.0f, 398.0f, 1.0f, 0);
    if (gHangar->mName) {
        fn_7FD3E9A4(gHangar->mNameBox, gHangar->mName->mX, gHangar->mName->mY);
        fn_7FD3E9F8(gHangar->mNameBox, FClamp(gHangar->mNameFade.GetValue() / 255.0f, 0.0f, 1.0f));
        if (gHangar->mName->mText)
            fn_7FD3E454(gHangar->mNameBox, gHangar->mName->mText);
        else
            fn_7FD3E418(gHangar->mNameBox, " ");
    }
    fn_7FD3E9F8(gHangar->mHintBox, FClamp(gHangar->mHintFade.GetValue() / 255.0f, 0.0f, 1.0f));
    if (gHangar->mWeapon) {
        fn_7FD3E9A4(gHangar->mWeaponBox, gHangar->mWeapon->mX, gHangar->mWeapon->mY);
        fn_7FD3E9F8(gHangar->mWeaponBox, FClamp(gHangar->mWeaponFade.GetValue() / 255.0f, 0.0f, 1.0f));
        if (gHangar->mWeapon->mText)
            fn_7FD3E454(gHangar->mWeaponBox, gHangar->mWeapon->mText);
        else
            fn_7FD3E418(gHangar->mWeaponBox, " ");
    }
    fn_7FD3F324(gGame.mDelta, 0, 0);
    ScreenDarken(gHangar->mBrightness.mValue);
    CameraSetAspect(4.0f / 3.0f);
    fn_7FC153C0();
    CameraGet(camera);
    ModelsSetProjection();
}

void HangarNear(s32 r3, s32 craft, bool same, s32 scene) {
    gHangar->xc8_ = r3;
    f32 hint, weaponLeft, weapon, hintLeft, name, nameLeft;
    name = gHangar->mNameFade.GetValue();
    weapon = gHangar->mWeaponFade.GetValue();
    hint = gHangar->mHintFade.GetValue();
    nameLeft = 255.0f - name;
    weaponLeft = 255.0f - weapon;
    hintLeft = 255.0f - hint;
    if (craft == kNoHangarCraft && gHangar->mNear != kNoHangarCraft) {
        GlideStart(&gHangar->mNameFade, name, 0.0f, 0.5f * name / 255.0f, kGlideSine, nullptr);
        GlideStart(&gHangar->mWeaponFade, weapon, 0.0f, 0.5f * weapon / 255.0f, kGlideSine, nullptr);
        GlideStart(&gHangar->mHintFade, hint, 0.0f, 0.5f * hint / 255.0f, kGlideSine, nullptr);
    } else if (craft != kNoHangarCraft) {
        if (!same) {
            GlideStart(&gHangar->mNameFade, name, 255.0f, 0.5f * nameLeft / 255.0f, kGlideSineIn, nullptr);
            GlideStart(&gHangar->mWeaponFade, weapon, 255.0f, 0.5f * weaponLeft / 255.0f, kGlideSineIn, nullptr);
        }
        GlideStart(&gHangar->mHintFade, hint, 255.0f, 0.5f * hintLeft / 255.0f, kGlideSineIn, nullptr);
        gHangar->mButtonWait = 0.0f;
    }
    gHangar->mNear = craft;
    gHangar->mScene = scene;
    gHangar->mTellWait = 10.0f;
}

void HangarChoose() {
    if (!gHangar->mLeaving) gHangar->mChoice = gHangar->mNear;
}

struct HangarPose {
    HangarPlace mPilot;
    HangarPlace mCamera;
};
HangarPose gHangarPoses[] = {
    {
        {{-0.429961f, 0.0f, -0.902847f}, {0.0f, 1.0f, 0.0f}, {0.902847f, 0.0f, -0.429961f}, {-17.229324f, -1.8e-05f, -8.681707f}},
        {{0.308149f, 0.0f, 0.951338f}, {-0.21685f, 0.973675f, 0.07024f}, {-0.926294f, -0.227942f, 0.300037f}, {-12.352821f, 2.199987f, -10.261257f}},
    },
    {
        {{-0.996983f, 0.0f, 0.077621f}, {0.0f, 1.0f, 0.0f}, {-0.077621f, 0.0f, -0.996983f}, {3.936076f, -1.8e-05f, 9.723447f}},
        {{0.935363f, 0.0f, -0.353691f}, {0.134431f, 0.924953f, 0.355514f}, {0.327147f, -0.380081f, 0.865166f}, {2.199963f, 3.017002f, 5.132139f}},
    },
    {
        {{0.427108f, 0.0f, 0.9042f}, {0.0f, 1.0f, 0.0f}, {-0.9042f, 0.0f, 0.427108f}, {15.102633f, -1.8e-05f, -15.017147f}},
        {{-0.304878f, 0.0f, -0.952391f}, {0.345899f, 0.931715f, -0.110728f}, {0.887358f, -0.363189f, -0.284059f}, {10.17426f, 3.017124f, -13.439488f}},
    },
    {
        {{-0.149931f, 1e-06f, 0.988696f}, {-4e-06f, 1.0f, -2e-06f}, {-0.988696f, -4e-06f, -0.149931f}, {12.344786f, 9e-06f, -5.727482f}},
        {{0.363055f, 0.0f, -0.931768f}, {0.212292f, 0.973699f, 0.082718f}, {0.907261f, -0.227838f, 0.353506f}, {7.566368f, 2.200001f, -7.589342f}},
    },
    {
        {{-0.907822f, 0.0f, -0.419356f}, {0.0f, 1.0f, 0.0f}, {0.419356f, 0.0f, -0.907822f}, {24.513958f, 0.0f, 7.39792f}},
        {{0.755021f, 0.0f, 0.6557f}, {-0.15029f, 0.973378f, 0.173055f}, {-0.638244f, -0.229205f, 0.734921f}, {27.855265f, 2.200002f, 3.550059f}},
    },
    {
        {{0.857561f, 0.0f, -0.514383f}, {0.0f, 1.0f, 0.0f}, {0.514383f, 0.0f, 0.857561f}, {23.025791f, 0.0f, -17.589808f}},
        {{-0.82347f, 0.0f, 0.56736f}, {-0.128662f, 0.973948f, -0.186741f}, {-0.552579f, -0.226774f, -0.802017f}, {25.949642f, 2.200002f, -13.345697f}},
    },
    {
        {{0.488469f, 0.0f, -0.872581f}, {0.0f, 1.0f, 0.0f}, {0.872581f, 0.0f, 0.488469f}, {7.688105f, 0.0f, -4.415044f}},
        {{-0.36507f, 0.0f, 0.93098f}, {-0.212232f, 0.973669f, -0.083224f}, {-0.906466f, -0.227966f, -0.355458f}, {12.459705f, 2.200002f, -2.54394f}},
    },
    {
        {{0.65703f, 0.0f, 0.753864f}, {0.0f, 1.0f, 0.0f}, {-0.753864f, 0.0f, 0.65703f}, {14.472243f, 0.0f, -14.825433f}},
        {{-0.827209f, 0.0f, -0.561894f}, {0.250114f, 0.895468f, -0.368213f}, {0.503158f, -0.445127f, -0.740739f}, {11.476584f, 3.650268f, -10.414882f}},
    },
    {
        {{0.983351f, 0.0f, 0.181715f}, {0.0f, 1.0f, 0.0f}, {-0.181715f, 0.0f, 0.983351f}, {11.994242f, 0.0f, 23.64468f}},
        {{-0.995706f, 0.0f, 0.092575f}, {-0.04146f, 0.894109f, -0.445925f}, {-0.082772f, -0.447849f, -0.89027f}, {12.48452f, 3.652643f, 28.91793f}},
    },
    {
        {{0.872945f, 0.0f, -0.487818f}, {0.0f, 1.0f, 0.0f}, {0.487818f, 0.0f, 0.872945f}, {-12.010287f, 0.0f, -17.685146f}},
        {{-0.733323f, 0.0f, 0.679881f}, {-0.300575f, 0.896966f, -0.324202f}, {-0.60983f, -0.4421f, -0.657765f}, {-8.347917f, 3.655076f, -13.734711f}},
    },
};

void HangarPlaces(HangarPlace* pilot, HangarPlace* camera) {
    const HangarPose* pose = nullptr;
    switch (gHangar->mKind) {
        case kHangar19:
            switch (gHangar->mPlace) {
                case kHangarXWing:
                    pose = &gHangarPoses[0];
                    break;
                case kHangarBWing:
                    pose = &gHangarPoses[1];
                    break;
                case kHangarAWing:
                    pose = &gHangarPoses[2];
                    break;
                case kHangarYWing:
                    pose = &gHangarPoses[3];
                    break;
            }
            break;
        case kHangar20:
            switch (gHangar->mPlace) {
                case kHangarXWing:
                    pose = &gHangarPoses[4];
                    break;
                case kHangarYWing:
                    pose = &gHangarPoses[5];
                    break;
            }
            break;
        case kHangar18:
            switch (gHangar->mPlace) {
                case kHangarSnowspeeder:
                    pose = &gHangarPoses[6];
                    break;
            }
            break;
        case kHangar21:
            switch (gHangar->mPlace) {
                case kHangarVader:
                    pose = &gHangarPoses[7];
                    break;
                case kHangarTie:
                    pose = &gHangarPoses[8];
                    break;
                case kHangarShuttle:
                    pose = &gHangarPoses[9];
                    break;
            }
            break;
    }
    if (pose) {
        pilot->mX = pose->mPilot.mX;
        pilot->mY = pose->mPilot.mY;
        pilot->mZ = pose->mPilot.mZ;
        pilot->mPos = pose->mPilot.mPos;
        camera->mX = pose->mCamera.mX;
        camera->mY = pose->mCamera.mY;
        camera->mZ = pose->mCamera.mZ;
        camera->mPos = pose->mCamera.mPos;
    }
}

// The endurance and defence missions give no medals that count.
static inline bool HasNoMedal(s32 mission) {
    switch (mission) {
        case kMissionEndurance:
        case kMissionDefence:
            return true;
    }
    return false;
}

bool AllMissionsMedal(bool bonus, s32 medal) {
    const s32 last = bonus ? 17 : 10;
    bool all = true;
    for (s32 i = 1; i <= last; i++) {
        if (!HasNoMedal(i) && gProgress.mPilots[gProgress.mPilot].mMedals[i] < medal) {
            all = false;
            break;
        }
    }
    return all;
}

bool MissionMedal(s32 mission, s32 medal) {
    if (HasNoMedal(mission)) return true;
    return gProgress.mPilots[gProgress.mPilot].mMedals[mission] >= medal;
}
static inline bool HasMedal(s32 mission, s32 medal) {
    if (HasNoMedal(mission)) return true;
    const PilotRecord* pilot = &gProgress.mPilots[gProgress.mPilot];
    return pilot->mMedals[mission] >= medal;
}

static inline const PilotRecord* Pilot() { return &gProgress.mPilots[gProgress.mPilot]; }
static inline bool HasCode(s32 craft) { return (gHangarCodes & 1 << craft) != 0; }
static inline bool HasFlags(u32 flags) { return (Pilot()->mFlags & flags) == flags; }

// Whether these stand in a hangar. They are u8 on purpose, as below: |= on a bool makes other code.
static inline u8 HasTie(s32 hangar) {
    switch (hangar) {
        case kHangar20:
        default:
            return false;
        case kHangar21:
            return true;
        case kHangar19: {
            u8 has = HasFlags(0x3);
            has |= HasCode(kHangarTie);
            return has;
        }
    }
}
static inline u8 HasVader(s32 hangar) {
    switch (hangar) {
        case kHangar20:
        default:
            return false;
        case kHangar21:
            return true;
        case kHangar19: {
            u8 has = AllMissionsMedal(true, 4);
            has |= HasCode(kHangarVader);
            return has;
        }
    }
}
static inline u8 HasCloudCar(s32 hangar) {
    if (hangar != kHangar20) return false;
    return HasCode(kHangarCloudCar);
}
static inline u8 HasNsf(s32 hangar) {
    if (hangar != kHangar19) return false;
    u8 has = HasFlags(0x3C);
    has |= HasCode(kHangarNsf);
    return has;
}
static inline u8 HasSlave(s32 hangar) {
    if (hangar != kHangar19) return false;
    u8 has = AllMissionsMedal(false, 3);
    has = has && MissionMedal(kMissionEscape, 3);
    has = has && MissionMedal(kMissionAsteroids, 3);
    has |= HasCode(kHangarSlave);
    return has;
}

u32 CraftMask(s32 hangar, s32) {
    gHangarCodes = 0;
    const u32 unlocks = gProgress.mUnlocks;
    if (unlocks & 0x400) gHangarCodes |= 1 << kHangarNsf;
    if (unlocks & 0x800) gHangarCodes |= 1 << kHangarAWing;
    if (unlocks & 0x1000) gHangarCodes |= 1 << kHangarYWing;
    if (unlocks & 0x2000) gHangarCodes |= 1 << kHangarBWing;
    if (unlocks & 0x4000) gHangarCodes |= 1 << kHangarFalcon;
    if (unlocks & 0x8000) gHangarCodes |= 1 << kHangarSlave;
    if (unlocks & 0x10000) gHangarCodes |= 1 << kHangarVader;
    if (unlocks & 0x20000) gHangarCodes |= 1 << kHangarTie;
    if (unlocks & 0x40000) gHangarCodes |= 1 << kHangarShuttle;
    if (unlocks & 0x200000) gHangarCodes |= 1 << kHangarRudi;

    u32 mask = 0;
    switch (hangar) {
        case kHangar18:
            mask = 0x31;
            break;
        case kHangar20:
            mask = 0x23;
            if (HasCloudCar(hangar)) mask |= 1 << kHangarCloudCar;
            break;
        case kHangar21:
            mask = 0x20C0;
            break;
        case kHangar19:
            mask = 0x2F;
            if (HasTie(hangar)) mask |= 1 << kHangarTie;
            if (HasVader(hangar)) mask |= 1 << kHangarVader;
            if (HasNsf(hangar)) mask |= 1 << kHangarNsf;
            if (HasSlave(hangar)) mask |= 1 << kHangarSlave;
            if (HasCode(kHangarRudi)) mask |= 1 << kHangarRudi;
            break;
    }
    return mask;
}

// Some missions leave little choice. A macro, as an inline function makes other code.
#define MISSION_RULES(mask, hangar, mission)            \
    switch (mission) {                                  \
        case kMissionIson:                              \
            break;                                      \
        case kMissionDs1:                               \
            mask &= ~0x3FFC;                            \
            break;                                      \
        case kMissionHoth:                              \
            mask = 1 << kHangarSnowspeeder;             \
            break;                                      \
        case kMissionMaw:                               \
            mask = 1 << kHangarYWing;                   \
            break;                                      \
        case kMissionDs2:                               \
            mask &= ~0x3FDE;                            \
            break;                                      \
    }                                                   \
    switch (hangar) {                                   \
        case kHangar21:                                 \
            mask &= ~0x1F3F;                            \
            break;                                      \
    }

u32 HangarOldMask(s32 hangar, s32 mission) {
    u32 mask = CraftMask(hangar, mission);
    u8 open;
    if (mission == kMissionDs2) {
        open = true;
    } else {
        open = HasMedal(kMissionAsteroids, 1);
        open |= AllMissionsMedal(false, 2);
    }
    open |= HasCode(kHangarFalcon);
    if (!open) mask &= ~(1 << kHangarFalcon);
    MISSION_RULES(mask, hangar, mission)
    return mask;
}

// Whether the pilot may fly them
static inline u8 MayFlyXWing(s32 hangar) {
    if (hangar == kHangar18) return false;
    return true;
}
static inline u8 MayFlyYWing() {
    u8 open = HasMedal(kMissionMaw, 1);
    open |= HasCode(kHangarYWing);
    return open;
}
static inline u8 MayFlyAWing(s32 mission) {
    u8 open = HasMedal(kMissionIson, 1);
    if (mission == kMissionBespin) open = true;
    open |= HasCode(kHangarAWing);
    return open;
}
static inline u8 MayFlyBWing() {
    u8 open = HasMedal(kMissionRazor, 1);
    open |= HasCode(kHangarBWing);
    return open;
}
static inline u8 MayFlyFalcon(s32 mission) {
    if (mission == kMissionAsteroids) return true;
    if (mission == kMissionDs2) {
        u8 open = HasMedal(kMissionDs2, 1);
        open |= HasCode(kHangarFalcon);
        return open;
    }
    u8 open = AllMissionsMedal(false, 2);
    open |= HasCode(kHangarFalcon);
    return open;
}
static inline u8 MayFlyTie(s32 hangar, s32 mission) {
    if (hangar == kHangar21) {
        u8 open = HasMedal(mission, 1);
        open |= HasCode(kHangarTie);
        return open;
    }
    u8 open = HasTie(hangar);
    return open;
}
static inline u8 MayFlyNsf(s32 hangar) {
    if (hangar != kHangar19) return false;
    u8 open = HasMedal(kMissionDs2, 1);
    open |= HasCode(kHangarNsf);
    return open;
}
static inline u8 MayFlyShuttle(s32 hangar) {
    if (hangar != kHangar21) return false;
    u8 open = HasMedal(16, 4);
    open = open && MissionMedal(17, 4);
    open |= HasCode(kHangarShuttle);
    return open;
}

u32 HangarMask(s32 hangar, s32 mission) {
    u32 mask = CraftMask(hangar, mission);
    if (HasMedal(mission, 1)) {
        if (mask & 1 << kHangarXWing && !MayFlyXWing(hangar)) mask &= ~(1 << kHangarXWing);
        if (mask & 1 << kHangarYWing && !MayFlyYWing()) mask &= ~(1 << kHangarYWing);
        if (mask & 1 << kHangarAWing && !MayFlyAWing(mission)) mask &= ~(1 << kHangarAWing);
        if (mask & 1 << kHangarBWing && !MayFlyBWing()) mask &= ~(1 << kHangarBWing);
        if (mask & 1 << kHangarFalcon && !MayFlyFalcon(mission)) mask &= ~(1 << kHangarFalcon);
        if (mask & 1 << kHangarTie && !MayFlyTie(hangar, mission)) mask &= ~(1 << kHangarTie);
        if (mask & 1 << kHangarVader && !HasVader(hangar)) mask &= ~(1 << kHangarVader);
        if (mask & 1 << kHangarCloudCar && !HasCloudCar(hangar)) mask &= ~(1 << kHangarCloudCar);
        if (mask & 1 << kHangarNsf && !MayFlyNsf(hangar)) mask &= ~(1 << kHangarNsf);
        if (mask & 1 << kHangarSlave && !HasSlave(hangar)) mask &= ~(1 << kHangarSlave);
        if (mask & 1 << kHangarRudi && !HasCode(kHangarRudi)) mask &= ~(1 << kHangarRudi);
        if (mask & 1 << kHangarShuttle && !MayFlyShuttle(hangar)) mask &= ~(1 << kHangarShuttle);
    } else {
        // The first time only the mission's own craft
        switch (MissionSetHangar()->x04_) {
            case kHangarXWing:
                mask = 1 << kHangarXWing;
                break;
            case kHangarYWing:
                mask = 1 << kHangarYWing;
                break;
            case kHangarAWing:
                mask = 1 << kHangarAWing;
                break;
            case kHangarBWing:
                mask = 1 << kHangarBWing;
                break;
            case kHangarSnowspeeder:
                mask = 1 << kHangarSnowspeeder;
                break;
            case kHangarFalcon:
                mask = 1 << kHangarFalcon;
                break;
            case kHangarTie:
                mask = 1 << kHangarTie;
                break;
            case kHangarVader:
                mask = 1 << kHangarVader;
                break;
            case kHangarCloudCar:
                mask = 1 << kHangarCloudCar;
                break;
            case kHangarNsf:
                mask = 1 << kHangarNsf;
                break;
            case kHangarSlave:
                mask = 1 << kHangarSlave;
                break;
            case kHangarRudi:
                mask = 1 << kHangarRudi;
                break;
            case kHangarSkyhopper:
                mask = 1 << kHangarSkyhopper;
                break;
            case kHangarShuttle:
                mask = 1 << kHangarShuttle;
                break;
        }
        const u32 codes = gHangarCodes;
        if (codes & 1 << kHangarXWing) mask |= 1 << kHangarXWing;
        if (codes & 1 << kHangarYWing) mask |= 1 << kHangarYWing;
        if (codes & 1 << kHangarAWing) mask |= 1 << kHangarAWing;
        if (codes & 1 << kHangarBWing) mask |= 1 << kHangarBWing;
        if (codes & 1 << kHangarSnowspeeder) mask |= 1 << kHangarSnowspeeder;
        if (codes & 1 << kHangarFalcon) mask |= 1 << kHangarFalcon;
        if (codes & 1 << kHangarTie) mask |= 1 << kHangarTie;
        if (codes & 1 << kHangarVader) mask |= 1 << kHangarVader;
        if (codes & 1 << kHangarCloudCar) mask |= 1 << kHangarCloudCar;
        if (codes & 1 << kHangarNsf) mask |= 1 << kHangarNsf;
        if (codes & 1 << kHangarSlave) mask |= 1 << kHangarSlave;
        if (codes & 1 << kHangarRudi) mask |= 1 << kHangarRudi;
        if (codes & 1 << kHangarSkyhopper) mask |= 1 << kHangarSkyhopper;
        if (codes & 1 << kHangarShuttle) mask |= 1 << kHangarShuttle;
    }
    MISSION_RULES(mask, hangar, mission)
    return mask;
}

u32 HangarUsable() { return gHangar->mUsable; }
u32 HangarOffered() { return gHangar->mOffered; }
