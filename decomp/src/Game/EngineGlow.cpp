#include "Game/EngineGlow.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Game/HudSpriteInit.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Sdk/GX.hpp"
#include "System/Random.hpp"

void* gEngineGlowImages[kNumEngineGlowSprites];
HudSprite gEngineGlowSprites[kNumEngineGlowSprites];

extern const EngineGlowKind kEngineGlowKinds[20] = {
    {0, Flare::kNone, 1.0f}, {1, 1, 1.0f}, {5, 4, 1.0f}, {3, 3, 1.0f}, {4, 2, 4.0f}, {1, 1, 1.0f}, {5, 2, 1.0f},
    {3, 4, 1.0f},            {2, 4, 1.0f}, {4, 0, 1.0f}, {4, 0, 1.0f}, {4, 0, 1.0f}, {2, 4, 1.0f}, {2, 4, 2.0f},
    {4, 2, 1.0f},            {4, 0, 2.5f}, {4, 0, 1.7f}, {4, 2, 1.0f}, {4, 2, 1.0f}, {4, 2, 0.7f}};

static const char* kEngineGlowNames[kNumEngineGlowSprites] = {"playerEG/plXWingEGI", "playerEG/plXWingEG", "playerEG/plAWingEG",
                                                       "playerEG/plBWingEG", "playerEG/capBlueEG", "playerEG/capWhiteEG"};
GXColor gFlameMaterial = {255, 255, 255, 255};

