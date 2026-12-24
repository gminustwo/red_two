#pragma once

#include "types.h"

// (0x7FD7F450 to 0x7FD7F6B8) The camera's flight through the briefing room, from the model files "briefing_room/_rbr_cam0".

void BriefingCameraFind();                  // the files
void BriefingCameraOpen();
void BriefingCameraClose();
void BriefingCameraShow(f32 time);          // seconds
f32 BriefingCameraStart();                  // seconds
f32 BriefingCameraEnd();
