#pragma once

#include "Engine/TextBox.hpp"
#include "Game/Picture.hpp"
#include "Game/SelectGame.hpp"
#include "Game/WObject.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// (0x7FD69314 to 0x7FD795F3) The menus outside of the missions: the title, the options, the pilots, the missions' results.
// One source file of the game. Each screen has a function that sets it up and one that runs every frame. There are two of
// everything that shows, so that one screen can fade out while the next one appears.

enum FrontEndScreen {
    kScreenLicenses,
    kScreen1,
    kScreen2,
    kScreen3,
    kScreenTitle,
    kScreenDemo,
    kScreenOptions,
    kScreenLeaders,
    kScreenPasscodes,
    kScreenGame,
    kScreenGameDefaults,            // asks whether to reset them
    kScreenVideo,
    kScreenVideoConfirm,            // asks whether the picture can be seen
    kScreenVideoBack,               // it couldn't
    kScreenVideoDefaults,
    kScreenSound,
    kScreenVolume,
    kScreenSoundDefaults,
    kScreenSpecial,
    kScreenMovie,
    kScreenGallery,                 // FrontEnd::x04_: 0 the music, 1 the pictures
    kScreenCardError,               // loads the game; stays only when the memory card can't be used
    kScreenSave,                    // saves it and goes on to FrontEnd::x04_, row x08_
    kScreenPilots,
    kScreenPilotName,               // the letters of a new one
    kScreenPilotConfirm,
    kScreenPilotErase,
    kScreenLeave,                   // to the briefing; from any row but the first the last mission again
    kScreenWon,
    kScreenLost,
    kScreenResults,                 // FrontEnd::x04_: which screen came before it
    kScreenTraining,                // the results of mission 0
    kScreenWonAce,                  // in place of kScreenWon in the ace mode
    kScreenNoLives,                 // there is no such screen, but lbl_800962EF is this after the last life
    kScreenGameOver,
    kScreenCredits,
    kScreenAudioTest,
    kScreenEnding,                  // after mission 10, then kScreenWon
    kNumScreens,
    kScreenNone = kNumScreens       // no change is wanted
};

// FrontEnd::mHeld and mPressed.
enum FrontEndButton {
    kButtonUp = 1,
    kButtonDown = 2,
    kButtonLeft = 4,
    kButtonRight = 8,
    kButtonA = 0x10,
    kButtonB = 0x20,
    kButtonStart = 0x40
};

// The sounds of the menus, for fn_7FD5123C.
enum FrontEndSound {
    kSoundAccept = 0x1E1,
    kSoundBack,
    kSoundGood,
    kSoundBad,
    kSoundMove
};

struct FrontEnd;

// How a mission went, and what it takes for a medal (the resource "medalreqs": bronze, silver and gold for each mission).
struct MissionRecord {
    f32 mMinutes;
    u16 mDestroyed;                 // +0x04: enemies
    u16 mAccuracy;                  // +0x06: percent
    u16 mFriendliesLost;            // +0x08: in mission 15 what is in Stats::x4c_[2] instead, and more is better
    u32 mLivesLost;                 // +0x0C
    f32 mTargeting;                 // +0x10: percent of the time without the targeting computer, a guess
};
CHECK_SIZEOF(MissionRecord, 0x14);

// A function for a screen; the game keeps them as pointers to member functions.
struct FrontEndStep {
    s32 mOffset;
    s32 mVirtual;                   // -1 for a function that isn't
    void (*mStep)(FrontEnd*);

    void Call(FrontEnd* frontEnd) {
#ifdef __MWERKS__
        typedef void (FrontEnd::*Method)();
        (frontEnd->**reinterpret_cast<Method*>(this))();
#else
        mStep(frontEnd);
#endif
    }
};
CHECK_SIZEOF(FrontEndStep, 0xC);

// The menus' objects, OBJfrontend; the classes derived from it are in Game/FrontEndObjects.hpp.
struct FrontEndModel : WObject {
    u8 mKind;                       // +0xE0: index into lbl_7FDE6148
    s8 mShown;                      // +0xE1: -1 for a hidden one
    u8 x0e2_[2];
};
CHECK_SIZEOF(FrontEndModel, 0xE4);

