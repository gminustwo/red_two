#include "Game/LetterRing.hpp"

#include "Engine/Font.hpp"
#include "Engine/Math.hpp"
#include "Engine/Renderer.hpp"
#include "Game/Game.hpp"
#include "Game/Sounds.hpp"
#include "Game/Text.hpp"
#include "Sdk/GX.hpp"
#include "System/Heap.hpp"

const f32 kPi = 3.1415927f;
const f32 kTurn = 2.0f * kPi;
const f32 kStep = kTurn / LetterRing::kNumLetters;          // from one letter to the next
const f32 kMostSpeed = kTurn / 3.0f;
const f32 kSpeedUp = 2.0f * kMostSpeed;                     // each second

void* fn_7FD7B720(LetterRing* ring) {
    ring->mOpen = false;
    ring->x04_ = 0.0f;
    ring->mLetter = 0;
    ring->x08_ = 0.0f;
    ring->x0c_ = 0.0f;
    ring->x10_ = 0.0f;
    ring->x18_ = 20.0f;
    ring->x14_ = 0.0f;
    ring->x1c_ = 0.0f;
    ring->x28_ = 0;
    ring->mFont = FontLoadStyle("FranklinGotCdITC", 24, 400, false, nullptr, nullptr);
    return ring;
}

void* fn_7FD7B7A4(LetterRing* ring, s16 how) {
    if (ring) {
        if (how > 0) MemDelete(ring);
    }
    return ring;
}

void fn_7FD7B7E4(LetterRing* ring, u8 page, u8 r5) {
    if (!ring->mOpen) {
        ring->mOpen = true;
        ring->mLetter = 0;
        ring->x18_ = 150.0f;
        ring->x1c_ = 0.0f;
        ring->x14_ = 0.0f;
        for (long i = 0; i < LetterRing::kNumLetters; i++) {
            ring->mLetters[i][0] = 0.0f;
            ring->mLetters[i][1] = 0.0f;
        }
        ring->mPage = page;
        ring->mChosen = 0;
        ring->x03_ = r5;
    }
}

void fn_7FD7B92C(LetterRing* ring) { ring->mOpen = false; }

// Turns it with the buttons to the left and right and, when they are up, on to the next letter in front.
void fn_7FD7B938(LetterRing* ring, u8 held) {
    if (!ring->mChosen) held = 0;
    if (ring->mOpen == 1) {
        if (ring->x04_ < 255.0f) {
            ring->x04_ += 59.94f * (4.0f * gGame.mDelta);
            if (ring->x04_ > 255.0f) ring->x04_ = 255.0f;
        }
        const f32 radius = ring->x03_ == 1 ? 22.0f : 20.0f;
        if (ring->x18_ > radius) {
            ring->x18_ -= 59.94f * (3.0f * gGame.mDelta);
            if (ring->x18_ < radius) ring->x18_ = radius;
        }
        if (held & kButtonRight) {
            if (held & (ring->x28_ ^ held) & kButtonRight) {
                fn_7FD5123C(kSoundMove, 0x40);
                ring->x2a_ = 1;
            }
            if (ring->x1c_ > -kMostSpeed) {
                ring->x1c_ -= kSpeedUp * gGame.mDelta;
                if (ring->x1c_ < -kMostSpeed) ring->x1c_ = -kMostSpeed;
            }
        } else if (held & kButtonLeft) {
            if (held & (ring->x28_ ^ held) & kButtonLeft) {
                fn_7FD5123C(kSoundMove, 0x40);
                ring->x2a_ = 1;
            }
            if (ring->x1c_ < kMostSpeed) {
                ring->x1c_ += kSpeedUp * gGame.mDelta;
                if (ring->x1c_ > kMostSpeed) ring->x1c_ = kMostSpeed;
            }
        } else {                                    // on to the next letter
            f32 letter = s32(ring->x14_ / kStep);
            if (ring->x1c_ > 0.0f) letter += 1.0f;
            f32 way = kStep;
            way = letter * way;
            way -= ring->x14_;
            f32 rate = kMostSpeed / kStep;
            ring->x1c_ = way * rate;
        }
    } else {
        if (ring->x04_ <= 0.0f) return;
        ring->x04_ -= 59.94f * (4.0f * gGame.mDelta);
        if (ring->x04_ < 0.0f) ring->x04_ = 0.0f;
        if (ring->x1c_ < kMostSpeed) {
            ring->x1c_ += kSpeedUp * gGame.mDelta;
            if (ring->x1c_ > kMostSpeed) ring->x1c_ = kMostSpeed;
        }
        ring->x18_ += 59.94f * (3.0f * gGame.mDelta);
    }
    ring->x28_ = held;
    ring->x14_ += ring->x1c_ * gGame.mDelta;
    if (ring->x14_ >= kTurn)
        ring->x14_ -= kTurn;
    else if (ring->x14_ < 0.0f)
        ring->x14_ += kTurn;
    ring->mLetter = LetterRing::kNumLetters - s32(kStep / 2.0f + ring->x14_ / kStep);
    if (ring->mLetter >= LetterRing::kNumLetters) ring->mLetter -= LetterRing::kNumLetters;
    if (ring->mFrom != ring->mLetter) {
        if (ring->mOpen == 1) {
            if (ring->x2a_ == 0)
                fn_7FD5123C(kSoundMove, 0x40);
            else
                ring->x2a_ = 0;
        }
        ring->mFrom = ring->mLetter;
    }
    // The letter in front turns about itself, the others on until they face the player.
    for (s32 i = 0; i < LetterRing::kNumLetters; i++) {
        ring->mLetters[i][0] += ring->mLetters[i][1] * gGame.mDelta;
        if (ring->mLetters[i][0] >= kTurn) ring->mLetters[i][0] -= kTurn;
        if (i == ring->mLetter && !(held & (kButtonLeft | kButtonRight)) && ring->mChosen) {
            if (ring->mLetters[i][1] < kTurn) {
                ring->mLetters[i][1] += 16.755161f * gGame.mDelta;
                if (ring->mLetters[i][1] > kTurn) ring->mLetters[i][1] = kTurn;
            }
        } else {
            f32 left = kTurn - ring->mLetters[i][0];
            if (left == kTurn) left = 0.0f;
            ring->mLetters[i][1] = 2.0f * left;
        }
    }
}

