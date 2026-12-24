#include "Game/AudioFade.hpp"

#include "Sdk/Audio.hpp"

f32 gStreamFadeTime;
f32 gStreamVolumeTo;
f32 gStreamVolume;
bool gStreamFades;

void StreamFadeUpdate(f32 dt) {
    if (!gStreamFades) return;
    if (gStreamVolumeTo == gStreamVolume) return;
    if (0.0f != gStreamFadeTime) {
        if (gStreamVolume < gStreamVolumeTo) {
            gStreamVolume += dt / gStreamFadeTime;
            if (gStreamVolume > gStreamVolumeTo) gStreamVolume = gStreamVolumeTo;
        } else {
            gStreamVolume -= dt / gStreamFadeTime;
            if (gStreamVolume < gStreamVolumeTo) gStreamVolume = gStreamVolumeTo;
        }
    } else {
        gStreamVolume = gStreamVolumeTo;
    }
    AISetStreamVolLeft(255.0f * gStreamVolume);
    AISetStreamVolRight(255.0f * gStreamVolume);
}
