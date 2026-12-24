#include "Game/Briefing.hpp"
#include "Game/FrontEnd.hpp"

#include "Engine/LevelRenderer.hpp"
#include "Engine/Movie.hpp"
#include "Engine/MoviePlayer.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/TextBox.hpp"
#include "Game/Game.hpp"
#include "Game/Music.hpp"
#include "Game/Packages.hpp"
#include "Game/Progress.hpp"
#include "Game/SelectGame.hpp"
#include "Game/SoundGroups.hpp"
#include "Game/Sounds.hpp"
#include "Game/Text.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"
#include "System/Runtime.hpp"

// (0x7FD71054 to 0x7FD7381B) More of the menus' source file: the movies, the gallery, the memory card and the pilots.

// A song of the music hall.
struct Song {
    u16 mSong;
    u16 mGroup;
    const u16* mTitle;              // +0x04
    bool mLoops;                    // +0x08: it doesn't end by itself
    bool mFades;                    // +0x09: before its end
    u8 mVolume;                     // +0x0A
    f32 mLength;                    // +0x0C: seconds
};
CHECK_SIZEOF(Song, 0x10);

#ifdef __MWERKS__
u8 lbl_7FDE22C8[0x1B34] = {0};          // the data of the file's start; what is in it doesn't matter here
static const u8 lbl_80060BC0[0x78] = {0};
static const Song lbl_80060C38[114] = {0};
#else
extern const Song lbl_80060C38[114];
#endif

extern u8 lbl_800962EC;             // the level and part before the menus
extern u8 lbl_800962EE;             // lives left
extern Movie* lbl_8009632C;         // of kScreenMovie
extern u8 lbl_80096330;             // why it ends: 1 A, 2 B, 3 by itself; 0 while it runs
extern u8 lbl_80096331;             // the music hall's sounds are being loaded
extern u8 lbl_80096332;             // they are there
extern f32 lbl_80096334;            // seconds since another song was chosen
extern u8 lbl_80096338;             // it isn't played yet
extern f32 lbl_8009633C;            // seconds until the song that ended is played again, 0 while it plays
extern s32 lbl_80096340;            // the song that plays

extern const u32 lbl_7FDD8DC4[];    // the movie's table of virtual functions

// The text that is being set up.
#define TEXT (&frontEnd->mTexts[frontEnd->mNumTexts])

// The next text of the page.
static inline void AddText(FrontEnd* frontEnd, const char* name, bool mirrored, f32 x, f32 y) {
    TextSetUpBox(TextGetByName(name), &frontEnd->mTexts[frontEnd->mNumTexts], mirrored, x, y);
}

void FeatureMovieSetup(FrontEnd* frontEnd) {
    frontEnd->x08_ = 0;
    lbl_8009632C = nullptr;
    lbl_80096330 = 0;
    fn_7FD30A38();
    FrontEndSetObjects(frontEnd, 30, 10, 22, false);
}

void FrontEndDrawMovie(FrontEnd*) {
    if (lbl_80096200) fn_7FD33BDC(lbl_80096200);
    if (lbl_8009632C && fn_7FD839D4(lbl_8009632C, nullptr)) {
        Mtx44 projection;
        fn_8002FF74(&projection, 0.0f, gGame.mHeight, 0.0f, gGame.mWidth, 0.0f, 1.0f);
        fn_8003761C(&projection, 1);
        fn_8003785C(60);
        fn_7FD836E4();
        fn_800327D4(0, 1, 4, 60, 0, 125);
        fn_800327D4(1, 1, 4, 60, 0, 125);
        fn_8003477C(0);
        fn_80036C8C(4);
        fn_80032AA4(2);
        fn_80036A18(7, 0, 0, 7, 0);
        fn_80036F74(0, 1, 1, 0);
        fn_800370F8(false, 7, false);
        fn_80037170(true);
        fn_800333A4(0);
        fn_800322F4();
        fn_80031E54(9, 1);
        fn_80031E54(13, 1);
        fn_80032340(0, 9, 0, 4, 0);
        fn_80032340(0, 13, 1, 0, 0);
        fn_80037BB4(0);
        fn_80033130(0x80, 0, 4);
        GXPosition2f32(640.0f, 0.0f);
        GXTexCoord2u8(1, 1);
        GXPosition2f32(0.0f, 0.0f);
        GXTexCoord2u8(0, 1);
        GXPosition2f32(0.0f, 480.0f);
        GXTexCoord2u8(0, 0);
        GXPosition2f32(640.0f, 480.0f);
        GXTexCoord2u8(1, 0);
        MovieEndDraw();
    } else {
        Mtx44 projection;
        fn_8002FF74(&projection, 0.0f, gGame.mHeight, 0.0f, gGame.mWidth, 0.0f, 1.0f);
        fn_8003761C(&projection, 1);
        fn_8003785C(60);
        fn_80036468(0, 15, 15, 15, 15);
        fn_8003656C(0, 0, 0, 0, true, 0);
        fn_800364E8(0, 7, 7, 7, 6);
        fn_8003662C(0, 0, 0, 0, true, 0);
        fn_80036AEC(0, 0xFF, 0xFF, 0);
        fn_800347C8(0, true, 1, 0, 0, 2, 1);
        fn_8003477C(1);
        fn_80036C8C(1);
        fn_80032AA4(0);
        fn_80036A18(7, 0, 0, 7, 0);
        fn_80036F74(0, 1, 1, 0);
        fn_800370F8(false, 7, false);
        fn_80037170(true);
        fn_800333A4(0);
        fn_800322F4();
        fn_80031E54(9, 1);
        fn_80032340(0, 9, 0, 0, 0);
        fn_80037BB4(0);
        fn_80033130(0x80, 0, 4);
        GXPosition2s8(0, 0);
        GXPosition2s8(1, 0);
        GXPosition2s8(1, 1);
        GXPosition2s8(0, 1);
    }
}

