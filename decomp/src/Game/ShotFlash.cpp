#include "Game/ShotFlash.hpp"

#include "Engine/Geometry.hpp"
#include "Engine/Math.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/HudSpriteInit.hpp"
#include "Game/ObjectRegistry.hpp"

HudSprite gShotFlashSprites[kNumShotFlashKinds];
ShotFlash gShotFlashes[kMostShotFlashes];
ShotFlash* gShotFlashLists[kNumShotFlashKinds];
ShotFlash* gShotFlashesFree;

static const char* kShotFlashNames[kNumShotFlashKinds] = {"weapons/lasBlstGreen", "weapons/lasBlstRed", "weapons/lasBlstBlue",
                                                          "weapons/lasBlstPinkyRed"};
GXColor gShotFlashColor = {255, 255, 255, 255};

void ShotFlashSetup(HudSprite* sprite) {
    fn_7FD33BDC(lbl_80096200);
    fn_8003785C(0x3C);
    fn_80036468(0, 15, 12, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 1, 7, 6);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0, 0, 0xFF);
    fn_800327D4(0, 1, 4, 0x3C, 0, 0x7D);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 1, 1, 0);
    fn_800370F8(1, 3, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80036C8C(1);
    fn_80032AA4(1);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 0, 0);
    fn_80035284(&sprite->mTexture, 0);
}

void ShotFlashDrawOne(HudSprite* sprite, const Vec3* pos, f32 size, u8 alpha) {
    gShotFlashColor.a = alpha;
    fn_800366EC(1, gShotFlashColor);
    fn_80037BB4(0);
    size *= 0.5f;
    fn_80033130(0x80, 0, 4);
    GXPosition3f32(pos->x - size, pos->y + size, pos->z);
    GXTexCoord2u8(0, 0);
    GXPosition3f32(pos->x + size, pos->y + size, pos->z);
    GXTexCoord2u8(1, 0);
    GXPosition3f32(pos->x + size, pos->y - size, pos->z);
    GXTexCoord2u8(1, 1);
    GXPosition3f32(pos->x - size, pos->y - size, pos->z);
    GXTexCoord2u8(0, 1);
}

void ShotFlashesClear() {
    u32 i;
    for (i = 1; i < kMostShotFlashes; i++) gShotFlashes[i - 1].mNext = &gShotFlashes[i];
    gShotFlashes[i - 1].mNext = nullptr;
    gShotFlashesFree = gShotFlashes;
    for (i = 0; i < kNumShotFlashKinds; i++) gShotFlashLists[i] = nullptr;
}

void ShotFlashAdd(u32 kind, const Vec3* at, u8 alpha, f32 size, f32 range) {
    ShotFlash* flash = gShotFlashesFree;
    if (!flash) return;
    fn_7FC8F9F0(&flash->mPos, &gObjectCamera->mWorld, at);
    if (flash->mPos.z < -gObjectCamera->mNear) {
        const f32 distance = fn_7FC90A9C(&flash->mPos);
        if (distance <= range) {
            if (0.0f != distance) VecScale(&flash->mPos, &flash->mPos, (distance - 0.66f * size) / distance);
            f32 larger;
            if (distance > 50.0f)
                larger = 1.0f + 2.0f * FAtMost((distance - 50.0f) / range, 1.0f);
            else
                larger = 1.0f;
            Vec4 seen;
            MtxMulPoint(&seen, &gObjectCamera->xa4_, &flash->mPos);
            if (0.5f * seen.x < seen.w && 0.5f * seen.y < seen.w) {
                gShotFlashesFree = gShotFlashesFree->mNext;
                flash->mNext = gShotFlashLists[kind];
                gShotFlashLists[kind] = flash;
                flash->mSize = size * larger;
                flash->mAlpha = alpha;
            }
        }
    }
}

static inline void LoadSprites() {
    for (u32 i = 0; i < kNumShotFlashKinds; i++) {
        fn_7FC6910C(&gShotFlashSprites[i], fn_7FD5A8A4(kShotFlashNames[i], nullptr), true, 0);
        gShotFlashSprites[i].mFlags |= HudSprite::kKeepPixels;
    }
}

static inline void FreeSprites() {
    for (u32 i = 0; i < kNumShotFlashKinds; i++) fn_7FC69254(&gShotFlashSprites[i]);
}

void ShotFlashesOpen() {
    u32 unused[2];          // the game keeps room for them
    LoadSprites();
    ShotFlashesClear();
}

void ShotFlashesClose() { FreeSprites(); }

static inline void DrawAll() {
    for (u32 i = 0; i < kNumShotFlashKinds; i++) {
        ShotFlash* flash;
        if ((flash = gShotFlashLists[i]) != nullptr) {
            ShotFlashSetup(&gShotFlashSprites[i]);
            for (; flash; flash = flash->mNext)
                ShotFlashDrawOne(&gShotFlashSprites[i], &flash->mPos, flash->mSize, flash->mAlpha);
        }
    }
}

void ShotFlashesDraw() {
    DrawAll();
    ShotFlashesClear();
}