// One of the animated models: the places the rows' texts hang on, the picture behind them. The kinds count from 5.
struct FrontEndObject : FrontEndModel {
    f32 mTime;                      // +0xE4: of its animation
    f32 mUntil;                     // +0xE8: where that stops, a guess
};
CHECK_OFFSETOF(FrontEndObject, mUntil, 0xE8);

// What stands in the menu behind a page of texts.
struct FrontEndPageObject : FrontEndObject {
    u8 mPage;                       // +0xEC
};
CHECK_OFFSETOF(FrontEndPageObject, mPage, 0xEC);

// The model of a row's mark.
struct FrontEndIconObject : FrontEndModel {
    u8 mPage;                       // +0xE4
    f32 mAngle;                     // +0xE8: degrees
    f32 mWantedSpeed;               // +0xEC: 0 and it turns on to the front
    f32 mSpeed;                     // +0xF0
    f32 mSize;                      // +0xF4: 0.26 to 0.5
    TextBox* mBox;                  // +0xF8
};
CHECK_OFFSETOF(FrontEndIconObject, mBox, 0xF8);

// The same for a call through their own part of the table: match.py wants the table in the struct itself.
struct FrontEndObjectFace;
struct FrontEndObjectFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0x4C];                  // as WObject's
    void (*SetUp)(FrontEndObjectFace*, s32 kind);   // +0x54
};
struct FrontEndObjectFace {
    u8 x00_[0x80];
    FrontEndObjectFaceTable* mTable;                // +0x80

    void SetUp(s32 kind) { mTable->SetUp(this, kind); }
};
CHECK_OFFSETOF(FrontEndObjectFace, mTable, 0x80);

extern AnimRange lbl_7FE1DFC8[24];                // the animations of the kinds from 5 on

// The mark beside a row.
struct FrontEndIcon {
    u8 mRight;                      // the other side of the row, a guess
    u8 mPage;
    s16 mNode;                      // +0x02: where it hangs, -1 for nowhere
    WObject* mObject;               // +0x04
    f32 mAngle;                     // +0x08: degrees
    f32 mWantedSpeed;               // +0x0C: 300 while its row is chosen
    f32 mSpeed;
    f32 mSize;                      // +0x14: 0.52 to 1
    f32 mScreenX;                   // +0x18: from the middle
    f32 mScreenY;
    f32 mX;                         // +0x20: beside its place
    f32 mY;
    TextBox* mBox;                  // +0x28
};
CHECK_SIZEOF(FrontEndIcon, 0x2C);

// The letters of the passcodes and the pilots' names, a ring that is turned with left and right.
struct LetterRing {
    enum { kNumLetters = 28 };

    u8 mOpen;
    u8 mLetter;                     // +0x01
    u8 mPage;
    u8 x03_;                        // the last argument of fn_7FD7B7E4
    f32 x04_;
    f32 x08_;
    f32 x0c_;
    f32 x10_;
    f32 x14_;
    f32 x18_;                       // 20, 150 when it opens
    f32 x1c_;
    u8 mChosen;                     // +0x20: the row with it is the chosen one
    Font* mFont;                    // +0x24
    u8 x28_;
    u8 mFrom;                       // +0x29
    u8 x2a_;
    f32 mLetters[kNumLetters][2];   // +0x2C
};
CHECK_OFFSETOF(LetterRing, mFrom, 0x29);
CHECK_SIZEOF(LetterRing, 0x10C);

// What runs over the picture from one screen to the next.
struct FrontEndWipe {
    enum { kNone = 3 };

    PictureFile* mFiles[2];
    GXTexObj mTextures[2];          // +0x08
    GXTexObj mScreen;               // +0x48: with mPixels
    u8 mState;                      // +0x68: 0 "verticleWipe", 1 "circularWipe", kNone when nothing runs
    u8 mFlipped;                    // +0x69: from the other side
    f32 mPlace;                     // +0x6C: of the edge, from 1 down
    void* mPixels;                  // +0x70: the picture drawn first
};
CHECK_SIZEOF(FrontEndWipe, 0x74);

