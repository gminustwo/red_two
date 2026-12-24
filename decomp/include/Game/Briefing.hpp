#pragma once

#include "Engine/Camera.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// (0x7FD7F6B8 to 0x7FD820FF) The briefing room, where a mission is picked or bought: two rows of them, 13 places each.

struct BriefingMission {
    enum { kNone, kLocked, kForSale, kOpen };

    s32 mState;
    u8 mMission;                    // +0x04: 0xFF for none
    u8 mPrice;                      // +0x05: points
    u8 x06_;                        // the places that have a mission, counted
};
CHECK_SIZEOF(BriefingMission, 8);

// How the room is lit: the ambient light and the sun.
struct BriefingLight {
    GXColor mColors[2];
    f32 mPitch;                     // +0x08: where the sun stands, degrees
    f32 mHeading;
};
CHECK_SIZEOF(BriefingLight, 0x10);

const u16* BriefingText(s32 number);                        // one of 15: headings, prices, what is unlocked
void BriefingSetMissions(u32 open, u32 forSale);            // from the pilot's record
void BriefingGetMissions(u32* open, u32* forSale);
void BriefingOpen();
void BriefingClose();
void BriefingShowPrice();
// Where a mission begins: its part, and what comes before it with its hangar and the craft picked for it. Tatooine and
// the Death Star's go by the time of day. Any of the pointers may be null.
s32 BriefingFirstPart(s32 mission, s32* step, s32* hangar, s32* choice);
void BriefingUpdate(f32 dt, Camera* camera);
void BriefingDraw(Camera* camera, bool begin);              // before and after the room's objects
void BriefingLightMix(BriefingLight* out, const BriefingLight* from, const BriefingLight* to, f32 part);
const GXColor* BriefingGetLight(Vec3* toSun);               // for LevelRenderer: the ambient light, then the sun's; toSun may be null
