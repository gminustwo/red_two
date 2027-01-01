// Reading .zip files (zlib, CRC-checked): a release (update.cpp) and a mod (modstore.cpp).
#pragma once
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "runtime.h"

namespace rt::zip {

struct Entry {
    std::string name;  // without the top folder ("red_two.exe", "sub/dir/file")
    u16 method;
    u32 crc;
    u64 compSize, size, localOffset;
};

// The files in it, relative to the top folder they all share, if any ("Red Two/"). false, with the
// reason: not a zip, damaged, packed in a way this can't unpack, or a name that leads outside.
bool list(FILE* f, std::vector<Entry>& out, std::string& err);
// One of them to a file of its own (its folders are made)
bool unpack(FILE* f, const Entry& en, const std::filesystem::path& dest, std::string& err);

FILE* openWrite(const std::filesystem::path& p);
FILE* openRead(const std::filesystem::path& p);

}  // namespace rt::zip