// The pictures of the gallery. They are loaded one after the other.
struct Gallery {
    enum { kNumPictures = 27, kNone = 28, kNoFile = 29, kAny = 30 };
    enum State { kClosed, kOpen, kCloses };

    PictureFile* mFiles[kNumPictures];
    GXTexObj mTextures[kNumPictures];       // +0x06C
    u8 mLoaded[kNumPictures];       // +0x3CC
    u8 mState;                      // +0x3E7
    u8 mShown;                      // +0x3E8
    u8 x3e9_;                       // kNone
    u8 mLoading;                    // +0x3EA: kNoFile while nothing is read
    u8 mPage;                       // +0x3EB
};
CHECK_SIZEOF(Gallery, 0x3EC);

// A laser hits the chosen row.
struct FrontEndLaser {
    u8 mOn;
    u8 mRight;                      // the side it comes from
    u8 mPage;
    f32 mX;                         // +0x04
    f32 mY;
    GXTexObj mTexture;              // +0x0C
};
CHECK_SIZEOF(FrontEndLaser, 0x2C);

// The table of the ten best pilots.
struct LeaderTable {
    enum State { kHidden, kComes, kStays, kGoes, kSecondComes, kSecondStays, kSecondGoes, kLeaves, kLast, kSecondLast };

    f32 mTime;                      // seconds of the state
    f32 mOffset;                    // +0x04: from where it stays
    f32 mLeftAt;                    // +0x08: mOffset when it was let go
    u8 mState;                      // +0x0C
    u8 mPage;
    u8 mFirstFive;                  // +0x0E: 0 for the places from 6 to 10
};
CHECK_SIZEOF(LeaderTable, 0x10);

struct FrontEnd {
    enum {
        kNumTexts = 70,
        kNumIcons = 9,
        kCodeLength = 8
    };

