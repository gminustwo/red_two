#include "Game/SceneCues.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/TileTerrain.hpp"
#include "Engine/Vec.hpp"
#include "Game/Ai.hpp"
#include "Game/Atmosphere.hpp"
#include "Game/Bolts.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/FrontEnd.hpp"
#include "Game/Game.hpp"
#include "Game/Music.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjCredits.hpp"
#include "Game/ObjDs2Core.hpp"
#include "Game/ObjScroller.hpp"
#include "Game/RockField.hpp"
#include "Game/Scene.hpp"
#include "Game/SceneSounds.hpp"
#include "Game/Smoke.hpp"
#include "Game/SoundGroups.hpp"
#include "Game/Weapons.hpp"
#include "System/Memory.hpp"
#include "System/Runtime.hpp"

SceneText gSceneText;

extern const TypeInfo lbl_8009553C;     // WObject and AI
extern const TypeInfo lbl_80095544;
extern const u32 lbl_7FDE041C[];        // ObjScroller's table
extern const u32 lbl_7FDE1EBC[];        // ObjCredits'
extern f32 lbl_800951F0;                // how much of the pictures' alpha there is in the level with the dancers


#define AsAi(object) static_cast<AiObject*>(fn_8004DDF8(object, 0x80, &lbl_80095544, &lbl_8009553C, 0))

struct NewObjScroller : NewObject {
    TABLE(NewObjScroller)
    u8 xe0_[sizeof(ObjScroller) - sizeof(WObject)];

    NewObjScroller() { SET_TABLE(lbl_7FDE041C); }
};
struct NewObjCredits : NewObject {
    TABLE(NewObjCredits)
    u8 xe0_[sizeof(ObjCredits) - sizeof(WObject)];

    NewObjCredits() { SET_TABLE(lbl_7FDE1EBC); }
};

void SceneTextClear() {
    SceneText* const text = &gSceneText;
    MemClear(text, sizeof(SceneText));
    text->mObject = kNoObject;
}

void fn_7FD55DA8() {}

static inline s32 NearestBolt(u8 red, u8 green, u8 blue) {
    if (green > red) return kBoltGreen;
    if (blue > red && blue > 0xA0) return kBoltBlue;
    if (red > green && blue > green) return kBoltPinkyRed;
    return kBoltRed;
}

void SceneShotCueRun(WObject* object, const Placement* place, s32, const SceneShotCue* cue, f32 time) {
    const u8 red = 255.0f * cue->mColor.x;
    const u8 green = 255.0f * cue->mColor.y;
    const u8 blue = 255.0f * cue->mColor.z;
    const s32 color = NearestBolt(red, green, blue);
    f32 length = cue->mLength;
    f32 speed = 24.0f * cue->mSpeed * cue->mFactor;
    f32 width = 0.4f;
    if (place) {
        fn_7FC6EF8C(place, width, length, speed, color, 0, kNoObject, false, 0.0f, time);
    } else if (object) {
        if (AiObject* const ai = AsAi(object)) {
            for (AiGun* gun = ai->mGuns; gun; gun = gun->mNext) {
                if (!gun->mWhich) {
                    gun->mFireAsleep = 1;
                    gun->mFireWait = 0.0f;
                }
            }
        }
    }
}

