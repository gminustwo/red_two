#include "Game/Listener.hpp"

bool gListenerCut;
bool gListenerStands;

static const Vec3 kListenerPos = {0.0f, 0.0f, 0.0f};
static const Vec3 kListenerHeading = {0.0f, 0.0f, 1.0f};
static const Vec3 kListenerUp = {0.0f, 1.0f, 0.0f};
static const Vec3 kNoSpeed = {0.0f, 0.0f, 0.0f};

void ListenerInit() {
    sndAddListener(&gListener, &kListenerPos, &kListenerPos, &kListenerHeading, &kListenerUp, 15.0f, 15.0f, 2500.0f, 30.0f, 1,
                   127, nullptr);
    gListenerCut = gListenerStands = true;
}

void ListenerCut() { gListenerCut = true; }

void ListenerUpdate() {
    gListenerStands = gListenerCut;
    gListenerCut = false;
    sndUpdateListener(&gListener, &gEar.mPlace.mPos, gListenerStands ? &kNoSpeed : &gEar.mPlace.x30_, &gEar.mPlace.mAxis.z,
                      &gEar.mPlace.mAxis.y, 127, nullptr);
}