    u8 mNextScreen;                 // +0x0000: a FrontEndScreen
    u8 mNextRow;                    // +0x0001: the chosen row of the next one
    u8 mSideways;                   // +0x0002: left and right choose, not up and down
    s32 x04_;                       // the letters of the passcode, the sound that is set, the movie: each screen's own
    s32 x08_;
    s32 x0c_;
    f32 x10_;
    char mCode[10];                 // +0x0014: a color code, then the passcode with dashes to its end; or a pilot's name
    u8 x1e_[5];
    s8 mRow;                        // +0x0023: the chosen one
    s8 mNumRows;                    // +0x0024: the first texts are the rows
    s8 mFirstRow;                   // +0x0025: the first that can be chosen
    f32 mDelay;                     // +0x0028: seconds until the next screen
    f32 mIdle;                      // +0x002C: seconds until the demo
    u8 mPictureFades;               // +0x0030: these three have to be gone before the next screen
    u8 mTextsFade;
    u8 mObjectsLeave;
    u8 x33_;                        // +0x0033: starts the camera's flights again
    u8 mKeepsIcons;                 // +0x0034
    u8 x35_;                        // +0x0035: 3 when no wipe is wanted
    u8 mFromMission;                // +0x0036: a guess; the leaders go on to the title
    f32 x38_;                       // +0x0038
    u8 x3c_;                        // +0x003C: the leaders show
    u8 mChanging;                   // +0x003D: the next screen is on its way
    u8 mPage;                       // +0x003E: which of the two
    u8 x3f_;
    MissionRecord* mMedals;         // +0x0040: the resource "medalreqs", three for each mission
    u8 mRowOrders[2][kNumIcons];    // +0x0044
    u8* mRowOrder;                  // +0x0058
    u8 x5c_[2];
    f32 x60_[2];
    f32 x68_[2];
    TextBox mTextBoxes[2][kNumTexts];       // +0x0070
    TextBox* mTexts;                // +0x3B80: this one and the pointers below are this page's
    Font* mFont;                    // +0x3B84
    u8 x3b88_[4];
    u32 mBlinkIds[2][2];            // +0x3B8C: the fades of the chosen row's text
    u32* mBlinks;                   // +0x3B9C
    u32 mFade;                      // +0x3BA0
    u8 mNumTexts;                   // +0x3BA4
    u8 mNumShown[2];                // +0x3BA5
    s8 mOtherRows[2][kNumTexts];    // +0x3BA7
    s8* mOtherRow;                  // +0x3C34: the row a text behind the rows belongs to, its other state; -1
    f32 mTextAlpha;                 // +0x3C38: 0 to 255
    f32 mAlphas[2][kNumTexts];      // +0x3C3C
    f32* mAlpha;                    // +0x3E6C
    f32 mGlows[2][kNumTexts];       // +0x3E70
    f32* mGlow;                     // +0x40A0: 1 for the chosen row
    f32 mWidths[2][kNumTexts];      // +0x40A4
    f32* mTextX;                    // +0x42D4
    s32 mTextNodes[2][kNumTexts];   // +0x42D8
    s32* mTextNode;                 // +0x4508: the node of the animated model that a text hangs on, -1 for none
    Mtx34 mMatrices[2][kNumTexts];  // +0x450C
    GXTexObj mTextures[9];          // +0x5F4C
    GXTexObj mSmoke;                // +0x606C
    f32 mSmokeTime;                 // +0x608C
    u8 mPicture;                    // +0x6090: 2 for none
    u8 mNextPicture;                // +0x6091: 3 for no change
    f32 mPictureAlpha;              // +0x6094
    Picture mPictures[1];           // +0x6098
    FrontEndObject* mFlights[5];    // +0x60F4
    FrontEndObject* mMenuObjects[2][24];    // +0x6108
    FrontEndObject** mMenus;        // +0x61C8
    FrontEndObject* mBackObjects[2][7];     // +0x61CC
    FrontEndObject** mBacks;        // +0x6204
    FrontEndIcon mIcons[2][kNumIcons];      // +0x6208
    FrontEndIcon* mIcon;            // +0x6520
    WObject* mIconObjects[2][kNumIcons];    // +0x6524
    WObject** mIconObject;          // +0x656C
    u8 mMenuKinds[2];               // +0x6570: 30 for none; also as an index, 5 for the first
    u8 mNextMenuKind;
    u8 mBackKinds[2];               // +0x6573: 22 for none, 14 for the first
    u8 mNextBackKind;
    u8 mThirdKinds[2];              // +0x6576: 10 for none
    u8 mNextThirdKind;
    u8 mBarShows;                   // +0x6579: the volume's
    f32 mBarAlpha;                  // +0x657C: 0 to 1
    f32 mBarLevel;                  // +0x6580: 0 to 1
    f32 mBarY;                      // +0x6584
    u8 mVolumeMoved;                // +0x6588
    LetterRing mRing;               // +0x658C
    u8 mHeld;                       // +0x6698: FrontEndButtons
    u8 mPressed;                    // +0x6699: once, then again and again while held
    u8 x669a_;
    u8 x669b_;
    f32 x669c_;
    FrontEndWipe mWipe;             // +0x66A0
    WObject* mRingObject;           // +0x6714
    FrontEndLaser mLaser;           // +0x6718
    SelectGame mSelectGame;         // +0x6744: the ring of saved games
    LeaderTable mLeaders;           // +0x6774
    s8 mCommentaryOff;              // +0x6784: these four are texts of the special features, -1 for none
    s8 mCommentaryOn;
    s8 mAceOff;
    s8 mAceOn;
    f32 x6788_;
    f32 x678c_;
    u8 mClip;                       // +0x6790: the movie behind the menu; 255 for none
    u8 mNextClip;                   // +0x6791: 20 for no change
    u8 x6792_[2];
    Gallery mGallery;               // +0x6794
};
CHECK_OFFSETOF(FrontEnd, mDelay, 0x28);
CHECK_OFFSETOF(FrontEnd, mRowOrder, 0x58);
CHECK_OFFSETOF(FrontEnd, mTextBoxes, 0x70);
CHECK_OFFSETOF(FrontEnd, mBlinks, 0x3B9C);
CHECK_OFFSETOF(FrontEnd, mOtherRow, 0x3C34);
CHECK_OFFSETOF(FrontEnd, mTextNode, 0x4508);
CHECK_OFFSETOF(FrontEnd, mSmokeTime, 0x608C);
CHECK_OFFSETOF(FrontEnd, mFlights, 0x60F4);
CHECK_OFFSETOF(FrontEnd, mIcon, 0x6520);
CHECK_OFFSETOF(FrontEnd, mMenuKinds, 0x6570);
CHECK_OFFSETOF(FrontEnd, mRing, 0x658C);
CHECK_OFFSETOF(FrontEnd, mPressed, 0x6699);
CHECK_OFFSETOF(FrontEnd, mRingObject, 0x6714);
CHECK_OFFSETOF(FrontEnd, mCommentaryOff, 0x6784);
CHECK_SIZEOF(FrontEnd, 0x6B80);

