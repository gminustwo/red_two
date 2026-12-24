#include "Game/ObjProjection.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Engine/Movie.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/TevColors.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftParts.hpp"
#include "Game/HudSprite.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Sdk/OS.hpp"
#include "System/Arrays.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"
#include "System/Random.hpp"

// The compiler's: runs a constructor for each element of an array, and the end of such an array.

extern const u32 lbl_7FDD8DC4[];        // MOVDataDisplay
extern const u32 lbl_7FDE75A8[];        // OBJProjection

enum { kNumObjects = 6, kNumInRow = 3, kListSize = 0x12C0, kNumMovieBuffers = 8 };
static const f32 kStep = 39.0f;         // degrees from one mission to the next
#ifdef __MWERKS__
static const f32 kProjectionTurns[kNumInRow] = {-39.0f, 0.0f, 39.0f};
#else
extern const f32 kProjectionTurns[];    // the game reads three numbers too many, see ProjectionsMake
#endif

// The locked cache: the new points and their colors
#define CACHED_POINTS (reinterpret_cast<Vec3*>(0xE0000000))
#define CACHED_COLORS (reinterpret_cast<GXColor*>(0xE0002000))

#define RANDOM_BYTE() s32(Random() & 0xFF)

HudSprite gProjectionNoise;
ObjectId gProjections[kNumObjects];
ProjectionWheel gProjectionWheel;
Movie* gProjectionMovie;
u8 gProjectionMovieClosed;
u8 gProjectionMovieStopping;
f32 gProjectionMovieWait;               // before it is asked whether it has stopped
void* gProjectionList;
u32 gProjectionListSize;
u8 gNumProjections;

struct NewObjProjection : NewObject {
    TABLE(NewObjProjection)
    u8 xe0_[0xC0];

    NewObjProjection() { SET_TABLE(lbl_7FDE75A8); }
};
CHECK_SIZEOF(NewObjProjection, sizeof(ObjProjection));

static inline void Drop(WObject* object) {
    WObject* const it = object;
    if (it) it->mTable->Delete(it, 1);
}

ProjectionFlicker* ProjectionFlickerInit(ProjectionFlicker* flicker) {
    flicker->mBrightness = 1.0f;
    flicker->mTintTarget = 0.0f;
    flicker->mTint = 0.0f;
    flicker->mTintWait = 0.0f;
    flicker->mStep = 0;
    flicker->mFlash = 0.0f;
    flicker->mFlashSpeed = 0.0f;
    flicker->mSizeTarget = 0.0f;
    flicker->mSize = 0.0f;
    flicker->mSizeWait = 0.0f;
    return flicker;
}

bool ProjectionInit(ObjProjection* object, ProjectionFlicker* flicker, f32 turn, f32 rise) {
    WObjectAddKind(object, 5);
    PlacementReset(&object->mPlace);
    object->mPlace.mPos.y += 1.5f;
    object->mTurn = turn;
    object->mRise = rise;
    object->mPicture = ObjProjection::kNoPicture;
    object->mFading = false;
    for (u32 i = 0; i < ObjProjection::kNumBuffers; i++) {
        object->mPointsOf[i] = static_cast<Vec3*>(HeapAlloc(ObjProjection::kNumPoints * sizeof(Vec3), 0));
        DCInvalidateRange(reinterpret_cast<u32>(object->mPointsOf[i]), ObjProjection::kNumPoints * sizeof(Vec3));
        object->mColorsOf[i] = static_cast<GXColor*>(HeapAlloc(ObjProjection::kNumPoints * sizeof(GXColor), 0));
        DCInvalidateRange(reinterpret_cast<u32>(object->mColorsOf[i]), ObjProjection::kNumPoints * sizeof(GXColor));
    }
    object->mBuffer = 0;
    object->mLeft = object->mRight = 1.0f;
    object->mTop = object->mBottom = 1.0f;
    object->mFlicker = flicker;
    return true;
}

