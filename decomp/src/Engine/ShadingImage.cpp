#include "Engine/ShadingImage.hpp"

#include "Engine/FilterDefaults.hpp"
#include "Engine/ImageBanks.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"
#include "System/Memory.hpp"

static const u16 kNoImage[16] = {0xF81F, 0xF81F, 0xF81F, 0xF81F, 0xF81F, 0xFFFF, 0xFFFF, 0xF81F,
                                 0xF81F, 0xFFFF, 0xFFFF, 0xF81F, 0xF81F, 0xF81F, 0xF81F, 0xF81F};

void fn_7FD2C54C(const ImageHash* image, GXTexObj* texture, GXTlutObj* palette, u16 width, u16 height, u8 format, u32 levels,
                 const ImageFilter* filters, s32 kind, s32 wrapS, s32 wrapT) {
    bool twice;
    void* pixels = fn_7FD40E68(image, &twice);
    if (twice) {
        const s32 shift = 1;
        width <<= shift;
        height <<= shift;
    }
    if (!filters) filters = fn_7FD2BCC4();
    bool missing;
    if (!pixels) {
        LogPrintf("shading_InitializeImage();: *** ERROR: image '%s' not found...\n", fn_7FD410A0(image));
        void* const checker = HeapAlloc(sizeof(kNoImage), 0);
        MemCopy(checker, kNoImage, sizeof(kNoImage));
        pixels = checker;
        width = height = 4;
        format = 4;
        levels = 1;
        missing = true;
    } else {
        missing = false;
    }
    if (format == 9) {
        fn_800352D8(palette, pixels, 2, 256);
        fn_80034E88(texture, static_cast<u8*>(pixels) + 0x200, width, height, format, wrapS, wrapT, 0, 0);
    } else {
        fn_80034C34(texture, pixels, width, height, format, wrapS, wrapT, 0);
    }
    if (levels > 1) {
        f32 bias;
        u8 clamp;
        s32 anisotropy;
        switch (kind) {
            case 5:
                bias = filters[1].mBias;
                clamp = filters[1].mClampBias;
                anisotropy = filters[1].mAnisotropy;
                break;
            default:
                bias = filters[0].mBias;
                clamp = filters[0].mClampBias;
                anisotropy = filters[0].mAnisotropy;
                break;
        }
        fn_80034ED0(texture, 5, 1, 0.0f, f32(levels) - 1.0f, bias, clamp, 0, anisotropy);
    }
    if (missing) fn_80034ED0(texture, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
}