static inline void DeleteMovie(Movie* movie) {
    if (movie) {
        reinterpret_cast<MovieHead*>(movie)->mTable = lbl_7FDD8DC4;
        fn_7FD82670(movie, 0);
        MemDelete(movie);
    }
}

void FeatureMovieUpdate(FrontEnd* frontEnd) {
    if (frontEnd->x08_ == 0) {
        if (frontEnd->mWipe.mState == 3 && fn_7FD30AC0()) {
            MusicStop(300);
            Movie* const movie = static_cast<Movie*>(MemNew(0x300));    // without Movie::mFromPauseMenu
            if (movie) fn_7FD835A8(movie);
            lbl_8009632C = movie;
            if (frontEnd->x04_ == 1) {
                fn_7FD82CE0(lbl_8009632C, "rogue2/makingof.movie", fn_7FD5A8A4("minfo_makingof", nullptr), false, 8);
            } else {
                fn_7FD82CE0(lbl_8009632C, "rogue2/teaser.movie", fn_7FD5A8A4("minfo_teaser", nullptr), false, 8);
            }
            frontEnd->x08_++;
        }
    } else {
        MovieUpdate(lbl_8009632C, 1.0f / 59.94f);
        if (lbl_80096330 == 0) {
            if (frontEnd->mPressed & (kButtonA | kButtonB) || fn_7FD83578(lbl_8009632C)) {
                if (frontEnd->mPressed & kButtonA) {
                    fn_7FD5123C(kSoundAccept, 0x40);
                    lbl_80096330 = 1;
                } else if (frontEnd->mPressed & kButtonB) {
                    fn_7FD5123C(kSoundBack, 0x40);
                    lbl_80096330 = 2;
                } else {
                    lbl_80096330 = 3;
                }
                fn_7FD82D80(lbl_8009632C);
            }
        } else if (fn_7FD83650(lbl_8009632C)) {
            DeleteMovie(lbl_8009632C);
            lbl_8009632C = nullptr;
            MusicPlay(0x58, 0x26, 0x74, 0, 0.0f);
            FrontEndGoTo(frontEnd, kScreenSpecial, 0);
        }
    }
}

#ifdef __MWERKS__
u8 lbl_7FDE3E48[0x165C] = {0};          // the songs' titles
#endif

