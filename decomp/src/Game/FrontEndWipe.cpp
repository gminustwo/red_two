#include "Game/FrontEndWipe.hpp"

#include "Engine/Renderer.hpp"
#include "Engine/Video.hpp"
#include "Game/Game.hpp"
#include "Game/Picture.hpp"
#include "Sdk/GX.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"

const char* lbl_800959E8[2] = {"verticleWipe", "circularWipe"};     // the resources of FrontEndWipe::mFiles

#ifdef __MWERKS__                   // the game fills these when it starts, clang would do it before
static FrontEndWipeStep kVerticalBegin = {0, -1, WipeVerticalBegin};
static FrontEndWipeStep kCircularBegin = {0, -1, WipeCircularBegin};
FrontEndWipeStep lbl_7FDE6488[2] = {kVerticalBegin, kCircularBegin};
static FrontEndWipeStep kVerticalUpdate = {0, -1, WipeVerticalUpdate};
static FrontEndWipeStep kCircularUpdate = {0, -1, WipeCircularUpdate};
FrontEndWipeStep lbl_7FDE64B8[2] = {kVerticalUpdate, kCircularUpdate};
#else
void __sinit_FrontEndWipe_cpp() {   // the same for clang: from the game's own constants
    extern const FrontEndWipeStep lbl_7FDE6470[2], lbl_7FDE64A0[2];
    s32 i;
    for (i = 0; i < 2; i++) lbl_7FDE6488[i] = lbl_7FDE6470[i];
    for (i = 0; i < 2; i++) lbl_7FDE64B8[i] = lbl_7FDE64A0[i];
}
#endif

void* fn_7FD7AE04(FrontEndWipe* wipe) {
    wipe->mState = FrontEndWipe::kNone;
    wipe->mPlace = 0.0f;
    wipe->mPixels = HeapAlloc(gGame.mWidth * gGame.mHeight * 4, 0);
    fn_80034C34(&wipe->mScreen, wipe->mPixels, gGame.mWidth, gGame.mHeight, 4, 0, 0, false);
    return wipe;
}

void* fn_7FD7AEA0(FrontEndWipe* wipe, s16 how) {
    if (wipe) {
        HeapFree(wipe->mPixels);
        if (how > 0) MemDelete(wipe);
    }
    return wipe;
}

void fn_7FD7AEF4(FrontEndWipe* wipe) {
    const u8 flipped = RandomUpTo(1);
    fn_7FD7AF48(wipe, RandomUpTo(1), flipped);
}

void fn_7FD7AF48(FrontEndWipe* wipe, s32 kind, u8 flipped) {
    wipe->mState = kind;
    wipe->mFlipped = flipped;
    lbl_7FDE6488[kind].Call(wipe);
}

void fn_7FD7AF84(FrontEndWipe* wipe) {
    if (wipe->mState != FrontEndWipe::kNone) lbl_7FDE64B8[wipe->mState].Call(wipe);
}

void WipeVerticalBegin(FrontEndWipe* wipe) { wipe->mPlace = 1.0f; }

void WipeVerticalUpdate(FrontEndWipe* wipe) {
    const f32 end = 0.2f * -(gGame.mWidth / wipe->mFiles[0]->mWidth);
    if (wipe->mPlace > end) {
        wipe->mPlace += 2.0f * (end * gGame.mDelta);
    } else {
        wipe->mState = FrontEndWipe::kNone;
    }
}

void WipeCircularBegin(FrontEndWipe* wipe) { wipe->mPlace = 1.0f; }

void WipeCircularUpdate(FrontEndWipe* wipe) {
    const f32 end = 0.2f * -(1.0f + gGame.mHeight / wipe->mFiles[0]->mWidth);
    if (wipe->mPlace > end) {
        wipe->mPlace += 2.0f * (end * gGame.mDelta);
    } else {
        wipe->mState = FrontEndWipe::kNone;
    }
}

void fn_7FD7B0DC(FrontEndWipe* wipe, s32 second) {
    if (wipe->mState != FrontEndWipe::kNone) VideoCopyPicture(wipe->mPixels, second);
}

