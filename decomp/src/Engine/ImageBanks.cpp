#include "Engine/ImageBanks.hpp"

#include "Sdk/String.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

enum { kNumBanks = 32, kNumWanted = 4 };

void fn_7FD40CF0() {
    MemClear(gImageBanks, sizeof(gImageBanks));
    MemClear(gImagesWanted, sizeof(gImagesWanted));
    lbl_80096238 = 0;
}

u32 fn_7FD40D34(const char* name, const ImageList* list, u8* pixels) {
    u32 i;
    for (i = 0; i < kNumBanks; i++) {
        if (!gImageBanks[i].mUsed) {
            ImageBank* bank = &gImageBanks[i];
            bank->mList = list;
            if (bank->mList->mCount == 0) return 0;
            bank->mPixels = pixels;
            bank->mUsed = true;
            bank->mOwned = 0;
            fn_80053114(bank->mName, name);
            fn_7FD40FDC(bank);
            break;
        }
    }
    return i != kNumBanks ? i + 1 : 0;
}

void fn_7FD40DF8(u32 bank) {
    if (bank == 0 || bank > kNumBanks) return;
    ImageBank* it = &gImageBanks[bank - 1];
    if (it->mOwned) {
        HeapFree(it->mPixels);
        HeapFree(const_cast<ImageList*>(it->mList));
    }
    it->mUsed = false;
}

u8* fn_7FD40E68(const ImageHash* image, bool* twice) {
    *twice = false;
    for (u32 i = 0; i < kNumBanks; i++) {
        const ImageBank* bank = &gImageBanks[i];
        if (bank->mUsed) {
            for (u32 j = 0; j < bank->mList->mCount; j++) {
                if (fn_8005106C(&bank->mList->mItems[j].mHash, image, sizeof(ImageHash)) == 0) {
                    const u32 place = bank->mList->mItems[j].mPlace;
                    if (place & ImageList::kTwice) *twice = true;
                    return bank->mPixels + (place & (ImageList::kTwice - 1));
                }
            }
        }
    }
    return nullptr;
}

void fn_7FD40F38(ImageFound function) { lbl_8009623C = function; }

void fn_7FD40F40(const ImageHash* image) {
    for (s32 i = 0; i < kNumWanted; i++) {
        if (fn_8005106C(&gImagesWanted[i], image, sizeof(ImageHash)) == 0) return;
    }
    MemCopy(&gImagesWanted[lbl_80096238++], image, sizeof(ImageHash));
}

void fn_7FD40FDC(const ImageBank* bank) {
    if (lbl_8009623C) {
        for (u32 i = 0; i < lbl_80096238; i++) {
            for (u32 j = 0; j < bank->mList->mCount; j++) {
                if (fn_8005106C(&bank->mList->mItems[j].mHash, &gImagesWanted[i], sizeof(ImageHash)) == 0) {
                    lbl_8009623C(&gImagesWanted[i], bank->mPixels + bank->mList->mItems[j].mPlace);
                }
            }
        }
    }
}

const char* fn_7FD410A0(const ImageHash* image) {
    static char text[41];
    static const char kDigits[] = "0123456789abcdef";
    for (u32 i = 0; i < 20; i++) {
        text[i * 2] = kDigits[image->mBytes[i] >> 4];
        text[i * 2 + 1] = kDigits[image->mBytes[i] & 15];
    }
    text[40] = '\0';
    return text;
}
