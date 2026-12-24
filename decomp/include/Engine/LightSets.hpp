#pragma once

#include "Engine/Vec.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

struct Renderer;
struct SpecularMap;

// A set of lights that things are drawn with, such as the one of a mission. Its lights are PointLights that name it.
struct LevelLights {
    enum { kSpecular = 1 };             // of mFlags: has a specular map

    u32 mId;                            // one bit
    u32 mFlags;                         // +0x04
    GXColor mAmbient;                   // +0x08
    SpecularMap* mSpecular;             // +0x0C: or null
    Vec3 mToSun;                        // +0x10: or from it
    Vec3 x1c_;                          // the same as the camera sees it
    const char* mName;                  // +0x28
};
CHECK_SIZEOF(LevelLights, 0x2C);
extern LevelLights* lbl_800961A0;       // the one in use
extern u32 lbl_8009619C;                // its mId

void fn_7FD2DC14();                                                                     // none yet
u32 fn_7FD2DC70(const char* name, const GXColor* ambient, u32 flags, u8 keepTexture);   // a new set: its mId, or 0
void fn_7FD2DD94(Renderer* renderer);                       // each frame: where the suns are, and the specular maps
void fn_7FD2DED4(u32 lights);                               // the set to draw with, by its mId
void fn_7FD2DF2C(u32 lights, const GXColor* ambient);
void* fn_7FD2DF70(u8* isFirst);                             // the specular map to draw with: the first set's if it has none
GXTexObj* fn_7FD2DFC4();                                    // the first set's