void ProjectionDestroy(ObjProjection* object) {
    LCQueueWait(0);
    for (u32 i = 0; i < ObjProjection::kNumBuffers; i++) {
        HeapFree(object->mPointsOf[i]);
        HeapFree(object->mColorsOf[i]);
    }
    Drop(object);
}

// The compiler's form of the destructor: how > 0 frees the memory as well.
ObjProjection* ProjectionDelete(ObjProjection* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDE75A8);
        WObjectDelete(object, 0);
        if (how > 0) WObjectFree(object);
    }
    return object;
}

// 1 up to 15 degrees off the middle, then less
static inline void SetEdgeLight(f32* light, f32 degrees) {
    if (degrees < -15.0f)
        *light = 1.0f - 4.0f * FAtMost((-degrees - 15.0f) / 15.0f, 1.0f);
    else if (degrees > 15.0f)
        *light = 1.0f - 5.0f * FAtMost((degrees - 15.0f) / 15.0f, 1.0f);
    else
        *light = 1.0f;
}

#define APPROACH(value, target, up, down)                       \
    if (value != target) {                                      \
        if (value < target) {                                   \
            value += (up) * gObjectDelta;                       \
            if (value > target) value = target;                 \
        } else {                                                \
            value -= (down) * gObjectDelta;                     \
            if (value < target) value = target;                 \
        }                                                       \
    }