static inline void Set(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

void SceneExplosionCueRun(WObject* object, const Placement* place, const SceneExplosionCue* cue, u32 model, s32 bone) {
    if (gGame.mMission != 22) {
        const ObjectId id = object ? object->mId : kNoObject;
        Vec3 own;
        const Vec3* pos;
        if (object) {
            if (bone == 0) {
                pos = &object->mPlace.mPos;
            } else {
                const Mtx34* const m = ModelBoneInModel(model, bone - 1, nullptr);
                Set(&own, m->m[0][3], m->m[1][3], m->m[2][3]);
                pos = &own;
            }
        } else {
            pos = &place->mPos;
        }
        fn_7FC7C718(id, pos, false, true, cue->mLeastSize, cue->mMostSize - cue->mLeastSize, cue->mRate);
    } else {
        Placement center;
        Mtx34 m;
        Vec3 half;
        Set(&half, 1.0f, 0.0f, 0.75f);
        if (cue->mLeastSize > 20.0f) {
            ModelBoneInModel(model, 40, &m);
            PlacementFromMatrix(&center, &m);
            VecAddScaled(&center.mPos, &center.mPos, &center.mAxis.x, 400.0f);
            VecAddScaled(&center.mPos, &center.mPos, &center.mAxis.z, 105.0f);
            ExplosionAddBox(kNoObject, &center, &half, 100, 102, false, true, 0.0f, 250.0f, 100.0f, 50.0f, 1.0f);
        } else {
            ModelBoneInModel(model, 57, &m);
            PlacementFromMatrix(&center, &m);
            VecAddScaled(&center.mPos, &center.mPos, &center.mAxis.x, -60.0f);
            VecAddScaled(&center.mPos, &center.mPos, &center.mAxis.y, 200.0f);
            VecAddScaled(&center.mPos, &center.mPos, &center.mAxis.z, 80.0f);
            ExplosionAddBox(kNoObject, &center, &half, 50, 70, false, true, 0.0f, 200.0f, 100.0f, 50.0f, 1.4f);
        }
    }
}

static inline void SetColor(Color* color, u8 r, u8 g, u8 b, u8 a) {
    color->b = b;
    color->g = g;
    color->r = r;
    color->a = a;
}

void SceneSmokeCueRun(WObject* object, const Placement*, const SceneSmokeCue* cue, u32 model, s32 bone) {
    if (!object) return;
    const ObjectId id = object->mId;
    Placement place;
    if (bone == 0)
        place = object->mPlace;
    else
        PlacementFromScaledMatrix(&place, ModelBoneInModel(model, bone - 1, nullptr));
    SmokeParams params;
    MemClear(&params, sizeof(params));
    params.mPriority = 0;
    params.mRate = cue->mRate;
    params.mRateRandom = cue->mRateRandom;
    params.mRateLoss = cue->mRateLoss;
    params.mRateLossRandom = cue->mRateLossRandom;
    params.mCount = cue->mCount;
    params.mLife = cue->mLife;
    params.mLifeRandom = cue->mLifeRandom;
    params.mSpeed = cue->mSpeed;
    params.mSpeedRandom = cue->mSpeedRandom;
    params.mSize = cue->mSize;
    params.mSizeRandom = cue->mSizeRandom;
    params.mSize2 = cue->mSize2;
    params.mSize2Random = cue->mSize2Random;
    params.mAngleFrom = cue->mAngleFrom;
    params.mAngleTo = cue->mAngleTo;
    params.mRingFrom = cue->mRingFrom;
    params.mRingTo = cue->mRingTo;
    params.mRunFor = 0.0f;
    params.mAlongZ = false;
    params.mIsLocal = true;
    params.mLimited = false;
    params.mWindy = false;
    SetColor(&params.mColors[0], 0, 0, 0, 255);
    SetColor(&params.mColors[1], 64, 64, 64, 255);
    *reinterpret_cast<u32*>(&params.mExtra) = 0;
    params.mExtra2 = 0;
    params.mExtra3 = 0;
    const ObjectId emitter = SmokeStart(&params, &place, id, -1);       // nobody asks for it
}

bool SceneTextIsDone() {
    SceneText* const text = &gSceneText;
    if (text->mObject != kNoObject) {
        if (text->mKind == SceneText::kScroller) {
            WObject* const object = ObjectById(text->mObject);
            if (object) {
                const bool done = ObjScrollerIsDone(reinterpret_cast<ObjScroller*>(object));
                if (done == true) ObjectDelete(object);
                return done;
            }
            text->mObject = kNoObject;
        } else {
            WObject* const object = ObjectById(text->mObject);
            if (object) {
                const bool done = ObjCreditsIsDone(reinterpret_cast<ObjCredits*>(object));
                if (done == true) ObjectDelete(object);
                return done;
            }
            text->mObject = kNoObject;
        }
    }
    return true;
}

void SceneTextUpdate(f32 dt) {
    if (gSceneText.mObject != kNoObject && gSceneText.mKind == SceneText::kScroller) {
        GlideUpdate(&gSceneText.mAlpha, dt);
        if (gSceneText.mAlpha.GetValue() == 0.0f) {
            ObjectDeleteById(gSceneText.mObject);
            gSceneText.mObject = kNoObject;
        } else {
            WObject* const object = ObjectById(gSceneText.mObject);
            if (object) reinterpret_cast<ObjScroller*>(object)->mAlpha = gSceneText.mAlpha.GetValue();
        }
    }
}

void SceneTextFade() { GlideStart(&gSceneText.mAlpha, 255.0f, 0.0f, 2.0f, kGlideLinear, nullptr); }

static inline bool IsForAll(u32 kind) {
    if (kind >= 0x8000) return true;
    return false;
}

static inline void SetText(const WObject* object, s32 kind) {
    gSceneText.mObject = object->mId;
    gSceneText.mKind = kind;
}

s32 SceneCueRun(WObject* object, const Placement* place, s32 how, u32 kind, u32 cue, s32 bone, f32 time) {
    if (IsForAll(kind)) {
        switch (s32(kind)) {
            case kCueSound: {
                const SceneSoundCue* const sound = reinterpret_cast<const SceneSoundCue*>(cue);
                switch (s32(sound->mSound >> 30)) {
                    case 0: return SceneLineCueRun(reinterpret_cast<const SceneLineCue*>(sound));
                    case 1: return SceneMusicCueRun(how, reinterpret_cast<const SceneMusicCue*>(sound), time);
                    case 2: {
                        cue = SceneGetTrack();            // the track
                        return SceneSoundCueRun(object, place, how, sound, SceneGetModel(), bone, cue, time);
                    }
                }
                break;
            }
            case kCueShot:
                SceneShotCueRun(object, place, how, reinterpret_cast<const SceneShotCue*>(cue), time);
                break;
        }
    } else {
        switch (kind) {
            case kCueScroller:
                if (lbl_800962EF == 5) {
                    MusicStopScene(100);
                    MusicPlayScene(0x81, 0x7E, 0x6E, 100, 0.0f);
                } else {
                    gObjectPriority = 15;
                    ObjScroller* const scroller = reinterpret_cast<ObjScroller*>(new NewObjScroller);
                    ObjScrollerInit(scroller);
                    SetText(scroller, SceneText::kScroller);
                    fn_7FD55390(0);
                    GlideStart(&gSceneText.mAlpha, 255.0f, 255.0f, 0.0f, kGlideLinear, nullptr);
                }
                return kCueFailed;
            case kCueCredits: {
                SceneSoundsStop();
                VolumeFade(1.0f, 0.0f, 1.0f, 0.0f);
                AtmospherePause();
                gObjectPriority = 15;
                ObjCredits* const credits = reinterpret_cast<ObjCredits*>(new NewObjCredits);
                ObjCreditsInit(credits);
                SetText(credits, SceneText::kCredits);
                fn_7FD55390(1);
                return kCueFailed;
            }
            case kCueFlash: {
                const SceneFlashCue* const flash = reinterpret_cast<const SceneFlashCue*>(cue);
                EffectsFlash(flash->mRed, flash->mGreen, flash->mBlue, flash->mSeconds - time);
                return kCueDone;
            }
            case kCueDestroy:
                if (object) {
                    HitInfo hit;
                    HitClear(&hit);
                    hit.mAmount = 0x3FFFFFFF;
                    if (AsAi(object)) hit.mKind = 8;
                    object->mTable->Damage(object, &hit);
                }
                return kCueDone;
            case kCueRocksRemove: RocksRemove(); return kCueDone;
            case kCueRocksReplace: {
                const SceneRocksCue* const rocks = reinterpret_cast<const SceneRocksCue*>(cue);
                RocksReplace(rocks->mHalf, &place->mPos, rocks->mScaleFrom, rocks->mScaleTo, rocks->mCount, rocks->mSpeedFrom,
                             rocks->mSpeedTo, rocks->mSpinFrom, rocks->mSpinTo);
                return kCueDone;
            }
            case kCueMusicStop: SceneMusicStop(); return kCueDone;
            case kCueExplode:
                SceneExplosionCueRun(object, place, reinterpret_cast<const SceneExplosionCue*>(cue), SceneGetModel(), bone);
                return kCueDone;
            case kCueModelValue:
                if (object && ModelExists(object->mModel)) ModelSetX154(object->mModel, *reinterpret_cast<const f32*>(cue));
                return kCueGoesOn;
            case kCueFog: {
                const SceneFogCue* const fog = reinterpret_cast<const SceneFogCue*>(cue);
                fn_7FD33D84(lbl_80096200, 2, 255, fog->mRed, fog->mGreen, fog->mBlue, 0, 0, 0.04f, fog->mStart, fog->mEnd, fog->mNear,
                            fog->mFar, 0.0f);
                return kCueDone;
            }
            case kCueModelFlag:
                if (object && ModelExists(object->mModel)) ModelSetFlags(object->mModel, 0x200000, 0);
                break;
            case kCueBrightness:
                switch (how) {
                    case 0:
                    case 1: EffectsSetBrightness(FClamp(255.0f * *reinterpret_cast<const f32*>(cue), 0.0f, 255.0f)); return kCueGoesOn;
                    case 2: EffectsSetBrightness(255); return kCueEnds;
                }
                return kCueFailed;
            case kCueSmoke: SceneSmokeCueRun(object, place, reinterpret_cast<const SceneSmokeCue*>(cue), SceneGetModel(), bone); break;
            case kCueShield: {
                const SceneShieldCue* const shield = reinterpret_cast<const SceneShieldCue*>(cue);
                SceneGetModel();
                gObjectPriority = 15;
                ObjCutsceneShieldInit(ObjCutsceneShieldNew(), place, shield->mSize, shield->mTime);
                break;
            }
            case kCueTerrainFog: {
                VEC_REG f32 fog;
                F_SET_CLAMPED(fog, *reinterpret_cast<const f32*>(cue), 0.0f, 1.0f)
                if (fog <= 0.1f) fog = 0.0f;
                TerrainSetFog(fog);
                return fog == 0.0f ? kCueFailed : kCueGoesOn;
            }
            case kCueRemoveObjects: {
                KindWalk walk;
                for (ObjectId id = ObjectsFirst(0x3A, &walk); id != kNoObject; id = ObjectsNext(&walk)) ObjectDeleteById(id);
                break;
            }
            case kCuePicturesAlpha:
                F_STORE_CLAMPED(lbl_800951F0, *reinterpret_cast<const f32*>(cue), 0.0f, 1.0f)
                return kCueGoesOn;
        }
    }
    return kCueDone;
}

s32 fn_7FD56A28(const Placement* place, u32 how, u32 kind, u32 cue, s32 bone, f32 time) {
    return SceneCueRun(nullptr, place, how, kind, cue, bone, time);
}

s32 fn_7FD56A6C(WObject* object, u32 how, u32 kind, u32 cue, s32 bone, f32 time) {
    return SceneCueRun(object, nullptr, how, kind, cue, bone, time);
}

bool fn_7FD56AA8(WObject*, u32, u32 kind, u32, s32, f32) {
    switch (kind) {
        case kCueScroller:
        case kCueCredits:
        case kCueFlash:
        case kCueRocksRemove:
        case kCueRocksReplace:
        case kCueDestroy:
        case kCueMusicStop:
        case kCueExplode:
        case kCueModelValue:
        case kCueModelFlag:
        case kCueBrightness:
        case kCueSmoke:
        case kCueShield:
        case kCueTerrainFog:
        case kCueRemoveObjects:
        case kCuePicturesAlpha: return true;
    }
    return false;
}