static inline void Corner(f32 x, f32 y, f32 s0, f32 t0, f32 s1, f32 t1) {
    GXPosition2f32(x, y);
    GXTexCoord2f32(s0, t0);
    GXTexCoord2f32(s1, t1);
}

// The screen as it was goes over the new one, with the picture of the edge as its alpha.
void fn_7FD7B10C(FrontEndWipe* wipe, s32 second) {
    f32 edge[2][4];
    Mtx44 projection;
    if (wipe->mState == FrontEndWipe::kNone) return;
    edge[0][0] = 0.2f;
    edge[0][1] = 0.0f;
    edge[0][2] = 0.0f;
    edge[0][3] = wipe->mPlace;
    edge[1][0] = 0.0f;
    edge[1][1] = 1.0f;
    edge[1][2] = 0.0f;
    edge[1][3] = 0.0f;
    fn_8003785C(60);
    fn_8002FF74(&projection, 0.0f, gGame.mHeight, 0.0f, gGame.mWidth, 0.0f, 1.0f);
    fn_8003761C(&projection, 1);
    if (lbl_80096200) {
        fn_7FD33BDC(lbl_80096200);
        fn_7FD34560(lbl_80096200, &wipe->mScreen);
    }
    fn_8003477C(0);
    fn_80036C8C(2);
    fn_80032AA4(2);
    fn_80036AEC(0, 0, 0, 0xFF);
    fn_80036AEC(1, 1, 1, 0xFF);
    fn_80035284(&wipe->mTextures[0], 0);
    fn_80035284(&wipe->mScreen, 1);
    fn_80037898(reinterpret_cast<const Mtx34*>(edge), 30, 1);
    fn_800327D4(0, 1, 4, 30, false, 125);
    fn_800327D4(1, 1, 5, 60, false, 125);
    fn_80036468(0, 15, 12, 8, 15);
    fn_8003656C(0, 0, 0, 0, true, 0);
    fn_800364E8(0, 7, 6, 4, 7);
    fn_8003662C(0, 0, 0, 0, true, 0);
    fn_80036468(1, 15, 12, 8, 15);
    fn_8003656C(1, 0, 0, 0, true, 0);
    fn_800364E8(1, 7, 0, 4, 7);
    fn_8003662C(1, 0, 0, 0, true, 0);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(false, 7, false);
    fn_80037170(true);
    fn_800333A4(0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80031E54(14, 1);
    fn_80032340(0, 9, 0, 4, 0);
    fn_80032340(0, 13, 1, 4, 0);
    fn_80032340(0, 14, 1, 4, 0);
    fn_80037BB4(0);

    f32 from, to, top;
    if (second)
        top = 2.0f / gGame.mHeight;
    else
        top = 0.0f;
    if (wipe->mFlipped == 0) {
        from = 0.0f;
        to = gGame.mWidth / wipe->mFiles[0]->mWidth;
    } else {
        to = 0.0f;
        from = gGame.mWidth / wipe->mFiles[0]->mWidth;
    }
    if (wipe->mState == 0) {
        fn_80033130(0x80, 0, 4);
        Corner(0.0f, 0.0f, from, 0.0f, 0.0f, top);
        Corner(gGame.mWidth, 0.0f, to, 0.0f, 1.0f, top);
        Corner(gGame.mWidth, gGame.mHeight, to, 1.0f, 1.0f, 1.0f + top);
        Corner(0.0f, gGame.mHeight, from, 1.0f, 0.0f, 1.0f + top);
    } else {
        fn_80033130(0x80, 0, 4);
        Corner(0.0f, 0.0f, from, 0.0f, 0.0f, top);
        Corner(gGame.mWidth, 0.0f, from, 1.0f, 1.0f, top);
        Corner(gGame.mWidth, gGame.mHeight, to, 1.0f, 1.0f, 1.0f + top);
        Corner(0.0f, gGame.mHeight, to, 0.0f, 0.0f, 1.0f + top);
    }
}
