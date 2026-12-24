#pragma once

#include "Engine/Vec.hpp"
#include "types.h"

struct HeightCorner;
struct HeightTerrain;

// The corners of the ground around the camera, worked out once and kept: a square of them for each level of detail, which moves
// along with the camera. A corner stays where it is in memory; the square's edges wrap around, and only what comes in new is
// worked out.
struct HeightSquare {
    s32 mLevel;                             // its corners are 1 << mLevel cells apart
    s32 mSize;                              // corners to a side, even
    s32 mColumn;                            // +0x08: the corner in the middle, an even number
    s32 mRow;
    s32 mLeft;                              // +0x10: where that one is in mCorners
    s32 mTop;
    HeightCorner* mCorners;                 // +0x18: all squares' in one piece
};
CHECK_SIZEOF(HeightSquare, 0x1C);

struct HeightSquares {
    enum { kMaxLevels = 4 };

    Vec3 mPos;                              // where the camera was, in blocks; y isn't used
    s32 mLastLevel;                         // +0x0C
    HeightSquare mSquares[kMaxLevels];      // +0x10
};
CHECK_SIZEOF(HeightSquares, 0x80);
extern HeightSquares gHeightSquares;

void HeightCornerMake(HeightCorner* corner, s32 level, s32 x, s32 z);       // works one out; the place is in cells
void HeightSquareMove(HeightSquare* square, bool right, bool down, s32 column, s32 row);    // the new corners only
void HeightSquaresMove(const Vec3* pos, bool right, bool down);
void fn_7FCC8E10(const Vec3* pos);          // before a frame: where the camera is, in blocks
void HeightSquaresLoad();
void HeightSquaresForget();                 // puts them so far off that the next move works everything out
void HeightSquaresFree();
