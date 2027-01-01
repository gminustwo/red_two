// The player's mods and the list on the site: see modstore.h.
//
// The list is GitHub Pages' catalog.json (github.com/gminustwo/mods makes it): {"format": 1, "mods":
// [{id, name, author, kind, version, date, about, url, size, sha256, thumb, page}]}, its addresses
// relative to its own. A download goes to mods\.<id>.zip, is checked against the list's size and
// SHA-256 and unpacked to mods\.<id>\; only then does that folder take the mod's place.
#include "modstore.h"

#include <aurora/imgui.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <condition_variable>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <functional>
#include <mutex>
#include <thread>

#include "http.h"
#include "mods.h"
#include "png_read.h"
#include "settings.h"
#include "sha256.h"
#include "update.h"
#include "zip_file.h"

namespace fs = std::filesystem;

namespace rt::modstore {
namespace {

constexpr u64 kLargestList = 4 << 20, kLargestPicture = 2 << 20, kLargestMod = 1u << 30, kLargestInside = u64(4) << 30;
#ifdef _WIN32
constexpr char kSep = '\\';
#else
constexpr char kSep = '/';
#endif

fs::path pathOf(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }
std::string textOf(const fs::path& p) {
    const std::u8string s = p.u8string();
    return std::string(s.begin(), s.end());
}
bool automated() { return envFlag("R2_BACKGROUND") || envFlag("R2_HEADLESS") || getenv("R2_INPUT"); }
std::string userAgent() { return std::string("RedTwo/") + update::version(); }
std::string listUrl() {
    const char* e = getenv("R2_MODS_LIST");
    return e && *e ? e : std::string(kSite) + "catalog.json";
}

// small letters, digits and single hyphens, as the site has them: also a folder's name, so nothing
// outside the mods' folder is ever written or deleted
bool isId(const std::string& s) {
    if (s.empty() || s.size() > 40 || s.front() == '-' || s.back() == '-') return false;
    for (size_t i = 0; i < s.size(); i++) {
        const char c = s[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || (c == '-' && s[i - 1] != '-'))) return false;
    }
    return true;
}

std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && isspace(u8(s[a]))) a++;
    while (b > a && isspace(u8(s[b - 1]))) b--;
    return s.substr(a, b - a);
}
std::string lower(std::string s) {
    for (char& c : s) c = char(tolower(u8(c)));
    return s;
}
std::vector<std::string> split(const std::string& s) {
    std::vector<std::string> out;
    for (size_t at = 0; at <= s.size();) {
        const size_t end = std::min(s.find(',', at), s.size());
        if (const std::string t = trim(s.substr(at, end - at)); !t.empty()) out.push_back(t);
        at = end + 1;
    }
    return out;
}
// one line for the menu: no line breaks or other control characters, not too long
std::string line(std::string s, size_t most) {
    for (char& c : s)
        if (u8(c) < 0x20 || c == 0x7F) c = ' ';
    if (s.size() > most) {
        s.resize(most);
        while (!s.empty() && (u8(s.back()) & 0xC0) == 0x80) s.pop_back();  // (not half a letter)
        if (!s.empty() && u8(s.back()) >= 0xC0) s.pop_back();
    }
    return trim(s);
}

std::string readFile(const fs::path& p, u64 largest) {
    std::string out;
    if (FILE* f = zip::openRead(p)) {
        char buf[65536];
        for (size_t n; (n = fread(buf, 1, sizeof buf, f)) > 0 && out.size() <= largest;) out.append(buf, n);
        fclose(f);
    }
    if (out.size() > largest) out.clear();
    return out;
}

// codes.ini, codes_GSWP64.ini: the release it is for, "" for any other file
std::string codesFor(const std::string& name) {
    const std::string n = lower(name);
    if (n == "codes.ini") return "GSWE64";
    for (const ReleaseInfo& r : kReleases)
        if (n == lower(std::string("codes_") + r.id + ".ini")) return r.id;
    return {};
}

// ---------------------------------------------------------------------------------------
// the mods that are here
// ---------------------------------------------------------------------------------------
std::vector<Mod> s_mods;

