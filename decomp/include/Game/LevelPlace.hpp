#pragma once

#include "Engine/Placement.hpp"

// Where a level object is, and back.
void fn_7FC22824(Placement* out, const LevelObject* object);        // at scale 1
void fn_7FC228B0(Mtx34* out, const LevelObject* object);
void fn_7FC22910(LevelObject* object, const Mtx34* m);              // moves it there