extern FrontEnd* lbl_800962E8;
extern u8 lbl_800962EF;             // the current FrontEndScreen
extern u8 lbl_800962F0;             // the settings were changed since the last start, a guess
extern u8 lbl_800962F1;             // the credits were chosen from the special features
extern s8 lbl_800962F2;             // the pilot's place in the table of the leaders, -1 for none
extern u8 lbl_800962F3;             // the demo's number
extern u8 lbl_800962F4;             // how often it was shown
extern f32 lbl_800962F8;            // seconds since the menus began
extern FrontEndStep lbl_7FDE2E04[kNumScreens];      // sets a screen up
extern FrontEndStep lbl_7FDE3170[kNumScreens];      // runs it for a frame; null for some

// What the two tables hold, in the order of enum Screen
void LicensesSetup(FrontEnd* frontEnd);
void fn_7FD6C070(FrontEnd* frontEnd);
void fn_7FD6C074(FrontEnd* frontEnd);
void fn_7FD6C090(FrontEnd* frontEnd);
void fn_7FD6C094(FrontEnd* frontEnd);
void fn_7FD6C0B0(FrontEnd* frontEnd);
void fn_7FD6C0B4(FrontEnd* frontEnd);
void fn_7FD6C0D0(FrontEnd* frontEnd);
void TitleSetup(FrontEnd* frontEnd);
void TitleInput(FrontEnd* frontEnd);
void DemoSetup(FrontEnd* frontEnd);
void DemoUpdate(FrontEnd* frontEnd);
void OptionsSetup(FrontEnd* frontEnd);
void OptionsInput(FrontEnd* frontEnd);
void LeadersSetup(FrontEnd* frontEnd);
void LeadersInput(FrontEnd* frontEnd);
void PasscodesSetup(FrontEnd* frontEnd);
void PasscodesInput(FrontEnd* frontEnd);
void GameSettingsSetup(FrontEnd* frontEnd);
void GameSettingsInput(FrontEnd* frontEnd);
void GameDefaultsSetup(FrontEnd* frontEnd);
void GameDefaultsInput(FrontEnd* frontEnd);
void VideoSettingsSetup(FrontEnd* frontEnd);
void VideoSettingsInput(FrontEnd* frontEnd);
void VideoConfirmSetup(FrontEnd* frontEnd);
void VideoConfirmInput(FrontEnd* frontEnd);
void VideoFallBackSetup(FrontEnd* frontEnd);
void VideoDefaultsSetup(FrontEnd* frontEnd);
void VideoDefaultsInput(FrontEnd* frontEnd);
void SoundSettingsSetup(FrontEnd* frontEnd);
void SoundSettingsInput(FrontEnd* frontEnd);
void VolumeSetup(FrontEnd* frontEnd);
void VolumeInput(FrontEnd* frontEnd);
void SoundDefaultsSetup(FrontEnd* frontEnd);
void SoundDefaultsInput(FrontEnd* frontEnd);
void SpecialFeaturesSetup(FrontEnd* frontEnd);
void SpecialFeaturesInput(FrontEnd* frontEnd);
void FeatureMovieSetup(FrontEnd* frontEnd);
void FeatureMovieUpdate(FrontEnd* frontEnd);
void GallerySetup(FrontEnd* frontEnd);
void GalleryInput(FrontEnd* frontEnd);
void CardErrorSetup(FrontEnd* frontEnd);
void CardErrorInput(FrontEnd* frontEnd);
void SaveScreenSetup(FrontEnd* frontEnd);
void SaveScreenInput(FrontEnd* frontEnd);
void PilotsSetup(FrontEnd* frontEnd);
void PilotsInput(FrontEnd* frontEnd);
void PilotNameSetup(FrontEnd* frontEnd);
void PilotNameInput(FrontEnd* frontEnd);
void PilotConfirmSetup(FrontEnd* frontEnd);
void PilotConfirmInput(FrontEnd* frontEnd);
void PilotEraseSetup(FrontEnd* frontEnd);
void PilotEraseInput(FrontEnd* frontEnd);
void LeaveSetup(FrontEnd* frontEnd);
void LeaveUpdate(FrontEnd* frontEnd);
void WonSetup(FrontEnd* frontEnd);
void WonUpdate(FrontEnd* frontEnd);
void LostSetup(FrontEnd* frontEnd);
void LostUpdate(FrontEnd* frontEnd);
void ResultsSetup(FrontEnd* frontEnd);
void ResultsInput(FrontEnd* frontEnd);
void TrainingSetup(FrontEnd* frontEnd);
void TrainingInput(FrontEnd* frontEnd);
void WonAceSetup(FrontEnd* frontEnd);
void GameOverSetup(FrontEnd* frontEnd);
void GameOverInput(FrontEnd* frontEnd);
void CreditsSetup(FrontEnd* frontEnd);
void CreditsUpdate(FrontEnd* frontEnd);
void AudioTestSetup(FrontEnd* frontEnd);
void AudioTestUpdate(FrontEnd* frontEnd);
void EndingSetup(FrontEnd* frontEnd);
void EndingUpdate(FrontEnd* frontEnd);