// a mod's folder (named by its id); false, with the reason: it isn't one
bool readMod(const fs::path& folder, const std::string& id, Mod& m, std::string& why) {
    std::string ini = readFile(folder / "mod.ini", 64 << 10);
    if (ini.compare(0, 3, "\xEF\xBB\xBF") == 0) ini.erase(0, 3);
    if (ini.empty()) {
        why = "it has no mod.ini";
        return false;
    }
    bool mod = false;
    for (size_t at = 0; at < ini.size();) {
        const size_t end = std::min(ini.find('\n', at), ini.size());
        const std::string l = trim(ini.substr(at, end - at));
        at = end + 1;
        if (l.empty() || l[0] == ';' || l[0] == '#') continue;
        if (l[0] == '[') {
            mod = lower(l) == "[mod]";
            continue;
        }
        const size_t eq = l.find('=');
        if (!mod || eq == std::string::npos) continue;
        const std::string key = lower(trim(l.substr(0, eq))), value = trim(l.substr(eq + 1));
        if (key == "id") m.id = value;
        else if (key == "name") m.name = line(value, 60);
        else if (key == "author") m.author = line(value, 60);
        else if (key == "version") m.version = line(value, 12);
        else if (key == "kind") m.kind = lower(line(value, 20));
        else if (key == "about") m.about = line(value, 120);
        else if (key == "not_with") m.notWith = split(value);
        else if (key == "text" && m.text.size() < 4000) m.text += (m.text.empty() ? "" : "\n") + line(value, 1500);
    }
    if (m.id.empty()) m.id = id;
    if (m.id != id) {
        why = "its mod.ini says that it is \"" + line(m.id, 40) + "\"";
        return false;
    }
    if (m.name.empty()) m.name = id;
    std::error_code ec;
    m.textures = fs::is_directory(folder / "textures", ec);
    for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec))
        if (const std::string file = textOf(it->path().filename()); !codesFor(file).empty()) m.codes[codesFor(file)] = file;
    if (!m.textures && m.codes.empty()) {
        why = "it has neither textures nor codes";
        return false;
    }
    m.dir = textOf(folder) + kSep;
    return true;
}

std::vector<std::string> onList() { return split(settings::get().modsOn); }
bool has(const std::vector<std::string>& l, const std::string& s) { return std::find(l.begin(), l.end(), s) != l.end(); }

