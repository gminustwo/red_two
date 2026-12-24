#include "Engine/Glide.hpp"

#include "Engine/Math.hpp"
#include "Engine/Vec.hpp"

const f32 kPi = 3.1415927f;

f32 CurveSquares(f32 done);
f32 CurveRoot(f32 done);
f32 CurveSquare(f32 done);
f32 CurveSineIn(f32 done);
f32 CurveCosine(f32 done);
f32 CurveSine(f32 done);
f32 CurveHalfSines(f32 done);
f32 CurveLinear(f32 done);

// Curves may overshoot a little; the value does not.
static inline void KeepBetween(Glide* glide) {
    if (glide->mFrom > glide->mTo)
        FKeep(&glide->mValue, glide->mTo, glide->mFrom);
    else
        FKeep(&glide->mValue, glide->mFrom, glide->mTo);
}

f32 GlideUpdate(Glide* glide, f32 dt) {
    if ((glide->mDone += glide->mRate * dt) >= 1.0f) {
        glide->mValue = glide->mTo;
        glide->mDone = 1.0f;
    } else if (glide->mCurve == kGlideSpeedUp) {
        if (glide->mDone < 0.5f)
            glide->mSpeed += glide->mSpeedUp * dt;
        else
            glide->mSpeed -= glide->mSpeedUp * dt;
        glide->mValue += glide->mSpeed * dt;
        KeepBetween(glide);
        return glide->mValue;
    } else {
        f32 part;
        if (glide->mCurve == kGlideCustom)
            part = FClamp(glide->mFunction(glide->mDone), 0.0f, 1.0f);
        else
            part = glide->mFunction(glide->mDone);
        const f32 way = glide->mTo - glide->mFrom;
        glide->mValue = glide->mFrom + way * part;
        KeepBetween(glide);
    }
    return glide->mValue;
}

void GlideStart(Glide* glide, f32 from, f32 to, f32 seconds, s32 curve, GlideCurve custom) {
    if (seconds <= 0.0f) {
        glide->mFrom = from;
        glide->mTo = to;
        glide->mDone = 1.0f;
        glide->mRate = 0.0f;
        glide->mValue = glide->mTo;
        glide->mSpeed = 0.0f;
        glide->mSpeedUp = 0.0f;
        GlideSetCurve(glide, curve, custom);
        return;
    }
    glide->mValue = from;
    glide->mFrom = from;
    glide->mTo = to;
    glide->mDone = 0.0f;
    glide->mRate = 1.0f / seconds;
    glide->mSpeed = 0.0f;
    if (curve == kGlideSpeedUp) {
        const f32 way = to - from;
        if (FAbs(way) > 0.0f)
            glide->mSpeedUp = way / (0.25f * (seconds * seconds));
        else
            glide->mSpeedUp = 0.0f;
    } else {
        glide->mSpeedUp = 0.0f;
    }
    GlideSetCurve(glide, curve, custom);
    GlideUpdate(glide, 0.0f);
}

void GlideSetCurve(Glide* glide, s32 curve, GlideCurve custom) {
    glide->mCurve = curve;
    if (curve == kGlideCustom) {
        glide->mFunction = custom;
        return;
    }
    switch (curve) {
    case kGlideLinear: glide->mFunction = CurveLinear; break;
    case kGlideHalfSines: glide->mFunction = CurveHalfSines; break;
    case kGlideSine: glide->mFunction = CurveSine; break;
    case kGlideCosine: glide->mFunction = CurveCosine; break;
    case kGlideSineIn: glide->mFunction = CurveSineIn; break;
    case kGlideSquare: glide->mFunction = CurveSquare; break;
    case kGlideRoot: glide->mFunction = CurveRoot; break;
    case kGlideSquares: glide->mFunction = CurveSquares; break;
    case kGlideSpeedUp: break;          // GlideStart has put a number there
    default: glide->mFunction = nullptr; break;
    }
}

f32 CurveSquares(f32 done) {
    if (done < 0.5f) return 2.0f * done * done;
    done = 1.0f - done;
    return 1.0f - 2.0f * done * done;
}

f32 CurveRoot(f32 done) { return fn_7FC8E954(done); }

f32 CurveSquare(f32 done) { return done * done; }

f32 CurveSineIn(f32 done) {
    f32 part = 1.0f - fn_80053884(kPi / 2.0f * done);
    if (part > 1.0f) part = 1.0f;
    return part;
}

f32 CurveCosine(f32 done) {
    f32 part = 0.5f - 0.5f * fn_80053884(kPi * done);
    if (part > 1.0f) part = 1.0f;
    return part;
}

f32 CurveSine(f32 done) {
    f32 part = fn_80053A18(kPi / 2.0f * done);
    if (part > 1.0f) part = 1.0f;
    return part;
}

f32 CurveHalfSines(f32 done) {
    f32 part = 0.5f * fn_80053A18(kPi * done);
    part = done < 0.5f ? part : 1.0f - part;
    if (part > 1.0f) part = 1.0f;
    return part;
}

f32 CurveLinear(f32 done) { return done; }

void GlideJump(Glide* glide, f32 done) {
    glide->mDone = FClamp(done, 0.0f, 1.0f);
    GlideUpdate(glide, 0.0f);
}

f32 GlideTimeLeft(const Glide* glide) {
    if (glide->mRate > 0.0f) return (1.0f - glide->mDone) * (1.0f / glide->mRate);
    return 0.0f;
}

f32 GlideWay(const Glide* glide) {
    const f32 to = glide->mTo;
    f32 way;
    if ((way = to - glide->mFrom) != 0.0f) return 1.0f - (to - glide->mValue) / way;
    return 1.0f;
}
