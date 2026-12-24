#include "Engine/MoviePlayer.hpp"

#include "Engine/Material.hpp"
#include "Engine/MaterialStages.hpp"
#include "Engine/StageSettings.hpp"
#include "Engine/TevColors.hpp"
#include "Engine/TextureCache.hpp"
#include "Game/Packages.hpp"
#include "Game/PauseMenu.hpp"
#include "Sdk/OS.hpp"
#include "Sdk/Printf.hpp"
#include "Sdk/String.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"


extern const u32 lbl_7FDD8DB4[];    // the tables of virtual functions: ours
extern const u32 lbl_7FDD8DC4[];    // and the one it is made from

// What the tables hold: where a movie gets its memory.
void* fn_7FD307F8(GameMovie* movie, u32 size) {
    if (movie->mFromPauseMenu) return fn_7FCDC170(size);
    return HeapAlloc(size, 0);
}

void fn_7FD30838(GameMovie* movie, void* memory) {
    if (movie->mFromPauseMenu)
        fn_7FCDC248(memory);
    else
        HeapFree(memory);
}

void fn_7FD30874() {
    MoviePlayer* player = static_cast<MoviePlayer*>(HeapAlloc(sizeof(MoviePlayer), 0));
    MemClear(player, sizeof(MoviePlayer));
    player->mAlpha = 255;
    lbl_800961E0 = player;
}

static inline void InitMovie(GameMovie* movie, bool fromPauseMenu) {
    fn_7FD835A8(movie);
    reinterpret_cast<MovieHead*>(movie)->mTable = lbl_7FDD8DB4;
    movie->mFromPauseMenu = fromPauseMenu;
}
static inline void CloseMovie(MovieHead* movie) {
    if (movie) {
        movie->mTable = lbl_7FDD8DC4;
        fn_7FD82670(reinterpret_cast<Movie*>(movie), 0);
    }
}
static inline void DeleteMovie(MovieHead* movie) {
    if (movie) {
        movie->mTable = lbl_7FDD8DB4;
        CloseMovie(movie);
        MemDelete(movie);
    }
}

void fn_7FD308BC(const char* file, s32 flags) {
    MoviePlayer* player = lbl_800961E0;
    if ((flags & kMovieThenBack) && player->mMovie) {
        player->mGoBack = true;
        fn_80053114(player->mBack, player->mName);
        player->mBackFlags = player->mFlags;
    }
    char name[64];
    fn_80053114(name, file + 7);                // without "Rogue2/"
    name[fn_800531C8(name) - 6] = 0;            // and ".movie"
    fn_80051498(player->mInfo, "minfo_%s", name);
    fn_80053114(player->mFile, file);
    fn_80053114(player->mName, file);
    player->mFlags = flags;
    if (!player->mMovie) {
        GameMovie* movie = static_cast<GameMovie*>(MemNew(sizeof(GameMovie)));
        if (movie) InitMovie(movie, (flags & kMovieFromPauseMenu) ? true : false);
        player->mMovie = movie;
        fn_7FD82CE0(player->mMovie, player->mFile, fn_7FD5A8A4(player->mInfo, nullptr),
                    (flags & kMovieLoop) ? true : false, 4);
    } else {
        fn_7FD82D80(player->mMovie);
        player->mStartNext = true;
        player->mStopping = true;
    }
    player->mPaused = (flags & kMoviePaused) ? true : false;
    player->mUpdated = false;
}

void fn_7FD30A38() {
    MoviePlayer* player = lbl_800961E0;
    if (player->mGoBack) {
        player->mGoBack = false;
        fn_7FD308BC(player->mBack, player->mBackFlags);
    } else if (player->mMovie) {
        if (!player->mStopping) {
            fn_7FD82D80(player->mMovie);
            player->mStartNext = false;
            player->mStopping = true;
            player->mPaused = false;
        } else {
            player->mStartNext = false;
        }
    }
}

bool fn_7FD30AC0() {
    MoviePlayer* player = lbl_800961E0;
    if (!player->mMovie) return true;
    if (player->mStartNext) return false;
    if (!player->mStopping) return true;
    if (fn_7FD83650(player->mMovie)) {
        DeleteMovie(reinterpret_cast<MovieHead*>(player->mMovie));
        player->mMovie = nullptr;
        player->mStopping = false;
        return true;
    }
    return false;
}

void fn_7FD30B8C(bool paused) { lbl_800961E0->mPaused = paused; }
void fn_7FD30B98(void (*onPicture)()) { lbl_800961E0->mOnPicture = onPicture; }
void fn_7FD30BA4(u8 alpha) { lbl_800961E0->mAlpha = alpha; }

void fn_7FD30BB0(f32 delta) {
    MoviePlayer* player = lbl_800961E0;
    if (player->mMovie && (player->mStartNext || player->mStopping) && fn_7FD83650(player->mMovie)) {
        DeleteMovie(reinterpret_cast<MovieHead*>(player->mMovie));
        player->mStopping = false;
        player->mMovie = nullptr;
        if (player->mStartNext) {
            GameMovie* movie = static_cast<GameMovie*>(MemNew(sizeof(GameMovie)));
            if (movie) InitMovie(movie, (player->mFlags & kMovieFromPauseMenu) ? true : false);
            player->mMovie = movie;
            fn_7FD82CE0(player->mMovie, player->mFile, fn_7FD5A8A4(player->mInfo, nullptr),
                        (player->mFlags & kMovieLoop) ? true : false, 4);
            player->mStartNext = false;
        }
    }
    if (player->mMovie && !player->mPaused) {
        GXTexObj* textures[3];
        LCQueueWait(0);
        PPCSync();
        MovieUpdate(player->mMovie, delta);
        LCQueueWait(0);
        PPCSync();
        if (fn_7FD839D4(player->mMovie, textures)) {
            fn_7FD40914(textures[1]);
            fn_7FD40914(textures[2]);
            fn_7FD40914(textures[0]);
        }
        if (fn_7FD83578(player->mMovie)) {
            if (player->mOnPicture) player->mOnPicture();
            player->mOnPicture = nullptr;
        }
        player->mUpdated = true;
    }
}