void EngineGlowSetup(HudSprite* sprite) {
    fn_7FD33BDC(lbl_80096200);
    fn_80036468(0, 15, 2, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 1, 4, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0, 0, 0xFF);
    fn_800327D4(0, 1, 4, 0x3C, 0, 0x7D);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(1, 3, 0);
    fn_80037170(1);
    fn_800333A4(2);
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

void EngineGlowDrawOne(const HudSprite* sprite, const Placement* place, f32 size, f32 flicker, f32 forward, f32 stretch) {
    Vec3 corner0, corner1, corner2, corner3;
    Vec3 pos;
    Vec3 x, y;
    Vec3 axis;
    Vec3 away;
    Vec4 turn;
    f32 sizes[4];
    GXColor color;
    VecSub(&away, &place->mPos, &gObjectCamera->mPlace.mPos);
    const f32 distance = fn_7FC90D50(&away);
    const f32 cosine = VecDot(&place->mAxis.z, &away);
    if (cosine <= 0.0f) {
        f32 fade;
        if (cosine > -0.9f) {
            fn_7FC8FC40(&axis, &away, &place->mAxis.z);
            fn_7FC8EAD4(&turn, &axis, 1.1111112f * (8.0f * (0.9f + FClamp(cosine, -0.9f, 0.0f))));
            fn_7FC8E9E0(&x, &place->mAxis.x, &turn);
            fn_7FC8E9E0(&y, &place->mAxis.y, &turn);
            fade = 1.0f - 20.0f * (0.05f + FClamp(cosine, -0.05f, -0.0f));
        } else {
            x = place->mAxis.x;
            y = place->mAxis.y;
            fade = 1.0f;
        }
        const f32 part = FClamp(0.018181818f * (distance - 15.0f), 0.0f, 1.0f);
        for (u32 i = 0; i < 4; i++) 
            sizes[i] = 0.5f * size + size * ((flicker + 4.8f * flicker * part) / 255.0f * s32(Random() & 0xFF));
        VecAddScaled(&pos, &place->mPos, &place->mAxis.z, forward);
        VecSubScaled(&pos, &pos, &away, 0.1f);
        VecSubScaled(&corner0, &pos, &x, sizes[0] * stretch);
        VecAddScaled(&corner0, &corner0, &y, sizes[0]);
        VecAddScaled(&corner1, &pos, &x, sizes[1] * stretch);
        VecAddScaled(&corner1, &corner1, &y, sizes[1]);
        VecAddScaled(&corner2, &pos, &x, sizes[2] * stretch);
        VecSubScaled(&corner2, &corner2, &y, sizes[2]);
        VecSubScaled(&corner3, &pos, &x, sizes[3] * stretch);
        VecSubScaled(&corner3, &corner3, &y, sizes[3]);
        color = sprite->mColor;
        color.a = color.a * fade;
        fn_800366EC(1, color);
        fn_80037BB4(0);
        fn_80033130(0x80, 0, 4);
        GXPosition3f32(corner0.x, corner0.y, corner0.z);
        GXTexCoord2u8(0, 0);
        GXPosition3f32(corner1.x, corner1.y, corner1.z);
        GXTexCoord2u8(1, 0);
        GXPosition3f32(corner2.x, corner2.y, corner2.z);
        GXTexCoord2u8(1, 1);
        GXPosition3f32(corner3.x, corner3.y, corner3.z);
        GXTexCoord2u8(0, 1);
    }
}

static inline void Start(const Mtx34* world) {
    fn_7FD33BDC(lbl_80096200);
    fn_8003777C(world, 0);
    fn_8003785C(0);
}

void fn_7FC7618C(EngineGlow* glow, const Placement* place, u32) {
    Placement places[EngineGlow::kMost];
    const GlowParams* params = glow->Params();
    const u32* bones = glow->Bones();
    u32 i;
    for (i = 0; i < params->mCount; i++) {
        ModelBonePlace(&places[i], glow->mModel, place, bones[i]);
        fn_7FC7F74C(&glow->mFlares[i], &places[i], params->mForward);
    }
    if (glow->mSprite != Flare::kNone) {
        Start(&gObjectCamera->mWorld);
        EngineGlowSetup(&gEngineGlowSprites[glow->mSprite]);
        fn_7FC69494(&gEngineGlowSprites[glow->mSprite], 255, 255, 255, params->mAlpha);
        for (i = 0; i < params->mCount; i++)
            EngineGlowDrawOne(&gEngineGlowSprites[glow->mSprite], &places[i], params->mSize, params->mFlicker, params->mForward,
                              glow->mStretch);
    }
}

void EngineGlowsOpen() {
    for (u32 i = 0; i < kNumEngineGlowSprites; i++) {
        gEngineGlowImages[i] = fn_7FD5A8A4(kEngineGlowNames[i], nullptr);
        fn_7FC6910C(&gEngineGlowSprites[i], gEngineGlowImages[i], true, 0);
        gEngineGlowSprites[i].mFlags |= HudSprite::kKeepPixels;
    }
}

void EngineGlowsClose() {
    for (u32 i = 0; i < kNumEngineGlowSprites; i++) fn_7FC69254(&gEngineGlowSprites[i]);
}

static inline void FlareInit(Flare* flare, s32 kind, f32 size, u8 brightness, f32 turn, f32 range, bool grows,
                             f32 clear) {
    flare->mFade = 0.0f;
    flare->mGrown = 1.0f;
    flare->mSize = size;
    flare->mKind = kind;
    flare->mBrightness = brightness;
    flare->mTurn = turn;
    flare->mGlareRange = range;
    flare->mGrows = grows;
    flare->mClear = clear;
    flare->mNew = true;
}

void fn_7FC76410(EngineGlow* glow, s32 kind, ModelHandle model) {
    const EngineGlowKind* info = &kEngineGlowKinds[kind];
    glow->mModel = model;
    glow->mSprite = info->mSprite;
    glow->mStretch = info->mStretch;
    const f32 clear = kind == 5 ? 3.0f : 0.0f;
    const GlowParams* params = glow->Params();
    for (u32 i = 0; i < params->mCount; i++) {
        FlareInit(&glow->mFlares[i], info->mFlare, params->mFlareSize, params->mFlareBrightness, params->mFlareTurn, params->mGlareRange,
                  bool(params->mFlareGrows), clear);
    }
}

void fn_7FC7650C(EngineGlow* glow) {
    for (u32 i = 0; i < glow->Params()->mCount; i++) {}
}

void FlamesSetup(EngineFlames*) {
    fn_7FD33BDC(lbl_80096200);
    fn_80036468(0, 15, 15, 15, 10);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 7, 7, 5);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0xFF, 0xFF, 4);
    fn_80034614(4, gFlameMaterial);
    fn_800347C8(4, 1, 1, 0, 0, 2, 1);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 1, 5, 0);
    fn_800370F8(1, 3, 0);
    fn_80037170(1);
    fn_8003477C(1);
    fn_80036C8C(1);
    fn_80032AA4(0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(11, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 11, 1, 5, 0);
    fn_800333A4(0);
}

