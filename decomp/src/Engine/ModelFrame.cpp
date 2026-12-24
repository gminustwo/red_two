#include "Engine/ModelFrame.hpp"

#include "Engine/FrameMemory.hpp"
#include "Engine/ModelBody.hpp"
#include "Engine/ModelQueue.hpp"
#include "Sdk/GX.hpp"

u32 lbl_800960F8;
u32 lbl_800960FC;

void fn_7FD27DD4(u32, u32 flags) {
    lbl_800960F8 = flags & 1 ? 3 : 2;
    lbl_800960FC = 0xAAAA;
}

void fn_7FD27DFC() {}

void fn_7FD27E00() {
    lbl_800960FC++;
    fn_7FD24234();
    FrameMemoryNext();
    fn_800327C4();
}

void fn_7FD27E34() { fn_7FD268F0(); }

bool fn_7FD27E54(const Vec3* middle, f32 radius) { return FrustumSeesSphere(&lbl_7FE05C54, middle, radius); }

bool fn_7FD27E80(const Vec3* center, const Vec3* axes) { return FrustumSeesBox(&lbl_7FE05C54, center, axes); }

void fn_7FD27EB0(const Mtx44* projection, f32 near, f32 far) { FrustumSet(&lbl_7FE05C54, projection, near, far); }
