// A .png in memory to RGBA8 (libpng's simple interface): achievement badges and the mods' pictures.
#pragma once
#include <png.h>

#include <cstdint>
#include <string>
#include <vector>

namespace rt {

inline bool readPng(const std::string& data, uint32_t& w, uint32_t& h, std::vector<uint8_t>& rgba, uint32_t largest = 4096) {
    png_image p{};
    p.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_memory(&p, data.data(), data.size())) return false;
    if (!p.width || !p.height || p.width > largest || p.height > largest) {
        png_image_free(&p);
        return false;
    }
    p.format = PNG_FORMAT_RGBA;
    rgba.resize(PNG_IMAGE_SIZE(p));
    if (!png_image_finish_read(&p, nullptr, rgba.data(), 0, nullptr)) {
        png_image_free(&p);
        return false;
    }
    w = p.width;
    h = p.height;
    return true;
}

}  // namespace rt
