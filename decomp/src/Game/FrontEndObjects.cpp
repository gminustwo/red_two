#include "Game/FrontEndObjects.hpp"

#include "Engine/MaterialEdit.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelExtras.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/TextBox.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Sdk/Printf.hpp"
#include "System/Log.hpp"

extern const u32 lbl_7FDE63F4[];    // OBJfrontend
extern const u32 lbl_7FDE639C[];    // OBJfrontendMedal
extern const u32 lbl_7FDE631C[];    // OBJfrontendFlashy
extern const u32 lbl_7FDE629C[];    // OBJfrontendRebelSymbolMenu
extern const u32 lbl_7FDE6214[];    // OBJfrontendHelmet

ModelAnim* lbl_7FE1DF68[24];        // the animations of the kinds from 5 on
AnimRange lbl_7FE1DFC8[24];

struct NewModel : NewObject {
    TABLE(NewModel)
    NewModel() { SET_TABLE(lbl_7FDE63F4); }
};
struct NewMedal : NewModel {
    TABLE(NewMedal)
    u8 xe0_[0xC];
    NewMedal() { SET_TABLE(lbl_7FDE639C); }
};
CHECK_SIZEOF(NewMedal, sizeof(FrontEndMedal));
struct NewPage : NewModel {
    TABLE(NewPage)
    u8 xe0_[0x10];
    NewPage() { SET_TABLE(lbl_7FDE631C); }
};
CHECK_SIZEOF(NewPage, sizeof(FrontEndPageObject));
struct NewSymbol : NewModel {
    TABLE(NewSymbol)
    u8 xe0_[0x1C];
    NewSymbol() { SET_TABLE(lbl_7FDE629C); }
};
CHECK_SIZEOF(NewSymbol, sizeof(FrontEndIconObject));
struct NewHelmet : NewModel {
    TABLE(NewHelmet)
    u8 xe0_[0xC];
    NewHelmet() { SET_TABLE(lbl_7FDE6214); }
};
CHECK_SIZEOF(NewHelmet, sizeof(FrontEndHelmet));

const GXColor lbl_80061470[5] = {{0xFF, 0xFF, 0xFF, 0}, {0x7D, 0, 0, 0}, {0x7D, 0x7D, 0, 0}, {0, 0x7D, 0, 0}, {0, 0, 0x7D, 0}};
const char* const lbl_7FDE6148[31] = {
    "bronzeMedal", "silverMedal", "goldMedal", "rebelSymbol", "finalMedal",
    "titleScreen", "options", "rogueLeaders", "passCodes", "gameSettings", "videoSettings", "soundSettings", "specialFeatures",
    "selectGame", "calWipe1", "calWipe2", "dsWipe1", "dsWipe2", "dsWipe3", "ds2Wipe1", "ds2Wipe2",
    "bwingFrontLeft", "bwingBackLeft", "bwingFrontRight", "bwingBackRight",
    "xwingFrontLeft", "xwingBackLeft", "xwingFrontRight", "xwingBackRight", "rebelSymbolMenu", "helmet",
};

static inline void SetUpModel(FrontEndModel* object, s32 kind) {
    object->mKind = kind;
    object->mModel = ModelNew(lbl_7FDE6148[object->mKind], 0);
    if (object->mModel) ModelPoseFor(object, object->mModel);
    PlacementReset(&object->mPlace);
    object->mShown = -1;
}

static inline void DrawModel(FrontEndModel* object, s32 pass) {
    if (object->mShown != -1 && object->mModel) {
        Mtx34 matrix;
        PlacementMatrix(&object->mPlace, &matrix);
        switch (pass) {
        case 1:
            object->xdc_ = ModelDraw(object->mModel, 0, &matrix, 0x80, 0.0f);
            ModelDraw(object->mModel, 1, &matrix, 0x80, 1.0f);
            break;
        case 0: ModelShadow(object->mModel, &matrix, object->xdc_, 1.0f); break;
        }
    }
}

static inline s32 ShownPage() { return lbl_800962E8->mPage; }

