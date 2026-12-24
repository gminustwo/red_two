#include "Engine/HeightShadow.hpp"

#include "Engine/HeightTerrain.hpp"
#include "Game/Packages.hpp"

#define LARGER(a, b) ((a) > (b) ? (a) : (b))

// One block, unpacked: the last one that was asked for.
struct HeightShadowBlock {
    enum { kCells = 8 };

    s32 mColumn;
    s32 mRow;
    const u8* mTimes;
    u8 mLight[kCells];                      // +0x0C: a bit for each corner of a row, the first one the highest
    u8 mFirst[kCells * kCells + 1];         // +0x14: where each corner's times begin, and where the last one's end
};
CHECK_SIZEOF(HeightShadowBlock, 0x58);

HeightShadowBlock gShadowBlock;

// A block has two bits for each row, the upper one set if its corners differ, then its times. In front of it, read backwards,
// is a row of bits for each corner of those rows (1: no time, 01: one, 00 and six bits: two more than these say) and behind
// those the light of the rows.
#ifndef __MWERKS__
__attribute__((used))       // the game has it as a function of its own
#endif
static void HeightShadowUnpack(s32 column, s32 row) {
    u8 mixed[HeightShadowBlock::kCells];
    u32 rows, bits, numBits;
    s32 i, numMixed, time;
    u8* first;
    const u8* back;
    const u8* block;
    const u8* table = gHeightTerrains.mShadowTimes[row];
    bits = 0;
    block = table + reinterpret_cast<const u16*>(table)[column];
    first = gShadowBlock.mFirst;
    back = block - 1;
    numMixed = 0;
    time = 0;
    numBits = 0;
    rows = block[0] << 24 | block[1] << 16;
    for (i = 0; i < HeightShadowBlock::kCells; i++) {
        const u32 kind = rows >> 30;
        rows <<= 2;
        if (!(kind & 2)) {
            gShadowBlock.mLight[i] = kind & 1 ? 0xFF : 0;
            u32 all = time | time << 8;
            all |= all << 16;
            reinterpret_cast<u32*>(first)[0] = all;
            reinterpret_cast<u32*>(first)[1] = all;
            first += 8;
        } else {
            mixed[numMixed++] = i;
            for (s32 k = 0; k < HeightShadowBlock::kCells; k++) {
                if (numBits < 1) {
                    bits |= *back-- << (24 - numBits);
                    numBits += 8;
                }
                if (bits & 0x80000000) {
                    *first++ = time;
                    bits <<= 1;
                    numBits -= 1;
                } else {
                    if (numBits < 2) {
                        bits |= *back-- << (24 - numBits);
                        numBits += 8;
                    }
                    if (bits & 0x40000000) {
                        bits <<= 2;
                        numBits -= 2;
                        *first++ = time;
                        time++;
                    } else {
                        if (numBits < 6) {
                            bits |= *back-- << (24 - numBits);
                            numBits += 8;
                        }
                        *first++ = time;
                        time += (bits >> 26) + 2;
                        bits <<= 6;
                        numBits -= 6;
                    }
                }
            }
        }
    }
    *first = time;
    for (i = 0; i < numMixed; i++) gShadowBlock.mLight[mixed[i]] = *back--;
    gShadowBlock.mTimes = block + 2;
}

// The file counts from its own start.
static inline void ToPointers(const HeightTerrain* terrain) {
    s32 i;
    const u32 base = u32(gHeightTerrains.mShadowTimes);
    for (i = 0; i < terrain->mRows + 2 * -HeightTerrain::kFirst; i++) {
        u32* row = reinterpret_cast<u32*>(&gHeightTerrains.mShadowTimes[i]);
        *row = base + *row;
    }
}

void HeightShadowsLoad() {
    const HeightTerrain* terrain = gHeightTerrains.mTerrains;
    gHeightTerrains.mShadowTimes = static_cast<u8**>(fn_7FD5A8A4("shadow_0", nullptr));
    ToPointers(terrain);
    gHeightTerrains.mShadowTimes -= HeightTerrain::kFirst;
    gShadowBlock.mColumn = -1;
    gShadowBlock.mRow = -1;
}

void HeightShadowsFree() {}

void HeightCornerShadow(HeightCorner* corner, const HeightTerrain* terrain, s32 x, s32 z, s32 step) {
    s32 number;
    s32 light[3];
    s32 i;
    const s32 column = x >> HeightTerrain::kBlockShift;
    for (i = 0; i < 3; i++, z += step) {
        const s32 row = z >> HeightTerrain::kBlockShift;
        s32 level, cellX, cellZ, forColumn, forRow;
        if (column >= HeightTerrain::kFirst && column < HeightTerrain::kLast && row >= HeightTerrain::kFirst &&
            row < HeightTerrain::kLast) {
            forColumn = terrain->mColumnLevels[column - HeightTerrain::kFirst];
            forRow = terrain->mRowLevels[row - HeightTerrain::kFirst];
            level = forColumn | forRow;
        } else {
            level = HeightTerrain::kOutside;
        }
        if (level == 0) {
            cellX = x & 7;
            cellZ = z & 7;
        } else if (level & HeightTerrain::kOutside) {
            light[i] = 0xFF;
            if (i == 0) {
                corner->mLight = 0xFF;
                corner->mNumTimes = 0;
            }
            continue;
        } else {
            const s32 shift = (LARGER(forColumn, forRow) >> 5) + 1;
            cellX = x >> shift & 7;
            cellZ = z >> shift & 7;
        }
        if (column != gShadowBlock.mColumn || row != gShadowBlock.mRow) {
            HeightShadowUnpack(column, row);
            gShadowBlock.mColumn = column;
            gShadowBlock.mRow = row;
        }
        light[i] = gShadowBlock.mLight[cellZ] & 1 << (7 - cellX) ? 0xFF : 0;
        number = cellZ * HeightShadowBlock::kCells + cellX;
        const u32 numTimes = gShadowBlock.mFirst[number + 1] - gShadowBlock.mFirst[number];
        if (i == 0) {
            corner->mLight = light[0];
            corner->mNumTimes = numTimes;
            corner->mFirstTime = gShadowBlock.mFirst[number] + 2;
        }
        if (numTimes != 0) break;
    }
    if (i == 3) *reinterpret_cast<s16*>(&corner->mNumTimes) = -(light[0] + 2 * light[1] + light[2]);
}
