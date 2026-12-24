#include "Game/SelectGame.hpp"

#include "Engine/Material.hpp"
#include "Engine/MaterialEdit.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/CraftParts.hpp"
#include "Game/FrontEnd.hpp"
#include "Game/Game.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Progress.hpp"
#include "System/Random.hpp"

extern const u32 lbl_7FDE65C0[];    // OBJfrontendSelectGame
extern const u32 lbl_7FDE6544[];    // OBJfrontendSelectGameRebelLogo

struct NewSelectGameScreen : NewObject {
    TABLE(NewSelectGameScreen)
    u8 xe0_[0x10];

    NewSelectGameScreen() { SET_TABLE(lbl_7FDE65C0); }
};
CHECK_SIZEOF(NewSelectGameScreen, sizeof(SelectGameScreen));

struct NewSelectGameLogo : NewObject {
    TABLE(NewSelectGameLogo)
    u8 xe0_[0xC];

    NewSelectGameLogo() { SET_TABLE(lbl_7FDE6544); }
};
CHECK_SIZEOF(NewSelectGameLogo, sizeof(SelectGameLogo));

const f32 kSize = 1.12f * 0.3f;               // of those behind; the one in front is twice as large
const f32 kLogoSize = 1.7f;

// A texture matrix without its third row.
struct Mtx24 {
    f32 m[2][4];
};

static inline void Drop(WObject* object) {
    WObject* const it = object;
    if (it) it->mTable->Delete(it, 1);
}

static inline s32 ShownPage() { return lbl_800962E8->mPage; }

// size: the part of the picture that shows, from (x, y) on
static inline void MatrixPart(Mtx24* out, f32 size, f32 x, f32 y) {
    out->m[0][0] = size;
    out->m[0][1] = 0.0f;
    out->m[0][2] = 0.0f;
    out->m[0][3] = x;
    out->m[1][0] = 0.0f;
    out->m[1][1] = size;
    out->m[1][2] = 0.0f;
    out->m[1][3] = y;
}

void SelectGameScreenSetUp(SelectGameScreen* screen) {
    screen->mModel = ModelNew("videoScreen", 0);
    if (screen->mModel) ModelPoseFor(screen, screen->mModel);
    PlacementReset(&screen->mPlace);
    screen->mShown = -1;
    screen->mMaterial = static_cast<Material*>(ModelFindTexture(screen->mModel, "movieShader"));
    fn_7FD413DC(screen->mMaterial, 0x300000, 0);
    screen->mBright = 0.0f;
}

