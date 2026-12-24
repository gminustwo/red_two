#pragma once

#include "Game/Level.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// (0x7FD688C0 to 0x7FD69240) A model of a cutscene that shows a movie (OBJcutsceneVideoObj), such as an explosion, and one of the
// logos (OBJcutsceneLogoObj).

struct QuadItem;

struct ObjCutsceneVideo : WObject {
    Vec3 mScale;                    // +0x0E0
    QuadItem* mRays;                // +0x0EC
    char mName[0x20];               // +0x0F0: the movie's, the model's without its first three characters
    bool mPlays;                    // +0x110
    bool mLoaded;                   // +0x111: the movie was started, but waits
    bool mOver;                     // +0x112
    s32 mFrames;                    // +0x114: until it is deleted, once it is over
    u8 mAlpha;                      // +0x118
};
CHECK_OFFSETOF(ObjCutsceneVideo, mPlays, 0x110);
CHECK_SIZEOF(ObjCutsceneVideo, 0x11C);

struct ObjCutsceneLogo : WObject {
    Vec3 mScale;                    // +0xE0
    QuadItem* mRays;                // +0xEC
    u32 xf0_;
    u8 mAlpha;                      // +0xF4
};
CHECK_SIZEOF(ObjCutsceneLogo, 0xF8);

WObject* ObjCutsceneVideoNew();
void ObjCutsceneVideoDestroy(ObjCutsceneVideo* video);
ObjCutsceneVideo* ObjCutsceneVideoDelete(ObjCutsceneVideo* video, s16 how);
bool ObjCutsceneVideoInit(ObjCutsceneVideo* video, LevelObject* record);   // true
bool ObjCutsceneVideoSetModel(ObjCutsceneVideo* video, const char* model);          // true
void ObjCutsceneVideoUpdate(ObjCutsceneVideo* video);
void CutsceneVideoDraw(ObjCutsceneVideo* video, s32 pass);
void ObjCutsceneVideoUpdateAsleep(ObjCutsceneVideo* video);
bool ObjCutsceneVideoX44(ObjCutsceneVideo* video);                  // true
void ObjCutsceneVideoMovieEnds();                                   // the movie player calls it
void ObjCutsceneVideoEnd(ObjCutsceneVideo* video);
s32 ObjCutsceneVideoSceneCue(ObjCutsceneVideo* video, u32 r4, u32 cue, u32 value, f32 time);

WObject* ObjCutsceneLogoNew();
void ObjCutsceneLogoDestroy(ObjCutsceneLogo* logo);
ObjCutsceneLogo* ObjCutsceneLogoDelete(ObjCutsceneLogo* logo, s16 how);
bool ObjCutsceneLogoInit(ObjCutsceneLogo* logo, LevelObject* record);    // true
bool ObjCutsceneLogoSetModel(ObjCutsceneLogo* logo, const char* model);             // true
void ObjCutsceneLogoUpdate(ObjCutsceneLogo* logo);
void CutsceneLogoDraw(ObjCutsceneLogo* logo, s32 pass);
void ObjCutsceneLogoUpdateAsleep(ObjCutsceneLogo* logo);
bool ObjCutsceneLogoX44(ObjCutsceneLogo* logo);                     // true
s32 ObjCutsceneLogoSceneCue(ObjCutsceneLogo* logo, u32 r4, u32 cue, u32 value, f32 time);
