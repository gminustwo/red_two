#include "Game/Rudi.hpp"

#include "Game/EngineGlow.hpp"

// The glow and the flames of the engines.
struct RudiPlasma {                // a PlasmaParams, all of it in numbers
    u32 x00_;
    f32 x04_[11];
    u32 x30_;               // two numbers of 16 bits, a guess
    u32 x34_[4];            // colors
};
CHECK_SIZEOF(RudiPlasma, 0x44);

const GlowParams kRudiGlow = {6, 0.1f, 0.45f, 0.0125f, 190, 130, 1.6f, 0.8f, false, 0.0f};
const RudiPlasma kRudiPlasma = {2,
                                {0.45f, 1.9f, 0.125f, 0.1f, 2.0f, 1.0f, 0.5f, 0.9f, 8.0f, 1.7f, 0.1f},
                                0x000A004B,
                                {0x03C89BC8, 0xFF6464C8, 0xFF286496, 0xFF284696}};
const u32 kRudiGlowBones[4] = {0xD, 0xE, 0xF, 0x10};
const u32 kRudiPlasmaBones[2] = {0xE, 0x11};

const u32* RudiGlowBones(CraftGlow*) { return kRudiGlowBones; }
const u32* RudiPlasmaBones(CraftPlasma*) { return kRudiPlasmaBones; }

bool RudiEffectsInit(Rudi* craft) {
    fn_7FC3DA7C(&craft->mGlow, craft->mModel, 0x10, false);
    fn_7FC3DB28(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
    return true;
}

void RudiEffectsClose(Rudi* craft) { fn_7FC3DAAC(&craft->mGlow); }

void RudiEffectsReset(Rudi* craft) {
    fn_7FC3DB8C(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
}

void RudiEffectsUpdate(Rudi* craft) { fn_7FC3DBE8(&craft->mPlasma, craft, true); }

void RudiEffectsDraw(Rudi* craft, u32 r4) {
    fn_7FC3DACC(&craft->mGlow, &craft->mPlace, r4);
    fn_7FC3DD88(&craft->mPlasma, &craft->mPlace, r4);
}

const PlasmaParams* RudiPlasmaParams(CraftPlasma*) {
    return reinterpret_cast<const PlasmaParams*>(&kRudiPlasma);
}
const GlowParams* RudiGlowParams(CraftGlow*) { return &kRudiGlow; }
