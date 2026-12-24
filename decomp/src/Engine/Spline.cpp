#include "Engine/Math.hpp"
#include "Engine/Spline.hpp"
#include "Game/Packages.hpp"
#include "Sdk/Printf.hpp"

const u8* gSplines;

u32 SplineFindSegment(const Spline* spline, f32 length, SplinePlace* place) {
    u32 i = place->mSegment;
    const f32* lengths = spline->mLengths;
    if (length >= lengths[i] && length <= lengths[i + 1]) return i;
    const u32 count = spline->mNumPoints;
    if (i == count - 4) {
        if (length <= lengths[1]) {
            place->mSegment = 0;
            return 0;
        }
    } else if (length > lengths[i + 1] && length <= lengths[i + 2]) {
        place->mSegment++;
        return i + 1;
    }
    u32 high = count - 3;
    u32 low = 0;
    while (low != high - 1) {
        const u32 middle = low + (high - low) / 2;
        if (length >= lengths[middle])
            low = middle;
        else
            high = middle;
    }
    place->mSegment = low;
    return low;
}

// The sum of Chebyshev polynomials for a value from start to start + width, by Clenshaw's method.
static inline f32 Chebyshev(f32 start, f32 width, const f32* terms, f32 value) {
    f32 last = 0.0f, sum = 0.0f, before;
    width = 0.5f * width;
    const f32 x = (value - start - width) / width;
    width = 2.0f * x;
    for (s32 i = SplineSegment::kNumTerms - 1; i > 0; i--) {
        before = sum;
        sum = width * sum - last + terms[i];
        last = before;
    }
    return x * sum - last + 0.5f * terms[0];
}

// One coordinate of the curve; t is a sixth of the way through the segment. The game works in steps like these
// rather than in one expression.
#define CURVE(to, a, b, c, d, t)                                                                              \
    cubic = (t) * ((d) + (-(a) + 3.0f * (b) - 3.0f * (c)));                                                   \
    cubic = (t) * (6.0f * cubic + (3.0f * (c) + (3.0f * (a) - 6.0f * (b))));                                  \
    cubic = (t) * (6.0f * cubic + (-3.0f * (a) + 3.0f * (c)));                                                \
    (to) = cubic + 1.0f / 6.0f * ((c) + ((a) + 4.0f * (b)))

// How fast it changes along the segment, and how fast that changes
#define CURVE_TURN(to, a, b, c, d, t)                                                                         \
    cubic = 3.0f * (t) * ((d) + (-(a) + 3.0f * (b) - 3.0f * (c)));                                            \
    cubic = 2.0f * (t) * (3.0f * cubic + (3.0f * (c) + (3.0f * (a) - 6.0f * (b))));                           \
    (to) = cubic + 1.0f / 6.0f * (-3.0f * (a) + 3.0f * (c))
#define CURVE_BEND(to, a, b, c, d, t)                                                                         \
    cubic = 6.0f * (t) * ((d) + (-(a) + 3.0f * (b) - 3.0f * (c)));                                            \
    (to) = cubic + 1.0f / 3.0f * (3.0f * (c) + (3.0f * (a) - 6.0f * (b)))

// Terms of the matrix that turns around an axis
#define AXIS_SAME(a, c) ((a) * (a) + (c) * (1.0f - (a) * (a)))
#define AXIS_PLUS(a, b, other, s, c) ((b) * ((1.0f - (c)) * (a)) + (s) * (other))
#define AXIS_MINUS(a, b, other, s, c) ((b) * ((1.0f - (c)) * (a)) - (s) * (other))