void ProjectionUpdate(ObjProjection* object) {
    if (object->mFlicker) {
        if (object->mFading) object->mFlicker->mBrightness = FClamp(object->mFlicker->mBrightness - 2.0f * gObjectDelta, 0.0f, 1.0f);
        object->mFlicker->mTintWait -= gObjectDelta;
        if (object->mFlicker->mTintWait <= 0.0f) {
            object->mFlicker->mTintWait = 0.1f + 2.0f / 255.0f * RANDOM_BYTE();
            object->mFlicker->mTintTarget = 0.25f / 255.0f * RANDOM_BYTE();
        }
        APPROACH(object->mFlicker->mTint, object->mFlicker->mTintTarget, 0.8f, 0.5f)
        object->mFlicker->mStep = (object->mFlicker->mStep + 1) & 3;
        object->mTint.r = (s32(150.0f * object->mFlicker->mTint) & 0xFF) + (Random() & 15);
        object->mTint.g = (s32(150.0f * object->mFlicker->mTint) & 0xFF) + (Random() & 15);
        object->mTint.b = (s32(150.0f * object->mFlicker->mTint) & 0xFF) + (Random() & 15);
        object->mTint.a = Random() & 31;

        // the noise is somewhere else each time
        fn_7FC8FE8C(&object->mNoiseMatrix, 4.0f, 4.0f, 1.0f);
        fn_7FC907F8(&object->mNoiseMatrix, -0.5f, -0.5f, -0.5f);
        const f32 high = 0.4f / 255.0f * (0.8f * RANDOM_BYTE());
        const f32 wide = 0.4f / 255.0f * (0.8f * RANDOM_BYTE());
        fn_7FC90730(&object->mNoiseMatrix, wide, high, 1.0f);
        fn_7FC907F8(&object->mNoiseMatrix, 0.5f, 0.5f, 0.5f);
        object->mNoise.r = 255;
        object->mNoise.g = 255;
        object->mNoise.b = 255;
        object->mNoise.a = 255 - object->mTint.a;

        if (object->mFlicker->mFlash == 0.0f) {
            if (s32(Random() & 0xFFF) < 0x80) object->mFlicker->mFlashSpeed = 2.0f;
        } else if (object->mFlicker->mFlashSpeed != 0.0f) {
            if (object->mFlicker->mFlashSpeed > 0.0f) {
                object->mFlicker->mFlash += gObjectDelta * object->mFlicker->mFlashSpeed;
                if (object->mFlicker->mFlash >= 1.0f) {
                    object->mFlicker->mFlash = 1.0f;
                    object->mFlicker->mFlashSpeed = -0.5f;
                }
            } else {
                object->mFlicker->mFlash += gObjectDelta * object->mFlicker->mFlashSpeed;
                if (object->mFlicker->mFlash <= 0.0f) {
                    object->mFlicker->mFlash = 0.0f;
                    object->mFlicker->mFlashSpeed = 0.0f;
                }
            }
        }
        object->mFlash.r = s32(200.0f * object->mFlicker->mFlash);
        object->mFlash.g = s32(255.0f * object->mFlicker->mFlash);
        object->mFlash.b = s32(200.0f * object->mFlicker->mFlash);

        object->mFlicker->mSizeWait -= gObjectDelta;
        if (object->mFlicker->mSizeWait <= 0.0f) {
            object->mFlicker->mSizeWait = 0.25f + 0.25f / 255.0f * RANDOM_BYTE();
            if (RANDOM_BYTE() < 0xA0) {
                object->mFlicker->mSizeTarget = 1.0f;
                object->mFlicker->mSizeWait *= 1.6f;
            } else {
                object->mFlicker->mSizeTarget = 1.0f - 0.5f / 255.0f * RANDOM_BYTE();
            }
        }
        APPROACH(object->mFlicker->mSize, object->mFlicker->mSizeTarget, 0.5f, 0.5f)

        const f32 x = 0.25f + 0.25f * (object->mPicture & 3);
        const f32 y = 0.25f + (1.0f - 0.25f * ((object->mPicture >> 2) + 1));
        fn_7FC8FF44(&object->mPictureMatrix, -x, -y, 0.0f);
        fn_7FC90730(&object->mPictureMatrix, object->mFlicker->mSize, object->mFlicker->mSize, 1.0f);
        fn_7FC907F8(&object->mPictureMatrix, x, y, 0.0f);

        // it faces the camera
        Vec3 way;
        VecSub(&way, &gObjectCamera->mPlace.mPos, &object->mPlace.mPos);
        way.y = 0.0f;
        if (fn_7FC90D50(&way) != 0.0f) {
            VecNeg(&object->mPlace.mAxis.z, &way);
            fn_7FC8FC40(&object->mPlace.mAxis.x, &object->mPlace.mAxis.z, &object->mPlace.mAxis.y);
            fn_7FC90D50(&object->mPlace.mAxis.x);
        }

        const f32 right = FAbs(21.8f + object->mTurn);
        const f32 left = FAbs(object->mTurn - 21.8f);
        object->mLeft = 2.4f - 5.0f * FClamp(left / 60.8f, 0.0f, 1.0f);
        object->mRight = 2.4f - 5.0f * FClamp(right / 60.8f, 0.0f, 1.0f);
        const f32 top = object->mRise - 15.0f;
        const f32 bottom = 15.0f + object->mRise;
        SetEdgeLight(&object->mTop, top);
        SetEdgeLight(&object->mBottom, bottom);

        object->mPoints = object->mPointsOf[object->mBuffer];
        object->mColors = object->mColorsOf[object->mBuffer];
        f32 lightHigh = object->mTop;
        const f32 firstWide = object->mLeft;
        const f32 stepHigh = (object->mBottom - lightHigh) / (ObjProjection::kRows - 1);
        const f32 stepWide = (object->mRight - firstWide) / (ObjProjection::kColumns - 1);
        const f32 most = object->mFlicker->mBrightness * object->mBrightness;
        LCQueueWait(0);
        u32 column, row;
        Vec3* points = CACHED_POINTS;
        GXColor* colors = CACHED_COLORS;
        u32 n = 0;
        f32 up = 0.6f;
        for (row = 0; row < ObjProjection::kRows; row++) {
            f32 lightWide = firstWide;
            f32 side = -0.8f;
            for (column = 0; column < ObjProjection::kColumns; column++) {
                points[n].x = side + (0.015f / 255.0f * RANDOM_BYTE() - 0.0125f) * (0.05f + FAbs(side) / 0.8f);
                points[n].y = up + (0.015f / 255.0f * RANDOM_BYTE() - 0.0125f) * (0.05f + FAbs(up) / 0.6f);
                points[n].z = 0.0f;
                const f32 light = most * (FClamp(lightWide, 0.0f, 1.0f) * FClamp(lightHigh, 0.0f, 1.0f));
                colors[n].r = s32(object->mTint.a * light);
                colors[n].a = s32(255.0f * light);
                colors[n].g = 255;
                colors[n].b = 255;
                n++;
                side += 0.1f;
                lightWide += stepWide;
            }
            up -= 0.1f;
            lightHigh += stepHigh;
        }
        LCStoreBlocks(object->mPoints, CACHED_POINTS, ObjProjection::kNumPoints * sizeof(Vec3) / 32);
        LCStoreBlocks(object->mColors, CACHED_COLORS, ObjProjection::kNumPoints * sizeof(GXColor) / 32);
        object->mBuffer = (object->mBuffer + 1) % ObjProjection::kNumBuffers;
    }
}