// Swings about the z axis, and slower about the y axis.
#ifdef __MWERKS__
#define COSINES(x, y) (fn_80053884(x) * fn_80053884(y))     // it takes the second one first
#else
static inline f32 COSINES(f32 x, f32 y) {
    const f32 second = fn_80053884(y);
    return fn_80053884(x) * second;
}
#endif
static inline void Swing(Mtx34* matrix, f32 time) {
    fn_7FC900A8(matrix, 1.2f * COSINES(0.1f * time, 0.35f * time));
    fn_7FC908C0(matrix, 15.2f * COSINES(0.2f * time, 0.25f * time));
}

void FrontEndModelSetUp(FrontEndModel* object, s32 kind) { SetUpModel(object, kind); }

void FrontEndModelDestroy(FrontEndModel* object) {
    if (object->mModel) ModelDelete(object->mModel);
    WObject* const it = object;
    if (it) it->mTable->Delete(it, 1);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
FrontEndModel* FrontEndModelDelete(FrontEndModel* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDE63F4);
        WObjectDelete(object, 0);
        if (how > 0) WObjectFree(object);
    }
    return object;
}

void FrontEndModelUpdate(FrontEndModel*) {}

void FrontEndModelDraw(FrontEndModel* object, s32 pass) { DrawModel(object, pass); }

WObject* fn_7FD799B8() { return reinterpret_cast<WObject*>(new NewMedal); }

void FrontEndMedalSetUp(FrontEndMedal* medal, s32 kind) {
    SetUpModel(medal, kind);
    medal->mWanted = 0;
    medal->mSize = 0.0f;
    WObjectAddKind(medal, 0);
}

void FrontEndMedalUpdate(FrontEndMedal* medal) {
    if (medal->mShown == -1) return;
    Mtx34 matrix;
    const f32 time = lbl_800962F8;
    Swing(&matrix, time);
    PlacementFromMatrix(&medal->mPlace, &matrix);
    const GXColor colors[5] = {{0xFF, 0xFF, 0xFF, 0}, {0x7D, 0, 0, 0}, {0x7D, 0x7D, 0, 0}, {0, 0x7D, 0, 0}, {0, 0, 0x7D, 0}};
    f32 low = -0.4f;
    Vec3 light = {0.0f, -1.0f, 0.0f};
    light.x = fn_80053A18(1.2f * time);
    light.y = low;
    light.z = fn_80053884(1.2f * time);
    fn_7FC90D50(&light);
    fn_7FD34208(lbl_80096200, 0xFFFFFFFF, 1, colors, &light);
    if (medal->mWanted) {
        if (medal->mSize < 1.0f) {
            const f32 speed = 4.0f * (1.0f - medal->mSize);
            f32 step = speed;
            if (speed < 0.03f) step = 0.03f;
            medal->mSize += gObjectDelta * step;
            if (medal->mSize > 1.0f) medal->mSize = 1.0f;
        }
    } else {
        if (medal->mSize > 0.0f) medal->mSize -= 2.0f * gObjectDelta;
        if (medal->mSize <= 0.0f) {
            medal->mSize = 0.0f;
            medal->mShown = -1;
        }
    }
    medal->mPlace.mScale = medal->mSize;
    if (medal->mKind == 3)
        medal->mPlace.mPos.z = -24.0f;
    else
        medal->mPlace.mPos.z = -38.0f;
    if (medal->mKind == 4) medal->mPlace.mPos.y = -3.0f;
}

void FrontEndMedalDraw(FrontEndMedal* medal, s32 pass) {
    if (medal->mShown != -1) {
        const GXColor ambient = {0x2D, 0x2B, 0x28, 0};
        fn_7FD33CA4(lbl_80096200, 1, &ambient);
        DrawModel(medal, pass);
    }
}

void fn_7FD79DCC(FrontEndObject* object) {
    FrontEndMedal* const medal = reinterpret_cast<FrontEndMedal*>(object);
    medal->mWanted = 1;
    medal->mShown = 0;
}

void fn_7FD79DE0(FrontEndObject* object) { reinterpret_cast<FrontEndMedal*>(object)->mWanted = 0; }