static inline s32 Gallery(const FrontEnd* frontEnd) { return frontEnd->x04_; }
void GallerySetup(FrontEnd* frontEnd) {
    fn_7FD789B4(&frontEnd->mGallery);
    const char* const titles[2] = {"FrntEnd_opts_musicHall_musicHall", "FrntEnd_opts_artGallery_artGallery"};
    frontEnd->x10_ = 0.0f;
    frontEnd->x08_ = 0;
    if (frontEnd->x04_ == 1) {
        frontEnd->x0c_ = frontEnd->mGallery.mShown;
    } else {
        frontEnd->x0c_ = 0;
    }
    AddText(frontEnd, titles[Gallery(frontEnd)], false, 320.0f, 40.0f);
    fn_7FD3EA00(TEXT, 0, 0xEB, 0xD7, 0x7D, 0xFF);
    fn_7FD3EA1C(TEXT, 0.8f);
    frontEnd->mNumTexts++;
    if (frontEnd->x04_ == 0) {
        // The title of the song, between two arrows
        fn_7FD3E418(TEXT, ".....");
        fn_7FD3E9A4(TEXT, 320.0f, 400.0f);
        fn_7FD3EA1C(TEXT, 0.8f * 0.8f);
        fn_7FD3E9F8(TEXT, frontEnd->x10_);
        fn_7FD3E9C0(TEXT, 2);
        fn_7FD3EA00(TEXT, 0, 0xEB, 0xD7, 0x7D, 0xFF);
        frontEnd->mNumTexts++;
        fn_7FD3E418(TEXT, "<");
        fn_7FD3E9A4(TEXT, 200.0f, 400.0f);
        fn_7FD3EA1C(TEXT, 0.8f * 0.8f);
        fn_7FD3E9F8(TEXT, frontEnd->x10_);
        fn_7FD3E9C0(TEXT, 2);
        fn_7FD3EA00(TEXT, 0, 0xEB, 0xD7, 0x7D, 0xFF);
        frontEnd->mNumTexts++;
        fn_7FD3E418(TEXT, ">");
        fn_7FD3E9A4(TEXT, 440.0f, 400.0f);
        fn_7FD3EA1C(TEXT, 0.8f * 0.8f);
        fn_7FD3E9F8(TEXT, frontEnd->x10_);
        fn_7FD3E9C0(TEXT, 2);
        fn_7FD3EA00(TEXT, 0, 0xEB, 0xD7, 0x7D, 0xFF);
        frontEnd->mNumTexts++;
        fn_7FD78D88(&frontEnd->mGallery, 30);
        lbl_80096332 = false;
        lbl_80096331 = false;
        lbl_80096338 = false;
        lbl_8009633C = 0.0f;
    } else {
        MusicPlay(0x6E, 0x65, 0x67, 0, 0.0f);
    }
    for (int i = 0; i < frontEnd->mNumTexts; i++) fn_7FD3E9B8(&frontEnd->mTexts[i], true);
    FrontEndSetObjects(frontEnd, 30, 10, 24, false);
    fn_7FD30A38();
}

static inline void PlaySong(s32 number, u16 fadeOut) {
    MusicPlay(lbl_80060C38[number].mGroup, lbl_80060C38[number].mSong, lbl_80060C38[number].mVolume, fadeOut, 0.0f);
}

// The title of the chosen song, and the arrows beside it.
static inline void ShowSong(FrontEnd* frontEnd) {
    f32 left, right, top, bottom;
    fn_7FD3E454(&frontEnd->mTexts[1], lbl_80060C38[frontEnd->x0c_].mTitle);
    fn_7FD3EB1C(&frontEnd->mTexts[1], &left, &right, &top, &bottom);
    fn_7FD3E9A4(&frontEnd->mTexts[2], left - 18.0f, 400.0f);
    fn_7FD3E9A4(&frontEnd->mTexts[3], 15.0f + right, 400.0f);
}