void scan() {
    s_mods.clear();
    const std::string root = dir();
    if (root.empty()) return;
    const std::vector<std::string> on = onList();
    std::error_code ec;
    for (fs::directory_iterator it(pathOf(root), ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        const std::string id = textOf(it->path().filename());
        if (!it->is_directory(e2) || id.empty() || id[0] == '.') continue;
        Mod m;
        std::string why;
        if (!isId(id)) why = "a mod's folder has small letters, digits and single hyphens in its name";
        else readMod(it->path(), id, m, why);
        if (!why.empty()) {
            logf("mods", "mods%c%s is not a mod: %s", kSep, id.c_str(), why.c_str());
            continue;
        }
        m.on = has(on, id);
        s_mods.push_back(std::move(m));
    }
    std::sort(s_mods.begin(), s_mods.end(), [](const Mod& a, const Mod& b) { return lower(a.name) < lower(b.name); });
}

// the textures and codes of those that are on, now
void apply() {
    std::vector<std::pair<std::string, std::string>> textures;
    std::vector<mods::ModCodes> codes;
    const std::string disc = currentGameId();
    for (const Mod& m : s_mods) {
        if (!m.on) continue;
        if (m.textures) textures.emplace_back(m.id, m.dir + "textures");
        const auto file = m.codes.find(disc);
        if (!*regionId() || file == m.codes.end()) continue;  // (the launcher: no codes before the game)
        mods::ModCodes c;
        c.mod = m.id;
        mods::parseCodeIni(readFile(pathOf(m.dir) / pathOf(file->second), 1 << 20), c.codes);
        for (mods::Code& one : c.codes) {
            one.enabled = true;
            if (!one.supported) logf("mods", "%s: its code '%s' cannot run here: %s", m.id.c_str(), one.name.c_str(), one.why.c_str());
        }
        codes.push_back(std::move(c));
    }
    mods::setModTextures(textures);
    mods::setModCodes(std::move(codes));
}

void logMods(const char* when) {
    std::string on, off;
    for (const Mod& m : s_mods) {
        std::string& s = m.on ? on : off;
        s += (s.empty() ? "" : ", ") + m.id + " " + m.version;
    }
    if (!s_mods.empty()) logf("mods", "%s: on: %s; off: %s", when, on.empty() ? "none" : on.c_str(), off.empty() ? "none" : off.c_str());
}

void saveOn() {
    // (a mod whose folder is away for now keeps its place in the setting)
    std::string s;
    for (const std::string& id : onList())
        if (!find(id) && isId(id)) s += (s.empty() ? "" : ",") + id;
    for (const Mod& m : s_mods)
        if (m.on) s += (s.empty() ? "" : ",") + m.id;
    if (s == settings::get().modsOn) return;
    settings::get().modsOn = s;
    settings::save();
}

// ---------------------------------------------------------------------------------------
// the worker: one job after another
// ---------------------------------------------------------------------------------------
std::mutex s_mutex;
std::condition_variable s_wake;
std::deque<std::function<void()>> s_jobs;
std::vector<std::function<void()>> s_done;  // what a job leaves to do on the game's thread (poll)
bool s_running = false;

void work(std::function<void()> job) {
    std::lock_guard lk(s_mutex);
    s_jobs.push_back(std::move(job));
    if (!s_running) {
        s_running = true;
        std::thread([] {
            for (;;) {
                std::function<void()> j;
                {
                    std::unique_lock lk2(s_mutex);
                    s_wake.wait(lk2, [] { return !s_jobs.empty(); });
                    j = std::move(s_jobs.front());
                    s_jobs.pop_front();
                }
                j();
            }
        }).detach();
    }
    s_wake.notify_one();
}
void finish(std::function<void()> f) {
    std::lock_guard lk(s_mutex);
    s_done.push_back(std::move(f));
}

std::string fetchSmall(const std::string& url, u64 largest, std::string& why) {
    http::Request r;
    r.url = url;
    r.userAgent = userAgent();
    r.progress = [largest](u64 got, u64) { return got <= largest; };
    http::Response res = http::fetch(r);
    if (!res.ok || res.body.size() > largest) why = "no connection";
    else if (res.status != 200) why = "the site answered " + std::to_string(res.status);
    return why.empty() ? std::move(res.body) : std::string();
}

// ---------------------------------------------------------------------------------------
// the list
// ---------------------------------------------------------------------------------------
List s_list = List::Not;
std::vector<Offer> s_offers;

// an address in the list: beside it, never on another server
bool isBeside(const std::string& s) {
    if (s.empty() || s.size() > 300 || s[0] == '/' || s.find("..") != std::string::npos) return false;
    for (const char c : s)
        if (!isalnum(u8(c)) && !strchr("-_./%()+", c)) return false;
    return true;
}

std::vector<Offer> readList(const std::string& body, const std::string& base, std::string& why) {
    std::vector<Offer> out;
    const nlohmann::json j = nlohmann::json::parse(body, nullptr, false);
    if (!j.is_object() || !j.contains("mods") || !j["mods"].is_array()) {
        why = "the answer is not a list of mods";
        return out;
    }
    if (!j.contains("format") || j["format"] != 1) {
        why = "the list needs a newer Red Two";
        return out;
    }
    const auto text = [](const nlohmann::json& m, const char* key, size_t most) {
        const auto it = m.find(key);
        return it != m.end() && it->is_string() ? line(it->get<std::string>(), most) : std::string();
    };
    for (const auto& m : j["mods"]) {
        if (!m.is_object()) continue;
        Offer o;
        o.id = text(m, "id", 64);
        o.name = text(m, "name", 60);
        o.author = text(m, "author", 60);
        o.version = text(m, "version", 12);
        o.kind = lower(text(m, "kind", 20));
        o.date = text(m, "date", 10);
        o.about = text(m, "about", 120);
        o.sha256 = lower(text(m, "sha256", 64));
        if (const auto it = m.find("size"); it != m.end() && it->is_number_unsigned()) o.size = it->get<u64>();
        const std::string url = text(m, "url", 301), thumb = text(m, "thumb", 301);
        if (!isId(o.id) || o.name.empty() || o.sha256.size() != 64 || !o.size || o.size > kLargestMod || !isBeside(url)) {
            logf("mods", "the list has a mod that can't be right (%s)", o.id.c_str());
            continue;
        }
        o.url = base + url;
        if (isBeside(thumb)) o.thumb = base + thumb;
        out.push_back(std::move(o));
    }
    return out;
}

// ---------------------------------------------------------------------------------------
// a download
// ---------------------------------------------------------------------------------------
struct Getting {
    Get state = Get::No;
    std::atomic<u64> got{0};
    u64 size = 0;
};
std::map<std::string, std::shared_ptr<Getting>> s_getting;
std::string s_message;

// what of a .zip is taken (modstore.h); anything else in it stays there
bool belongs(const std::string& name) {
    const std::string n = lower(name);
    const size_t dot = n.rfind('.');
    const std::string ending = dot == std::string::npos ? std::string() : n.substr(dot);
    if (n.find('/') == std::string::npos)
        return n == "mod.ini" || n == "picture.png" || !codesFor(n).empty() || ((ending == ".txt" || ending == ".md") && dot > 0);
    if (n.compare(0, 9, "textures/") != 0 || (ending != ".png" && ending != ".dds")) return false;
    if (n.compare(n.rfind('/') + 1, 5, "tex1_") != 0) return false;
    for (const char c : n)
        if (u8(c) < 0x20 || strchr("<>:\"|?*\\", c)) return false;
    return n.find("//") == std::string::npos && n.find(" /") == std::string::npos && n.find("./") == std::string::npos;
}

// on the worker: the .zip to the folder `fresh`, which becomes the mod's; the reason if it can't be
std::string unpackMod(const fs::path& file, const fs::path& fresh, const std::string& id) {
    FILE* f = zip::openRead(file);
    if (!f) return "the download can't be read";
    std::vector<zip::Entry> entries;
    std::string err;
    bool ok = zip::list(f, entries, err);
    u64 inside = 0;
    for (const zip::Entry& e : entries) inside += belongs(e.name) ? e.size : 0;
    if (ok && inside > kLargestInside) ok = false, err = "it is too large unpacked";
    for (const zip::Entry& e : entries) {
        if (!ok) break;
        if (!belongs(e.name)) {
            logf("mods", "%s: %s in its .zip is not used", id.c_str(), line(e.name, 100).c_str());
            continue;
        }
        // (mod.ini, picture.png and textures: in small letters, whatever the .zip has)
        const std::string n = lower(e.name);
        ok = zip::unpack(f, e, fresh / pathOf(n.compare(0, 9, "textures/") == 0 ? n.substr(0, 9) + e.name.substr(9) : codesFor(n).empty() ? n : e.name), err);
    }
    fclose(f);
    if (!ok) return err.empty() ? "the .zip is damaged" : err;
    Mod m;
    readMod(fresh, id, m, err);
    return err;
}

// on the worker; the folder left to put in place ("" and the reason: it failed)
void download(const Offer& o, const std::shared_ptr<Getting>& g, const fs::path& root) {
    const fs::path file = root / ("." + o.id + ".zip"), fresh = root / ("." + o.id);
    std::error_code ec;
    fs::create_directories(root, ec);
    fs::remove_all(fresh, ec);
    std::string why;
    if (FILE* f = zip::openWrite(file)) {
        http::Request r;
        r.url = o.url;
        r.userAgent = userAgent();
        r.timeoutSeconds = 0;
        r.file = f;
        r.progress = [&](u64 got, u64) {
            g->got = got;
            return got <= o.size;
        };
        const http::Response res = http::fetch(r);
        const bool written = fclose(f) == 0;
        if (!res.ok) why = g->got > o.size ? "it isn't the file that the list means" : "the connection was lost";
        else if (res.status != 200) why = "the site answered " + std::to_string(res.status);
        else if (!written) why = "it can't be written to " + textOf(root);
        else if (fs::file_size(file, ec) != o.size || sha256File(file) != o.sha256) why = "it isn't the file that the list means";
    } else {
        why = "Red Two can't write to " + textOf(root);
    }
    if (why.empty()) {
        finish([g] { g->state = Get::Installing; });
        why = unpackMod(file, fresh, o.id);
    }
    // its picture from the site, if it brought none
    if (why.empty() && !o.thumb.empty() && !fs::exists(fresh / "picture.png", ec)) {
        std::string no;
        const std::string png = fetchSmall(o.thumb, kLargestPicture, no);
        if (!png.empty())
            if (FILE* f = zip::openWrite(fresh / "picture.png")) {
                fwrite(png.data(), 1, png.size(), f);
                fclose(f);
            }
    }
    fs::remove(file, ec);
    if (!why.empty()) fs::remove_all(fresh, ec);
    finish([o, fresh, root, why]() mutable {
        s_getting.erase(o.id);
        const Mod* const old = find(o.id);
        const bool update = old != nullptr, on = !old || old->on;
        if (why.empty()) {
            // (off first: nothing of the old one is in use while its folder goes)
            for (Mod& m : s_mods)
                if (m.id == o.id) m.on = false;
            if (update) apply();
            std::error_code e;
            const fs::path place = root / o.id, before = root / ("." + o.id + ".old");
            fs::remove_all(before, e);
            e.clear();
            if (fs::exists(place, e)) fs::rename(place, before, e);
            if (!e) {
                fs::rename(fresh, place, e);
                std::error_code e2;
                if (e) fs::rename(before, place, e2);  // (back as it was)
            }
            if (e) why = "its folder can't be put in place (" + e.message() + ")";
            fs::remove_all(before, e);
            fs::remove_all(fresh, e);
            scan();
        }
        if (!why.empty()) {
            logf("mods", "%s %s: not installed: %s", o.id.c_str(), o.version.c_str(), why.c_str());
            s_message = o.name + " was not installed: " + why + ".";
            if (update) setOn(o.id, on);
            return;
        }
        logf("mods", "%s %s %s", o.id.c_str(), o.version.c_str(), update ? "updated" : "installed");
        const std::string said = setOn(o.id, on);
        s_message = o.name + (update ? " is up to date now." : " is installed and on.") + (said.empty() ? "" : " " + said);
    });
}

// ---------------------------------------------------------------------------------------
// pictures
// ---------------------------------------------------------------------------------------
struct Picture {
    uint32_t w = 0, h = 0;
    std::vector<uint8_t> rgba;
    ImTextureID tex{};
    bool ready = false;
};
std::map<std::string, std::shared_ptr<Picture>> s_pictures;

void test() {
    struct Step {
        double at;
        std::string what, id;
    };
    static std::vector<Step> steps = [] {
        std::vector<Step> v;
        const char* const e = getenv("R2_MODS_TEST");
        std::string s = e ? e : "";
        for (size_t at = 0; at < s.size();) {
            const size_t end = std::min(s.find(';', at), s.size());
            const std::string one = s.substr(at, end - at);
            const size_t a = one.find(':'), b = one.find(':', a + 1);
            if (a != std::string::npos && b != std::string::npos) v.push_back({atof(one.c_str()), one.substr(a + 1, b - a - 1), one.substr(b + 1)});
            at = end + 1;
        }
        return v;
    }();
    if (steps.empty()) return;
    static const u64 start = tbNow();
    if (double(tbNow() - start) / double(kTbClock) < steps.front().at) return;
    const Step s = steps.front();
    if (s.what == "get" && s_list != List::Here) {  // (the list first)
        if (s_list == List::Not) look();
        if (s_list != List::Failed) return;
    }
    steps.erase(steps.begin());
    std::string said;
    if (s.what == "get") get(s.id);
    else if (s.what == "remove") said = remove(s.id);
    else said = setOn(s.id, s.what == "on");
    logf("mods", "test: %s %s%s%s", s.what.c_str(), s.id.c_str(), said.empty() ? "" : ": ", said.c_str());
}

}  // namespace

