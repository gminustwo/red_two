#include "zip_file.h"

#include <zlib.h>

#include <algorithm>

namespace fs = std::filesystem;

namespace rt::zip {
namespace {

#ifdef _WIN32
int seek(FILE* f, s64 at, int from) { return _fseeki64(f, at, from); }
s64 tell(FILE* f) { return _ftelli64(f); }
#else
int seek(FILE* f, s64 at, int from) { return fseeko(f, off_t(at), from); }
s64 tell(FILE* f) { return s64(ftello(f)); }
#endif

std::string text(const fs::path& p) {
    const std::u8string s = p.u8string();
    return std::string(s.begin(), s.end());
}

u16 le16(const u8* p) { return u16(p[0] | p[1] << 8); }
u32 le32(const u8* p) { return u32(p[0]) | u32(p[1]) << 8 | u32(p[2]) << 16 | u32(p[3]) << 24; }

}  // namespace

bool list(FILE* f, std::vector<Entry>& out, std::string& err) {
    if (seek(f, 0, SEEK_END) != 0) return false;
    const s64 fileSize = tell(f);
    const s64 tail = std::min<s64>(fileSize, 65536 + 22);
    std::vector<u8> t(static_cast<size_t>(tail));
    seek(f, fileSize - tail, SEEK_SET);
    if (fread(t.data(), 1, t.size(), f) != t.size()) return false;
    s64 eocd = -1;
    for (s64 i = tail - 22; i >= 0; i--)
        if (le32(&t[size_t(i)]) == 0x06054b50) {
            eocd = i;
            break;
        }
    if (eocd < 0) {
        err = "the download is not a zip file";
        return false;
    }
    const u8* e = &t[size_t(eocd)];
    const u32 count = le16(e + 10), cdSize = le32(e + 12), cdOffset = le32(e + 16);
    if (s64(cdOffset) + cdSize > fileSize) {
        err = "the zip's directory is damaged";
        return false;
    }
    std::vector<u8> cd(cdSize);
    seek(f, cdOffset, SEEK_SET);
    if (fread(cd.data(), 1, cd.size(), f) != cd.size()) return false;
    std::vector<Entry> all;
    for (size_t p = 0, i = 0; i < count; i++) {
        if (p + 46 > cd.size() || le32(&cd[p]) != 0x02014b50) {
            err = "the zip's directory is damaged";
            return false;
        }
        Entry en;
        en.method = le16(&cd[p + 10]);
        en.crc = le32(&cd[p + 16]);
        en.compSize = le32(&cd[p + 20]);
        en.size = le32(&cd[p + 24]);
        const u16 nameLen = le16(&cd[p + 28]), extraLen = le16(&cd[p + 30]), commentLen = le16(&cd[p + 32]);
        en.localOffset = le32(&cd[p + 42]);
        if (p + 46 + nameLen > cd.size()) return false;
        en.name.assign(reinterpret_cast<const char*>(&cd[p + 46]), nameLen);
        for (char& c : en.name)
            if (c == '\\') c = '/';
        p += 46 + nameLen + extraLen + commentLen;
        all.push_back(std::move(en));
    }
    // the top folder ("Red Two/") they all share
    std::string top;
    if (!all.empty()) {
        const size_t slash = all[0].name.find('/');
        if (slash != std::string::npos) top = all[0].name.substr(0, slash + 1);
        for (const Entry& en : all)
            if (en.name.compare(0, top.size(), top) != 0) top.clear();
    }
    for (Entry& en : all) {
        en.name.erase(0, top.size());
        if (en.name.empty() || en.name.back() == '/') continue;  // folders
        if (en.name.find("..") != std::string::npos || en.name[0] == '/' || en.name.find(':') != std::string::npos) {
            err = "the zip holds a path outside the program's folder";
            return false;
        }
        if (en.method != 0 && en.method != 8) {
            err = "the zip uses a compression Red Two cannot unpack";
            return false;
        }
        out.push_back(std::move(en));
    }
    if (out.empty()) err = "the zip is empty";
    return !out.empty();
}

bool unpack(FILE* f, const Entry& en, const fs::path& dest, std::string& err) {
    u8 lh[30];
    seek(f, s64(en.localOffset), SEEK_SET);
    if (fread(lh, 1, 30, f) != 30 || le32(lh) != 0x04034b50) {
        err = "the zip is damaged";
        return false;
    }
    seek(f, s64(en.localOffset + 30 + le16(lh + 26) + le16(lh + 28)), SEEK_SET);
    std::error_code ec;
    fs::create_directories(dest.parent_path(), ec);
    FILE* out = openWrite(dest);
    if (!out) {
        err = "cannot write " + text(dest);
        return false;
    }
    std::vector<u8> in(1 << 20), buf(1 << 20);
    u64 left = en.compSize, written = 0;
    uLong crc = crc32(0, nullptr, 0);
    bool ok = true;
    if (en.method == 0) {
        while (left && ok) {
            const size_t n = fread(in.data(), 1, size_t(std::min<u64>(left, in.size())), f);
            if (!n) ok = false;
            left -= n;
            crc = crc32(crc, in.data(), uInt(n));
            ok = ok && fwrite(in.data(), 1, n, out) == n;
        }
    } else {
        z_stream z{};
        ok = inflateInit2(&z, -15) == Z_OK;
        int rc = Z_OK;
        while (ok && rc != Z_STREAM_END) {
            if (!z.avail_in) {
                const size_t n = fread(in.data(), 1, size_t(std::min<u64>(left, in.size())), f);
                if (!n) {
                    ok = false;
                    break;
                }
                left -= n;
                z.next_in = in.data();
                z.avail_in = uInt(n);
            }
            z.next_out = buf.data();
            z.avail_out = uInt(buf.size());
            rc = inflate(&z, Z_NO_FLUSH);
            if (rc != Z_OK && rc != Z_STREAM_END) {
                ok = false;
                break;
            }
            const size_t made = buf.size() - z.avail_out;
            crc = crc32(crc, buf.data(), uInt(made));
            if ((written += made) > en.size) {  // (more than it said)
                ok = false;
                break;
            }
            ok = fwrite(buf.data(), 1, made, out) == made;
        }
        inflateEnd(&z);
    }
    if (fclose(out) != 0) ok = false;
    if (ok && crc != en.crc) ok = false;
    if (!ok && err.empty()) err = "unpacking " + en.name + " failed";
    return ok;
}

FILE* openWrite(const fs::path& p) {
#ifdef _WIN32
    return _wfopen(p.c_str(), L"wb");
#else
    return fopen(p.c_str(), "wb");
#endif
}

FILE* openRead(const fs::path& p) {
#ifdef _WIN32
    return _wfopen(p.c_str(), L"rb");
#else
    return fopen(p.c_str(), "rb");
#endif
}

}  // namespace rt::zip
