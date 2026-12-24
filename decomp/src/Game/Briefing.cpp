#include "Game/Briefing.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/ScreenFade.hpp"
#include "Engine/TextBox.hpp"
#include "Engine/Vec.hpp"
#include "Engine/Video.hpp"
#include "Game/BriefingCamera.hpp"
#include "Game/BriefingCraft.hpp"
#include "Game/CameraView.hpp"
#include "Game/Controls.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/Game.hpp"
#include "Game/Hangar.hpp"
#include "Game/HudSprite.hpp"
#include "Game/Music.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/ObjFurniture.hpp"
#include "Game/ObjPilot.hpp"
#include "Game/ObjProjection.hpp"
#include "Game/Packages.hpp"
#include "Game/Progress.hpp"
#include "Game/Sounds.hpp"
#include "Game/Text.hpp"
#include "Game/Voice.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"

enum {
    kNumRows = 2,
    kNumColumns = 13,
    kBonusShift = 16,               // the second row's bits in a pilot's record
    kNumLevels = 18,
    kNumIcons = 8,
    kWidth = 640,
    kHeight = 264
};

enum Action { kActionNone, kActionLeft, kActionRight, kActionUp, kActionDown, kActionAccept, kActionBack, kActionVoice };

enum State { kStatePick, kStateBuy = 2, kStateCraft, kStateLeave };

enum { kGoOn, kGoBack };

enum {
    kSoundRoom1 = 0x1DD,
    kSoundRoom2,
    kSoundMove,
    kSoundAccept = 0x1E1,
    kSoundBack,
    kSoundBuy,
    kSoundRefuse,
    kSoundAnswer
};

enum {
    kTextPickMission,
    kTextPickCraft,
    kTextDescription,
    kTextCannotBuy,
    kTextCanBuy,
    kTextCannotBuySingle,
    kTextCanBuySingle,
    kTextBuyYes,
    kTextBuyNo
};

