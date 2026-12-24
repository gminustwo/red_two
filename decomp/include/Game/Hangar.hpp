#pragma once

#include "Engine/Camera.hpp"
#include "Engine/Glide.hpp"
#include "Engine/Placement.hpp"
#include "Game/Loading.hpp"
#include "Game/Text.hpp"
#include "Game/Tie.hpp"             // LoopSound
#include "Sdk/GX.hpp"
#include "types.h"

// Where the player picks a craft before a mission. Each of the four hangars is a level of its own; the pilot walks around in it.

enum HangarKind {
    kHangar18,                      // named after their levels
    kHangar19,
    kHangar20,
    kHangar21
};

// The craft in the hangars, one bit each in the masks below. gGame.mHangarChoice is one of these too.
enum HangarCraft {
    kHangarXWing,
    kHangarYWing,
    kHangarAWing,
    kHangarBWing,
    kHangarSnowspeeder,
    kHangarFalcon,
    kHangarTie,
    kHangarVader,
    kHangarCloudCar,
    kHangarNsf,
    kHangarSlave,
    kHangarRudi,
    kHangarSkyhopper,
    kHangarShuttle,
    kNumHangarCraft,
    kNoHangarCraft = -1
};

// A line on the screen.
struct HangarText {
    f32 mX;
    f32 mY;
    const char* mName;              // for TextGetByName; may be null
    const u16* mText;               // +0x0C: filled in when the hangar is opened
};

struct HangarSound {
    s32 mSound;
    Vec3 mPos;
};

struct HangarSounds {
    enum { kNumLoops = 4 };

    u32 mSounds[2];                 // heard everywhere
    LoopSound* mLoops[6];           // +0x08: kNumLoops are used
    Placement mPlaces[6];           // +0x20
};
CHECK_SIZEOF(HangarSounds, 0x1B8);

struct Hangar {
    s32 mKind;                      // a HangarKind
    Picture mButton;                // +0x004: the Y button, a character of mSmallFont
    Picture mHelp;                  // +0x060
    s32 mChoice;                    // +0x0BC: a HangarCraft, once the player got in
    s32 mNear;                      // +0x0C0: the craft the pilot stands at
    s32 mPlace;                     // +0x0C4: MissionHangar::x04_
    s32 xc8_;
    s32 mScene;                     // +0x0CC: how he gets into it
    Glide mNameFade;                // +0x0D0: these go from 0 to 255
    Glide mWeaponFade;              // +0x0F0
    Glide mHintFade;                // +0x110
    Glide mTitleFade;               // +0x130
    Glide mHelpFade;                // +0x150
    Glide mBrightness;              // +0x170: the hangar closes at 0
    u32 mUsable;                    // +0x190: masks of craft
    u32 mOffered;                   // +0x194
    void* mPixels;                  // +0x198: the picture so far, drawn again under the text
    GXTexObj mPicture;              // +0x19C
    bool mGettingIn;                // +0x1BC: the scene runs
    bool mLeaving;                  // +0x1BD: back to the briefing
    Font* mBigFont;                 // +0x1C0
    Font* mSmallFont;
    TextBox* mHintBox;              // +0x1C8
    TextBox* mWeaponBox;
    TextBox* mNameBox;
    TextBox* mTitleBox;
    const HangarText* mName;        // +0x1D8
    const HangarText* mWeapon;
    HangarSounds mSounds;           // +0x1E0
    s32 mTold;                      // +0x398: the craft whose lines were asked for
    f32 mTellWait;                  // +0x39C: seconds until they come by themselves
    f32 mButtonWait;                // +0x3A0: and until the button works again
};
CHECK_OFFSETOF(Hangar, mNameFade, 0xD0);
CHECK_OFFSETOF(Hangar, mUsable, 0x190);
CHECK_OFFSETOF(Hangar, mSounds, 0x1E0);
CHECK_OFFSETOF(Hangar, mTold, 0x398);
CHECK_SIZEOF(Hangar, 0x3A4);

// Where the camera or the pilot starts.
struct HangarPlace {
    Vec3 mX;
    Vec3 mY;
    Vec3 mZ;
    Vec3 mPos;
};

// A level object of the kind kObjHangarPilot.
struct HangarPilotObject {
    u8 x00_[0x80];
    s32 mPlace;                     // +0x80: compared with Hangar::mPlace
};

extern Hangar* gHangar;
extern const s32* gHangarWeapons;   // by craft: which missiles it has there, -1 for none
extern s32 gHangarChoice;           // stays after the hangar is closed
extern u32 gHangarCodes;            // the craft that codes have unlocked

bool HangarLoad();
s32 HangarChoice();
void HangarTell(f32 dt);            // what is there to know about the craft, spoken
void HangarSoundsStart();
void HangarSoundsStop();
bool HangarOpen(s32 kind, s32 place, s32 r5, s32 r6);
void HangarClose();
s32 HangarSceneDone();
bool HangarUpdate(f32 dt, Camera* camera);          // true: it is over
void HangarDraw(Camera* camera, bool begin);        // begin is for before the world is drawn
void HangarNear(s32 r3, s32 craft, bool same, s32 scene);       // the pilot stands at a craft, or -1 for none
void HangarChoose();                // that craft
void HangarPlaces(HangarPlace* pilot, HangarPlace* camera);     // untouched for most hangars; which is which is a guess

// What can be flown
bool AllMissionsMedal(bool bonus, s32 medal);       // whether the pilot has at least this medal in every mission
bool MissionMedal(s32 mission, s32 medal);
u32 CraftMask(s32 hangar, s32 mission);             // what stands in the hangar; the mission is not used
u32 HangarOldMask(s32 hangar, s32 mission);         // the rules of CraftMask and a few of the next one
u32 HangarMask(s32 hangar, s32 mission);            // what may be flown in the mission
u32 HangarUsable();
u32 HangarOffered();