void FrontEndUnusedNew();                                         // memory that nothing uses, for the pilots' data
void FrontEndUnusedDelete();                                         // frees it
bool FrontEndIsDemo();                                         // whether this is the demo
void FrontEndBegin();                                         // when the game starts
void FrontEndNew();                                         // makes lbl_800962E8
void FrontEndInit(FrontEnd* frontEnd);
void FrontEndDelete(FrontEnd* frontEnd);                       // frees it
void FrontEndUpdate(FrontEnd* frontEnd);                       // every frame
void FrontEndSetObjects(FrontEnd* frontEnd, u8 menu, s32 third, s32 back, s32 always);     // the animated models of the next screen
void FrontEndMarkRow(FrontEnd* frontEnd);                       // the chosen row blinks, the others don't
void FrontEndDrawPages(FrontEnd* frontEnd, s32 second);          // draws it
void FrontEndDrawBar(FrontEnd* frontEnd);                       // draws the volume's bar
void FrontEndShowScreen(FrontEnd* frontEnd, u8 screen, u8 row);    // shows a screen
void FrontEndGoTo(FrontEnd* frontEnd, u8 screen, u8 row);    // goes to another one, when this one has gone
void GameSettingsShow(FrontEnd* frontEnd, s32 row);              // shows the switches of the game's settings as they are
void ConfirmDefaultsSetup(FrontEnd* frontEnd, const char* title);    // asks whether to reset settings
void VideoSettingsShow(FrontEnd* frontEnd);                       // shows the picture's mode
void SoundSettingsShow(FrontEnd* frontEnd);                       // shows mono or stereo
void SpecialFeaturesShow(FrontEnd* frontEnd);                       // shows the switches of the special features

void FrontEndDrawMovie(FrontEnd* frontEnd);                     // draws the movie of kScreenMovie, or nothing but black
void PilotsShow(FrontEnd* frontEnd);                            // the five names, the current one first, and its medals
void PilotNameShow(FrontEnd* frontEnd);                         // the letters so far
void ResultsKeep(FrontEnd* frontEnd);                           // the medal and the points go to the pilot, and are saved
void FrontEndCheckAce(FrontEnd* frontEnd);                      // unlocks the ace mode if everything is done

