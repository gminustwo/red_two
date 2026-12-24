#include "Game/CraftCamera.hpp"
#include "Game/Shuttle.hpp"

// The glow and the flames of the engines, the lights on the hull, and the numbers they are made with.
extern const u32 lbl_8005C838[6];       // the engines' bones, for the glow
extern const u32 lbl_80097BA8[2];       // and for the flames
extern const u32 lbl_7FDC3D04[][8];     // the bones of each kind of light
extern const GlowParams lbl_7FDC3C78;
extern const PlasmaParams lbl_7FDC3C9C;

const u32* ShuttleGlowBones(CraftGlow*) { return lbl_8005C838; }
const u32* ShuttlePlasmaBones(CraftFlames*) { return lbl_80097BA8; }
const u32* ShuttleLightBones(GlowLights*, u32 kind) { return lbl_7FDC3D04[kind]; }

bool ShuttleEffectsInit(Shuttle* craft) {
    fn_7FC3DA7C(&craft->mGlow, craft->mModel, 0x10, false);
    fn_7FC3DB28(&craft->mPlasma, craft);
    GlowLightsOpen(&craft->mLights);
    craft->xa78_ = craft->x6cc_;
    craft->xa7c_ = 0.0f;
    return true;
}

void ShuttleEffectsClose(Shuttle* craft) {
    fn_7FC3DAAC(&craft->mGlow);
    GlowLightsClose(&craft->mLights);
}

void ShuttleEffectsReset(Shuttle* craft) {
    fn_7FC3DB8C(&craft->mPlasma, craft);
    craft->xa78_ = craft->x6cc_;
    craft->xa7c_ = 0.0f;
}

void ShuttleEffectsUpdate(Shuttle* craft) {
    fn_7FC3DBE8(&craft->mPlasma, craft, true);
    if (!InCockpit()) GlowLightsUpdate(&craft->mLights, reinterpret_cast<const WObject*>(craft));
}

void ShuttleEffectsDraw(Shuttle* craft, u32 r4) {
    fn_7FC3DACC(&craft->mGlow, &craft->mPlace, r4);
    fn_7FC3DD88(&craft->mPlasma, &craft->mPlace, r4);
}

const PlasmaParams* ShuttlePlasmaParams(CraftFlames*) { return &lbl_7FDC3C9C; }
const GlowParams* ShuttleGlowParams(CraftGlow*) { return &lbl_7FDC3C78; }
