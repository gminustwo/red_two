#include "Engine/Material.hpp"

// Counts the color stages, texture coordinates and textures that are taken while a material is set up.

void fn_7FD2A924(TevStages* stages) {
    stages->mStage = 0;
    stages->mCoord = 0;
    stages->mMap = 0;
    stages->mKeptCoord = -1;
}

void fn_7FD2A940(TevStages* stages, s32 numStages, s32 numCoords, s32 numMaps) {
    stages->mStage += numStages;
    stages->mCoord += numCoords;
    stages->mMap += numMaps;
}

void fn_7FD2A968(TevStages* stages, s32 coord, s32 function, s32 source, s32 stage, s32 map) {
    stages->mKeptCoord = coord;
    stages->mKeptFunction = function;
    stages->mKeptSource = source;
    stages->mKeptStage = stage;
    stages->mKeptMap = map;
}

s32 fn_7FD2A980(TevStages* stages, s32 function, s32 source, u32 matrix, u8 normalize, u32 postMatrix) {
    s32 coord;
    if (stages->mKeptCoord != -1) {
        // The one set aside moves to the end: some kinds must come after the others, a guess
        coord = stages->mKeptCoord;
        stages->mKeptCoord = stages->mCoord;
    } else {
        coord = stages->mCoord;
    }
    fn_800327D4(coord, function, source, matrix, normalize, postMatrix);
    stages->mCoord++;
    return coord;
}

void fn_7FD2A9E8(TevStages* stages) {
    if (stages->mKeptCoord != -1) {
        const s32 source = stages->mKeptSource;
        fn_800327D4(stages->mKeptCoord, stages->mKeptFunction, source, 60, 0, 125);
        fn_80036AEC(stages->mKeptStage, stages->mKeptCoord, stages->mKeptMap, 0);
    }
    fn_80036C8C(stages->mStage);
    fn_80032AA4(stages->mCoord);
    lbl_80096208->mNumStages = stages->mStage;
}
