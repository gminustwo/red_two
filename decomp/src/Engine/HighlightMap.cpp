#include "Engine/HighlightMap.hpp"

#include "Engine/TextureCache.hpp"
#include "Engine/Textures.hpp"
#include "Game/Packages.hpp"
#include "System/Heap.hpp"

HighlightMap* fn_7FD3DEB0(const char* name) {
    HighlightMap* map = static_cast<HighlightMap*>(HeapAlloc(sizeof(HighlightMap), 0));
    const ImageHeader* image = static_cast<ImageHeader*>(fn_7FD5A8A4("envHilite", nullptr));
    if (image) {
        fn_7FD2C894(&map->mOwn, image, image + 1, 0);
        map->mTexture = &map->mOwn;
    } else {
        map->mTexture = TextureLoad(name, 0);
    }
    return map;
}

void fn_7FD3DF3C(HighlightMap* map) {
    if (map) {
        if (map->mTexture != &map->mOwn) HeapFree(map->mTexture);
        HeapFree(map);
    }
}

void fn_7FD3DF84(HighlightMap* map) { fn_7FD408AC(map->mTexture); }