// The place of each level: the column, then the row
const u8 kPlaces[kNumLevels][2] = {
    {0, 0}, {1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {8, 0},
    {9, 0}, {10, 0}, {1, 1}, {3, 1}, {0, 0}, {0, 0}, {12, 1}, {10, 1}, {11, 1}
};
const u8 kHangars[kNumLevels] = {19, 20, 19, 18, 19, 19, 19, 19, 19, 19, 19, 19, 19, 19, 19, 19, 21, 21};
const u16 kVoices[kNumLevels] = {
    0x65B, 0x63D, 0x63E, 0x640, 0x646, 0x647, 0x64A, 0x64E, 0x792,
    0x655, 0x658, 0x765, 0x791, 0xFFFF, 0xFFFF, 0x751, 0x793, 0x794
};
const s16 kIconRises[kNumIcons] = {-5, -4, -5, -5, -5, -5, -5, -5};
const f32 kIconScales[kNumIcons] = {1.0f, 1.0f, 0.6f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f};
const u8 kIconShadows[kNumIcons] = {0, 0, 1, 1, 0, 0, 0, 0};
// For each class of craft its number in the hangar
const s32 kHangarChoices[] = {0, 3, 2, 8, 4, 1, 5, 5, 6, 7, 12, 13, 10, 9, -1};

BriefingLight kLightDark = {{{64, 64, 64, 0}, {120, 120, 180, 0}}, 45.0f, 10.0f};
BriefingLight kLightRoom = {{{32, 32, 32, 0}, {50, 50, 70, 0}}, 45.0f, 10.0f};
const char* kTexts[] = {
    "frntend/rbr/selmission", "frntend/rbr/availcraft", "frntend/rbr/lvldesc", "frntend/rbr/unlock1",
    "frntend/rbr/unlock2", "frntend/rbr/unlock1Single", "frntend/rbr/unlock2Single", "frntend/rbr/unlockyes",
    "frntend/rbr/unlockno", "frntend/rbr/blasters", "frntend/rbr/advblasters", "frntend/rbr/shields",
    "frntend/rbr/advshields", "frntend/rbr/weapons", "frntend/rbr/testdesc"
};
const char* kLevelTexts[kNumLevels] = {
    "frntend/rbr/lvl/l00", "frntend/rbr/lvl/l01", "frntend/rbr/lvl/l02", "frntend/rbr/lvl/l03", "frntend/rbr/lvl/l04",
    "frntend/rbr/lvl/l05", "frntend/rbr/lvl/l06", "frntend/rbr/lvl/l07", "frntend/rbr/lvl/l08", "frntend/rbr/lvl/l09",
    "frntend/rbr/lvl/l10", "frntend/rbr/lvl/b01", "frntend/rbr/lvl/b02", nullptr, nullptr, "frntend/rbr/lvl/b05",
    "frntend/rbr/lvl/b06", "frntend/rbr/lvl/b07"
};
BriefingMission sMissions[kNumRows][kNumColumns] = {
    {{3, 0, 0, 0}, {3, 1, 0, 1}, {3, 2, 0, 2}, {3, 3, 0, 3}, {3, 4, 0, 4}, {3, 5, 0, 5}, {3, 6, 0, 6}, {3, 7, 0, 7},
     {3, 8, 0, 8}, {3, 9, 0, 9}, {3, 10, 0, 10}, {0, 0xFF, 0, 0}, {0, 0xFF, 0, 0}},
    {{0, 0xFF, 0, 0}, {3, 11, 20, 11}, {0, 0xFF, 0, 0}, {3, 12, 30, 12}, {0, 0xFF, 0, 0}, {0, 0xFF, 0, 0},
     {0, 0xFF, 0, 0}, {0, 0xFF, 0, 0}, {0, 0xFF, 0, 0}, {0, 0xFF, 0, 0}, {3, 16, 30, 13}, {3, 17, 40, 14},
     {3, 15, 20, 15}}
};
const char* kIconFiles[kNumIcons] = {
    "xbutton", "ybutton", "abutton", "bbutton", "mBronze", "mSilver", "mGold", "mCrystal"
};
u16 kArrowLeft[2] = {'<', 0};
u16 kArrowRight[2] = {'>', 0};
u16 kNoMedal[1] = {0};
u16 kMedalBronze[2] = {0x14, 0};     // icons of the font, see kIconFiles
u16 kMedalSilver[2] = {0x15, 0};
u16 kMedalGold[2] = {0x16, 0};
u16 kMedalCrystal[2] = {0x17, 0};

u32 sNumObjects;
void* sPixels;
f32 sLight;                         // 0 to 1
f32 sLightWait;                     // seconds
Font* sFont;
Font* sTitleFont;
f32 sCameraTime;
u32 sRoomSound1;
u32 sRoomSound2;
s32 sColumn;
u8 sRow;
bool sMovedSideways;
bool sMovedUpDown;
f32 sRepeat;
f32 sVoiceWait;
u8 sLeaving;
s32 sWay;
s32 sState;
f32 sPicture;                       // the whole picture's brightness
f32 sLeaveTime;
f32 sMedalAlpha;
u8 sMedalShown;
s32 sShownColumn;
u8 sShownRow;
TextBox* sTitle;
u32 sTitleFade;
TextBox* sHeading;
u32 sHeadingFade;
f32 sHeadingAlpha;
TextBox* sDescription;
f32 sDescriptionAlpha;
f32 sIdleAlpha;
TextBox* sPrice;
f32 sPriceAlpha;
TextBox* sQuestion;
f32 sQuestionAlpha;
u8 sYes;
TextBox* sLeft;
TextBox* sRight;
f32 sArrowsAlpha;
TextBox* sMedalLeft;
TextBox* sMedalRight;
f32 sBrightness;
u8 sLit;
BriefingCraft* sCraft;
u8 sFaded;
u8 sCheated;                        // the pilot doesn't come back to such a mission

ObjectId sObjects[64];
GXTexObj sTexture;
BriefingLight sLightNow;
HudSprite sIcons[kNumIcons];
u16 sText[256];

static inline const u16* TextOf(const char* name) {
    const TextEntry* const entry = TextGetByName(name);
    return entry->mText;
}

static inline BriefingMission* Mission() { return &sMissions[sRow][sColumn]; }

static inline bool CanBuy(const BriefingMission* mission) {
    if (mission->mState != BriefingMission::kForSale) return false;
    return gProgress.mPilots[gProgress.mPilot].mPoints >= mission->mPrice;
}

const u16* BriefingText(s32 number) { return TextOf(kTexts[number]); }

static inline s32 MedalOf(u8 mission) {
    const s32 medal = gProgress.mPilots[gProgress.mPilot].mMedals[mission];
    return medal;
}

void BriefingSetMissions(u32 open, u32 forSale) {
    open &= 0x1C0A07FF;
    forSale &= 0x1C0A07FF;
    u32 low = 1;
    u32 high = 1 << kBonusShift;
    for (u32 column = 0; column < kNumColumns; column++, high <<= 1, low <<= 1) {
        u32 bit = low;
        for (u32 row = 0; row < kNumRows; row++, bit = high) {
            if (open & bit) {
                sMissions[row][column].mState = BriefingMission::kOpen;
            } else if (forSale & bit) {
                if (row == 0) {
                    sMissions[row][column].mState = BriefingMission::kForSale;
                } else if (sMissions[0][column].mState == BriefingMission::kNone) {
                    if (column == 0) {
                        sMissions[1][column].mState = BriefingMission::kForSale;
                    } else if (sMissions[1][column - 1].mState == BriefingMission::kOpen) {
                        const s32 medal = MedalOf(sMissions[1][column - 1].mMission);
                        if (medal != 1 && medal != 0)
                            sMissions[1][column].mState = BriefingMission::kForSale;
                        else
                            sMissions[1][column].mState = BriefingMission::kNone;
                    } else {
                        sMissions[1][column].mState = BriefingMission::kNone;
                    }
                } else if (sMissions[0][column].mState == BriefingMission::kOpen) {
                    const s32 medal = MedalOf(sMissions[0][column].mMission);
                    if (medal != 1 && medal != 0)
                        sMissions[1][column].mState = BriefingMission::kForSale;
                    else
                        sMissions[1][column].mState = BriefingMission::kNone;
                } else {
                    sMissions[1][column].mState = BriefingMission::kNone;
                }
            } else if (sMissions[row][column].mState != BriefingMission::kNone) {
                sMissions[row][column].mState = BriefingMission::kLocked;
            }
        }
    }
}

void BriefingGetMissions(u32* open, u32* forSale) {
    u32 column;
    const u32 bought = gProgress.mPilots[gProgress.mPilot].mForSale;
    *open = 0;
    *forSale = 0;
    for (column = 0; column < kNumColumns; column++) {
        for (u32 row = 0; row < kNumRows; row++) {
            const u32 bit = 1 << (column + row * kBonusShift);
            if (sMissions[row][column].mState == BriefingMission::kOpen)
                *open |= bit;
            else if (sMissions[row][column].mState == BriefingMission::kForSale)
                *forSale |= bit;
            else if (sMissions[row][column].mState == BriefingMission::kLocked && (bought & bit))
                *forSale |= bit;
            else if (sMissions[row][column].mState == BriefingMission::kNone && (bought & bit))
                *forSale |= bit;
        }
    }
}

static inline Font* LoadFont(const char* name, const char* infoFile, const char* mapFile) {
    void* const info = fn_7FD5A8A4(infoFile, nullptr);
    void* const map = fn_7FD5A8A4(mapFile, nullptr);
    return FontLoadStyle(name, 24, 400, false, info, map);
}

static inline bool IsOn(u8 flag) { return flag; }

static inline void LoadIcons() {
    for (u32 i = 0; i < kNumIcons; i++) {
        fn_7FC6910C(&sIcons[i], fn_7FD5A8A4(kIconFiles[i], nullptr), true, 0);
        sIcons[i].mFlags |= HudSprite::kKeepPixels;
        fn_7FD2C284(sFont, i + 0x10, &sIcons[i].mTexture, 20, 20, kIconRises[i], IsOn(kIconShadows[i]),
                    kIconScales[i] / 0.3666665f);
    }
}

static char sTitleInfo[] = "FranklinGotCdITC_24_400_N/info";
static char sTitleMap[] = "FranklinGotCdITC_24_400_N/map";
static char sTitleName[] = "FranklinGotCdITC";
static char sTextInfo[] = "FranklinGothicNo2_24_400_N/info";
static char sTextMap[] = "FranklinGothicNo2_24_400_N/map";
static char sTextName[] = "FranklinGothicNo2";

void BriefingOpen() {
    u32 open = gProgress.mPilots[gProgress.mPilot].mOpen;
    u32 forSale = gProgress.mPilots[gProgress.mPilot].mForSale;
    sCheated = false;
    if (gProgress.mCheats & 1) {
        sCheated = true;
        open |= 0x7FF;
        forSale |= 0x7FF;
    }
    if ((open & 2) && (gProgress.mCheats & 0x100000)) {
        sCheated = true;
        open |= 0x20000;
        forSale |= 0x20000;
    }
    if ((open & 8) && (gProgress.mCheats & 0x10000)) {
        sCheated = true;
        open |= 0x80000;
        forSale |= 0x80000;
    }
    if ((open & 0x400) && (gProgress.mCheats & 0x40000)) {
        sCheated = true;
        open |= 0x4000000;
        forSale |= 0x4000000;
    }
    if ((open & 0x4000000) && (gProgress.mCheats & 0x80000)) {
        sCheated = true;
        open |= 0x8000000;
        forSale |= 0x8000000;
    }
    if ((open & 0x8000000) && (gProgress.mCheats & 0x20000)) {
        sCheated = true;
        open |= 0x10000000;
        forSale |= 0x10000000;
    }
    BriefingSetMissions(open, forSale);
    VideoSetSize(kWidth, kHeight, true, 0);
    CameraSetAspect(2.1052632f);
    sPixels = HeapAlloc(fn_80034A10(kWidth, kHeight, 4, 0, 1), 0x20000);
    fn_80034C34(&sTexture, sPixels, kWidth, kHeight, 4, 0, 0, 0);
    FurnitureLoad();
    BriefingPilotsLoad();
    ProjectionsLoad();

    sTitleFont = LoadFont(sTitleName, sTitleInfo, sTitleMap);
    sFont = LoadFont(sTextName, sTextInfo, sTextMap);
    LoadIcons();
    BriefingCraftLoad();

    sTitle = new TextBox;
    fn_7FD3EA2C(sTitle, sTitleFont);
    fn_7FD3E9A4(sTitle, 320.0f, 385.0f);
    fn_7FD3E9D4(sTitle, true, 2.2f, 2.2f, 0.7f);
    fn_7FD3E9C0(sTitle, 2);
    fn_7FD3EA00(sTitle, 0, 251, 227, 81, 255);
    sTitleFade = 0;

    sHeading = new TextBox;
    fn_7FD3EA2C(sHeading, sTitleFont);
    fn_7FD3E9A4(sHeading, 320.0f, 80.0f);
    fn_7FD3E9C0(sHeading, 2);
    fn_7FD3EA00(sHeading, 0, 251, 227, 81, 255);
    fn_7FD3E454(sHeading, TextOf(kTexts[kTextPickMission]));
    sHeadingFade = 0;

    sDescription = new TextBox;
    fn_7FD3EA2C(sDescription, sFont);
    fn_7FD3E9A4(sDescription, 320.0f, 106.0f);
    fn_7FD3E9D4(sDescription, true, 1.5f, 1.5f, 0.7f);
    fn_7FD3E9C0(sDescription, 2);
    fn_7FD3EA00(sDescription, 0, 255, 255, 255, 255);
    fn_7FD3EA1C(sDescription, 0.75f * 0.3666665f);
    fn_7FD3E454(sDescription, TextOf(kTexts[kTextDescription]));

    sPrice = new TextBox;
    fn_7FD3EA2C(sPrice, sFont);
    fn_7FD3E9A4(sPrice, 320.0f, 210.0f);
    fn_7FD3E9D4(sPrice, true, 1.5f, 1.5f, 0.7f);
    fn_7FD3E9C0(sPrice, 2);
    fn_7FD3EA00(sPrice, 0, 255, 255, 255, 255);
    fn_7FD3EA00(sPrice, 1, 100, 255, 100, 255);
    fn_7FD3EA1C(sPrice, 0.3666665f);

    sQuestion = new TextBox;
    fn_7FD3EA2C(sQuestion, sFont);
    fn_7FD3E9A4(sQuestion, 320.0f, 210.0f);
    fn_7FD3E9D4(sQuestion, true, 1.5f, 1.5f, 0.7f);
    fn_7FD3E9C0(sQuestion, 2);
    fn_7FD3EA00(sQuestion, 0, 255, 255, 255, 255);
    fn_7FD3EA00(sQuestion, 1, 251, 227, 81, 255);
    fn_7FD3EA00(sQuestion, 2, 255, 100, 120, 255);
    fn_7FD3EA00(sQuestion, 3, 255, 100, 120, 255);
    fn_7FD3EA1C(sQuestion, 0.3666665f);
    static GXColor sFades[] = {{251, 227, 81, 255}, {255, 100, 120, 255}, {251, 227, 81, 0}, {251, 227, 81, 255}};
    fn_7FD3F0C0(sQuestion, 2, &sFades[0], &sFades[1], TextFade::kLoops, 1.5f);

    sLeft = new TextBox;
    fn_7FD3EA2C(sLeft, sTitleFont);
    fn_7FD3E9A4(sLeft, 100.0f, 381.0f);
    fn_7FD3E9C0(sLeft, 3);
    fn_7FD3E9D4(sLeft, true, 2.2f, 2.2f, 0.7f);
    fn_7FD3EA1C(sLeft, 0.7f);
    fn_7FD3F0C0(sLeft, 0, &sFades[2], &sFades[3], TextFade::kLoops, 0.4f);
    fn_7FD3E454(sLeft, kArrowLeft);

    sRight = new TextBox;
    fn_7FD3EA2C(sRight, sTitleFont);
    fn_7FD3E9A4(sRight, 540.0f, 381.0f);
    fn_7FD3E9C0(sRight, 0);
    fn_7FD3E9D4(sRight, true, 2.2f, 2.2f, 0.7f);
    fn_7FD3EA1C(sRight, 0.7f);
    fn_7FD3F0C0(sRight, 0, &sFades[2], &sFades[3], TextFade::kLoops, 0.4f);
    fn_7FD3E454(sRight, kArrowRight);

    sMedalLeft = new TextBox;
    fn_7FD3EA2C(sMedalLeft, sFont);
    fn_7FD3E9A4(sMedalLeft, 94.0f, 378.0f);
    fn_7FD3E9C0(sMedalLeft, 2);
    fn_7FD3EA1C(sMedalLeft, 0.3666665f);
    fn_7FD3E9B0(sMedalLeft, 1);
    fn_7FD3E454(sMedalLeft, kNoMedal);

    sMedalRight = new TextBox;
    fn_7FD3EA2C(sMedalRight, sFont);
    fn_7FD3E9A4(sMedalRight, 552.0f, 378.0f);
    fn_7FD3E9C0(sMedalRight, 2);
    fn_7FD3EA1C(sMedalRight, 0.3666665f);
    fn_7FD3E9B0(sMedalRight, 1);
    fn_7FD3E454(sMedalRight, kNoMedal);

    BriefingCameraFind();
    u8 level = gProgress.mPilots[gProgress.mPilot].mLastOpened;
    if (level == 0xFF) level = 1;
    sColumn = kPlaces[level][0];
    sRow = kPlaces[level][1];
    BriefingShowPrice();
    sNumObjects = 0;
    FurnitureMakeAll();
    BriefingPilotsMake();
    ProjectionsMake(sMissions, 39.0f * sColumn, sRow ? -27.0f : 0.0f);
    BriefingCameraOpen();
    sCameraTime = BriefingCameraStart();
    sMovedSideways = false;
    sMovedUpDown = false;
    sRepeat = 0.0f;
    sState = kStatePick;
    sLeaving = false;
    sLight = 0.0f;
    sLightWait = 1.0f;
    sPicture = 1.0f;
    sLeaveTime = 1.0f;
    sMedalAlpha = 0.0f;
    sMedalShown = false;
    sShownColumn = -1;
    sShownRow = !sRow;
    sDescriptionAlpha = 0.0f;
    sIdleAlpha = 0.0f;
    sPriceAlpha = 0.0f;
    sQuestionAlpha = 0.0f;
    sArrowsAlpha = 0.0f;
    sHeadingAlpha = 1.0f;
    sBrightness = 1.0f;
    sLit = false;
    sVoiceWait = 2.75f;
    MusicPlay(88, 39, 99, 0, 0.0f);
    sRoomSound1 = fn_7FD5123C(kSoundRoom1, 0x40);
    sRoomSound2 = fn_7FD5123C(kSoundRoom2, 0x40);
    sFaded = false;
}

static inline void FreeIcons() {
    for (u32 i = 0; i < kNumIcons; i++) fn_7FC69254(&sIcons[i]);
}

static inline void FreeObjects() {
    for (u32 i = 0; i < sNumObjects; i++) ObjectDeleteById(sObjects[i]);
}

void BriefingClose() {
    sndFXKeyOff(sRoomSound1);
    sndFXKeyOff(sRoomSound2);
    BriefingCameraClose();
    fn_7FD3E1F8(sTitle, 1);
    fn_7FD3E1F8(sHeading, 1);
    fn_7FD3E1F8(sDescription, 1);
    fn_7FD3E1F8(sPrice, 1);
    fn_7FD3E1F8(sQuestion, 1);
    fn_7FD3E1F8(sLeft, 1);
    fn_7FD3E1F8(sRight, 1);
    fn_7FD3E1F8(sMedalLeft, 1);
    fn_7FD3E1F8(sMedalRight, 1);
    BriefingCraftDeleteAll();
    BriefingCraftUnload();
    FontRelease(sTitleFont);
    FontRelease(sFont);
    FreeIcons();
    FreeObjects();
    BriefingPilotsDelete();
    ProjectionsDelete();
    FurnitureDeleteAll();
    fn_7FD5A0F0("briefing");
    HeapFree(sPixels);
}

// What the mission costs, if it is for sale: one text if the pilot has the points, another if not, with an own one for
// a single point in each case.
void BriefingShowPrice() {
    if (Mission()->mState == BriefingMission::kForSale) {
        const u16 points = gProgress.mPilots[gProgress.mPilot].mPoints;
        if (!CanBuy(Mission())) {
            fn_7FD3FE64(sText, TextOf(kTexts[points == 1 ? kTextCannotBuySingle : kTextCannotBuy]), Mission()->mPrice,
                        points);
        } else {
            fn_7FD3FE64(sText, TextOf(kTexts[points == 1 ? kTextCanBuySingle : kTextCanBuy]), Mission()->mPrice, points);
        }
        fn_7FD3E454(sPrice, sText);
    }
}

s32 BriefingFirstPart(s32 mission, s32* step, s32* hangar, s32* choice) {
    OSCalendarTime now;
    s32 part;
    s32 first;
    s32 level;                      // not set where no hangar comes first
    s32 craft;
    OSTicksToCalendarTime(OSGetTime(), &now);
    switch (mission) {
    case 0:
        if (now.mHour >= 6 && now.mHour < 10)
            part = 3;
        else if (now.mHour >= 10 && now.mHour < 16)
            part = 0;
        else if (now.mHour >= 16 && now.mHour < 20)
            part = 1;
        else
            part = 2;
        first = kStepMission;
        craft = 12;
        break;
    case 7:
        if (now.mHour >= 6 && now.mHour < 18)
            part = 1;
        else
            part = 0;
        first = kStepMission;
        craft = -1;
        break;
    case 11:
    case 12:
        first = kStepMission;
        part = 0;
        craft = -1;
        break;
    default:
        level = kHangars[mission];
        first = kStepHangar;
        part = 0;
        craft = -1;
        break;
    }
    if (step) *step = first;
    if (hangar) *hangar = level;
    if (choice) *choice = craft;
    return part;
}

static inline void Hush() {
    VoiceClearQueue();
    VoiceStopAll();
}

static inline void Finish(BriefingCraft* craft) { craft->mDone = true; }


static inline void SetMissions(Progress* progress, u32 open, u32 forSale) {
    ProgressSetMissions(progress, progress->mPilot, open, forSale);
}
static inline u16 PointsOf(const Progress* progress) { return progress->mPilots[progress->mPilot].mPoints; }

static inline void SetPoints(Progress* progress, u16 points) {
    const u8 pilot = progress->mPilot;
    progress->mPilots[pilot].mPoints = points;
}

static inline u8 MedalAt(u8 mission) { return gProgress.mPilots[gProgress.mPilot].mMedals[mission]; }
static inline u8 SeenAt(u8 mission) { return gProgress.mPilots[gProgress.mPilot].x22_[mission]; }

void BriefingUpdate(f32 dt, Camera*) {
    f32 x, y;
    f32 left, right, top, bottom;
    u32 forSale, open;
    s32 action = kActionNone;
    s32 vertical = kActionNone;
    ControlsStick(&x, &y);
    const bool straight = ControlsHeld(kPadL) && ControlsHeld(kPadR);       // on without the choice of the craft
    if (ControlsPressed(kPadA)) {
        action = kActionAccept;
    } else if (ControlsPressed(kPadB)) {
        action = kActionBack;
    } else if (ControlsPressed(kPadY)) {
        action = kActionVoice;
    } else {
        if (ControlsHeld(kPadLeft) || x < -0.4f) {
            if (!sMovedSideways) action = kActionLeft;
            sMovedSideways = true;
            sRepeat += gObjectDelta;
            if (sRepeat >= 0.5f) {
                action = kActionLeft;
                sRepeat = 0.25f;
            }
        } else if (ControlsHeld(kPadRight) || x > 0.4f) {
            if (!sMovedSideways) action = kActionRight;
            sMovedSideways = true;
            sRepeat += gObjectDelta;
            if (sRepeat >= 0.5f) {
                action = kActionRight;
                sRepeat = 0.25f;
            }
        } else {
            sMovedSideways = false;
            sRepeat = 0.0f;
        }
        if (ControlsHeld(kPadUp) || y < -0.4f) {
            if (!sMovedUpDown) vertical = kActionUp;
            sMovedUpDown = true;
        } else if (ControlsHeld(kPadDown) || y > 0.4f) {
            if (!sMovedUpDown) vertical = kActionDown;
            sMovedUpDown = true;
        } else {
            sMovedUpDown = false;
        }
    }

    switch (sState) {
    case kStatePick:
        switch (action) {
        case kActionRight:
            if (!sLeaving && sColumn < kNumColumns - 1 && sMissions[sRow][sColumn + 1].mState != BriefingMission::kNone &&
                sMissions[sRow][sColumn + 1].mState != BriefingMission::kLocked) {
                fn_7FD5123C(kSoundMove, 0x40);
                sColumn++;
                sVoiceWait = 2.75f;
                Hush();
                BriefingShowPrice();
            }
            break;
        case kActionLeft:
            if (!sLeaving && sColumn != 0 && sMissions[sRow][sColumn - 1].mState != BriefingMission::kNone &&
                sMissions[sRow][sColumn - 1].mState != BriefingMission::kLocked) {
                fn_7FD5123C(kSoundMove, 0x40);
                sColumn--;
                sVoiceWait = 2.75f;
                Hush();
                BriefingShowPrice();
            }
            break;
        case kActionAccept:
            if (sLeaving) break;
            Hush();
            switch (sMissions[sRow][sColumn].mState) {
            case BriefingMission::kOpen: {
                u32 oldMask;
                u32 mask;
                fn_7FD5123C(kSoundAccept, 0x40);
                sHeadingFade = fn_7FD3F140(sHeading, TextOf(kTexts[kTextPickCraft]), 1.5f);
                gGame.mNextMission = sMissions[sRow][sColumn].mMission;
                gGame.mNextPart =
                    BriefingFirstPart(gGame.mNextMission, &gGame.mNextStep, &gGame.mHangar, &gGame.mHangarChoice);
                if (gGame.mNextStep == kStepHangar) {
                    s32 hangar;
                    switch (gGame.mHangar) {
                    case 19:
                        hangar = 1;
                        break;
                    case 18:
                        hangar = 0;
                        break;
                    case 20:
                        hangar = 2;
                        break;
                    case 21:
                        hangar = 3;
                        break;
                    }
                    mask = HangarMask(hangar, gGame.mNextMission);
                    oldMask = HangarOldMask(hangar, gGame.mNextMission);
                } else {
                    switch (gGame.mNextMission) {
                    case 0:
                        oldMask = 0x1000;
                        mask = 0x1000;
                        break;
                    case 7:
                        if (gGame.mNextPart == 0) {
                            oldMask = 0x10;
                            mask = 0x10;
                        } else {
                            oldMask = 2;
                            mask = 2;
                        }
                        break;
                    case 11:
                    case 12:
                        oldMask = 0x20;
                        mask = 0x20;
                        break;
                    }
                }
                if (straight) {
                    if (gGame.mNextStep == kStepHangar) {
                        gGame.mNextStep = kStepMission;
                        gGame.mHangarChoice = kHangarChoices[MissionCraft(gGame.mNextMission)];
                    }
                    sWay = kGoOn;
                    sVoiceWait = 2.75f;
                    goto leave;
                }
                sCraft = new BriefingCraft(mask, oldMask);
                sState = kStateCraft;
            }
                // The game goes on here: an open mission also gets the sound of one that is too dear.
            case BriefingMission::kForSale:
                if (CanBuy(&sMissions[sRow][sColumn])) {
                    fn_7FD5123C(kSoundAccept, 0x40);
                    sState = kStateBuy;
                    sYes = true;
                    fn_7FD3E418(sQuestion, "");
                } else {
                    fn_7FD5123C(kSoundRefuse, 0x40);
                }
                break;
            }
            break;
        case kActionBack:
            if (sLeaving) break;
            Hush();
            sWay = kGoBack;
            fn_7FD5123C(kSoundBack, 0x40);
        leave:
            sLeaving = true;
            if (sWay == kGoBack)
                fn_7FD5A4A0(kNextFrontEnd);
            else if (gGame.mNextStep == kStepMission)
                fn_7FD5A4A0(kNextMission);
            else
                fn_7FD5A4A0(kNextHangar);
            break;
        case kActionVoice:
            if (!VoicePlaying() && VoiceQueueEmpty()) {
                VoiceEnqueue(kVoices[sMissions[sRow][sColumn].mMission], 0x40, 0);
                sVoiceWait = 30.0f;
            } else {
                fn_7FD5123C(kSoundRefuse, 0x40);
            }
            break;
        }

        switch (vertical) {
        case kActionUp:
            if (!sLeaving && sMissions[1][sColumn].mState != BriefingMission::kNone &&
                sMissions[1][sColumn].mState != BriefingMission::kLocked) {
                fn_7FD5123C(kSoundMove, 0x40);
                sRow = 1;
                sVoiceWait = 2.75f;
                Hush();
                BriefingShowPrice();
            }
            break;
        case kActionDown:
            if (!sLeaving && sMissions[0][sColumn].mState != BriefingMission::kNone &&
                sMissions[0][sColumn].mState != BriefingMission::kLocked) {
                fn_7FD5123C(kSoundMove, 0x40);
                sRow = 0;
                sVoiceWait = 2.75f;
                Hush();
                BriefingShowPrice();
            }
            break;
        }

        if (!VoicePlaying()) sVoiceWait -= dt;
        if (sVoiceWait <= 0.0f) {
            if (kVoices[sMissions[sRow][sColumn].mMission] != 0xFFFF) {
                Hush();
                VoiceEnqueue(kVoices[sMissions[sRow][sColumn].mMission], 0x40, 0);
            }
            sVoiceWait = 30.0f;
        }
        if (sVoiceWait <= 0.0f && !VoicePlaying() && VoiceQueueEmpty())
            sIdleAlpha = FMin(sIdleAlpha + 3.0f * dt, 1.0f);
        else
            sIdleAlpha = FClamp(sIdleAlpha - 3.0f * dt, 0.0f, 1.0f);
        sDescriptionAlpha = FMin(sDescriptionAlpha + 3.0f * dt, 1.0f);
        sBrightness = FMin(sBrightness + 3.0f * dt, 1.0f);
        sQuestionAlpha = FClamp(sQuestionAlpha - 3.0f * dt, 0.0f, 1.0f);
        sArrowsAlpha = FMin(sArrowsAlpha + 3.0f * dt, 1.0f);
        if (sMissions[sRow][sColumn].mState == BriefingMission::kForSale)
            sPriceAlpha = FMin(sPriceAlpha + 3.0f * dt, 1.0f);
        else
            sPriceAlpha = FClamp(sPriceAlpha - 3.0f * dt, 0.0f, 1.0f);
        break;

    case kStateCraft:
        if (action == kActionBack || action == kActionVoice) {
            fn_7FD5123C(kSoundBack, 0x40);
            Finish(sCraft);
            sState = kStatePick;
            sVoiceWait = 2.75f;
            sHeadingFade = fn_7FD3F140(sHeading, TextOf(kTexts[kTextPickMission]), 1.5f);
        } else if (action == kActionAccept) {
            fn_7FD5123C(kSoundAccept, 0x40);
            Finish(sCraft);
            sVoiceWait = 2.75f;
            sState = kStatePick;
            sWay = kGoOn;
            goto leave;
        }
        sDescriptionAlpha = FClamp(sDescriptionAlpha - 3.0f * dt, 0.0f, 1.0f);
        sBrightness = FClamp(sBrightness - 3.0f * dt, 0.35f, 1.0f);
        sPriceAlpha = FClamp(sPriceAlpha - 3.0f * dt, 0.0f, 1.0f);
        sQuestionAlpha = FClamp(sQuestionAlpha - 3.0f * dt, 0.0f, 1.0f);
        sArrowsAlpha = FClamp(sArrowsAlpha - 3.0f * dt, 0.0f, 1.0f);
        break;

    case kStateBuy:
        if (action == kActionBack) {
            fn_7FD5123C(kSoundBack, 0x40);
            sState = kStatePick;
            sVoiceWait = 2.75f;
            break;
        }
        if (action == kActionLeft) {
            if (!sYes) {
                fn_7FD5123C(kSoundAnswer, 0x40);
                sYes = true;
            }
        } else if (action == kActionRight) {
            if (sYes) {
                fn_7FD5123C(kSoundAnswer, 0x40);
                sYes = false;
            }
        }
        if (action == kActionAccept) {
            if (sYes) {
                fn_7FD5123C(kSoundBuy, 0x40);
                SetPoints(&gProgress, PointsOf(&gProgress) - sMissions[sRow][sColumn].mPrice);
                gProgress.mDirty = true;
                sMissions[sRow][sColumn].mState = BriefingMission::kOpen;
                BriefingGetMissions(&open, &forSale);
                SetMissions(&gProgress, open, forSale);
                ProgressSave(&gProgress);
            } else {
                fn_7FD5123C(kSoundRefuse, 0x40);
            }
            sState = kStatePick;
            sVoiceWait = 2.75f;
            break;
        }
        if (sYes)
            fn_7FD3E454(sQuestion, fn_7FD3FE64(sText, TextOf(kTexts[kTextBuyYes]), sMissions[sRow][sColumn].mPrice));
        else
            fn_7FD3E454(sQuestion, fn_7FD3FE64(sText, TextOf(kTexts[kTextBuyNo]), sMissions[sRow][sColumn].mPrice));
        sDescriptionAlpha = FClamp(sDescriptionAlpha - 3.0f * dt, 0.0f, 1.0f);
        sBrightness = FClamp(sBrightness - 3.0f * dt, 0.5f, 1.0f);
        sPriceAlpha = FClamp(sPriceAlpha - 3.0f * dt, 0.0f, 1.0f);
        sQuestionAlpha = FMin(sQuestionAlpha + 3.0f * dt, 1.0f);
        sArrowsAlpha = FClamp(sArrowsAlpha - 3.0f * dt, 0.0f, 1.0f);
        break;

    case kStateLeave:
        if (sWay != kGoOn)
            sPicture = FClamp(sPicture - 1.3f * dt, 0.0f, 1.0f);
        else
            sHeadingAlpha = FClamp(sHeadingAlpha - 1.3f * dt, 0.0f, 1.0f);
        sDescriptionAlpha = FClamp(sDescriptionAlpha - 1.3f * dt, 0.0f, 1.0f);
        sPriceAlpha = FClamp(sPriceAlpha - 1.3f * dt, 0.0f, 1.0f);
        sBrightness = FClamp(sBrightness - 1.3f * dt, 0.0f, 1.0f);
        sQuestionAlpha = FClamp(sQuestionAlpha - 1.3f * dt, 0.0f, 1.0f);
        sArrowsAlpha = FClamp(sArrowsAlpha - 1.3f * dt, 0.0f, 1.0f);
        sLeaveTime -= 1.3f * dt;
        if (sLeaveTime <= 0.0f && sFaded) {
            switch (sWay) {
            case kGoOn:
                if (!sCheated) {
                    gProgress.mPilots[gProgress.mPilot].mLastOpened = gGame.mNextMission;
                    gProgress.mDirty = true;
                }
                break;
            case kGoBack:
                gGame.mNextStep = kStepBack;
                break;
            }
            VideoKeep();
            gGame.x219_ = true;
        }
        break;
    }

    if (ProjectionsTurn(39.0f * sColumn, sRow ? -27.0f : 0.0f) && sLeaving && sState != kStateLeave) {
        ProjectionsFade();
        sState = kStateLeave;
    }
    sFaded = ProjectionsUpdate(sBrightness);
    if (sShownColumn != sColumn || sShownRow != sRow) {
        sShownColumn = sColumn;
        sShownRow = sRow;
        fn_7FD3F260(sTitleFade, false);
        sTitleFade = fn_7FD3F140(sTitle, TextOf(kLevelTexts[sMissions[sShownRow][sShownColumn].mMission]), 1.8f);
        sMedalShown = false;
    }
    if (sMedalShown) {
        sMedalAlpha += 4.0f * dt;
        if (sMedalAlpha > 1.0f) sMedalAlpha = 1.0f;
    } else {
        sMedalAlpha -= 4.0f * dt;
        if (sMedalAlpha <= 0.0f) {
            sMedalAlpha = 0.0f;
            TextBox* box = fn_7FD3F2E4(sTitleFade);
            if (!box) box = sTitle;
            fn_7FD3EB1C(box, &left, &right, &top, &bottom);
            fn_7FD3E9A4(sLeft, left - 25.0f, 381.0f);
            fn_7FD3E9A4(sMedalLeft, left - 28.0f, 378.0f);
            fn_7FD3E9A4(sRight, 20.0f + right, 381.0f);
            fn_7FD3E9A4(sMedalRight, 30.0f + right, 378.0f);
            const BriefingMission* mission = Mission();
            if (!(gProgress.mUnlocks & 0x200)) {
                switch (MedalAt(mission->mMission)) {
                case 0:
                case 1:
                    fn_7FD3E454(sMedalLeft, kNoMedal);
                    fn_7FD3E454(sMedalRight, kNoMedal);
                    break;
                case 2:
                    fn_7FD3E454(sMedalLeft, kMedalBronze);
                    fn_7FD3E454(sMedalRight, kMedalBronze);
                    break;
                case 3:
                    fn_7FD3E454(sMedalLeft, kMedalSilver);
                    fn_7FD3E454(sMedalRight, kMedalSilver);
                    break;
                case 4:
                    fn_7FD3E454(sMedalLeft, kMedalGold);
                    fn_7FD3E454(sMedalRight, kMedalGold);
                    break;
                }
            } else {
                switch (SeenAt(mission->mMission)) {
                default:
                    fn_7FD3E454(sMedalLeft, kMedalCrystal);
                    fn_7FD3E454(sMedalRight, kMedalCrystal);
                    break;
                case 0:
                    fn_7FD3E454(sMedalLeft, kNoMedal);
                    fn_7FD3E454(sMedalRight, kNoMedal);
                    break;
                }
            }
            sMedalShown = true;
        }
    }

    if (sColumn != 0 && (sMissions[sRow][sColumn - 1].mState == BriefingMission::kOpen ||
                         sMissions[sRow][sColumn - 1].mState == BriefingMission::kForSale))
        fn_7FD3E9F8(sLeft, sHeadingAlpha * (sArrowsAlpha * sMedalAlpha));
    else
        fn_7FD3E9F8(sLeft, 0.0f);
    if (sColumn < kNumColumns - 1 && (sMissions[sRow][sColumn + 1].mState == BriefingMission::kOpen ||
                                      sMissions[sRow][sColumn + 1].mState == BriefingMission::kForSale))
        fn_7FD3E9F8(sRight, sHeadingAlpha * (sArrowsAlpha * sMedalAlpha));
    else
        fn_7FD3E9F8(sRight, 0.0f);
    fn_7FD3E9F8(sMedalLeft, sMedalAlpha);
    fn_7FD3E9F8(sMedalRight, sMedalAlpha);
    fn_7FD3E9F8(sDescription, sDescriptionAlpha);
    fn_7FD3E9F8(sPrice, sPriceAlpha);
    fn_7FD3E9F8(sQuestion, sQuestionAlpha);
    fn_7FD3E9F8(sHeading, sHeadingAlpha);

    BriefingLightMix(&sLightNow, &kLightDark, &kLightRoom, sLight);
    if (sLightWait <= 0.0f) {
        if (!sLit) sLit = true;
        sLight = FMin(sLight + 0.5f * dt, 1.0f);
    } else {
        sLightWait -= dt;
    }
    FurnitureUpdateLight();
    BriefingCameraShow(sCameraTime);
    sCameraTime += dt;
    if (sCameraTime >= BriefingCameraEnd()) sCameraTime = 2.0f + (sCameraTime - BriefingCameraEnd());
}

// The room is drawn 264 lines high; then that picture goes to the middle of the screen, with the texts above it.
void BriefingDraw(Camera* camera, bool begin) {
    fn_7FD33BDC(lbl_80096200);
    if (begin) {
        VideoSetSizeInFrame(true, kHeight, 1.0f);
        CameraSetAspect(2.1052632f);
        fn_7FC153C0();
        CameraGet(camera);
        ModelsSetProjection();
    } else {
        Mtx44 view;
        BriefingCraftDrawAll();
        fn_8003785C(60);
        fn_800370F8(true, 3, true);
        fn_8003351C(0, 0, kWidth, kHeight);
        fn_80033620(kWidth, kHeight, 4, false);
        fn_8003395C(lbl_800667A4.mAntialias, lbl_800667A4.mPattern, false, nullptr);
        fn_80033D10(sPixels, true);
        fn_80032D4C();

        VideoSetSizeInFrame(false, 480, 1.0f);
        fn_8002FF74(&view, 0.0f, 480.0f, 0.0f, gGame.mWidth, 0.0f, 1.0f);
        fn_8003761C(&view, 1);
        fn_7FD34560(lbl_80096200, &sTexture);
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
        fn_80035284(&sTexture, 0);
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

        BriefingCraftUpdateAll();
        fn_7FD3F324(gObjectDelta, 1, 1);
        fn_7FD3F324(gObjectDelta, 0, 0);
        CameraSetAspect(4.0f / 3.0f);
        fn_7FC153C0();
        CameraGet(camera);
        ModelsSetProjection();
        if (1.0f != sPicture) ScreenDarken(s32(255.0f * sPicture));
    }
}

void BriefingLightMix(BriefingLight* out, const BriefingLight* from, const BriefingLight* to, f32 part) {
    out->mColors[0].r = u8(from->mColors[0].r + part * (f32(to->mColors[0].r) - f32(from->mColors[0].r)));
    out->mColors[0].g = u8(from->mColors[0].g + part * (f32(to->mColors[0].g) - f32(from->mColors[0].g)));
    out->mColors[0].b = u8(from->mColors[0].b + part * (f32(to->mColors[0].b) - f32(from->mColors[0].b)));
    out->mColors[0].a = u8(from->mColors[0].a + part * (f32(to->mColors[0].a) - f32(from->mColors[0].a)));
    out->mColors[1].r = u8(from->mColors[1].r + part * (f32(to->mColors[1].r) - f32(from->mColors[1].r)));
    out->mColors[1].g = u8(from->mColors[1].g + part * (f32(to->mColors[1].g) - f32(from->mColors[1].g)));
    out->mColors[1].b = u8(from->mColors[1].b + part * (f32(to->mColors[1].b) - f32(from->mColors[1].b)));
    out->mColors[1].a = u8(from->mColors[1].a + part * (f32(to->mColors[1].a) - f32(from->mColors[1].a)));
    out->mPitch = from->mPitch + part * (to->mPitch - from->mPitch);
    out->mHeading = from->mHeading + part * (to->mHeading - from->mHeading);
}

const GXColor* BriefingGetLight(Vec3* toSun) {
    if (toSun) {
        Mtx34 turn;
        fn_7FC8FF80(&turn, sLightNow.mPitch);
        fn_7FC908C0(&turn, sLightNow.mHeading);
        toSun->x = turn.m[0][2];
        toSun->y = turn.m[1][2];
        toSun->z = turn.m[2][2];
    }
    return sLightNow.mColors;
}