// Behind the screens' functions
bool fn_7FD7646C();                                         // LoseLife
void fn_7FD76500(FrontEnd* frontEnd, s32 picture);          // the next picture
void MissionResults(const FrontEnd* frontEnd, MissionRecord* record);    // how the last mission went
s32 MedalRank(const FrontEnd* frontEnd, const MissionRecord* record);    // the medal for it: 2 to 4, 1 for none, 5 for nothing new
void fn_7FD767BC(FrontEnd* frontEnd, s32 page);              // sets the pointers to the page's things
void fn_7FD768B4(FrontEnd* frontEnd);
void fn_7FD76904(FrontEnd* frontEnd);
void fn_7FD7695C(FrontEnd* frontEnd, s32 clip);             // the next movie behind the menu, 21 for any
void fn_7FD77158(FrontEndLaser* laser, s32 text, s32 r5, u8 page);      // shoots at a text
void fn_7FD77924(FrontEndIcon* icon);                       // clears it
void fn_7FD77960(FrontEndIcon* icon, s16 node);             // hangs it on the menu's model
void fn_7FD780A8(LeaderTable* leaders, bool r4);            // shows them
void fn_7FD78100(LeaderTable* leaders);                     // lets them go
void fn_7FD7883C(LeaderTable* leaders);                     // on to the next ones
void fn_7FD79DE0(FrontEndObject* flight);                   // starts it again
void fn_7FD79DCC(FrontEndObject* flight);                   // lets it begin, a guess
void fn_7FD7A344(FrontEndObject* object, f32 time);         // sets the time of the movie on it, a guess
void fn_7FD7AC10(WObject* ring);                            // shows it
void fn_7FD7AC28(WObject* ring);
void fn_7FD7AEF4(FrontEndWipe* wipe);                       // starts it
void fn_7FD7B7E4(LetterRing* ring, u8 page, u8 r5);         // opens it
void fn_7FD7B92C(LetterRing* ring);                         // closes it
char fn_7FD7C490(const LetterRing* ring);                   // the letter in front

// The parts' constructors, destructors and frames
void* fn_7FD775A4(FrontEndIcon* icon);
void* fn_7FD7B720(LetterRing* ring);
void* fn_7FD7AE04(FrontEndWipe* wipe);
void* fn_7FD770B4(FrontEndLaser* laser);
void* fn_7FD7809C(LeaderTable* leaders);
void* fn_7FD7885C(Gallery* gallery);
void* fn_7FD78930(Gallery* gallery, s16 how);
void* fn_7FD770CC(FrontEndLaser* laser, s16 how);
void* fn_7FD7AEA0(FrontEndWipe* wipe, s16 how);
void* fn_7FD7B7A4(LetterRing* ring, s16 how);
void fn_7FD76A34(FrontEnd* frontEnd);                       // draws the table of the leaders
void fn_7FD7710C(FrontEndLaser* laser);                     // loads it
void fn_7FD7726C(FrontEndLaser* laser);
void fn_7FD77340(FrontEndLaser* laser);                     // draws it
void fn_7FD775DC();
void fn_7FD775E8();
void fn_7FD778EC();
void fn_7FD779BC(FrontEndIcon* icon);
void fn_7FD77C50();
void fn_7FD77DCC(FrontEndIcon* icon);                       // draws it
void fn_7FD78084(FrontEndIcon* icon);                       // its row is chosen
void fn_7FD78090(FrontEndIcon* icon);                       // it isn't
void fn_7FD78150(LeaderTable* leaders);
void fn_7FD789B4(Gallery* gallery);                              // opens the gallery
void fn_7FD789CC(Gallery* gallery);                              // closes it
void fn_7FD78D88(Gallery* gallery, s32 picture);                 // shows one, 30 for any
void fn_7FD789D8(Gallery* gallery);
void fn_7FD78AD0(Gallery* gallery);
WObject* fn_7FD799B8();                                     // the camera's flights
WObject* fn_7FD79DEC();                                     // a FrontEndPageObject
void fn_7FD7A288(FrontEndObject* object, s32 node, Mtx34* out);     // the place of one of its model's nodes
WObject* fn_7FD7A3A8();                                     // a FrontEndIconObject
WObject* fn_7FD7A8C4();                                     // the letters' ring
void fn_7FD7AF84(FrontEndWipe* wipe);
void fn_7FD7B0DC(FrontEndWipe* wipe, s32 second);           // draws it, behind the first page and behind the second
void fn_7FD7B10C(FrontEndWipe* wipe, s32 second);
void fn_7FD7B938(LetterRing* ring, u8 held);
void fn_7FD7BE60(LetterRing* ring, u8 page);                // draws it