void SplinePlaceAt(const Spline* spline, f32 length, SplinePlace* place) {
    const u32 index = SplineFindSegment(spline, length, place);
    const SplineSegment* segment = SplineGetSegment(spline, place, index);
    length = Chebyshev(spline->mLengths[index], spline->mLengths[index + 1] - spline->mLengths[index], segment->mTerms, length);
    length *= 1.0f / 6.0f;         // now how far through the segment, a sixth of it
    const Vec3* p = segment->mPoints;
    f32 cubic;
    CURVE(place->mPos.x, p[0].x, p[1].x, p[2].x, p[3].x, length);
    CURVE(place->mPos.y, p[0].y, p[1].y, p[2].y, p[3].y, length);
    CURVE(place->mPos.z, p[0].z, p[1].z, p[2].z, p[3].z, length);
    Vec3 turn;
    CURVE_TURN(turn.x, p[0].x, p[1].x, p[2].x, p[3].x, length);
    CURVE_TURN(turn.y, p[0].y, p[1].y, p[2].y, p[3].y, length);
    CURVE_TURN(turn.z, p[0].z, p[1].z, p[2].z, p[3].z, length);
    const f32 inverse = 1.0f / fn_7FC90A9C(&turn);
    const f32 inverse2 = inverse * inverse;
    VecScale(&place->mForward, &turn, inverse);
    VecScale(&place->mTurn, &turn, inverse);
    Vec3 bend;
    CURVE_BEND(bend.x, p[0].x, p[1].x, p[2].x, p[3].x, length);
    CURVE_BEND(bend.y, p[0].y, p[1].y, p[2].y, p[3].y, length);
    CURVE_BEND(bend.z, p[0].z, p[1].z, p[2].z, p[3].z, length);
    Vec3 along;
    VecScale(&along, &turn, inverse2 * VecDot(&turn, &bend));
    VecSub(&place->mBend, &bend, &along);
    VecScale(&place->mBend, &place->mBend, inverse2);

    // Leans into the bend, a quarter turn at most.
    f32 lean = place->mTurn.z * place->mBend.x - place->mTurn.x * place->mBend.z;
    lean = lean * (0.5f * place->mLean);
    if (lean < -1.5707964f)
        lean = -1.5707964f;
    else if (lean > 1.5707964f)
        lean = 1.5707964f;
    Vec3 axis;
    axis.x = place->mForward.x;
    axis.y = place->mForward.y;
    axis.z = place->mForward.z;
    const f32 s = fn_80053A18(lean);
    const f32 c = fn_80053884(lean);
    place->mRight.x = axis.z * AXIS_SAME(axis.x, c) - axis.x * AXIS_PLUS(axis.x, axis.z, axis.y, s, c);
    place->mRight.y = axis.z * AXIS_PLUS(axis.x, axis.y, axis.z, s, c) - axis.x * AXIS_MINUS(axis.y, axis.z, axis.x, s, c);
    place->mRight.z = axis.z * AXIS_MINUS(axis.x, axis.z, axis.y, s, c) - axis.x * AXIS_SAME(axis.z, c);
    place->mRight.y = -place->mRight.y;
    fn_7FC90D50(&place->mRight);
}

void SplinePoint(const Spline* spline, f32 length, SplinePlace* place, Vec3* out) {
    const u32 index = SplineFindSegment(spline, length, place);
    const SplineSegment* segment = SplineGetSegment(spline, place, index);
    length = Chebyshev(spline->mLengths[index], spline->mLengths[index + 1] - spline->mLengths[index], segment->mTerms, length);
    length *= 1.0f / 6.0f;         // now how far through the segment, a sixth of it
    const Vec3* p = segment->mPoints;
    f32 cubic;
    CURVE(out->x, p[0].x, p[1].x, p[2].x, p[3].x, length);
    CURVE(out->y, p[0].y, p[1].y, p[2].y, p[3].y, length);
    CURVE(out->z, p[0].z, p[1].z, p[2].z, p[3].z, length);
}

static inline s32 Least(const f32* values) {
    if (values[0] < values[1]) {
        if (values[0] < values[2]) return 0;
        return 2;
    }
    if (values[1] < values[2]) return 1;
    return 2;
}

// Halves the stretch searched until it is 2 long, so this finds the nearest place around, not always the nearest of
// all.
f32 SplineNearest(const Spline* spline, SplinePlace* place, const Vec3* to, Vec3* out) {
    Vec3 points[3];
    f32 lengths[3];
    f32 distances[3];
    Vec3 between;
    const f32 end = spline->mLengths[spline->mNumPoints - 3];
    f32 step = end;
    lengths[0] = 0.0f;
    lengths[2] = end;
    SplinePoint(spline, 0.0f, place, &points[0]);
    VecSub(&between, &points[0], to);
    distances[0] = VecLengthSq(&between);
    SplinePoint(spline, end, place, &points[2]);
    VecSub(&between, &points[2], to);
    distances[2] = VecLengthSq(&between);
    do {
        lengths[1] = 0.5f * (lengths[0] + lengths[2]);
        SplinePoint(spline, lengths[1], place, &points[1]);
        VecSub(&between, &points[1], to);
        distances[1] = VecLengthSq(&between);
        const s32 least = Least(distances);
        if (least == 0) {
            lengths[2] = lengths[1];
            distances[2] = distances[1];
        } else if (least == 2) {
            lengths[0] = lengths[1];
            distances[0] = distances[1];
        } else {
            lengths[0] = lengths[1] - 0.25f * step;
            SplinePoint(spline, lengths[0], place, &points[0]);
            VecSub(&between, &points[0], to);
            distances[0] = VecLengthSq(&between);
            lengths[2] = lengths[1] + 0.25f * step;
            SplinePoint(spline, lengths[2], place, &points[2]);
            VecSub(&between, &points[2], to);
            distances[2] = VecLengthSq(&between);
        }
        step *= 0.5f;
    } while (lengths[2] - lengths[0] > 2.0f);
    *out = points[1];
    return lengths[1];
}

const SplineSegment* SplineGetSegment(const Spline* spline, const SplinePlace*, u32 segment) {
    return reinterpret_cast<const SplineSegment*>(u32(&spline->mSegments[segment]) + u32(gSplines));
}

void SplineLoad(s32 level) {
    char name[80];
    fn_80051498(name, "level/l%02d/spl", level);
    gSplines = static_cast<const u8*>(fn_7FD5A8A4("spl", nullptr));
}

void SplineUnload() {
    gSplines = nullptr;
}
