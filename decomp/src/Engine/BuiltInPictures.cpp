#include "Engine/BuiltInPictures.hpp"

#include "System/Heap.hpp"
#include "System/Memory.hpp"

// The pictures themselves are the game's art and not kept here: 4 by 4 and 32 by 32.
extern const ImageHeader lbl_7FDD8E10;
extern const ImageHeader lbl_7FDD8E70;

ImageHeader* fn_7FD330A8(s32 which) {
    const ImageHeader* image;
    ImageHeader* copy;
    u32 size;       // the game leaves it unset for a picture it does not have
    switch (which) {
    case 0:
        image = &lbl_7FDD8E10;
        size = 0x60;
        break;
    case 1:
        image = &lbl_7FDD8E70;
        size = 0x820;
        break;
    default: image = nullptr; break;
    }
    copy = static_cast<ImageHeader*>(HeapAlloc(size, 0));
    MemCopy(copy, image, size);
    return copy;
}
