#include "Game/Slave.hpp"

// The glows and the flames of the engines, and the numbers they are made with.
extern const u32 lbl_80097D80[2];           // the engines' bones: the small ones
extern const u32 lbl_8005C850[3];           // and the wide ones
extern const GlowParams lbl_7FDC51C8, lbl_7FDC51EC;
extern const PlasmaParams lbl_7FDC5210, lbl_7FDC5278;

const u32* SlaveGlowBones(CraftGlow*) { return lbl_80097D80; }
const u32* SlaveWideGlowBones(CraftGlow*) { return lbl_8005C850; }
const u32* SlaveFlameBones(CraftFlames*) { return lbl_80097D80; }
const u32* SlaveWideFlameBones(CraftFlames*) { return &lbl_8005C850[1]; }

bool SlaveEffectsInit(Slave* craft) {
    fn_7FC3DA7C(&craft->mGlow, craft->mModel, 12, false);
    fn_7FC3DA7C(&craft->mWideGlow, craft->mModel, 13, false);
    fn_7FC3DB28(&craft->mFlames, craft);
    fn_7FC3DB28(&craft->mWideFlames, craft);
    craft->mWideFlames.x30_ = craft->x6cc_;
    craft->mWideFlames.x34_ = 0.0f;
    return true;
}

void SlaveEffectsClose(Slave* craft) {
    fn_7FC3DAAC(&craft->mGlow);
    fn_7FC3DAAC(&craft->mWideGlow);
}

void SlaveEffectsReset(Slave* craft) {
    fn_7FC3DB8C(&craft->mFlames, craft);
    fn_7FC3DB8C(&craft->mWideFlames, craft);
    craft->mWideFlames.x30_ = craft->x6cc_;
    craft->mWideFlames.x34_ = 0.0f;
}

void SlaveEffectsUpdate(Slave* craft) {
    fn_7FC3DBE8(&craft->mFlames, craft, true);
    fn_7FC3DBE8(&craft->mWideFlames, craft, true);
}

void SlaveEffectsDraw(Slave* craft, u32 r4) {
    fn_7FC3DACC(&craft->mGlow, &craft->mPlace, r4);
    fn_7FC3DACC(&craft->mWideGlow, &craft->mPlace, r4);
    fn_7FC3DD88(&craft->mFlames, &craft->mPlace, r4);
    fn_7FC3DD88(&craft->mWideFlames, &craft->mPlace, r4);
}

const PlasmaParams* SlaveWideFlameParams(CraftFlames*) { return &lbl_7FDC5278; }
const PlasmaParams* SlaveFlameParams(CraftFlames*) { return &lbl_7FDC5210; }
const GlowParams* SlaveWideGlowParams(CraftGlow*) { return &lbl_7FDC51EC; }
const GlowParams* SlaveGlowParams(CraftGlow*) { return &lbl_7FDC51C8; }
