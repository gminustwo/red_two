#pragma once

#include "Game/WObject.hpp"
#include "types.h"

struct ScriptContext;

// The runner of the levels' scripts. The larger actions are in ScriptActions.hpp.

// A script is a list of triggers. Behind each are its conditions and then its actions, and behind the last a trigger
// without either.
struct ScriptTrigger {
    bool mEnabled;
    u8 mNumConditions;
    u8 mNumActions;
    u8 x03_;
    u16 mSize;              // +0x04: words of the conditions and actions
};
CHECK_SIZEOF(ScriptTrigger, 0x6);

// Runs a script. Triggers whose conditions hold run their actions; again: whether they may do so again later. b is the level
// object that the script belongs to (a ScriptContext), a goes to the actions, which don't use it.
bool ScriptRun(void* script, bool again, void* a, void* b);
void fn_7FC96A1C(void* script, bool again, void* a, ObjectId id);   // for the level object that an object was made from
bool fn_7FC96AB8(void* script, u8 again, void* object);     // has a script run once a frame; false if there are too many
void ScriptRunPerFrame();
void fn_7FC96B78();              // forgets the scripts that run once a frame

// Up to max objects, or level objects, that a target number stands for, or if it is none, the context. Returns how many.
s32 fn_7FC96B84(ObjectId* out, s32 max, u16 target, const ScriptContext* context);
s32 fn_7FC96CFC(ObjectId* out, s32 max, u32 number, s32 count);      // adds the objects made from a level object behind the first count
s32 fn_7FC96C0C(LevelObject** out, s32 max, u16 target, const ScriptContext* context);