void SelectGameScreenDestroy(SelectGameScreen* screen) {
    if (screen->mModel) ModelDelete(screen->mModel);
    Drop(screen);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
SelectGameScreen* SelectGameScreenDelete(SelectGameScreen* screen, s16 how) {
    if (screen) {
        SetTable(screen, 0x80, lbl_7FDE65C0);
        WObjectDelete(screen, 0);
        if (how > 0) WObjectFree(screen);
    }
    return screen;
}

void SelectGameScreenUpdate(SelectGameScreen*) {}

void SelectGameScreenDraw(SelectGameScreen* screen, s32 pass) {
    if (screen->mShown != -1 && screen->mPage == ShownPage() && screen->mModel) {
        Mtx34 matrix;
        Mtx24 picture;
        Mtx24 whole;
        PlacementMatrix(&screen->mPlace, &matrix);
        const f32 x = 0.25f * (screen->mPicture & 3);
        const f32 y = 0.75f - 0.25f * (screen->mPicture >> 2);
        MatrixPart(&picture, 0.25f, x, y);
        MatrixPart(&whole, 1.0f, 0.0f, 0.0f);
        fn_7FD34BA8();
        fn_7FD4139C(reinterpret_cast<const Mtx34*>(&picture), 1);
        fn_7FD4139C(reinterpret_cast<const Mtx34*>(&whole), 0);
        fn_7FD413FC(screen->mMaterial, screen->mBright);
        if (screen->mUsed)
            ModelSetColor(screen->mModel, 0xFF, 0xFF, 0xFF, 0xFF);
        else
            ModelSetColor(screen->mModel, 0, 0, 0, 0xFF);
        switch (pass) {
        case 1:
            screen->xdc_ = ModelDraw(screen->mModel, 0, &matrix, 0x80, 0.0f);
            ModelDraw(screen->mModel, 1, &matrix, 0x80, 1.0f);
            break;
        case 0: ModelShadow(screen->mModel, &matrix, screen->xdc_, 1.0f); break;
        }
    }
}

void SelectGameLogoSetUp(SelectGameLogo* logo) {
    logo->mModel = ModelNew("rebelSymbol", 0);
    if (logo->mModel) ModelPoseFor(logo, logo->mModel);
    PlacementReset(&logo->mPlace);
    logo->mShown = -1;
    logo->mPicture = RandomUpTo(10);
    logo->mMaterial = static_cast<Material*>(ModelFindTexture(logo->mModel, "redmovie"));
    fn_7FD413DC(logo->mMaterial, 0x300000, 0);
}

void SelectGameLogoDestroy(SelectGameLogo* logo) {
    if (logo->mModel) ModelDelete(logo->mModel);
    Drop(logo);
}

SelectGameLogo* SelectGameLogoDelete(SelectGameLogo* logo, s16 how) {
    if (logo) {
        SetTable(logo, 0x80, lbl_7FDE6544);
        WObjectDelete(logo, 0);
        if (how > 0) WObjectFree(logo);
    }
    return logo;
}

void SelectGameLogoUpdate(SelectGameLogo* logo) {
    PlacementRotateAxis(&logo->mPlace, kAxisY, 60.0f * gObjectDelta);
    PlacementSquare(&logo->mPlace);
}

void SelectGameLogoDraw(SelectGameLogo* logo, s32 pass) {
    if (logo->mShown != -1 && logo->mPage == ShownPage() && logo->mModel) {
        Mtx34 matrix;
        Mtx24 picture;
        Mtx24 whole;
        PlacementMatrix(&logo->mPlace, &matrix);
        const f32 x = 0.25f * (logo->mPicture & 3);
        const f32 y = 0.75f - 0.25f * (logo->mPicture >> 2);
        MatrixPart(&picture, 0.25f, x, y);
        MatrixPart(&whole, 1.0f, 0.0f, 0.0f);
        fn_7FD34BA8();
        fn_7FD4139C(reinterpret_cast<const Mtx34*>(&picture), 1);
        fn_7FD4139C(reinterpret_cast<const Mtx34*>(&whole), 0);
        switch (pass) {
        case 1:
            logo->xdc_ = ModelDraw(logo->mModel, 0, &matrix, 0x80, 0.0f);
            ModelDraw(logo->mModel, 1, &matrix, 0x80, 1.0f);
            break;
        case 0: ModelShadow(logo->mModel, &matrix, logo->xdc_, 1.0f); break;
        }
    }
}

SelectGame* SelectGameInit(SelectGame* select) {
    select->mState = SelectGame::kHidden;
    select->mTurned = 0.0f;
    return select;
}

static inline WObject* MakeScreen() {
    gObjectPriority = 15;
    return reinterpret_cast<WObject*>(new NewSelectGameScreen);
}

static inline WObject* MakeLogo() {
    gObjectPriority = 15;
    return reinterpret_cast<WObject*>(new NewSelectGameLogo);
}

void SelectGameOpen(SelectGame* select) {
    for (s32 i = 0; i < SelectGame::kNumPlaces; i++) {
        select->mScreens[i] = static_cast<SelectGameScreen*>(MakeScreen());
        reinterpret_cast<SelectGameFace*>(select->mScreens[i])->SetUp();
        WObjectAddKind(select->mScreens[i], 0);
        select->mScreens[i]->mPlace.mPos.z = -95.0f;
        select->mScreens[i]->mPlace.mScale = kSize;
        select->mLogos[i] = static_cast<SelectGameLogo*>(MakeLogo());
        reinterpret_cast<SelectGameFace*>(select->mLogos[i])->SetUp();
        WObjectAddKind(select->mLogos[i], 0);
        select->mLogos[i]->mPlace.mPos.z = -95.0f;
        select->mLogos[i]->mPlace.mScale = kLogoSize * kSize;
    }
    select->mScreens[0]->mPlace.mScale = 2.0f * kSize;
    select->mLogos[0]->mPlace.mScale = kLogoSize * (2.0f * kSize);
}

void SelectGameClose(SelectGame* select) {
    for (s32 i = 0; i < SelectGame::kNumPlaces; i++) {
        ObjectDelete(select->mScreens[i]);
        ObjectDelete(select->mLogos[i]);
    }
}

void SelectGameShow(SelectGame* select) {
    select->mState = SelectGame::kStill;
    const u8 page = lbl_800962E8->mPage;
    for (s32 i = 0; i < SelectGame::kNumPlaces; i++) {
        select->mScreens[i]->mShown = 0;
        select->mScreens[i]->mPage = page;
        select->mLogos[i]->mShown = 0;
        select->mLogos[i]->mPage = page;
    }
    SelectGameSetPilots(select);
}

void SelectGameSetPilots(SelectGame* select) {
    s32 pilot = gProgress.mPilot;
    for (s32 i = 0; i < SelectGame::kNumPlaces; i++) {
        s32 picture;
        s32 used;
        if (gProgress.mPilots[pilot].mUsed == 1) {
            picture = gProgress.mPilots[pilot].mLastOpened;
            if (picture == 17)
                picture = 14;
            else if (picture == 16)
                picture = 13;
            else if (picture == 15)
                picture = 15;
            if (picture == 0xFF) picture = 1;
            used = 1;
        } else {
            picture = 0;
            used = 0;
        }
        select->mScreens[i]->mPicture = picture;
        select->mScreens[i]->mUsed = used;
        if (used)
            select->mLogos[i]->mShown = -1;
        else
            select->mLogos[i]->mShown = 0;
        if (++pilot == Progress::kNumPilots) pilot = 0;
    }
}

void SelectGameLeave(SelectGame* select) { select->mState = SelectGame::kLeaving; }

void SelectGameTurn(SelectGame* select, u8 forward) {
    select->mTurned = 0.0f;
    select->mForward = forward;
    select->mState = SelectGame::kTurning;
}

static inline void SetScale(WObject* object, f32 scale) { object->mPlace.mScale = scale; }

static inline bool WipeRuns(const FrontEnd* frontEnd) { return frontEnd->mWipe.mState != 3; }

void SelectGameUpdate(SelectGame* select) {
    s32 i;
    bool runs;
    if (select->mState == SelectGame::kTurning) {
        select->mTurned += 1.6f * gGame.mDelta;
        if (select->mTurned >= 1.0f) {
            select->mState = SelectGame::kStill;
            select->mTurned = 0.0f;
            SetScale(select->mScreens[0], 2.0f * kSize);
            SetScale(select->mScreens[1], kSize);
            SetScale(select->mScreens[4], kSize);
            if (select->mForward == 0) {
                const u8 first = select->GetLogo(0)->GetPicture();
                for (i = 0; i < SelectGame::kNumPlaces - 1; i++) select->GetLogo(i)->mPicture = select->GetLogo(i + 1)->GetPicture();
                select->GetLogo(i)->mPicture = first;
            } else {
                const u8 last = select->GetLogo(4)->GetPicture();
                for (i = SelectGame::kNumPlaces - 1; i > 0; i--) select->GetLogo(i)->mPicture = select->GetLogo(i - 1)->GetPicture();
                select->GetLogo(i)->mPicture = last;
            }
        }
    }
    for (i = 0; i < SelectGame::kNumPlaces; i++) {
        Vec3 pos;
        SelectGamePlace(select, i, &pos, &select->mScreens[i]->mPlace.mScale);
        select->mScreens[i]->mPlace.mPos.x = pos.x;
        select->mScreens[i]->mPlace.mPos.y = pos.y;
        if (i == 0)
            select->mScreens[i]->mBright = 1.0f - select->mTurned;
        else if ((i == 1 && select->mForward == 0) || (i == 4 && select->mForward == 1))
            select->mScreens[i]->mBright = select->mTurned;
        select->GetLogo(i)->mPlace.mPos.x = select->mScreens[i]->mPlace.mPos.x;
        select->GetLogo(i)->mPlace.mPos.y = select->mScreens[i]->mPlace.mPos.y;
        SetScale(select->GetLogo(i), kLogoSize * select->mScreens[i]->mPlace.mScale);
    }
    if (select->mState == SelectGame::kLeaving && !(runs = WipeRuns(lbl_800962E8))) {
        select->mState = SelectGame::kHidden;
        for (i = 0; i < SelectGame::kNumPlaces; i++) {
            select->mScreens[i]->mShown = -1;
            select->mLogos[i]->mShown = -1;
        }
    }
}

static inline void StillPlace(s32 place, f32* x, f32* y) {
    if (place == 0) {
        *x = -22.4f;
        *y = 0.0f;
    } else {
        *x = 1.12f * (-50.0f + 20.0f * place);
        *y = 22.4f;
    }
}

static inline s32 NextPlace(const SelectGame* select, s32 place) {
    s32 next;
    if (select->mForward == 1) {
        next = place + 1;
        if (next == SelectGame::kNumPlaces) next = 0;
    } else {
        if ((next = place - 1) < 0) next = SelectGame::kNumPlaces - 1;
    }
    return next;
}

void SelectGamePlace(SelectGame* select, s32 place, Vec3* pos, f32* scale) {
    f32 x, y;
    StillPlace(place, &pos->x, &pos->y);
    if (select->mState == SelectGame::kStill) return;
    const s32 next = NextPlace(select, place);
    StillPlace(next, &x, &y);
    if (place == 0) {
        const f32 way = x - pos->x;
        f32 slope = y - pos->y;
        if (FAbs(way) > 0.01f)
            slope /= FAbs(way);
        else
            slope = 1.0f;
        pos->x += way * fn_80053A18(0.017453292f * (90.0f * select->mTurned));
        pos->y = y - slope * (FAbs(way) * fn_80053884(0.017453292f * (90.0f * select->mTurned)));
        const f32 left = 1.0f - select->mTurned;
        *scale = kSize + kSize * (left * (left * left));
    } else if ((place == 1 && select->mForward == 0) || (place == 4 && select->mForward == 1)) {
        const f32 way = x - pos->x;
        f32 slope = FAbs(y - pos->y);
        if (FAbs(way) > 0.01f)
            slope /= FAbs(way);
        else
            slope = 1.0f;
        pos->x = x - way * fn_80053884(0.017453292f * (90.0f * select->mTurned));
        pos->y -= slope * (FAbs(way) * fn_80053A18(0.017453292f * (90.0f * select->mTurned)));
        *scale = kSize + kSize * (select->mTurned * (select->mTurned * select->mTurned));
    } else {
        pos->x += select->mTurned * (x - pos->x);
        pos->y += select->mTurned * (y - pos->y);
        *scale = kSize;
    }
}

void SelectGameClearLogoFlags(SelectGame* select) {
    SelectGameLogo* const logo = select->mLogos[0];
    logo->mMaterial = static_cast<Material*>(ModelFindTexture(logo->mModel, "redmovie"));
    fn_7FD413DC(logo->mMaterial, 0, 0x300000);
}