WObject* fn_7FD79DEC() { return reinterpret_cast<WObject*>(new NewPage); }

void FrontEndPageSetUp(FrontEndPageObject* page, s32 kind) {
    char name[256];
    SetUpModel(page, kind + 5);
    if (page->mKind >= 21 && page->mKind < 29)
        WObjectAddKind(page, 34);
    else
        WObjectAddKind(page, 32);
    fn_80051498(name, "%s_an", lbl_7FDE6148[page->mKind]);
    lbl_7FE1DF68[page->mKind - 5] = static_cast<ModelAnim*>(fn_7FD5A93C(name, nullptr));
    ModelPrepareAnim(page->mModel, lbl_7FE1DF68[page->mKind - 5], &lbl_7FE1DFC8[page->mKind - 5]);
    ModelStartAnim(page->mModel, &lbl_7FE1DFC8[page->mKind - 5], 0);
    page->mTime = 0.0f;
    page->mUntil = 0.0f;
    page->mPage = 0x7F;
    if (page->mKind == 6)
        page->mPlace.mPos.z = 0.0f;
    else if (page->mKind == 9)
        page->mPlace.mPos.z = -110.0f;
    else if (page->mKind == 7)
        page->mPlace.mPos.z = -4.0f;
    else if (page->mKind == 11)
        page->mPlace.mPos.z = -4.0f;
    else if (page->mKind == 8)
        page->mPlace.mPos.z = -4.0f;
    else if (page->mKind == 10)
        page->mPlace.mPos.z = -50.0f;
    else if (page->mKind == 12)
        page->mPlace.mPos.z = -143.0f;
    else if (page->mKind == 14 || page->mKind == 15 || page->mKind == 17 || page->mKind == 18)
        page->mPlace.mPos.z = -110.0f;
    else if (page->mKind == 16)
        page->mPlace.mPos.z = -190.0f;
    else
        page->mPlace.mPos.z = -150.0f;
}

void FrontEndPageUpdate(FrontEndPageObject* page) {
    if (page->mTime != page->mUntil) {
        if (page->mTime < page->mUntil) {
            page->mTime += 24.0f * gObjectDelta;
            if (page->mTime > page->mUntil) page->mTime = page->mUntil;
        } else {
            page->mTime -= 24.0f * gObjectDelta;
            if (page->mTime < page->mUntil) page->mTime = page->mUntil;
        }
        ModelSetAnimTime(page->mModel, page->mTime, 0);
        ModelPoseFor(page, page->mModel);
        if (0.0f == page->mTime)
            page->mShown = -1;
        else
            page->mShown = 0;
    }
}

static inline s32 PageOf(const FrontEndPageObject* page) { return page->mPage; }

void FrontEndPageDraw(FrontEndPageObject* page, s32 pass) {
    if (PageOf(page) == ShownPage() && page->mShown != -1) {
        const GXColor ambient = {0xFF, 0xFF, 0xFF, 0};
        fn_7FD33CA4(lbl_80096200, 1, &ambient);
        if (page->mKind == 27 || page->mKind == 28) {
            const s32 screen = lbl_800962EF;
            if (u32(screen - 22) <= 5 || screen == 4)
                page->mPlace.mPos.x = -34.0f;
            else
                page->mPlace.mPos.x = 0.0f;
        }
        DrawModel(page, pass);
    }
}

void fn_7FD7A288(FrontEndObject* object, s32 node, Mtx34* out) {
    Mtx34 matrix;
    PlacementMatrix(&object->mPlace, &matrix);
    ModelBone(out, object->mModel, &matrix, node);
    out->m[0][3] += 0.5f * gGame.mWidth;
    out->m[1][3] = 0.5f * gGame.mHeight - out->m[1][3];
}

void fn_7FD7A344(FrontEndObject* object, f32 time) {
    Material* const material = static_cast<Material*>(ModelFindTexture(object->mModel, "movieRLeader"));
    LogPrintf("poo %d\n", object->mKind);
    fn_7FD413FC(material, time);
}