static inline void PutIndex(u16 index) { gGxFifo.mU16 = index; }
static inline void PutTexCoord(f32 s, f32 t) {
    gGxFifo.mF32 = s;
    gGxFifo.mF32 = t;
}
static inline void PutVertex(u16 point, f32 s, f32 t) {
    PutIndex(point);
    PutIndex(point);
    PutTexCoord(s, t);
}

// The grid of points as strips; each hologram brings its own points and colors.
void ProjectionMakeList() {
    gProjectionList = HeapAlloc(kListSize, 0);
    DCInvalidateRange(reinterpret_cast<u32>(gProjectionList), kListSize);
    fn_80037410(gProjectionList, kListSize);
    fn_80032BAC();
    f32 t = 0.25f;
    for (u32 row = 0; row < ObjProjection::kRows - 1; row++) {
        fn_80033130(0x98, 0, 2 * ObjProjection::kColumns);
        f32 s = 0.0f;
        for (s32 column = 0; column < ObjProjection::kColumns; column++) {
            PutVertex((row << 4) + (column + ObjProjection::kColumns), s, t - 0.25f / (ObjProjection::kRows - 1));
            PutVertex((row << 4) + column, s, t);
            s += 0.25f / (ObjProjection::kColumns - 1);
        }
        t -= 0.25f / (ObjProjection::kRows - 1);
    }
    gProjectionListSize = fn_800374D8();
}

static const GXColorS10 kPictureOffset = {-90, 0, -114, 135};

static inline u32 Picture(const ObjProjection* object) { return object->mPicture; }

