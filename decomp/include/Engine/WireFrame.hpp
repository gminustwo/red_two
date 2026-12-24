#pragma once

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "types.h"

// (0x7FD42B48 to 0x7FD430EB) A model as lines, as on the targeting screen: the outlines of the polygons it collides with.

struct WireFrame {
    void* mList;            // the graphics chip's commands
    u32 mSize;
};

void WireFrameSetup();                                              // once at the start: how the lines look
WireFrame* WireFrameCreate(ModelCollision* collision);              // opkgWireFrame_Create; may fail
void WireFrameFree(WireFrame* frame);                               // frees it
void WireFrameDraw(WireFrame* frame, const Mtx34* place, const ModelColor* color, u32 width, u8 placed);  // draws it;
                                                                // width in 6ths of a pixel; placed: place is to the camera
void WireFrameDrawParts(ModelCollision* collision, s32 which);      // the lines of one of the file's lists of parts
void WireFrameDrawNode(ModelCollision* collision, ModelShapeNode* node);
void WireFrameDrawPolygons(const ModelPolygonList* polygons, const Vec3* points);