// 0 to most, a cheap one
static inline f32 RandomPart(f32 most) { return most / 255.0f * s32(Random() & 0xFF); }

static inline void Shade(GXColor* out, const GXColor* color, f32 level) {
    out->r = color->r * level;
    out->g = color->g * level;
    out->b = color->b * level;
    out->a = color->a * level;
}

static inline void Vertex(const Vec3* pos, const GXColor* color, u8 alpha) {
    GXPosition3f32(pos->x, pos->y, pos->z);
    GXColor4u8(color->r, color->g, color->b, alpha);
}

void FlameDraw(EngineFlames* flames, const Mtx34* place, f32 width, f32 length, f32 radius, f32 flicker, u32 sides,
               const GXColor* colors, f32 alpha, f32 aspect) {
    f32 cosine;
    Vec3 pos, along, tip, way;
    Vec3 outer0, outer1, outer2;
    Vec3 inner0, inner1, inner2;
    Vec3 ahead, away;
    GXColor color0, color1, color2;
    away.x = place->m[0][3];
    away.y = place->m[1][3];
    away.z = place->m[2][3];
    if (0.0f != away.x || 0.0f != away.y || 0.0f != away.z) {
        fn_7FC90D50(&away);
        f32 scale = 1.0f;
        ahead.x = place->m[0][2];
        ahead.y = place->m[1][2];
        ahead.z = place->m[2][2];
        fn_7FC90D50(&ahead);
        const f32 part = 3.3333333f * (1.05f * (FClamp(FAbs(VecDot(&away, &ahead)), 0.7f, 1.0f) - 0.7f));
        length += length * part;
        flicker += flicker * part;
        tip.x = 0.0f;
        tip.y = 0.0f;
        width *= 0.5f;
        tip.z = 1.5f * length;
        fn_8003777C(place, 0);
        fn_8003785C(0);
        fn_80037BB4(0);
        fn_80033130(0x90, 0, sides * 6);
        const f32 step = 6.2831855f / sides;
        f32 angle = 0.0f;
        for (u32 i = 0; i < sides; i++, angle += step) {
            // A place on the rim of the flame and the way along it there.
            f32 sine, size, distance, reach;
            sine = fn_7FC8E518(&cosine, angle);
            pos.x = aspect * (sine * radius);
            pos.y = cosine * radius;
            pos.z = 0.0f;
            if (0.0f != pos.y) {
                along.x = 1.0f;
                along.y = -pos.x / (aspect * (pos.y * aspect));
                along.z = 0.0f;
                size = fn_7FC90A9C(&along);
            } else {
                along.x = 0.0f;
                along.y = 1.0f;
                along.z = 0.0f;
                size = 1.0f;
            }
            VecSub(&way, &tip, &pos);
            distance = fn_7FC90A9C(&way);
            reach = length + scale * flicker * (RandomPart(1.0f));
            VecAddScaled(&outer0, &pos, &along, width / size);
            VecSubScaled(&outer1, &pos, &along, width / size);
            VecAddScaled(&outer2, &pos, &way, reach / distance);
            outer2.x *= scale * (0.6f + RandomPart(0.8f));
            outer2.y *= scale * (0.6f + RandomPart(0.8f));

            sine = fn_7FC8E518(&cosine, angle + 0.5f * step);
            pos.x = aspect * (sine * radius);
            pos.y = cosine * radius;
            pos.z = 0.0f;
            if (0.0f != pos.y) {
                along.x = 1.0f;
                along.y = -pos.x / (aspect * (pos.y * aspect));
                along.z = 0.0f;
                size = fn_7FC90A9C(&along);
            } else {
                along.x = 0.0f;
                along.y = 1.0f;
                along.z = 0.0f;
                size = 1.0f;
            }
            VecSub(&way, &tip, &pos);
            distance = fn_7FC90A9C(&way);
            reach = length + scale * flicker * (RandomPart(1.0f));
            VecAddScaled(&inner0, &pos, &along, width / size);
            VecSubScaled(&inner1, &pos, &along, width / size);
            VecAddScaled(&inner2, &pos, &way, reach / distance);
            VecScale(&inner0, &inner0, 0.8f);
            VecScale(&inner1, &inner1, 0.8f);
            VecAddScaled(&inner2, &pos, &way, 0.7f * reach / distance);
            inner2.x *= scale * (0.7f + RandomPart(0.4f));
            inner2.y *= scale * (0.7f + RandomPart(0.4f));

            Shade(&color0, &colors[2], alpha * (0.3f + RandomPart(0.3f)));
            Shade(&color1, &colors[2], alpha * (0.3f + RandomPart(0.3f)));
            Shade(&color2, &colors[3], alpha * (0.1f + RandomPart(0.2f)));
            Vertex(&inner0, &color0, 150.0f * alpha);
            Vertex(&inner1, &color1, 150.0f * alpha);
            Vertex(&inner2, &color2, 0);
            Shade(&color0, &colors[0], alpha * (0.3f + RandomPart(0.3f)));
            Shade(&color1, &colors[0], alpha * (0.3f + RandomPart(0.3f)));
            Shade(&color2, &colors[1], alpha * (0.1f + RandomPart(0.2f)));
            Vertex(&outer0, &color0, 90.0f * alpha);
            Vertex(&outer1, &color1, 90.0f * alpha);
            Vertex(&outer2, &color2, 0);
        }
    }
}

