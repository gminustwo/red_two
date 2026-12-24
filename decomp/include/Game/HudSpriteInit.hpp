#pragma once

#include "Engine/Renderer.hpp"
#include "Game/HudSprite.hpp"
#include "Game/Packages.hpp"
#include "Sdk/GX.hpp"
#include "System/Heap.hpp"

// How the file of the sights sets up its pictures: the bodies of HudSprite.hpp's fn_7FC6910C and fn_7FC69254, which the
// functions of that file have expanded in themselves.


// The console's texture format for each of an image's (0x8005CB88)
const u16 kImageFormats[14] = {0, 2, 1, 3, 8, 9, 10, 5, 4, 5, 6, 6, 14, 0};

inline void HudSpriteInit(HudSprite* sprite, void* data, bool blend, u32 wrap) {
    ImageHeader* image = static_cast<ImageHeader*>(data);
    sprite->mImage = image;
    sprite->mColor.r = sprite->mColor.g = sprite->mColor.b = sprite->mColor.a = 255;
    const s32 format = kImageFormats[u8(image->mFormat)];
    sprite->mFlags = blend ? 0 : HudSprite::kOpaque;
    if (u16(format - 8) <= 2)                   // with a palette
        fn_80034E88(&sprite->mTexture, image + 1, image->mWidth, image->mHeight, format, wrap, wrap,
                    image->mMipmaps & 1 ? true : false, 0);
    else
        fn_80034C34(&sprite->mTexture, image + 1, image->mWidth, image->mHeight, format, wrap, wrap,
                    image->mMipmaps & 1 ? true : false);
    if (image->mMipmaps & 1) fn_80034ED0(&sprite->mTexture, 1, 1, 0.0f, image->mMaxLod, 0.0f, 1, 1, 0);
}

// The flat screen, the body of fn_7FC69444.
inline void HudScreenStart() {
    Mtx44 m;
    fn_8003785C(0x3C);
    fn_8002FF74(&m, 1.0f, -1.0f, -1.0f, 1.0f, 0.0f, 1.0f);
    fn_8003761C(&m, 1);
}

inline void HudSpriteDrop(HudSprite* sprite) {
    fn_7FD34584(lbl_80096200, &sprite->mTexture);
    if (!(sprite->mFlags & HudSprite::kKeepPixels)) HeapFree(sprite->mImage);
}