// ---------------------------------------------------------------------------------------
bool Mod::forDisc(const std::string& gameId) const { return textures || codes.count(gameId); }

std::string dir() {
    static const std::string d = [] {
        if (const char* e = getenv("R2_MODS_DIR"); e && *e) return std::string(e) + kSep;
        const std::string u = automated() ? std::string() : mods::userDir();
        return u.empty() ? u : u + "mods" + kSep;
    }();
    return d;
}

void init() {
    const std::string root = dir();
    if (root.empty()) return;
    // what a download that was cut off left
    std::error_code ec;
    std::vector<fs::path> left;
    for (fs::directory_iterator it(pathOf(root), ec), end; !ec && it != end; it.increment(ec)) {
        std::string n = textOf(it->path().filename());
        if (n.size() < 2 || n[0] != '.') continue;
        n.erase(0, 1);
        for (const char* ending : {".zip", ".old"})
            if (n.size() > 4 && n.compare(n.size() - 4, 4, ending) == 0) n.resize(n.size() - 4);
        if (isId(n)) left.push_back(it->path());
    }
    for (const fs::path& p : left) fs::remove_all(p, ec);
    scan();
    logMods("mods");
    apply();
}

void discKnown() {
    for (const Mod& m : s_mods)
        if (m.on && !m.forDisc(currentGameId())) logf("mods", "%s has no codes for this disc (%s)", m.id.c_str(), currentGameId().c_str());
    apply();
}

