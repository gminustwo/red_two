#pragma once

#include "Engine/Camera.hpp"
#include "Musyx/Sound.hpp"
#include "types.h"

// Where the player hears the sounds from: the camera.
extern SoundListener gListener;
extern Camera gEar;                 // the camera at the last SoundsUpdate
extern bool gListenerCut;           // asked for since the last update
extern bool gListenerStands;        // since the last update the camera has jumped: it has no speed

void ListenerInit();
void ListenerCut();                 // the camera jumps to another place, so that doesn't count as its speed
void ListenerUpdate();