static inline f32 AlphaOf(const LetterRing* ring) { return ring->x04_; }

void fn_7FD7BE60(LetterRing* ring, u8 page) {
    if (0.0f == ring->x04_ || page != ring->mPage) return;
    if (lbl_80096200) fn_7FD33BDC(lbl_80096200);
    fn_8003785C(0);
    fn_8003477C(0);
    fn_80036C8C(1);
    fn_80032AA4(1);
    fn_80036AEC(0, 0, 0, 255);
    fn_80035284(ring->mFont->mTexture, 0);
    fn_800327D4(0, 1, 4, 60, 0, 125);
    fn_80036468(0, 15, 2, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 1, 4, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036A18(4, 0, 0, 4, 0);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(1, 1, 1);
    fn_80037170(0);
    fn_800333A4(0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 2, 10);
    Vec3 pos;
    f32 texWidth, texHeight;        // not used
    GXColor color;
    long letter;
    Vec3 middle;                    // of the ring; its z is not set, see pos.z
    Mtx34 matrix;
    if (ring->x03_ == 1) {
        middle.x = 16.0f;
        middle.y = 0.0f;
    } else {
        middle.x = -22.3f;
        middle.y = 0.0f;
    }
    fn_80037BB4(0);
    color.a = u8(AlphaOf(ring));
    texWidth = fn_80035080(ring->mFont->mTexture);
    texHeight = fn_80035090(ring->mFont->mTexture);
    letter = ring->mLetter + 7;
    if (letter >= LetterRing::kNumLetters) letter -= LetterRing::kNumLetters;
    for (s32 i = 0; i < LetterRing::kNumLetters; i++) {
        f32 angle = ring->x14_ + kTurn * letter / 28.0f;
        if (ring->x03_ == 1)
            angle += -0.08726646f;
        else
            angle += 0.17453292f;
        pos.x = middle.x + ring->x18_ * fn_80053A18(angle);
        pos.y = middle.y;
        pos.z = -100.0f + ring->x18_ * fn_80053884(angle);
        angle += ring->mLetters[letter][0];
        fn_7FC8FEC4(&matrix, 1.7f);
        fn_7FC90A00(&matrix, angle);
        fn_7FC907C8(&matrix, &pos);
        s16 corners[4][2];
        FontCorners(ring->mFont, LetterRingLetter(ring, letter), corners);
        f32 light = fn_80053884(angle);
        if (letter == ring->mLetter && ring->mChosen) {
            u8 alpha;
            fn_7FD3EAE8(lbl_800962E8->mTexts, 0, &color.r, &color.g, &color.b, &alpha);
            if (light < 0.0f) light = -0.5f * light;
            color.r = u8(color.r * light);
            color.g = u8(color.g * light);
            color.b = u8(color.b * light);
        } else if (light < 0.0f) {
            color.r = u8(96.0f * -light);
            color.g = u8(16.0f * -light);
            color.b = u8(16.0f * -light);
        } else {
            color.r = u8(122.0f * light);
            color.g = u8(178.0f * light);
            color.b = u8(255.0f * light);
        }
        const f32 width = 0.04f * (u16(corners[1][0]) - u16(corners[0][0]));
        fn_800366EC(1, color);
        fn_8003777C(&matrix, 0);
        fn_80033130(0x80, 0, 4);
        GXPosition3f32(-width, 1.0f, 0.0f);
        GXTexCoord2u16(corners[0][0], corners[0][1]);
        GXPosition3f32(width, 1.0f, 0.0f);
        GXTexCoord2u16(corners[1][0], corners[1][1]);
        GXPosition3f32(width, -1.0f, 0.0f);
        GXTexCoord2u16(corners[2][0], corners[2][1]);
        GXPosition3f32(-width, -1.0f, 0.0f);
        GXTexCoord2u16(corners[3][0], corners[3][1]);
        if (++letter == LetterRing::kNumLetters) letter = 0;
    }
    fn_80037170(1);
}

char fn_7FD7C490(const LetterRing* ring) { return LetterRingLetter(ring, ring->mLetter); }

char LetterRingLetter(const LetterRing*, s32 letter) {
    if (letter < 26) return 'A' + letter;
    if (letter == 26) return '!';
    if (letter == 27) return '?';
    return '?';
}