const std::vector<Mod>& mods() { return s_mods; }
const Mod* find(const std::string& id) {
    for (const Mod& m : s_mods)
        if (m.id == id) return &m;
    return nullptr;
}

std::string setOn(const std::string& id, bool on) {
    std::string said;
    Mod* mod = nullptr;
    for (Mod& m : s_mods)
        if (m.id == id) mod = &m;
    if (!mod) return said;
    mod->on = on;
    for (Mod& m : s_mods) {
        if (!on || &m == mod || !m.on || (!has(mod->notWith, m.id) && !has(m.notWith, id))) continue;
        m.on = false;
        said += (said.empty() ? "" : " ") + m.name + " is off now: they can't be on together.";
    }
    apply();
    saveOn();
    logMods(on ? "a mod on" : "a mod off");
    return said;
}

std::string remove(const std::string& id) {
    const Mod* const m = find(id);
    if (!m || !isId(id)) return {};
    const std::string name = m->name;
    setOn(id, false);
    std::error_code ec;
    fs::remove_all(pathOf(dir()) / id, ec);
    scan();
    logf("mods", "%s removed%s%s", id.c_str(), ec ? ", not all of it: " : "", ec ? ec.message().c_str() : "");
    return ec ? name + " could not be removed: " + ec.message() + "." : name + " is removed.";
}