void ProjectionDraw(ObjProjection* object, s32 pass) {
    if (Picture(object) != ObjProjection::kNoPicture && object->mFlicker && !gProjectionMovieClosed && pass == 2
        && fn_7FD839D4(gProjectionMovie, nullptr)) {
        GXColor alpha;
        Mtx34 matrix, turn, place, picture;
        LCQueueWait(0);
        fn_7FD33BDC(lbl_80096200);
        fn_7FC8FF44(&turn, 0.0f, 0.0f, 2.5f);
        fn_7FC908C0(&turn, object->mTurn);
        fn_7FC90820(&turn, object->mRise);
        fn_7FC907F8(&turn, 0.0f, -0.15f, -2.5f);
        PlacementMatrix(&object->mPlace, &place);
        fn_7FC90610(&matrix, &place, &turn);
        fn_7FC90610(&matrix, &gObjectCamera->mWorld, &matrix);
        fn_8003785C(0);

        // the movie's colors from its three textures, then the noise and the tint
        fn_80036AEC(0, 1, 1, 0xFF);
        fn_80036468(0, 15, 8, 14, 2);
        fn_8003656C(0, 0, 0, 0, false, 0);
        fn_800364E8(0, 7, 4, 6, 1);
        fn_8003662C(0, 1, 0, 0, false, 0);
        fn_80036848(0, 12);
        fn_800368B4(0, 28);
        fn_80036AEC(1, 2, 2, 0xFF);
        fn_80036468(1, 15, 8, 14, 0);
        fn_8003656C(1, 0, 0, 1, false, 0);
        fn_800364E8(1, 7, 4, 6, 0);
        fn_8003662C(1, 1, 0, 0, false, 0);
        fn_80036848(1, 13);
        fn_800368B4(1, 29);
        fn_80036AEC(2, 0, 0, 0xFF);
        fn_80036468(2, 15, 8, 12, 0);
        fn_8003656C(2, 0, 0, 0, true, 0);
        fn_800364E8(2, 4, 7, 7, 0);
        fn_8003662C(2, 0, 0, 0, true, 0);
        fn_80036AEC(3, 0xFF, 0xFF, 0xFF);
        fn_80036468(3, 1, 0, 14, 15);
        fn_8003656C(3, 0, 0, 0, true, 0);
        fn_800364E8(3, 7, 7, 7, 7);
        fn_8003662C(3, 0, 0, 0, true, 0);
        fn_80036848(3, 14);
        fn_80036760(1, GXColorS10(kPictureOffset));
        TevColorSetParts(0, 0, 0, 226, 88);
        TevColorSetParts(1, 179, 0, 0, 182);
        TevColorSetParts(2, 255, 0, 255, 128);
        fn_800366EC(2, object->mTint);
        fn_80036468(4, 15, 8, 4, 0);
        fn_8003656C(4, 0, 0, 0, true, 0);
        fn_800364E8(4, 7, 4, 5, 7);
        fn_8003662C(4, 0, 0, 0, true, 0);
        fn_80036AEC(4, 3, 3, 4);
        fn_80036468(5, 15, 15, 15, 0);
        fn_8003656C(5, 0, 0, 0, true, 0);
        fn_800364E8(5, 7, 3, 5, 0);
        fn_8003662C(5, 0, 0, 0, true, 0);
        fn_80036AEC(5, 0xFF, 0xFF, 4);
        fn_800344AC(4, object->mNoise);
        fn_800347C8(4, true, 0, 1, 0, 2, 1);
        fn_80036A18(7, 0, 0, 7, 0);
        fn_80036F74(1, 4, 5, 0);
        fn_800370F8(false, 3, false);
        fn_80037170(true);
        fn_800327D4(0, 1, 4, 36, false, 125);
        fn_800327D4(1, 1, 4, 36, false, 125);
        fn_800327D4(2, 1, 4, 36, false, 121);
        fn_80037898(&object->mPictureMatrix, 121, 0);
        fn_7FC8FF44(&picture, 0.25f * (object->mPicture & 3), 1.0f - 0.25f * ((object->mPicture >> 2) + 1), 0.0f);
        fn_80037898(&picture, 36, 1);
        fn_800327D4(3, 1, 4, 30, false, 125);
        fn_80037898(&object->mNoiseMatrix, 30, 1);
        fn_8003477C(1);
        fn_80036C8C(6);
        fn_80032AA4(4);

        fn_800322F4();
        fn_80031E54(9, 3);
        fn_80031E54(11, 3);
        fn_80031E54(13, 1);
        fn_80032340(0, 9, 1, 4, 0);
        fn_80032340(0, 11, 1, 5, 0);
        fn_80032340(0, 13, 1, 4, 0);
        fn_80032738(9, object->mPoints, sizeof(Vec3));
        fn_80032738(11, object->mColors, sizeof(GXColor));
        fn_800327C4();
        fn_800333A4(0);
        fn_7FD839D4(gProjectionMovie, nullptr);
        fn_80035284(&gProjectionNoise.mTexture, 3);
        fn_8003777C(&matrix, 0);
        alpha.a = 150;
        fn_800366EC(3, alpha);
        fn_80037BB4(0);
        fn_800375AC(gProjectionList, gProjectionListSize);
        fn_80036848(0, 0);
        fn_800368B4(0, 0);
        fn_80036848(1, 0);
        fn_800368B4(1, 0);
        fn_80036848(3, 0);
    }
}

void ProjectionsLoad() {
    fn_7FC6910C(&gProjectionNoise, fn_7FD5A8A4("noise", nullptr), true, 0);
    gProjectionNoise.mFlags |= HudSprite::kKeepPixels;
}

static inline ObjProjection* New() {
    NewObjProjection* const object = new NewObjProjection;
    return reinterpret_cast<ObjProjection*>(object);
}