void fn_7FC773D0(EngineFlames* flames, f32 speed, f32 low, f32 high, ModelHandle model, f32 rest) {
    flames->mLevel = 1.0f;
    flames->mWanted = 1.0f;
    flames->x0c_ = 0.0f;
    flames->mRest = rest;
    flames->mSpeed = speed;
    flames->mLow = low;
    flames->mHigh = high;
    flames->mModel = model;
}

void fn_7FC773FC(EngineFlames* flames, const Placement* place) {
    if (flames->mLow == flames->mHigh) {
        flames->mLevel = 0.0f;
        return;
    }
    const PlasmaParams* params = flames->Params();
    const f32 faster = FAtMost(50.0f * ((place->x3c_ - flames->mSpeed) / (flames->mHigh - flames->mLow)), 1.0f);
    if (faster > params->x2c_)
        flames->mWanted = 1.0f;
    else
        flames->mWanted = flames->mRest;
    if (flames->mWanted != flames->mLevel) {
        if (flames->mWanted > flames->mLevel)
            flames->mLevel = FAtMost(flames->mLevel + params->mRise * gObjectDelta, flames->mWanted);
        else
            flames->mLevel = FClamp(flames->mLevel - params->mFall * gObjectDelta, flames->mWanted, 1.0f);
    }
    flames->mSpeed = place->x3c_;
}

static inline void Blend(GXColor* out, const GXColor* a, const GXColor* b, f32 part) {
    out->r = a->r + part * (f32(b->r) - f32(a->r));
    out->g = a->g + part * (f32(b->g) - f32(a->g));
    out->b = a->b + part * (f32(b->b) - f32(a->b));
    out->a = a->a + part * (f32(b->a) - f32(a->a));
}

void fn_7FC77514(EngineFlames* flames, const Placement* place, s32 pass) {
    Mtx34 base, m;
    Vec3 move;
    GXColor colors[4];
    const PlasmaParams* params = flames->Params();
    if (pass == 2 && flames->mLevel > 0.0f) {
        const f32 level = flames->mLevel * params->mLength;
        for (u32 i = 0; i < 4; i++) {
            f32 part = flames->mLevel;
            if (part <= 0.5f) {
                part *= 2.0f;
                Blend(&colors[i], &params->mColors[0][i], &params->mColors[1][i], part);
            } else {
                part = 2.0f * (part - 0.5f);
                Blend(&colors[i], &params->mColors[1][i], &params->mColors[2][i], part);
            }
        }
        FlamesSetup(flames);
        PlacementMatrix(place, &base);
        VecScale(&move, &place->mAxis.z, params->mBack);
        fn_7FC907C8(&base, &move);
        const u32* bones = flames->Bones();
        for (u32 i = 0; i < params->x00_; i++) {
            ModelBoneUnscaled(&m, flames->mModel, &base, bones[i]);
            fn_7FC90610(&m, &gObjectCamera->mWorld, &m);
FlameDraw(flames, &m, params->mWidth, params->mLength * level, params->x10_, params->mFlicker * level, params->mSides, colors, 1.0f, params->x14_);
        }
    }
}