void GalleryInput(FrontEnd* frontEnd) {
    static const u8 lasts[2] = {113, 26};
    const bool ready = fn_7FD30AC0();
    if (frontEnd->x04_ == 0) {
        if (ready && !lbl_80096331 && !lbl_80096332) {
            SoundLoadSet28();
            lbl_80096331 = true;
        }
        if (lbl_80096331 && *fn_7FD59A84()) {
            LogPrintf("### Music data is loaded.\n");
            lbl_80096331 = false;
            lbl_80096332 = true;
            PlaySong(frontEnd->x0c_, 300);
            lbl_8009633C = 0.0f;
            lbl_80096340 = frontEnd->x0c_;
            ShowSong(frontEnd);
        }
    }
    if (frontEnd->x04_ == 0) {
        // The title and the arrow behind it glow
        if (frontEnd->x08_ == 0) {
            frontEnd->x10_ += 1.5f * gGame.mDelta;
            if (frontEnd->x10_ >= 1.0f) {
                frontEnd->x10_ = 1.0f;
                frontEnd->x08_ = 1;
            }
        } else {
            frontEnd->x10_ -= 1.5f * gGame.mDelta;
            if (frontEnd->x10_ <= 0.0f) {
                frontEnd->x10_ = 0.0f;
                frontEnd->x08_ = 0;
            }
        }
        frontEnd->mAlpha[frontEnd->mNumTexts - 2] = frontEnd->x10_;
        frontEnd->mAlpha[frontEnd->mNumTexts - 1] = frontEnd->x10_;
    }
    if (lbl_80096338) {
        lbl_80096334 += gGame.mDelta;
        if (lbl_80096334 > 0.75f) {
            PlaySong(frontEnd->x0c_, 300);
            lbl_8009633C = 0.0f;
            lbl_80096340 = frontEnd->x0c_;
            lbl_80096338 = false;
            fn_7FD78D88(&frontEnd->mGallery, 30);
        }
    }
    if (frontEnd->x04_ == 0 && !lbl_80096332) return;
    if (frontEnd->x04_ == 0) {
        if (0.0f == lbl_8009633C) {
            if (!lbl_80060C38[lbl_80096340].mLoops) {
                const f32 time = MusicTime();
                if (lbl_80060C38[lbl_80096340].mFades) {
                    if (lbl_80060C38[lbl_80096340].mLength - time < 2.0f) {
                        MusicStop(1900);
                        lbl_8009633C = 7.0f;
                    }
                } else if (time >= lbl_80060C38[lbl_80096340].mLength) {
                    MusicStop(1000);
                    lbl_8009633C = 5.0f;
                } else if (!MusicPlays()) {
                    lbl_8009633C = 5.0f;
                }
            }
        } else if (lbl_8009633C > 0.0f) {
            lbl_8009633C -= gGame.mDelta;
            if (lbl_8009633C <= 0.0f) {
                PlaySong(lbl_80096340, 0);
                lbl_8009633C = 0.0f;
            }
        }
    }
    bool changed = false;
    if (frontEnd->mPressed & kButtonB && ready) {
        frontEnd->mObjectsLeave = true;
        frontEnd->x35_ = 0;
        FrontEndGoTo(frontEnd, kScreenSpecial, 0);
        fn_7FD789CC(&frontEnd->mGallery);
        fn_7FD5123C(kSoundBack, 0x40);
        if (frontEnd->x04_ == 0) SoundUnloadSet28();
        MusicPlay(0x58, 0x26, 0x74, 0, 0.0f);
    } else {
        if (frontEnd->mPressed & kButtonLeft) {
            fn_7FD5123C(kSoundMove, 0x40);
            if (frontEnd->x0c_ != 0) {
                frontEnd->x0c_--;
            } else {
                frontEnd->x0c_ = lasts[frontEnd->x04_];
            }
            changed = true;
        } else if (frontEnd->mPressed & kButtonRight) {
            fn_7FD5123C(kSoundMove, 0x40);
            if (frontEnd->x0c_ != lasts[frontEnd->x04_]) {
                frontEnd->x0c_++;
            } else {
                frontEnd->x0c_ = 0;
            }
            changed = true;
        }
        if (changed) {
            if (frontEnd->x04_ == 0) {
                lbl_80096338 = true;
                lbl_80096334 = 0.0f;
                ShowSong(frontEnd);
            } else {
                fn_7FD78D88(&frontEnd->mGallery, frontEnd->x0c_);
            }
        }
    }
}

void CardErrorSetup(FrontEnd* frontEnd) {
    const int result = fn_7FD57624(&gProgress);
    if (result == 0) {
        lbl_800962F0 = true;
        FrontEndGoTo(frontEnd, kScreenTitle, 0);
        return;
    }
    lbl_800962F0 = false;
    const char* const errors[5] = {"FrntEnd_loadGame_cardFull", "FrntEnd_loadGame_cardNeedsFormat",
                                   "FrntEnd_loadGame_cardUnsupported", "FrntEnd_loadGame_noMemoryCard",
                                   "FrntEnd_loadGame_errorWriting"};
    s32 error;
    if (result == 2) {
        error = 0;
    } else if (result == 3) {
        error = 1;
    } else if (result == 5) {
        error = 2;
    } else if (result == 1) {
        error = 3;
    } else if (result == 4) {
        error = 4;
    } else {
        FrontEndGoTo(frontEnd, kScreenTitle, 0);
        return;
    }
    AddText(frontEnd, errors[error], false, 320.0f, 330.0f);
    fn_7FD3EA1C(TEXT, 0.8f * 0.8f);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_loadGame_warningCantSave", false, 320.0f, 180.0f);
    fn_7FD3EA1C(TEXT, 0.8f);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) fn_7FD3E9B8(&frontEnd->mTexts[i], true);
    fn_7FD76500(frontEnd, 2);
}

void CardErrorInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed & kButtonA) {
        fn_7FD5123C(kSoundAccept, 0x40);
        FrontEndGoTo(frontEnd, kScreenTitle, 0);
    }
}

static inline s32 Save() { return ProgressSave(&gProgress); }

void SaveScreenSetup(FrontEnd* frontEnd) {
    if (gProgress.mDirty && lbl_800962F0) {
        const s32 saved = Save();
        FrontEndGoTo(frontEnd, frontEnd->x04_, frontEnd->x08_);
    } else {
        FrontEndGoTo(frontEnd, frontEnd->x04_, frontEnd->x08_);
    }
}

void SaveScreenInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed & kButtonA) {
        fn_7FD5123C(kSoundAccept, 0x40);
        FrontEndGoTo(frontEnd, frontEnd->x04_, 0);
    }
}

void PilotsSetup(FrontEnd* frontEnd) {
    frontEnd->mTextsFade = true;
    MusicPlay(0x58, 0x26, 0x74, 0, 0.0f);
    fn_7FD3E9A4(TEXT, 53.0f, 315.0f);
    fn_7FD3EA1C(TEXT, 0.8f * 0.8f);
    fn_7FD3E9C0(TEXT, 0);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_selectGame_eraseGame", false, 53.0f, 360.0f);
    fn_7FD3E9C0(TEXT, 0);
    fn_7FD3EA1C(TEXT, 0.8f * 0.8f);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_selectGame_back", false, 53.0f, 415.0f);
    fn_7FD3E9C0(TEXT, 0);
    fn_7FD3EA1C(TEXT, 0.8f * 0.8f);
    frontEnd->mNumTexts++;
    for (int i = 1; i < 5; i++) {               // the names of the other pilots
        fn_7FD3E9A4(TEXT, -60.0f + 153.0f * i, 135.0f);
        fn_7FD3EA1C(TEXT, 0.4f);
        fn_7FD3E9C0(TEXT, 2);
        frontEnd->mNumTexts++;
    }
    AddText(frontEnd, "FrntEnd_selectGame_selectGame", false, 53.0f, 40.0f);
    fn_7FD3E9C0(TEXT, 0);
    fn_7FD3EA1C(TEXT, 0.8f);
    fn_7FD3EA00(TEXT, 0, 0xEB, 0xD7, 0x7D, 0xFF);
    frontEnd->mNumTexts++;
    // The medals' pictures and their numbers
    fn_7FD3E418(TEXT, "\x12\n\x11\n\x10");
    fn_7FD3E9A4(TEXT, 300.0f, 200.0f);
    fn_7FD3E9C0(TEXT, 0);
    fn_7FD3E998(TEXT, 0.0f, 10.0f);
    fn_7FD3EA1C(TEXT, 0.8f);
    frontEnd->mNumTexts++;
    fn_7FD3E9A4(TEXT, 307.0f, 200.0f);
    fn_7FD3E9C0(TEXT, 2);
    fn_7FD3EA1C(TEXT, 0.5f);
    fn_7FD3E998(TEXT, 0.0f, 43.0f);
    frontEnd->mNumTexts++;
    if (gProgress.mUnlocks & 0x200) {
        fn_7FD3E418(TEXT, "\x18");
        fn_7FD3E9A4(TEXT, 343.0f, 245.0f);
        fn_7FD3E9C0(TEXT, 2);
        fn_7FD3EA1C(TEXT, 0.8f);
        frontEnd->mNumTexts++;
        fn_7FD3E9A4(TEXT, 350.0f, 245.0f);
        fn_7FD3E9C0(TEXT, 2);
        fn_7FD3EA1C(TEXT, 0.5f);
        frontEnd->mNumTexts++;
    }
    PilotsShow(frontEnd);
    for (int i = 0; i < frontEnd->mNumTexts; i++) fn_7FD3E9B8(&frontEnd->mTexts[i], true);
    for (int i = 0; i < 7; i++) {               // all the names
        fn_7FD3E998(&frontEnd->mTexts[i], 5.0f, 0.0f);
        if (i == 0) i += 2;
    }
    frontEnd->mNumRows = 3;
    FrontEndMarkRow(frontEnd);
    fn_7FD76500(frontEnd, 2);
    FrontEndSetObjects(frontEnd, 13, 14, 24, false);
    frontEnd->x04_ = 0;
    SelectGameShow(&frontEnd->mSelectGame);
    fn_7FD7695C(frontEnd, 19);
    lbl_800962F2 = -1;
}

// The names, the medals and their numbers fade together.
static inline void SetPilotsAlpha(FrontEnd* frontEnd) {
    frontEnd->mAlpha[3] = frontEnd->mAlpha[0];
    frontEnd->mAlpha[4] = frontEnd->mAlpha[0];
    frontEnd->mAlpha[5] = frontEnd->mAlpha[0];
    frontEnd->mAlpha[6] = frontEnd->mAlpha[0];
    frontEnd->mAlpha[8] = frontEnd->mAlpha[0];
    frontEnd->mAlpha[9] = frontEnd->mAlpha[0];
    if (gProgress.mUnlocks & 0x200) {
        frontEnd->mAlpha[10] = frontEnd->mAlpha[0];
        frontEnd->mAlpha[11] = frontEnd->mAlpha[0];
    }
}