static inline ObjectId IdOf(const ObjProjection* object) { return object->mId; }

void ProjectionsMake(BriefingMission (*missions)[ProjectionWheel::kColumns], f32 turn, f32 rise) {
    ProjectionMakeList();
    ProjectionWheelOpen(&gProjectionWheel, missions, turn, rise);
    gNumProjections = 0;
    for (u32 i = 0; i < kNumObjects; i++) {
        gObjectPriority = 15;
        ObjProjection* const object = New();
        ProjectionInit(object, nullptr, kProjectionTurns[i], 0.0f);     // past its end; the wheel sets it again
        gProjections[gNumProjections++] = IdOf(object);
    }
}

void ProjectionsDelete() {
    ProjectionWheelClose(&gProjectionWheel);
    for (u32 i = 0; i < gNumProjections; i++) ObjectDeleteById(gProjections[i]);
    HeapFree(gProjectionList);
    fn_7FC69254(&gProjectionNoise);
}

bool ProjectionsUpdate(f32 brightness) { return ProjectionWheelUpdate(&gProjectionWheel, brightness); }

bool ProjectionsTurn(f32 turn, f32 rise) { return ProjectionWheelTurn(&gProjectionWheel, turn, rise); }

void ProjectionsFade() {
    for (u32 i = 0; i < kNumObjects; i++) static_cast<ObjProjection*>(ObjectById(gProjections[i]))->mFading = true;
    if (!gProjectionMovieStopping) {
        fn_7FD82D80(gProjectionMovie);
        gProjectionMovieStopping = true;
        gProjectionMovieWait = 0.5f;
    }
}

static inline ProjectionFlicker* NewFlickers() {
    return static_cast<ProjectionFlicker*>(fn_8004D998(MemNewArray(ProjectionWheel::kColumns * sizeof(ProjectionFlicker) + 8),
                                                       ConstructFn(ProjectionFlickerInit), nullptr, sizeof(ProjectionFlicker),
                                                       ProjectionWheel::kColumns));
}

struct NewMovieBase {
    NewMovieBase() {}
};
struct NewMovie : NewMovieBase {
    u8 mBytes[sizeof(Movie)];

    NewMovie() { fn_7FD835A8(reinterpret_cast<Movie*>(this)); }
#ifndef __MWERKS__
    static void* operator new(unsigned long size) noexcept { return MemNew(size); }    // what new is in the game
#endif
};
CHECK_SIZEOF(NewMovie, sizeof(Movie));

void ProjectionWheelOpen(ProjectionWheel* wheel, BriefingMission (*missions)[ProjectionWheel::kColumns], f32 turn, f32 rise) {
    wheel->mMissions = missions;
    wheel->mNumColumns = ProjectionWheel::kColumns;
    wheel->mTurn = turn;
    wheel->mRise = rise;
    wheel->mFlickers[0] = NewFlickers();
    wheel->mFlickers[1] = NewFlickers();
    gProjectionMovie = reinterpret_cast<Movie*>(new NewMovie);
    fn_7FD82CE0(gProjectionMovie, "rogue2/lvlvideo.movie", fn_7FD5A8A4("minfo_lvlvideo", nullptr), true, kNumMovieBuffers);
    gProjectionMovieStopping = false;
    gProjectionMovieClosed = false;
}

static inline void DeleteMovie(MovieHead* movie) {
    if (movie) {
        movie->mTable = lbl_7FDD8DC4;
        fn_7FD82670(reinterpret_cast<Movie*>(movie), 0);
        MemDelete(movie);
    }
}

void ProjectionWheelClose(ProjectionWheel* wheel) {
    if (!gProjectionMovieClosed) {
        LogPrintf("*** WARNING: RBR movie did NOT close down in time\n");
        while (!fn_7FD83650(gProjectionMovie)) {}
    }
    DeleteMovie(reinterpret_cast<MovieHead*>(gProjectionMovie));
    fn_8004D6EC(wheel->mFlickers[0], nullptr);
    fn_8004D6EC(wheel->mFlickers[1], nullptr);
}