void fn_7FD30D98(TevStages* stages, u8 onlyBrightness, u32 matrix, f32 shade) {
    GXColorS10 base;
    GXColor blue, red;
    Color mix;
    GXTexObj* textures[3];
    bool none = true;
    if (lbl_800961E0->mMovie && fn_7FD839D4(lbl_800961E0->mMovie, textures)) none = false;
    if (none) {
        const s32 stage = stages->mStage;
        fn_7FD2A940(stages, 1, 0, 0);
        fn_80036AEC(stage, kNoCoord, kNoMap, kNoLight);
        fn_80036468(stage, kColorZero, kColorZero, kColorZero, kColorZero);
        fn_800364E8(stage, kAZero, kAZero, kAZero, kAConst);
    } else if (onlyBrightness) {
        const s32 stage = stages->mStage;
        const s32 map = stages->mMap;
        fn_7FD2A940(stages, 1, 0, 1);
        fn_80035284(textures[0], map);
        fn_80036AEC(stage, fn_7FD2A980(stages, kCoord2, kFromTexture, matrix, false, kNotAfter), map, kNoLight);
        fn_80036468(stage, kColorZero, kColorZero, kColorZero, kColorTexture);
        fn_800364E8(stage, kAZero, kAZero, kAZero, kAConst);
    } else {
        // From brightness and two differences of color to red, green and blue.
        s32 stage, second, third, last, colors, map, map1, map2, brightness;
        stage = stages->mStage;
        map = stages->mMap;
        second = stage + 1;
        third = stage + 2;
        last = stage + 3;
        map1 = map + 1;
        map2 = map + 2;
        fn_7FD2A940(stages, 4, 0, 3);
        fn_80035284(textures[1], map1);
        fn_80035284(textures[2], map2);
        fn_80035284(textures[0], map);
        colors = fn_7FD2A980(stages, kCoord2, kFromTexture, matrix, false, kNotAfter);
        brightness = fn_7FD2A980(stages, kCoord2, kFromTexture, matrix, false, kNotAfter);
        fn_80036AEC(stage, colors, map1, kNoLight);
        fn_80036AEC(second, colors, map2, kNoLight);
        fn_80036AEC(third, brightness, map, kNoLight);
        fn_80036AEC(last, kNoCoord, kNoMap, kNoLight);
        fn_80036468(stage, kColorZero, kColorTexture, kColor1, kColor0);
        SetColorOp(stage, kTevAdd, kNoBias, kTimes1, false, kToPrev);
        fn_80036468(second, kColorZero, kColorTexture, kColor2, kColorPrev);
        SetColorOp(second, kTevAdd, kNoBias, kTimes2, false, kToPrev);
        fn_80036468(third, kColorTexture, kColorZero, kColorZero, kColorPrev);
        fn_80036848(last, kKonst1);
        fn_80036468(last, kAlphaPrev, kColorPrev, kColorConst, kColorZero);
        fn_800364E8(stage, kAZero, kATexture, kA1, kA0);
        SetAlphaOp(stage, kTevSub, kNoBias, kTimes1, false, kToPrev);
        fn_800364E8(second, kAZero, kATexture, kA2, kAPrev);
        SetAlphaOp(second, kTevSub, kNoBias, kTimes1, false, kToPrev);
        fn_800364E8(third, kATexture, kAZero, kAZero, kAPrev);
        fn_800364E8(last, kAZero, kAZero, kAZero, kAConst);
        const u8 alpha = lbl_800961E0->mAlpha;
        if (alpha != 255) {
            const s32 fade = stages->mStage;
            fn_80036AEC(fade, kNoCoord, kNoMap, kNoLight);
            fn_80036848(fade, kKonst1Alpha);
            fn_80036468(fade, kColorZero, kColorPrev, kColorConst, kColorZero);
            fn_800364E8(fade, kAZero, kAZero, kAZero, kAPrev);
            fn_7FD2A940(stages, 1, 0, 0);
        }
        base.r = -90.0f * shade;
        base.b = -114.0f * shade;
        base.a = 135.0f * shade;
        blue.b = 226.0f * shade;
        blue.a = 88.0f * shade;
        red.r = 179.0f * shade;
        red.a = 182.0f * shade;
        mix.r = mix.b = 255.0f * shade;
        base.g = 0;
        blue.r = blue.g = 0;
        red.g = red.b = 0;
        mix.g = 0;
        mix.a = alpha;
        fn_80036760(1, base);
        fn_800366EC(2, blue);
        fn_800366EC(3, red);
        fn_7FD2CBA4(1, &mix);
    }
}

void* fn_7FD312F8(Movie*, u32 size) { return HeapAlloc(size, 0); }
void fn_7FD31320(Movie*, void* memory) { HeapFree(memory); }
