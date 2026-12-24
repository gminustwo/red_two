#pragma once

#include "Engine/MeshDraw.hpp"
#include "Engine/ModelGeometry.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/ModelTextures.hpp"
#include "Engine/TileQueue.hpp"
#include "types.h"

// (0x7FD2768C to 0x7FD27DD4) Draws models without bones, whole or by the parts that TileQueue sorts. src/Engine/ModelPackage.cpp
// has what the game calls.

extern MeshDraw lbl_7FE05C18;

void fn_7FD2768C(StaticModel* model, ModelSkeleton** skeleton, ModelGeometry** geometry, ModelTextures* textures);
void fn_7FD276B0(StaticModel* model, u8 alpha);
void fn_7FD276B8(StaticModel* model, const ModelColor* color);
void fn_7FD276CC(StaticModel* model, const Mtx34* place, bool second, u32 flags, u32 detail);
bool fn_7FD27938(TileModel* tile, TilePart* out, bool second);              // the first part of one of its two halves
bool fn_7FD27984(TileModel* tile, TilePart* out, const TilePart* part);     // the next one
bool fn_7FD279D8(const TilePart* a, const TilePart* b);                     // whether their materials are the same
void fn_7FD27AF0();
void fn_7FD27B00(const TilePart* part, bool fading);                        // sets the material
void fn_7FD27BA8(const TilePart* part, const Mtx34* place, u8 r5, s32 depthTest, u8 alpha);     // draws
bool fn_7FD27CA0(StaticModel* model);
void fn_7FD27D40(StaticModel* model);
f32 fn_7FD27DA0(StaticModel* model);
ModelCorners* fn_7FD27DC4(StaticModel* model);
ModelColor StaticModelColor(StaticModel* model);
