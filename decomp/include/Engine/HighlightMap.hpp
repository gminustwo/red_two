#pragma once

#include "Sdk/GX.hpp"

// (0x7FD3DEB0 to 0x7FD3DFA7) The picture of highlights that shiny materials reflect.

struct HighlightMap {
    GXTexObj* mTexture;             // the next field, or one from a file
    GXTexObj mOwn;
};
CHECK_OFFSETOF(HighlightMap, mOwn, 0x4);

HighlightMap* fn_7FD3DEB0(const char* name);        // the mission's own "envHilite" if it is loaded, else the file
void fn_7FD3DF3C(HighlightMap* map);
void fn_7FD3DF84(HighlightMap* map);                // sends it to the chip's memory
