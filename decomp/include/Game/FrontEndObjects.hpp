#pragma once

#include "Game/FrontEnd.hpp"
#include "types.h"

// (0x7FD797C4 to 0x7FD7AE03) The menus' objects: OBJfrontend and the classes derived from it, OBJfrontendMedal, OBJfrontendFlashy
// (FrontEndPageObject, what the texts hang on), OBJfrontendRebelSymbolMenu (FrontEndIconObject) and OBJfrontendHelmet.

struct Material;

// One of the medals: it grows and turns until it is hidden again.
struct FrontEndMedal : FrontEndModel {
    f32 mSize;                      // +0xE4: 0 to 1
    u8 mWanted;                     // +0xE8
};
CHECK_SIZEOF(FrontEndMedal, 0xEC);

// The helmet in the ring of letters.
struct FrontEndHelmet : FrontEndModel {
    f32 mSize;                      // +0xE4: what its scale goes to
    u8 mPage;                       // +0xE8
};
CHECK_SIZEOF(FrontEndHelmet, 0xEC);

extern const char* const lbl_7FDE6148[31];                  // the models of all kinds
extern const GXColor lbl_80061470[5];

void FrontEndModelSetUp(FrontEndModel* object, s32 kind);
void FrontEndModelDestroy(FrontEndModel* object);
FrontEndModel* FrontEndModelDelete(FrontEndModel* object, s16 how);
void FrontEndModelUpdate(FrontEndModel* object);
void FrontEndModelDraw(FrontEndModel* object, s32 pass);

void FrontEndMedalSetUp(FrontEndMedal* medal, s32 kind);
void FrontEndMedalUpdate(FrontEndMedal* medal);
void FrontEndMedalDraw(FrontEndMedal* medal, s32 pass);
FrontEndMedal* FrontEndMedalDelete(FrontEndMedal* medal, s16 how);

void FrontEndPageSetUp(FrontEndPageObject* page, s32 kind);     // counts from 0 for kind 5
void FrontEndPageUpdate(FrontEndPageObject* page);
void FrontEndPageDraw(FrontEndPageObject* page, s32 pass);
FrontEndPageObject* FrontEndPageDelete(FrontEndPageObject* page, s16 how);

void FrontEndSymbolSetUp(FrontEndIconObject* symbol, s32 kind);
void FrontEndSymbolUpdate(FrontEndIconObject* symbol);
void FrontEndSymbolDraw(FrontEndIconObject* symbol, s32 pass);
void FrontEndSymbolMoveTo(FrontEndIconObject* symbol, f32 x, f32 y);    // a place on the screen
FrontEndIconObject* FrontEndSymbolDelete(FrontEndIconObject* symbol, s16 how);

void FrontEndHelmetSetUp(FrontEndHelmet* helmet, s32 kind);
void FrontEndHelmetUpdate(FrontEndHelmet* helmet);
void FrontEndHelmetDraw(FrontEndHelmet* helmet, s32 pass);
FrontEndHelmet* FrontEndHelmetDelete(FrontEndHelmet* helmet, s16 how);