// FrontEnd::x04_: 1 while the ring of pilots turns to the left, 2 to the right.
// The neighbors in the ring; long, or the compiler takes another register.
static inline s32 PilotBefore(s32 pilot) {
    long next = pilot;
    if (next == 0) {
        next = 4;
    } else {
        next--;
    }
    return next;
}
static inline s32 PilotAfter(s32 pilot) {
    long next = pilot;
    if (next == 4) {
        next = 0;
    } else {
        next++;
    }
    return next;
}

void PilotsInput(FrontEnd* frontEnd) {
    if (frontEnd->x04_ == 0) {
        if (1.0f != frontEnd->mAlpha[0]) {
            frontEnd->mAlpha[0] += 4.0f * gGame.mDelta;
            if (frontEnd->mAlpha[0] > 1.0f) frontEnd->mAlpha[0] = 1.0f;
            SetPilotsAlpha(frontEnd);
        }
        if (frontEnd->mPressed & kButtonB || (frontEnd->mPressed & kButtonA && frontEnd->mRow == 2)) {
            fn_7FD5123C(kSoundBack, 0x40);
            fn_7FD77158(&frontEnd->mLaser, 2, 1, frontEnd->mPage);
            frontEnd->mTextsFade = false;
            SelectGameLeave(&frontEnd->mSelectGame);
            FrontEndGoTo(frontEnd, kScreenTitle, 0);
        } else if (frontEnd->mPressed & kButtonA) {
            fn_7FD5123C(kSoundAccept, 0x40);
            if (frontEnd->mRow == 0) {
                fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
                if (gProgress.mPilots[gProgress.mPilot].mUsed == 1) {
                    frontEnd->mTextsFade = false;
                    ProgressCheckPilot(&gProgress);
                    if (gProgress.mDirty && lbl_800962F0) ProgressSave(&gProgress);
                    FrontEndGoTo(frontEnd, kScreenLeave, 0);
                    SelectGameLeave(&frontEnd->mSelectGame);
                } else {
                    FrontEndGoTo(frontEnd, kScreenPilotName, 0);
                }
            } else if (gProgress.mPilots[gProgress.mPilot].mUsed == 1) {
                fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
                FrontEndGoTo(frontEnd, kScreenPilotErase, 1);
            }
        } else if (frontEnd->mPressed & kButtonLeft) {
            frontEnd->x04_ = 1;
            fn_7FD5123C(kSoundMove, 0x40);
            SelectGameTurn(&frontEnd->mSelectGame, false);
        } else if (frontEnd->mPressed & kButtonRight) {
            frontEnd->x04_ = 2;
            fn_7FD5123C(kSoundMove, 0x40);
            SelectGameTurn(&frontEnd->mSelectGame, true);
        }
    } else {
        if (0.0f != frontEnd->mAlpha[0]) {
            frontEnd->mAlpha[0] -= 4.0f * gGame.mDelta;
            if (frontEnd->mAlpha[0] < 0.0f) frontEnd->mAlpha[0] = 0.0f;
            SetPilotsAlpha(frontEnd);
        }
        if (frontEnd->mSelectGame.mState == SelectGame::kStill) {
            s32 changed;
            if (frontEnd->x04_ == 2) {
                ProgressSetPilot(&gProgress, PilotBefore(gProgress.mPilot));
                changed = true;
            } else {
                ProgressSetPilot(&gProgress, PilotAfter(gProgress.mPilot));
                changed = true;
            }
            SelectGameSetPilots(&frontEnd->mSelectGame);
            if (changed) PilotsShow(frontEnd);
            frontEnd->x04_ = 0;
        }
    }
}

void PilotNameSetup(FrontEnd* frontEnd) {
    frontEnd->mTextsFade = true;
    frontEnd->x04_ = 0;
    frontEnd->mCode[0] = '-';
    frontEnd->mCode[1] = '-';
    frontEnd->mCode[2] = '-';
    frontEnd->mCode[3] = 0;
    PilotNameShow(frontEnd);
    fn_7FD3E9A4(TEXT, 53.0f, 315.0f);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_selectGame_selectGame", false, 53.0f, 40.0f);
    fn_7FD3EA00(TEXT, 0, 0xEB, 0xD7, 0x7D, 0xFF);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) {
        fn_7FD3E9B8(&frontEnd->mTexts[i], true);
        fn_7FD3E9C0(&frontEnd->mTexts[i], 0);
        fn_7FD3EA1C(&frontEnd->mTexts[i], 0.68f);
    }
    fn_7FD3E998(&frontEnd->mTexts[0], 10.0f, 0.0f);
    frontEnd->mNumRows = 1;
    FrontEndMarkRow(frontEnd);
    fn_7FD7B7E4(&frontEnd->mRing, frontEnd->mPage, 0);
    if (frontEnd->mRing.mChosen != 1) {
        frontEnd->mRing.mChosen = 1;
        frontEnd->mRing.x28_ = 0;
        frontEnd->mRing.mFrom = frontEnd->mRing.mLetter;
        frontEnd->mRing.x2a_ = 0;
    }
}

