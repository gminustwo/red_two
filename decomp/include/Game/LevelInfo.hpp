#pragma once

#include "types.h"

// The file "level/info": for each mission the number of its parts, for each part two lists of craft that end with -1.

void LevelInfoLoad();
const s16* LevelInfoFirst(s32 mission, s32 part);
const s16* LevelInfoSecond(s32 mission, s32 part);      // the wingmen's craft