void look() {
    if (s_list == List::Looking || s_list == List::Here) return;
    if (automated() && !getenv("R2_MODS_LIST")) return;
    s_list = List::Looking;
    work([url = listUrl()] {
        std::string why;
        const std::string body = fetchSmall(url, kLargestList, why);
        std::vector<Offer> offers;
        if (why.empty()) offers = readList(body, url.substr(0, url.rfind('/') + 1), why);
        finish([why, offers = std::move(offers)]() mutable {
            if (!why.empty()) {
                logf("mods", "the list of mods can't be read: %s", why.c_str());
                s_list = List::Failed;
                return;
            }
            logf("mods", "%zu mods in the list", offers.size());
            s_offers = std::move(offers);
            s_list = List::Here;
        });
    });
}

List listState() { return s_list; }
const std::vector<Offer>& offers() { return s_offers; }

const Offer* newer(const Mod& mod) {
    for (const Offer& o : s_offers)
        if (o.id == mod.id) return update::newerVersion(o.version, mod.version) ? &o : nullptr;
    return nullptr;
}

void get(const std::string& id) {
    const std::string root = dir();
    if (root.empty() || s_getting.count(id)) return;
    for (const Offer& o : s_offers) {
        if (o.id != id) continue;
        logf("mods", "%s %s: downloading %llu bytes", id.c_str(), o.version.c_str(), (unsigned long long)o.size);
        auto g = std::make_shared<Getting>();
        g->state = Get::Loading;
        g->size = o.size;
        s_getting[id] = g;
        s_message.clear();
        work([o, g, root = pathOf(root)] { download(o, g, root); });
        return;
    }
}

Get getting(const std::string& id, float* part) {
    const auto it = s_getting.find(id);
    if (it == s_getting.end()) return Get::No;
    if (part) *part = float(std::min(1.0, double(it->second->got) / double(std::max<u64>(1, it->second->size))));
    return it->second->state;
}

std::string takeMessage() { return std::exchange(s_message, {}); }

void* picture(const std::string& id, bool offer, float* aspect) {
    std::string key, url;
    fs::path file;
    for (const Offer& o : s_offers)
        if (o.id == id) key = "site " + id + " " + o.version, url = o.thumb;
    if (const Mod* const m = find(id); m && !offer) {
        file = pathOf(m->dir) / "picture.png";
        key = id + " " + m->version;
    }
    if (key.empty()) return nullptr;
    std::shared_ptr<Picture>& p = s_pictures[key];
    if (!p) {
        p = std::make_shared<Picture>();
        work([p, url, file] {
            std::string no;
            std::string png = file.empty() ? std::string() : readFile(file, kLargestPicture);
            if (png.empty() && !url.empty()) png = fetchSmall(url, kLargestPicture, no);
            auto read = std::make_shared<Picture>();
            if (png.empty() || !readPng(png, read->w, read->h, read->rgba)) return;
            finish([p, read] {
                p->w = read->w, p->h = read->h;
                p->tex = aurora_imgui_add_texture(read->w, read->h, read->rgba.data());
                p->ready = true;
            });
        });
    }
    if (!p->ready) return nullptr;
    if (aspect) *aspect = float(p->w) / float(p->h);
    return reinterpret_cast<void*>(p->tex);
}

void poll() {
    std::vector<std::function<void()>> done;
    {
        std::lock_guard lk(s_mutex);
        done.swap(s_done);
    }
    for (const auto& f : done) f();
    test();
}

}  // namespace rt::modstore