bool ProjectionWheelTurn(ProjectionWheel* wheel, f32 turn, f32 rise) {
    bool there;
    if (wheel->mTurn != turn) {
        if (wheel->mTurn < turn) {
            wheel->mTurn += 4.0f * (39.0f * gObjectDelta);
            if (wheel->mTurn > turn) wheel->mTurn = turn;
        } else {
            wheel->mTurn -= 4.0f * (39.0f * gObjectDelta);
            if (wheel->mTurn < turn) wheel->mTurn = turn;
        }
        there = false;
    } else {
        there = true;
    }
    if (wheel->mRise == rise) return there;
    if (wheel->mRise < rise) {
        wheel->mRise += 3.0f * (39.0f * gObjectDelta);
        if (wheel->mRise > rise) wheel->mRise = rise;
    } else {
        wheel->mRise -= 3.0f * (39.0f * gObjectDelta);
        if (wheel->mRise < rise) wheel->mRise = rise;
    }
    return false;
}

static inline void SetFlicker(ObjProjection* object, ProjectionFlicker* flicker) { object->mFlicker = flicker; }
static inline void SetPicture(ObjProjection* object, u32 picture) { object->mPicture = picture; }
static inline void SetTurn(ObjProjection* object, f32 turn) { object->mTurn = turn; }
static inline void SetRise(ObjProjection* object, f32 rise) { object->mRise = rise; }
static inline void SetBrightness(ObjProjection* object, f32 light) { object->mBrightness = light; }

bool ProjectionWheelUpdate(ProjectionWheel* wheel, f32 brightness) {
    ObjProjection* objects[kNumObjects];
    f32 more = 0.0f;
    const f32 off = fn_7FC8E90C(wheel->mTurn, 39.0f);
    ObjProjection** at = objects;
    s32 column = s32(wheel->mTurn / 39.0f) - 1;
    for (u32 i = 0; i < kNumObjects; i++) objects[i] = static_cast<ObjProjection*>(ObjectById(gProjections[i]));
    if (off > 19.5f) {
        more = 39.0f;
        column++;
    }
    for (s32 i = 0; i < kNumInRow; at++, i++, column++) {
        if (column >= 0 && u32(column) < wheel->mNumColumns) {
            if (wheel->mMissions[0][column].mState != BriefingMission::kNone) {
                SetFlicker(at[0], &gProjectionWheel.mFlickers[0][column]);
                SetPicture(at[0], wheel->mMissions[0][column].x06_);
                SetTurn(at[0], more + kProjectionTurns[i] - off);
                SetRise(at[0], -wheel->mRise);
                SetBrightness(at[0], brightness);
            } else {
                SetFlicker(at[0], nullptr);
                SetPicture(at[0], ObjProjection::kNoPicture);
            }
            if (wheel->mMissions[1][column].mState != BriefingMission::kNone) {
                SetFlicker(at[kNumInRow], &gProjectionWheel.mFlickers[1][column]);
                SetPicture(at[kNumInRow], wheel->mMissions[1][column].x06_);
                SetTurn(at[kNumInRow], more + kProjectionTurns[i] - off);
                SetRise(at[kNumInRow], -27.0f - wheel->mRise);
                SetBrightness(at[kNumInRow], brightness);
            } else {
                SetFlicker(at[kNumInRow], nullptr);
                SetPicture(at[kNumInRow], ObjProjection::kNoPicture);
            }
        } else {
            SetFlicker(at[0], nullptr);
            SetPicture(at[0], ObjProjection::kNoPicture);
            SetFlicker(at[kNumInRow], nullptr);
            SetPicture(at[kNumInRow], ObjProjection::kNoPicture);
        }
    }
    MovieUpdate(gProjectionMovie, gObjectDelta);
    if (gProjectionMovieStopping) {
        if (gProjectionMovieWait <= 0.0f) {
            if (!gProjectionMovieClosed) gProjectionMovieClosed = fn_7FD83650(gProjectionMovie);
        } else {
            gProjectionMovieWait -= gObjectDelta;
        }
    }
    return gProjectionMovieClosed;
}