static inline s32 CurrentPilot() { return gProgress.mPilot; }
static inline const PilotRecord* PilotAt(s32 pilot) { return &gProgress.mPilots[pilot]; }
static inline const char* NameAt(s32 pilot) { return gProgress.mPilots[pilot].mName; }
void PilotsShow(FrontEnd* frontEnd) {
    char text[256];
    s32 i = 0;
    s32 number = 0;
    s32 pilot = CurrentPilot();
    for (; i < 5; i++) {
        const char* const name = NameAt(pilot);
        text[0] = 1;
        text[1] = name[0];
        text[2] = name[1];
        text[3] = name[2];
        text[4] = 0;
        fn_7FD3E418(&frontEnd->mTexts[number], text);
        number++;
        if (i == 0) number += 2;                // the rows below the first one
        if (pilot != 4) {
            pilot++;
        } else {
            pilot = 0;
        }
    }
    u8 bronze, silver, gold;
    ProgressCountMedals(&gProgress, &bronze, &silver, &gold, gProgress.mPilot);
    fn_80051498(text, "%s%d\n%d\n%d", "\x01", gold, silver, bronze);
    fn_7FD3E418(&frontEnd->mTexts[9], text);
    if (gProgress.mUnlocks & 0x200) {
        fn_80051498(text, "%s%d", "\x01", fn_7FD58998(&gProgress, gProgress.mPilot));
        fn_7FD3E418(&frontEnd->mTexts[11], text);
    }
}

void PilotNameInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed & kButtonA) {
        fn_7FD5123C(kSoundAccept, 0x40);
        frontEnd->mCode[frontEnd->x04_] = fn_7FD7C490(&frontEnd->mRing);
        frontEnd->x04_++;
        PilotNameShow(frontEnd);
        if (frontEnd->x04_ == 3) {
            fn_7FD7B92C(&frontEnd->mRing);
            FrontEndGoTo(frontEnd, kScreenPilotConfirm, 0);
        }
    } else if (frontEnd->mPressed & kButtonB) {
        if (frontEnd->x04_ != 0) {
            fn_7FD5123C(kSoundBack, 0x40);
            frontEnd->x04_--;
            frontEnd->mCode[frontEnd->x04_] = '-';
            PilotNameShow(frontEnd);
        } else {
            fn_7FD5123C(kSoundBad, 0x40);
        }
    }
}

void PilotNameShow(FrontEnd* frontEnd) {
    char text[256];
    text[0] = 1;
    text[1] = frontEnd->mCode[0];
    text[2] = frontEnd->mCode[1];
    text[3] = frontEnd->mCode[2];
    text[4] = 0;
    fn_7FD3E418(&frontEnd->mTexts[0], text);
}

void PilotConfirmSetup(FrontEnd* frontEnd) {
    frontEnd->mTextsFade = true;
    AddText(frontEnd, "FrntEnd_selectGame_yes", false, 90.0f, 250.0f);
    fn_7FD3E9C0(TEXT, 3);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_selectGame_no", false, 200.0f, 250.0f);
    fn_7FD3E9C0(TEXT, 0);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_selectGame_areYouSure", false, 53.0f, 190.0f);
    fn_7FD3E9C0(TEXT, 0);
    frontEnd->mNumTexts++;
    fn_7FD3E418(TEXT, frontEnd->mCode);
    fn_7FD3E9A4(TEXT, 53.0f, 315.0f);
    fn_7FD3E9C0(TEXT, 0);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) {
        fn_7FD3E9B8(&frontEnd->mTexts[i], true);
        fn_7FD3EA1C(&frontEnd->mTexts[i], 0.8f * 0.8f);
    }
    fn_7FD3E998(&frontEnd->mTexts[3], 10.0f, 0.0f);
    frontEnd->mSideways = true;
    frontEnd->mNumRows = 2;
    FrontEndMarkRow(frontEnd);
}

void PilotConfirmInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed & kButtonA) {
        fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
        if (frontEnd->mRow == 0) {
            fn_7FD5123C(kSoundGood, 0x40);
            ProgressNewPilot(&gProgress, frontEnd->mCode);
            if (gProgress.mDirty && lbl_800962F0) ProgressSave(&gProgress);
            frontEnd->mTextsFade = false;
            frontEnd->mMenus[frontEnd->mThirdKinds[frontEnd->mPage] - 5]->mUntil = 0.0f;
            SelectGameLeave(&frontEnd->mSelectGame);
            FrontEndGoTo(frontEnd, kScreenLeave, 0);
        } else {
            fn_7FD5123C(kSoundBad, 0x40);
            FrontEndGoTo(frontEnd, kScreenPilots, 0);
        }
    } else if (frontEnd->mPressed & kButtonB) {
        fn_7FD5123C(kSoundBack, 0x40);
        fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
        FrontEndGoTo(frontEnd, kScreenPilots, 0);
    }
}

static inline const char* NameOf(const PilotRecord* pilot) { return pilot->mName; }
static inline const char* NameNow() { return NameOf(PilotAt(CurrentPilot())); }
void PilotEraseSetup(FrontEnd* frontEnd) {
    frontEnd->mTextsFade = true;
    AddText(frontEnd, "FrntEnd_selectGame_yes", false, 90.0f, 250.0f);
    fn_7FD3E9C0(TEXT, 3);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_selectGame_no", false, 200.0f, 250.0f);
    fn_7FD3E9C0(TEXT, 0);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_selectGame_areYouSure", false, 53.0f, 190.0f);
    fn_7FD3E9C0(TEXT, 0);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_selectGame_eraseGame", false, 53.0f, 360.0f);
    fn_7FD3EA00(TEXT, 0, 0xEB, 0xD7, 0x7D, 0xFF);
    fn_7FD3E9C0(TEXT, 0);
    frontEnd->mNumTexts++;
    fn_7FD3E418(TEXT, NameNow());
    fn_7FD3E9A4(TEXT, 53.0f, 315.0f);
    fn_7FD3E9C0(TEXT, 0);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) {
        fn_7FD3E9B8(&frontEnd->mTexts[i], true);
        fn_7FD3EA1C(&frontEnd->mTexts[i], 0.8f * 0.8f);
    }
    fn_7FD3E998(&frontEnd->mTexts[4], 10.0f, 0.0f);
    frontEnd->mSideways = true;
    frontEnd->mNumRows = 2;
    FrontEndMarkRow(frontEnd);
}

void PilotEraseInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed & kButtonA) {
        fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
        if (frontEnd->mRow == 0) {
            fn_7FD5123C(kSoundGood, 0x40);
            ProgressClearPilot(&gProgress);
            frontEnd->x04_ = kScreenPilots;
            frontEnd->x08_ = 0;
            FrontEndGoTo(frontEnd, kScreenSave, 0);
        } else {
            fn_7FD5123C(kSoundBad, 0x40);
            FrontEndGoTo(frontEnd, kScreenPilots, 1);
        }
    } else if (frontEnd->mPressed & kButtonB) {
        fn_7FD5123C(kSoundBack, 0x40);
        fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
        FrontEndGoTo(frontEnd, kScreenPilots, 1);
    }
}

// The part of the last mission to begin with, when it is flown again.
static inline s32 FirstPart(const FrontEnd* frontEnd, const s32& mission) {
    if (!frontEnd->x3f_) return 0;
    if (mission == 0 || mission == 7) {
        return BriefingFirstPart(*static_cast<const volatile s32*>(&mission), nullptr, nullptr, nullptr);     // read again
    }
    if (mission == 10) {
        if (gGame.mHangarChoice == 5) return 2;
        return 0;
    }
    return 0;
}

void LeaveSetup(FrontEnd* frontEnd) {
    if (frontEnd->mRow == 0) {
        gGame.mNextStep = kStepBriefing;
    } else {
        gGame.mNextStep = kStepMission;
        gGame.mNextMission = lbl_800962EC;
        gGame.mNextPart = FirstPart(frontEnd, gGame.mNextMission);
    }
    lbl_800962EE = 3;
    FrontEndSetObjects(frontEnd, 30, 10, 24, true);
    fn_7FD30A38();
}

static inline const FrontEndObject* BackObject(const FrontEnd* frontEnd) {
    return frontEnd->mBacks[frontEnd->mBackKinds[frontEnd->mPage] - 14];
}
static inline f32 TimeOf(const FrontEndObject* object) { return object->mTime; }
static inline f32 EndOf(const FrontEndObject* object) { return lbl_7FE1DFC8[object->mKind - 5].mEnd; }
static inline bool IsOver(const FrontEndObject* object) { return TimeOf(object) == EndOf(object); }

void LeaveUpdate(FrontEnd* frontEnd) {
    if (frontEnd->mWipe.mState == 3 && fn_7FD30AC0()) {
        if (IsOver(BackObject(frontEnd))) gGame.x219_ = true;
    }
}
