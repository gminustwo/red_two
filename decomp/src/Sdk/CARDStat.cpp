#include "Sdk/CARDPriv.hpp"

#include "Sdk/Mem.hpp"
#include "Sdk/OSTime.hpp"

enum { kPictureNone, kPictureIndexed, kPictureColors };      // two bits of the formats
enum { kIcons = 8, kIconSize = 32 * 32, kBannerSize = 96 * 32, kPaletteSize = 256 * 2 };

void CARDFindIcons(const CARDDirEntry* entry, CARDStat* stat) {
    u32 at;
    BOOL palette;
    if ((at = entry->mIconAt) == 0xFFFFFFFF) {
        stat->mBannerFormat = 0;
        stat->mIconFormat = 0;
        stat->mIconSpeed = 0;
        at = 0;
    }
    palette = false;
    switch (entry->mBannerFormat & 3) {
    case kPictureIndexed:
        stat->mBannerAt = at;
        at += kBannerSize;
        stat->mBannerPaletteAt = at;
        at += kPaletteSize;
        break;
    case kPictureColors:
        stat->mBannerAt = at;
        stat->mBannerPaletteAt = 0xFFFFFFFF;
        at += kBannerSize * 2;
        break;
    default:
        stat->mBannerAt = 0xFFFFFFFF;
        stat->mBannerPaletteAt = 0xFFFFFFFF;
        break;
    }
    for (int i = 0; i < kIcons; i++) {
        switch ((entry->mIconFormat >> (2 * i)) & 3) {
        case kPictureIndexed:
            stat->mIconsAt[i] = at;
            at += kIconSize;
            palette = true;
            break;
        case kPictureColors:
            stat->mIconsAt[i] = at;
            at += kIconSize * 2;
            break;
        default:
            stat->mIconsAt[i] = 0xFFFFFFFF;
            break;
        }
    }
    if (palette) {
        stat->mIconPaletteAt = at;
        at += kPaletteSize;
    } else {
        stat->mIconPaletteAt = 0xFFFFFFFF;
    }
    stat->mDataAt = at;
}

s32 CARDGetStatus(s32 slot, s32 number, CARDStat* stat) {
    if (number < 0 || number >= kCardFiles) return kCardFatal;
    CARDControl* card;
    s32 result = CARDGetControl(slot, &card);
    if (result < 0) return result;
    const CARDDirEntry* const entry = &CARDGetDir(card)[number];
    result = CARDMayWrite(entry);
    if (result == kCardNoPermission) result = CARDMayRead(entry);
    if (result >= 0) {
        fn_8000538C(stat->mGameName, entry->mGameName, sizeof(stat->mGameName));
        fn_8000538C(stat->mCompany, entry->mCompany, sizeof(stat->mCompany));
        stat->mLength = entry->mBlocks * card->mSectorSize;
        fn_8000538C(stat->mFileName, entry->mFileName, sizeof(stat->mFileName));
        stat->mTime = entry->mTime;
        stat->mBannerFormat = entry->mBannerFormat;
        stat->mIconAt = entry->mIconAt;
        stat->mIconFormat = entry->mIconFormat;
        stat->mIconSpeed = entry->mIconSpeed;
        stat->mCommentAt = entry->mCommentAt;
        CARDFindIcons(entry, stat);
    }
    return CARDPutControl(card, result);
}

s32 CARDSetStatusAsync(s32 slot, s32 number, const CARDStat* stat, CARDCallback done) {
    if (number < 0 || number >= kCardFiles || (stat->mIconAt != 0xFFFFFFFF && stat->mIconAt >= 0x200) ||
        (stat->mCommentAt != 0xFFFFFFFF && stat->mCommentAt % kCardBlockSize > kCardBlockSize - 64)) {
        return kCardFatal;
    }
    CARDControl* card;
    s32 result = CARDGetControl(slot, &card);
    if (result < 0) return result;
    CARDDirEntry* const entry = &CARDGetDir(card)[number];
    result = CARDMayWrite(entry);
    if (result < 0) return CARDPutControl(card, result);

    entry->mBannerFormat = stat->mBannerFormat;
    entry->mIconAt = stat->mIconAt;
    entry->mIconFormat = stat->mIconFormat;
    entry->mIconSpeed = stat->mIconSpeed;
    entry->mCommentAt = stat->mCommentAt;
    CARDFindIcons(entry, const_cast<CARDStat*>(stat));
    if (entry->mIconAt == 0xFFFFFFFF) entry->mIconSpeed = (entry->mIconSpeed & ~3) | 1;
    entry->mTime = u32(OSGetTime() / TICKS_PER_SECOND);
    result = CARDUpdateDir(slot, done);
    if (result < 0) CARDPutControl(card, result);
    return result;
}

s32 CARDSetStatus(s32 slot, s32 number, const CARDStat* stat) {
    const s32 result = CARDSetStatusAsync(slot, number, stat, CARDSyncCallback);
    if (result < 0) return result;
    return CARDSync(slot);
}
