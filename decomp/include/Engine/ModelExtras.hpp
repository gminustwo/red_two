#pragma once

#include "Engine/ModelPackage.hpp"

// What models can have besides themselves: flat shadows and wire frames. The end of the same file as
// Engine/ModelPackage.

void fn_7FC13C94(ModelHandle handle, u32 width, u32 height, bool r6);          // makes its flat shadow
void fn_7FC13D30(ModelHandle handle, const Mtx34* place);
void fn_7FC13D9C(ModelHandle handle);
s32 ModelDetailBits(f32 depth, f32 radius);
void ModelMakeWireFrame(ModelHandle handle);
void ModelDropWireFrame(ModelHandle handle);
void ModelDrawWireFrame(ModelHandle handle, const Mtx34* place, u32 r5, u8 r6);
