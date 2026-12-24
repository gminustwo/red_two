#include "Engine/Dither.hpp"

#include "Engine/BuiltInPictures.hpp"
#include "Engine/Material.hpp"
#include "Engine/MaterialStages.hpp"
#include "Engine/Math.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/TextureCache.hpp"
#include "Engine/Textures.hpp"

GXTexObj gDitherTexture;
ImageHeader* gDitherImage;

void fn_7FD2AACC() {
    ImageHeader* const image = fn_7FD330A8(0);
    fn_7FD2C894(&gDitherTexture, image, image + 1, 1);
    TextureCache* const cache = fn_7FD33AC4(lbl_80096200);
    fn_7FD40634(cache, &gDitherTexture);
    fn_7FD406C8(cache);
    gDitherImage = image;
}

void fn_7FD2AB48(s32 kind, u32 width) {
    f32 size;
    f32 depth;
    switch (kind) {
        case 0:
            size = 1.0f;
            depth = 1.243486f;
            break;
        case 1:
            size = 1.5f;
            depth = 1.208087f;
            break;
    }
    const f32 repeats = 0.25f * width;
    size *= repeats;
    Mtx34 matrix;
    fn_7FC8FE8C(&matrix, size, size, depth);
    fn_80037898(&matrix, 76, 0);
    fn_7FD408AC(&gDitherTexture);
}

void fn_7FD2ABDC(TevStages* stages) {
    fn_800350DC(&gDitherTexture, fn_7FD408E4(&gDitherTexture), stages->mMap);
    fn_800327D4(stages->mCoord, 0, 0, 0, 0, 76);
    fn_80036AEC(stages->mStage, stages->mCoord, stages->mMap, 255);
    fn_80036848(stages->mStage, 31);
    fn_80036468(stages->mStage, 13, 8, 14, 0);
    fn_8003656C(stages->mStage, 0, 2, 0, 1, 0);
    gTevColorOpSet[stages->mStage] = 1;
    fn_800368B4(stages->mStage, 31);
    gTevAlphaConstSet[stages->mStage] = 1;
    fn_800364E8(stages->mStage, 7, 4, 6, 0);
    fn_8003662C(stages->mStage, 1, 0, 0, 1, 0);
    gTevAlphaOpSet[stages->mStage] = 1;
    fn_7FD2A940(stages, 1, 1, 1);
}