WObject* fn_7FD7A3A8() { return reinterpret_cast<WObject*>(new NewSymbol); }

void FrontEndSymbolSetUp(FrontEndIconObject* symbol, s32 kind) {
    SetUpModel(symbol, kind);
    WObjectAddKind(symbol, 32);
    ModelMakeWireFrame(symbol->mModel);
    ModelPoseFor(symbol, symbol->mModel);
    symbol->mPlace.mPos.z = -50.0f;
    symbol->mAngle = 0.0f;
    symbol->mSpeed = 0.0f;
    symbol->mWantedSpeed = 0.0f;
    symbol->mPage = 0x7F;
    symbol->mBox = nullptr;
}

void FrontEndSymbolUpdate(FrontEndIconObject* symbol) {
    f32 x, y;
    if (symbol->mShown == 0) {
        fn_7FD3EA58(symbol->mBox, &x, &y);
        if (fn_7FD3EB14(symbol->mBox) == 0)
            x -= 16.0f;
        else if (fn_7FD3EB14(symbol->mBox) != 2)
            x += 20.0f;
        FrontEndSymbolMoveTo(symbol, x, y);
    }
    if (0.0f != symbol->mWantedSpeed) {
        if (symbol->mSpeed < symbol->mWantedSpeed) {
            symbol->mSpeed += 700.0f * gObjectDelta;
            if (symbol->mSpeed > symbol->mWantedSpeed) symbol->mSpeed = symbol->mWantedSpeed;
        }
        if (0.5f != symbol->mSize) {
            symbol->mSize += gObjectDelta;
            if (symbol->mSize > 0.5f) symbol->mSize = 0.5f;
        }
    } else {
        if (0.26f != symbol->mSize) {
            symbol->mSize -= gObjectDelta;
            if (symbol->mSize < 0.26f) symbol->mSize = 0.26f;
        }
        if (0.0f == symbol->mAngle && 0.0f == symbol->mSpeed) return;
        const f32 left = 180.0f - symbol->mAngle;
        const f32 speed = 300.0f * (1.0f / 180.0f * left);
        if (speed > symbol->mSpeed - 1400.0f * gObjectDelta) symbol->mSpeed = speed;
        if (symbol->mSpeed < 1.0f && left < 1.0f) {
            symbol->mSpeed = 0.0f;
            symbol->mAngle = 0.0f;
        }
    }
    symbol->mAngle += symbol->mSpeed * gObjectDelta;
    if (symbol->mAngle >= 180.0f) symbol->mAngle -= 180.0f;
}

// Once in the color of the text, once beside that as its shadow.
void FrontEndSymbolDraw(FrontEndIconObject* symbol, s32) {
    if (symbol->mShown != -1 && symbol->mPage == ShownPage()) {
        const GXColor ambient = {0xFF, 0xFF, 0xFF, 0};
        fn_7FD33CA4(lbl_80096200, 1, &ambient);
        f32 angle = symbol->mAngle;
        Mtx34 matrix = *fn_7FD33C48(lbl_80096200);
        fn_7FC8FD64(&matrix, &symbol->mPlace.mPos, 3);
        Mtx34 turn;
        fn_7FC90014(&turn, angle);
        fn_7FC9077C(&turn, symbol->mSize);
        fn_7FC90610(&matrix, &matrix, &turn);
        u8 r, g, b, a;
        fn_7FD3EAE8(symbol->mBox, 0, &r, &g, &b, &a);
        ModelSetColor(symbol->mModel, r, g, b, a);
        ModelDrawWireFrame(symbol->mModel, &matrix, 3, 0);
        f32 down = -5.0f;
        Vec3 move;
        move.x = 5.0f;
        move.y = down;
        move.z = 0.0f;
        fn_7FC907C8(&matrix, &move);
        ModelSetColor(symbol->mModel, 0, 0, 0, a >> 3);
        ModelDrawWireFrame(symbol->mModel, &matrix, 3, 0);
    }
}

