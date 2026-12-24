#include "Engine/Textures.hpp"

#include "Engine/TextureCache.hpp"
#include "System/Heap.hpp"
#include "System/Resource.hpp"
#include "System/ResourceRead.hpp"

GXTexObj* TextureLoad(const char* name, s32 wrap) {
    void* pixels;
    u32 size;
    ImageHeader* image = static_cast<ImageHeader*>(HeapAlloc(sizeof(ImageHeader), 0));
    ResourceReadPart(name, image, 0, sizeof(ImageHeader));
    size = ResourceSize(name);
    GXTexObj* texture = static_cast<GXTexObj*>(HeapAlloc(size, 0));
    pixels = texture + 1;
    ResourceReadPart(name, pixels, sizeof(ImageHeader), size - sizeof(ImageHeader));
    fn_7FD2C894(texture, image, pixels, wrap);
    HeapFree(image);
    return texture;
}

static inline Resource* OpenFile(const char* name) {
    Resource* const resource = gsysLoadResource(name, nullptr, 0, ResourceAnyFile());
    return resource;
}

void* FileLoad(const char* name, u32* size) {
    void* data;
    u32 length;
    Resource* resource = OpenFile(name);
    length = gsysGetResourceLength(resource, false);
    data = HeapAlloc(length, 0);
    gsysGetData(resource, 0, length, data, nullptr);
    gsysUnloadResource(resource, nullptr);
    if (size) *size = length;
    return data;
}

// The converter's numbers for formats, as the chip's.
void fn_7FD2C894(GXTexObj* texture, const ImageHeader* image, const void* pixels, s32 wrap) {
    s32 format;
    switch (image->mFormat) {
        case 12: format = 14; break;
        case 2: format = 1; break;
        case 3: format = 3; break;
        case 10:
        case 11: format = 6; break;
        case 8: format = 4; break;
        case 9: format = 5; break;
        case 0: format = 0; break;
        case 1: format = 2; break;
    }
    fn_80034C34(texture, const_cast<void*>(pixels), image->mWidth, image->mHeight, format, wrap, wrap, 0);
    fn_80034ED0(texture, 5, 1, 0.0f, f32(image->mMaxLod) - 1.0f, 0.0f, 1, 0, 0);
}

void TextureFree(GXTexObj* texture) {
    if (texture) {
        fn_7FD40994(texture);
        HeapFree(texture);
    }
}
