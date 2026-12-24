#include "Game/LevelInfo.hpp"

#include "Game/Packages.hpp"

u32 lbl_80095E08;                       // only cleared here
const s16* gLevelInfo;

void LevelInfoLoad() {
    lbl_80095E08 = 0;
    gLevelInfo = static_cast<const s16*>(fn_7FD59D30("level/info", 0, 0, 1, 0, nullptr, 0));
}

const s16* LevelInfoFirst(s32 mission, s32 part) {
    const s16* p = gLevelInfo;
    s32 i;
    while (mission > 0) {
        const s32 parts = *p++;
        for (i = 0; i < parts; i++) {
            while (*p++ >= 0) {}
            while (*p++ >= 0) {}
        }
        mission--;
    }
    p++;
    for (i = 0; i < part; i++) {
        while (*p++ >= 0) {}
        while (*p++ >= 0) {}
    }
    return p;
}

const s16* LevelInfoSecond(s32 mission, s32 part) {
    const s16* p = gLevelInfo;
    s32 i;
    while (mission > 0) {
        const s32 parts = *p++;
        for (i = 0; i < parts; i++) {
            while (*p++ >= 0) {}
            while (*p++ >= 0) {}
        }
        mission--;
    }
    p++;
    for (i = 0; i < part; i++) {
        while (*p++ >= 0) {}
        while (*p++ >= 0) {}
    }
    while (*p++ >= 0) {}
    return p;
}