void FrontEndSymbolMoveTo(FrontEndIconObject* symbol, f32 x, f32 y) {
    symbol->mPlace.mPos.x = x - 0.5f * gGame.mWidth;
    symbol->mPlace.mPos.y = 10.0f + (0.5f * gGame.mHeight - y);
}

WObject* fn_7FD7A8C4() { return reinterpret_cast<WObject*>(new NewHelmet); }

void FrontEndHelmetSetUp(FrontEndHelmet* helmet, s32 kind) {
    SetUpModel(helmet, kind);
    WObjectAddKind(helmet, 0);
    helmet->mPlace.mPos.x = 18.0f;
    helmet->mPlace.mPos.y = -2.4f;
    helmet->mPlace.mPos.z = -100.0f;
    helmet->mPlace.mScale = 0.0f;
    helmet->mSize = 0.0f;
    helmet->mPage = 0x7F;
}

void FrontEndHelmetUpdate(FrontEndHelmet* helmet) {
    if (helmet->mPlace.mScale != helmet->mSize) {
        if (helmet->mPlace.mScale < helmet->mSize) {
            helmet->mPlace.mScale += 4.0f * gObjectDelta;
            if (helmet->mPlace.mScale > helmet->mSize) helmet->mPlace.mScale = helmet->mSize;
            helmet->mShown = 0;
        } else {
            helmet->mPlace.mScale -= 4.0f * gObjectDelta;
            if (helmet->mPlace.mScale < helmet->mSize) helmet->mPlace.mScale = helmet->mSize;
            if (0.0f == helmet->mPlace.mScale) helmet->mShown = -1;
        }
    }
    if (helmet->mShown == 0) {
        Mtx34 matrix;
        Swing(&matrix, lbl_800962F8);
        PlacementSetAxes(&helmet->mPlace, &matrix);
    }
}

void FrontEndHelmetDraw(FrontEndHelmet* helmet, s32 pass) {
    if (helmet->mPage == ShownPage() && helmet->mShown != -1) {
        const GXColor ambient = {0x2D, 0x2B, 0x28, 0};
        fn_7FD33CA4(lbl_80096200, 1, &ambient);
        DrawModel(helmet, pass);
    }
}

void fn_7FD7AC10(WObject* ring) {
    FrontEndHelmet* const helmet = static_cast<FrontEndHelmet*>(ring);
    helmet->mSize = 2.0f;
    helmet->mPage = lbl_800962E8->mPage;
}

void fn_7FD7AC28(WObject* ring) { static_cast<FrontEndHelmet*>(ring)->mSize = 0.0f; }

static inline void CloseModel(ObjectFront* object) {
    if (object) {
        object->mTable = lbl_7FDE63F4;
        WObjectDelete(reinterpret_cast<WObject*>(object), 0);
    }
}

FrontEndHelmet* FrontEndHelmetDelete(FrontEndHelmet* helmet, s16 how) {
    if (helmet) {
        SetTable(helmet, 0x80, lbl_7FDE6214);
        CloseModel(reinterpret_cast<ObjectFront*>(helmet));
        if (how > 0) WObjectFree(helmet);
    }
    return helmet;
}

FrontEndIconObject* FrontEndSymbolDelete(FrontEndIconObject* symbol, s16 how) {
    if (symbol) {
        SetTable(symbol, 0x80, lbl_7FDE629C);
        CloseModel(reinterpret_cast<ObjectFront*>(symbol));
        if (how > 0) WObjectFree(symbol);
    }
    return symbol;
}

FrontEndPageObject* FrontEndPageDelete(FrontEndPageObject* page, s16 how) {
    if (page) {
        SetTable(page, 0x80, lbl_7FDE631C);
        CloseModel(reinterpret_cast<ObjectFront*>(page));
        if (how > 0) WObjectFree(page);
    }
    return page;
}

FrontEndMedal* FrontEndMedalDelete(FrontEndMedal* medal, s16 how) {
    if (medal) {
        SetTable(medal, 0x80, lbl_7FDE639C);
        CloseModel(reinterpret_cast<ObjectFront*>(medal));
        if (how > 0) WObjectFree(medal);
    }
    return medal;
}
