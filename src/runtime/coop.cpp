// Online co-op: two players fly the same mission, each on their own Red Two (MULTIPLAYER on the title screen, coop_menu.cpp; the link is
// coop_net.cpp's). Modeled on Rebel Strike's co-op, which is these missions with two craft.
//
// Both games play the whole mission. Each player's craft, camera, lives and results are their own game's; the partner
// is a second player craft here, made by the game's own code (makePartner) and moved from what their game sends. What
// has to agree goes over the link:
//   - the host's missions: the partner's game goes to the same hangar, where each picks a craft, or straight into the
//     same mission; whoever is there first waits
//   - damage: what a player's shots do, they do in both games; what everyone else's do counts in the host's game
//     only, which passes it on. An object is named by its record in the level's data (the same in both games) and by
//     how many that record has made
//   - where things that move are: the game whose player is nearer decides (the host's unless the partner is a good
//     deal closer), the other's are drawn toward it
//   - walkers brought down with a tow cable, by either player or a wingman, fall in both games
//   - the level's area triggers count either player (areaTriggers); its scripts then run the same in both. Their
//     counters and event bits are compared all the same, and the partner's put right when they stay different
//   - skipped scenes, pauses, the mission's end; a player out of ships takes one of the partner's
// If the partner leaves, the mission goes on alone.
//
// Tests: R2_COOP_TEST=host | join (opens a listed-nowhere game / joins the one in R2_COOP_CODE_FILE, by itself),
// R2_COOP_MISSION=<mission>[:<craft index>] (starts it from the title, once linked if a game is open; h: from SELECT
// MISSION through its hangar, s: from there straight), R2_COOP_CRAFT=<index> (the joining game's craft), R2_COOP_DO=<seconds
// both have played>:craft<class> | win | hits | kill<record> | dead<record> | look<record> | trip[<record>] | quiet | go<x>/<y>/<z>[,...] (changes craft as a ring in the level does,
// wins the part, sends hits by missiles, destroys a level object here or
// only says so, logs what is left of it, brings a walker down as a tow cable does, the same without telling the other
// game, puts the craft there), R2_COOP_RELAY=1 (no direct connection), R2_COOP_LOG=1.
#include "coop.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <iterator>
#include <map>
#include <string>
#include <type_traits>
#include <vector>

#include "table.h"
#include "coop_net.h"
#include "runtime.h"
#include "settings.h"

namespace rt {
namespace {

// the game's registers around calls of its functions from a hook
struct Frame {
    Ctx& c;
    Ctx keep;
    explicit Frame(Ctx& c) : c(c), keep(c) {
        const u32 sp = c.r[1];
        wr32(sp - 0x40u, sp);
        c.r[1] = sp - 0x40u;
    }
    ~Frame() {
        const u32 r2 = c.r[2], r13 = c.r[13];
        memcpy(c.r, keep.r, sizeof c.r);
        c.r[2] = r2, c.r[13] = r13;
        memcpy(c.f, keep.f, sizeof c.f);
        memcpy(c.ps1, keep.ps1, sizeof c.ps1);
        memcpy(c.cr, keep.cr, sizeof c.cr);
        c.lr = keep.lr, c.ctr = keep.ctr, c.so = keep.so, c.ov = keep.ov, c.ca = keep.ca;
    }
};
// A craft manager of the port's own for the partner's craft, laid out as the game's (0x7FDEFE14: +0 the craft, +4 its
// id, +8 its class, +0xB8 / +0xBC the buffers its model and textures load into, +0xC8 the class whose files are read
// ahead, +0xCC the craft's name, +0xEC which textures are in: 1 the craft's, 2 the cockpit's). In saved states.
constexpr u32 kManager = kPortScratch + 0x300, kManagerSize = 0xF0;
constexpr u32 kFiles = kManager + kManagerSize;  // (partnerFiles)
constexpr u32 kMatrix = kPortScratch + 0x400;  // (for the calls below)
constexpr u32 kOwnFields = 0xB8, kOwnFieldsEnd = 0xF0;
bool s_making = false;  // the game's craft code runs for the partner's craft

float rdf(u32 a) { return float(s2d(rd32(a))); }
void wrf(u32 a, float v) { wr32(a, d2s(double(v))); }

}  // namespace

// Craft models. A craft's files (pl_<name>_base, _craftTex, _cockpit) are listed by name with every other loaded file
// ([0x800962A8]: next +0, name +0x18), and give models named plCraft and plCockpit whatever the craft ([0x7FDECED0]:
// name +0, next +0x20). The game has one player craft, and looks for these by name. With two, the names of whichever is
// not being worked on carry bit 7 of their first letter; this swaps the two. What is in the files goes by name too
// (plCraft_an, the wings' animation: a Falcon in a scene took a partner's X-wing's, and the game crashed, #116), the
// newest file first: those of the craft not being worked on are marked as still loading (+0x11), and passed over.
static void swapCraftNames() {
    const auto swap = [](u32 name, bool ours) {
        if (ours) wr8(name, u8(rd8(name) ^ 0x80));
    };
    const auto is = [](u32 name, const char* text) {
        if ((rd8(name) & 0x7F) != u8(text[0])) return false;
        for (u32 i = 1; text[i]; i++)
            if (rd8(name + i) != u8(text[i])) return false;
        return true;
    };
    int guard = 0;
    for (u32 e = rd32(GA(0x800962A8u)); e && ++guard < 4096; e = rd32(e)) {
        if (!is(e + 0x18, "pl_")) continue;
        swap(e + 0x18, true);
        wr8(e + 0x11, rd8(e + 0x18) >> 7);
    }
    guard = 0;
    for (u32 e = rd32(GA(0x7FDECED0u)); e && ++guard < 4096; e = rd32(e + 0x20))
        swap(e, is(e, "plCraft") || is(e, "plCockpit"));
}

// Runs the game's craft code on the partner's craft: its names in place of the player's, and its own buffers and
// loading state in the game's craft manager, which that code takes for granted
template <class F>
static void asPartner(F&& f) {
    const u32 mgr = GA(0x7FDEFE14u);
    u32 keep[(kOwnFieldsEnd - kOwnFields) / 4];
    for (u32 i = 0; i < std::size(keep); i++) {
        keep[i] = rd32(mgr + kOwnFields + i * 4);
        wr32(mgr + kOwnFields + i * 4, rd32(kManager + kOwnFields + i * 4));
    }
    swapCraftNames();
    s_making = true;
    f(mgr);
    s_making = false;
    swapCraftNames();
    for (u32 i = 0; i < std::size(keep); i++) {
        wr32(kManager + kOwnFields + i * 4, rd32(mgr + kOwnFields + i * 4));
        wr32(mgr + kOwnFields + i * 4, keep[i]);
    }
}

static u32 callGame(Ctx& c, u32 fn, u32 a = 0, u32 b = 0, u32 d = 0) {
    c.r[3] = a, c.r[4] = b, c.r[5] = d;
    dispatch(c, fn);
    return c.r[3];
}
// A craft's own method (vtable +0x80)
static u32 callMethod(Ctx& c, u32 craft, u32 slot, u32 b = 0, u32 d = 0) {
    return callGame(c, rd32(rd32(craft + 0x80) + slot), craft, b, d);
}

// The partner's craft, or 0 once the game has thrown it away
static u32 partnerCraft(Ctx& c) {
    const u32 id = rd32(kManager + 4);
    return rd8(kManager + 0xCC) && id != 0xFFFFFFFFu && callGame(c, GA(0x7FC0CCD8u), id) ? rd32(kManager) : 0;
}

// Puts a craft somewhere: position, and its rotation as rows (left, up, forward)
static void placeCraft(Ctx& c, u32 craft, const float* pos, const float* rot) {
    for (u32 i = 0; i < 3; i++) wrf(kMatrix + 0x40 + i * 4, pos[i]);
    for (u32 i = 0; i < 3; i++)  // (as a 3 x 4 matrix: the rows are its columns)
        for (u32 k = 0; k < 4; k++) wrf(kMatrix + (i * 4 + k) * 4, k < 3 ? rot[k * 3 + i] : pos[i]);
    callMethod(c, craft, 288, kMatrix + 0x40);
    callMethod(c, craft, 280, kMatrix);
}

// As the game puts its own craft at the mission's start (0x7FC45144): in place, seen and solid, whole, flying
static void startPartner(Ctx& c) {
    const u32 craft = rd32(kManager), me = rd32(GA(0x7FDEFE14u));
    float pos[3], rot[9];
    for (u32 i = 0; i < 3; i++) pos[i] = rdf(me + 0xA8 + i * 4);
    for (u32 i = 0; i < 9; i++) rot[i] = rdf(me + 0x84 + i * 4);
    placeCraft(c, craft, pos, rot);
    callMethod(c, craft, 268, 0xF3);
    callMethod(c, craft, 304);
    // (not +760, the fly-in: that is the camera's, and there is one)
}

// The files of the partner's class of craft, read ahead as the game does it for a craft the player changes to: only
// what is read ahead loads at once, the rest stops the game (over a second from a slow disc). They are listed by class,
// so the player's own (+0xC8 of the game's manager) serve both, and are left to the player. True: they are there.
static void leaveFiles(Ctx& c) {
    if (const u32 type = rd32(kManager + 0xC8); rd32(kFiles) && type != 15 && type != rd32(GA(0x7FDEFE14u) + 0xC8))
        callGame(c, GA(0x7FC44664u), kManager, 15);
    wr32(kManager + 0xC8, 15);
    wr32(kFiles, 1);  // (+0xC8 holds something: at first it is 0, a class)
}
static bool partnerFiles(Ctx& c, u32 type) {
    Frame f(c);
    const u32 mgr = GA(0x7FDEFE14u);
    if (!rd32(kFiles) || rd32(kManager + 0xC8) != type) leaveFiles(c);
    if (rd32(mgr + 0xC8) == type) return callGame(c, GA(0x7FC44880u), mgr) != 0;
    wr32(kManager + 0xC8, 15);  // (asked for each time: the player's manager may have dropped the same ones)
    callGame(c, GA(0x7FC44664u), kManager, type);
    return callGame(c, GA(0x7FC44880u), kManager) != 0;
}

// The partner's craft: made as the player's is, but not told to the HUD, and never updated by the game (it updates
// only its own manager's craft), so it does nothing by itself
static void makePartner(Ctx& c, u32 type) {
    const auto t = std::chrono::steady_clock::now();
    for (u32 i = 0; i < kManagerSize; i += 4)
        if (i != 0xC8) wr32(kManager + i, 0);
    wr32(kManager + 4, 0xFFFFFFFFu);
    Frame f(c);
    const u8 held = rd8(GA(0x7FDE8218u));  // (the game's loading loop, 0x7FC02EE8, does not end while this is set)
    wr8(GA(0x7FDE8218u), 0);
    asPartner([&](u32) { callGame(c, GA(0x7FC442E8u), kManager, type); });
    leaveFiles(c);
    startPartner(c);
    wr8(GA(0x7FDE8218u), held);
    const u32 craft = rd32(kManager);
    logf("coop", "partner's craft %08X id %08X class %u (%.0f ms)", craft, craft ? rd32(craft + 0x14) : 0, type,
         std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count());
}

static void dropPartner(Ctx& c) {
    if (!rd8(kManager + 0xCC)) return;
    Frame f(c);
    const u32 id = rd32(kManager + 4);
    if (id != 0xFFFFFFFFu && callGame(c, GA(0x7FC0CCD8u), id)) callGame(c, GA(0x7FC0CF60u), id);  // (hle_CraftShutdown)
    if (rd8(kManager + 0xCC)) asPartner([&](u32 mgr) { callGame(c, GA(0x7FC44A2Cu), mgr, 1); });
    wr32(kManager, 0), wr32(kManager + 4, 0xFFFFFFFFu);
}

// A craft that is deleted (the game deletes them all between a mission's parts) unloads "the" craft's files. The
// partner's gave up the player's that way whenever it was the older of the two - after a change of craft in the
// mission - and the next part had no model for the player's craft (#116).
void hle_CraftShutdown(Ctx& c) {
    if (!coop::isPartner(c.r[3])) return ORIG(CraftShutdown)(c);
    asPartner([&](u32) { ORIG(CraftShutdown)(c); });
    wr32(kManager, 0), wr32(kManager + 4, 0xFFFFFFFFu);
    logf("coop", "partner's craft gone");
}

void hle_PlayerCreate(Ctx& c) {
    dropPartner(c);
    ORIG(PlayerCreate)(c);
    coop::playerCreated(c);
}

// The mission's end: the game gives up its craft
void hle_CraftManagerClose(Ctx& c) {
    dropPartner(c);
    {
        Frame f(c);
        leaveFiles(c);
    }
    ORIG(CraftManagerClose)(c);
}

// The partner's craft gets no cockpit: its textures would take the place of the craft's own. While its setup runs, the
// method that makes one (vtable +0xE8) is one that does nothing.
void hle_CraftSetup(Ctx& c) {
    if (!s_making) return ORIG(CraftSetup)(c);
    const u32 craft = c.r[3], slot = rd32(craft + 0x80) + 0xE8, method = rd32(slot);
    wr32(craft + 0x384, 0);
    wr32(slot, GA(0x7FC2E618u));
    ORIG(CraftSetup)(c);
    wr32(slot, method);
}

// In flight a craft is drawn from its place relative to the camera (+0x3A0), which its own update keeps: the partner's
// has none
void hle_CraftDraw(Ctx& c) {
    if (const u32 craft = c.r[3]; coop::isPartner(craft)) {
        const u32 eye = rd32(c.r[13] - 19360u) + 0x3C;
        for (u32 i = 0; i < 12; i += 4) wrf(craft + 0x3A0 + i, rdf(craft + 0xA8 + i) - rdf(eye + i));
    }
    ORIG(CraftDraw)(c);
}

// The game turns a craft back at the level's edge, and the camera with it. The partner's craft is turned back in their
// own game, and waits under the level while it is not to be seen.
void hle_CraftAtEdge(Ctx& c) {
    if (coop::isPartner(c.r[3])) c.r[3] = 0;
    else ORIG(CraftAtEdge)(c);
}

// The HUD's craft and weapon symbols follow the player's craft only
void hle_HudCraftSymbols(Ctx& c) {
    if (!s_making) ORIG(HudCraftSymbols)(c);
}
void hle_HudCraftSymbolsDrop(Ctx& c) {
    if (!s_making) ORIG(HudCraftSymbolsDrop)(c);
}

// --- The session ---------------------------------------------------------------------------------
namespace {

double seconds() { return double(tbNow()) / double(kTbClock); }
bool logAll() {
    static const bool on = envFlag("R2_COOP_LOG");
    return on;
}

// what goes over the link: plain values one after the other (every machine Red Two runs on is little-endian)
struct Out {
    std::string s;
    explicit Out(char type) : s(1, type) {}
    template <class T>
    Out& operator<<(const T& v) {
        static_assert(std::is_trivially_copyable_v<T>);
        s.append(reinterpret_cast<const char*>(&v), sizeof v);
        return *this;
    }
};
struct In {
    const std::string& s;
    size_t at = 1;
    bool ok = true;
    explicit In(const std::string& s) : s(s) {}
    template <class T>
    T get() {
        T v{};
        if (at + sizeof v > s.size()) ok = false;
        else memcpy(&v, s.data() + at, sizeof v), at += sizeof v;
        return v;
    }
};
struct Vec {
    float v[3];
};
bool sane(const Vec& p) {
    for (const float f : p.v)
        if (!(std::abs(f) < 100000.f)) return false;  // (NaN too)
    return true;
}
Vec rdVec(u32 a) { return {{rdf(a), rdf(a + 4), rdf(a + 8)}}; }
float distance(const Vec& a, const Vec& b) {
    return std::hypot(a.v[0] - b.v[0], a.v[1] - b.v[1], a.v[2] - b.v[2]);
}
struct Turned {  // a rotation's nine numbers, in 16 bits each
    s16 r[9];
};
Turned rdTurned(u32 a) {
    Turned t;
    for (u32 i = 0; i < 9; i++) t.r[i] = s16(std::clamp(rdf(a + i * 4), -1.f, 1.f) * 32767.f);
    return t;
}
// toward `to` by the share k, kept a rotation (rows left, up, forward)
void turnToward(float* rot, const Turned& to, float k) {
    float m[9];
    for (int i = 0; i < 9; i++) m[i] = rot[i] + (float(to.r[i]) / 32767.f - rot[i]) * k;
    const auto length = [&](int row) { return std::hypot(m[row], m[row + 1], m[row + 2]); };
    const float f = length(6);
    if (!(f > 0.05f)) {  // (about face: half way there is nowhere)
        for (int i = 0; i < 9; i++) rot[i] = float(to.r[i]) / 32767.f;
        return;
    }
    for (int i = 6; i < 9; i++) m[i] /= f;
    const float d = m[3] * m[6] + m[4] * m[7] + m[5] * m[8];
    for (int i = 0; i < 3; i++) m[3 + i] -= d * m[6 + i];
    const float u = length(3);
    if (!(u > 0.05f)) {
        for (int i = 0; i < 9; i++) rot[i] = float(to.r[i]) / 32767.f;
        return;
    }
    for (int i = 3; i < 6; i++) m[i] /= u;
    float side[3] = {m[4] * m[8] - m[5] * m[7], m[5] * m[6] - m[3] * m[8], m[3] * m[7] - m[4] * m[6]};
    if (side[0] * m[0] + side[1] * m[1] + side[2] * m[2] < 0)
        for (float& v : side) v = -v;
    for (int i = 0; i < 3; i++) rot[i] = side[i];
    for (int i = 3; i < 9; i++) rot[i] = m[i];
}

// messages ("say": they arrive, in order). Those from Hit on belong to a mission's part (their first value is its tag)
enum Msg : char { MsgHello = 'H', MsgHangar = 'Z', MsgMission = 'M', MsgLeft = 'Q', MsgCraft = 'c', MsgHit = 'h', MsgDead = 'd', MsgBolt = 'b', MsgTorpedo = 't',
                  MsgFlash = 'f', MsgSkip = 's', MsgLife = 'l', MsgEnd = 'e', MsgScript = 'v', MsgTrip = 'w' };
enum StateFlag : u8 { Loaded = 1, Paused = 2, Cinematic = 4, Flying = 8, InHangar = 16 };

constexpr u32 kHit = kPortScratch + 0x480;  // a hit as the game passes it (0x1C bytes), its direction, what it hit
constexpr u32 kHitWay = kHit + 0x20, kHitPlace = kHit + 0x30, kHitPlaceSize = 0x60;
constexpr u32 kShot = kPortScratch + 0x520;     // a gun's matrix
constexpr u32 kTriggers = kPortScratch + 0x580, kTriggersMax = 48;  // a trigger list for one of the two players
constexpr u32 kCounters = 128, kEventWords = 4;
constexpr double kWaitMost = 40;  // seconds for the partner's game to load
constexpr float kSnap = 250;      // farther off than this is not drawn over, it jumps
constexpr u32 kFalling = 0x3E5;   // (walkers) brought down

struct Name {  // a level object, the same in both games
    u16 record = 0;
    u8 nth = 0;
    bool operator<(const Name& o) const { return record != o.record ? record < o.record : nth < o.nth; }
};
struct Thing {
    Name name;
    u32 id = 0xFFFFFFFF;
    Vec last{};
    double lastAt = 0, movedAt = -100;
    Vec speed{};
    bool theirs = false;      // the partner's game says where it is
    double mineAt = -100;     // the host left it to this game then
    double toldAt = -100;     // the partner's last word on it:
    Vec at{}, going{};
    Turned turned{};
    double lookedAt = 0;
    bool died = false;        // destroyed, here or there: its number is not given again (hle_LevelObjectSpawn)
};
struct Waiting {
    Name name;
    std::string message;
    double until;
};

bool s_inLoop = false;  // a mission is being played (MissionLoop), cutscenes and the pause screen too
u32 s_attempt = 0;      // the mission both are in, counted by the host; 0: alone
u32 s_tag = 0;          // s_attempt << 8 | the part of it
bool s_replay = false;  // what runs is the partner's
unsigned s_partnerSeen = 0;
std::string s_partnerName;
struct {
    bool have = false;     // the host has gone for a mission this game is not in yet
    bool started = false;  // out of the hangar, or it has none
    bool sent = false;     // this game was put into the hangar for it
    u32 attempt = 0, mission = 0, start = 0;
} s_next;
bool s_pilot = false;  // the player has chosen a pilot (SELECT GAME): the results are kept for them
struct {
    u32 mission = ~0u, craft = ~0u;
} s_last;  // flown last

std::map<u32, u16> s_records;  // address -> number
std::map<u32, Name> s_names;   // by id
std::map<Name, Thing> s_things;  // those that are gone too
std::deque<Waiting> s_waiting;    // for objects that are not there yet
std::deque<std::string> s_early;  // for a mission or part this game has not reached

struct Partner {
    double at = -100;  // the last state
    u32 seq = 0, tag = 0;
    u8 flags = 0, lives = 0, state = 0;
    float health = 0;
    Vec pos{}, vel{};
    Turned turned{};
    int craft = -1;  // class
    u32 craftTag = 0;
    bool shown = false;
    Vec showPos{};
    float showRot[9]{};
} s_p;
u32 s_seq = 0;
double s_sentAt = 0, s_thingsAt = 0, s_scriptAt = 0, s_loadedAt = 0;
bool s_over = false, s_endFromThem = false;
int s_skipScene = -1;
double s_skipUntil = 0;
bool s_held = false;
double s_goneAt = -100;
s32 s_theirValues[kCounters + kEventWords]{}, s_ourValues[kCounters + kEventWords]{};
int s_differs[kCounters + kEventWords]{};

u32 playerCraftNow() { return rd32(GA(0x7FDEFE14u)); }
u32 playerId() {
    const u32 me = playerCraftNow();
    return me ? rd32(me + 0x14) : 0xFFFFFFFFu;
}
bool isPlayerId(u32 id) {  // (in the cockpit view the shots are the cockpit's)
    const u32 me = playerCraftNow();
    if (!me || id == 0xFFFFFFFFu) return false;
    const u32 cockpit = rd32(me + 0x384);
    return id == rd32(me + 0x14) || (cockpit && id == rd32(cockpit + 0x14));
}
u32 partnerId() { return rd8(kManager + 0xCC) ? rd32(kManager + 4) : 0xFFFFFFFFu; }
bool host() { return coopnet::hosting(); }
// both are in the same part of the same mission, and it plays
bool together() {
    return s_attempt && s_inLoop && coopnet::linked() && s_p.tag == s_tag && (s_p.flags & Loaded) && seconds() - s_p.at < 5;
}
u32 tagNow() { return s_attempt << 8 | (rd32(GA(0x7FDE8230u)) & 0xFF); }

u32 objectById(Ctx& c, u32 id) { return id == 0xFFFFFFFFu ? 0 : callGame(c, GA(0x7FC0CCD8u), id); }
u32 objectOf(Ctx& c, const Thing& o) {  // (0: gone; the game's lookup may find a newer one in its place)
    const u32 object = objectById(c, o.id);
    return object && rd32(object + 0x14) == o.id ? object : 0;
}

void newPart() {
    const u32 tag = tagNow();
    if (tag == s_tag) return;
    s_tag = tag;
    s_records.clear(), s_names.clear(), s_things.clear(), s_waiting.clear();
    memset(s_differs, 0, sizeof s_differs);
    s_over = s_endFromThem = false;
    s_skipScene = -1;
    s_loadedAt = 0;
    s_p.shown = false;
}
u16 recordNumber(u32 record) {  // 1..; 0: none
    if (!record) return 0;
    if (s_records.empty()) {
        const u32 level = rd32(GA(0x7FDECF10u));
        const u32 count = level ? rd32(level + 80) : 0, table = level ? rd32(level + 84) : 0;
        if (count < 0x4000 && table)
            for (u32 i = 0; i < count; i++) s_records[rd32(table + i * 4)] = u16(i + 1);
    }
    const auto it = s_records.find(record);
    return it == s_records.end() ? 0 : it->second;
}
const Name* nameOf(u32 id) {
    const auto it = s_names.find(id);
    return it == s_names.end() ? nullptr : &it->second;
}
void tell(const Out& m) { coopnet::say(m.s); }

// A hit on its way to an object. False: it does nothing in this game
bool hitCounts(Ctx& c, u32 hit, u32 object) {
    if (!object || s_replay || !together()) return true;
    const u32 id = rd32(object + 0x14), from = rd32(hit + 4);
    if (id == playerId()) return true;
    if (id == partnerId()) return false;  // (their own game sees to them)
    const Name* name = nameOf(id);
    if (!name) return true;  // (not the level's: each game's own)
    if (from != 0xFFFFFFFFu && from == partnerId()) return false;  // (their game sends it)
    const bool mine = isPlayerId(from);
    if (!mine && !host()) return false;
    // The game takes no damage from one's own side (ObjectDamage). The other game is not told who shot, and counted the
    // TIEs' stray shots at each other: some were down there and flew on here (#116)
    u32 shooter;
    {
        Frame f(c);
        shooter = objectById(c, from);
    }
    if (shooter && rd32(shooter + 8) == rd32(object + 8)) return true;
    Out m(MsgHit);
    // (the first value is the missile's or torpedo's id, which is this game's alone: see takeHit)
    m << s_tag << name->record << name->nth << u8(mine) << 0xFFFFFFFFu << rd32(hit + 8) << rd32(hit + 12) << rd32(hit + 16);
    const u32 way = rd32(hit + 20), place = rd32(hit + 24);
    m << (way ? rdVec(way) : Vec{});
    m << u8(place != 0);
    if (place)
        for (u32 i = 0; i < kHitPlaceSize; i += 4) m << rd32(place + i);
    tell(m);
    return true;
}
void deal(Ctx& c, u32 object, u32 from) {
    wr32(kHit + 4, from);
    s_replay = true;
    callGame(c, GA(0x7FC6D64Cu), kHit, object);
    s_replay = false;
}
bool takeHit(Ctx& c, const std::string& message) {  // false: the object is not there (yet)
    In in(message);
    in.get<u32>();
    Name name;
    name.record = in.get<u16>(), name.nth = in.get<u8>();
    const bool dead = message[0] == MsgDead;
    const auto it = s_things.find(name);
    if (it == s_things.end()) return false;
    const u32 object = objectOf(c, it->second);
    if (!object) {
        if (dead) it->second.died = true;
        return it->second.died || it->second.movedAt > 0;  // (else a turret that is made again as this player comes near)
    }
    if (message[0] == MsgTrip) {
        if (rd8(object + kFalling)) return true;
        s_replay = true;
        callGame(c, GA(0x7FD118DCu), object);
        s_replay = false;
        logf("coop", "walker %u/%u is brought down in the partner's game: here too", name.record, name.nth);
        return true;
    }
    if (dead) {
        if (s32(rd32(object + 0xE4)) <= 0) return true;
        const u32 before = rd32(object + 0xE4);
        for (u32 i = 0; i < 0x90; i += 4) wr32(kHit + i, 0);
        wr32(kHit, 0xFFFFFFFFu);
        wr32(kHit + 16, 0x00FFFFFF);
        wr32(kHit + 20, kHitWay), wr32(kHit + 24, kHitPlace);
        for (u32 i = 0; i < 12; i += 4) wr32(kHitPlace + i, rd32(object + 0xA8 + i));
        wr32(kHitPlace + 88, it->second.id);
        deal(c, object, in.get<u8>() && partnerCraft(c) ? partnerId() : 0xFFFFFFFFu);
        const u32 still = objectOf(c, it->second);
        logf("coop", "object %u/%u is destroyed in the partner's game: here it had %d left%s", name.record, name.nth, int(before),
             still && s32(rd32(still + 0xE4)) > 0 ? ", and STANDS" : "");
        return true;
    }
    const bool theirs = in.get<u8>() != 0;
    // What it was hit by, for the way sparks fly: an object's id. The missile's own (sent up to 1.6) means nothing
    // here: now and then it found something that is no object, and the game crashed. Their craft in its place
    in.get<u32>();
    wr32(kHit, theirs && partnerCraft(c) ? partnerId() : 0xFFFFFFFFu);
    wr32(kHit + 8, in.get<u32>());
    wr32(kHit + 12, in.get<u32>());
    wr32(kHit + 16, in.get<u32>());
    const Vec way = in.get<Vec>();
    for (u32 i = 0; i < 3; i++) wrf(kHitWay + i * 4, way.v[i]);
    wr32(kHit + 20, kHitWay);
    const bool place = in.get<u8>() != 0;
    for (u32 i = 0; i < kHitPlaceSize; i += 4) wr32(kHitPlace + i, place ? in.get<u32>() : 0);
    if (!in.ok || !sane(way)) return true;
    wr32(kHitPlace + 88, it->second.id);
    wr32(kHit + 24, place ? kHitPlace : 0);
    deal(c, object, theirs && partnerCraft(c) ? partnerId() : 0xFFFFFFFFu);
    if (logAll()) logf("coop", "hit from the partner's game on %u/%u: %d left", name.record, name.nth, int(rd32(object + 0xE4)));
    return true;
}

// The partner's shots, for show: from their craft where it is seen here
void takeShot(Ctx& c, const std::string& message) {
    const u32 craft = partnerCraft(c);
    if (!craft || !s_p.shown) return;
    In in(message);
    in.get<u32>();
    const u32 a = in.get<u32>(), b = in.get<u32>(), d = in.get<u32>();
    float f[7];
    for (float& v : f) v = in.get<float>();
    Vec from{};
    if (message[0] != MsgFlash) {
        for (u32 i = 0; i < 9; i++) wrf(kShot + i * 4, in.get<float>());
        from = in.get<Vec>();
        if (!in.ok || !sane(from)) return;
        for (u32 i = 0; i < 3; i++) wrf(kShot + 0x24 + i * 4, rdf(craft + 0xA8 + i * 4) + from.v[i]);
    }
    if (!in.ok) return;
    for (const float v : f)
        if (!std::isfinite(v)) return;
    for (int i = 0; i < 7; i++) c.f[1 + i] = c.ps1[1 + i] = double(f[i]);
    if (message[0] == MsgFlash && rd32(kManager + 8) != u32(s_p.craft)) return;  // (at a gun of another class of craft)
    s_replay = true;
    if (message[0] == MsgFlash) {
        callGame(c, GA(0x7FC6F694u), partnerId(), a, b);
    } else if (message[0] == MsgBolt) {
        const u32 stats = GA(0x7FDF04F0u), shots = rd32(stats);
        c.r[6] = partnerId(), c.r[7] = d;
        callGame(c, GA(0x7FC6F1D0u), kShot, a, b);
        wr32(stats, shots);  // (it counts them as the player's)
    } else {
        c.r[6] = d;
        callGame(c, GA(0x7FC70A6Cu), kShot, a, partnerId());
    }
    s_replay = false;
}
void sendShot(Ctx& c, char type, u32 a, u32 b, u32 d) {
    const u32 me = playerCraftNow();
    Out m(type);
    m << s_tag << a << b << d;
    for (int i = 0; i < 7; i++) m << float(c.f[1 + i]);
    if (type != MsgFlash) {
        const u32 rows = c.r[3];
        for (u32 i = 0; i < 9; i++) m << rdf(rows + i * 4);
        Vec from = rdVec(rows + 0x24);
        for (u32 i = 0; i < 3; i++) from.v[i] -= rdf(me + 0xA8 + i * 4);
        m << from;
    }
    tell(m);
}

// --- where things are ---
void lookAtThings(Ctx& c, double t) {  // what moves, a few times a second
    for (auto& [name, o] : s_things) {
        const u32 object = objectOf(c, o);
        if (!object) continue;
        o.lookedAt = t;
        const Vec now = rdVec(object + 0xA8);
        if (o.lastAt > 0 && t > o.lastAt) {
            const float dt = float(t - o.lastAt);
            for (int i = 0; i < 3; i++) o.speed.v[i] = (now.v[i] - o.last.v[i]) / dt;
            if (distance(now, o.last) > 0.02f) o.movedAt = t;
        }
        o.last = now, o.lastAt = t;
    }
}
void sendThings(Ctx& c, double t) {
    lookAtThings(c, t);
    const u32 me = playerCraftNow();
    if (!me) return;
    const Vec here = rdVec(me + 0xA8);
    const bool amHost = host();
    std::vector<std::pair<float, Thing*>> moving;
    for (auto& [name, o] : s_things) {
        if (t - o.movedAt > 1.5 || t - o.lookedAt > 0.5) continue;
        const float mine = distance(o.last, here), theirs = distance(o.last, s_p.pos);
        if (amHost) o.theirs = (s_p.flags & Flying) && theirs < mine * (o.theirs ? 0.95f : 0.6f);
        else if (t - o.mineAt > 1) continue;
        moving.push_back({std::min(mine, theirs), &o});
    }
    std::sort(moving.begin(), moving.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    if (moving.size() > 48) moving.resize(48);
    for (size_t at = 0; at < moving.size();) {
        Out m('o');
        m << s_tag;
        int n = 0;
        for (; at < moving.size() && n < 20; at++, n++) {
            const Thing& o = *moving[at].second;
            const u32 object = objectOf(c, o);
            const bool leave = (amHost && o.theirs) || !object;
            m << o.name.record << o.name.nth << u8(leave);
            if (!leave) m << o.last << o.speed << rdTurned(object + 0x84);
        }
        coopnet::sendState(m.s.data(), int(m.s.size()));
    }
}
void takeThings(const std::string& message, double t) {
    In in(message);
    if (in.get<u32>() != s_tag) return;
    while (in.at < message.size()) {
        Name name;
        name.record = in.get<u16>(), name.nth = in.get<u8>();
        const bool leave = in.get<u8>() != 0;
        Vec at{}, going{};
        Turned turned{};
        if (!leave) at = in.get<Vec>(), going = in.get<Vec>(), turned = in.get<Turned>();
        if (!in.ok) return;
        const auto it = s_things.find(name);
        if (it == s_things.end()) continue;
        Thing& o = it->second;
        if (leave) {
            o.mineAt = t, o.toldAt = -100;
        } else if (sane(at) && sane(going) && (!host() || o.theirs)) {
            o.at = at, o.going = going, o.turned = turned, o.toldAt = t, o.mineAt = -100;
        }
    }
}
void moveThings(Ctx& c, double t, float dt) {
    for (auto& [name, o] : s_things) {
        const float age = float(t - o.toldAt);
        if (age > 0.5f || (host() && !o.theirs)) continue;
        const u32 object = objectOf(c, o);
        if (!object || s32(rd32(object + 0xE4)) <= 0) continue;
        Vec at = rdVec(object + 0xA8), to = o.at;
        for (int i = 0; i < 3; i++) to.v[i] += o.going.v[i] * std::min(age, 0.25f);
        const float off = distance(at, to);
        if (off < 0.05f) continue;
        const float k = off > kSnap ? 1.f : 1.f - std::exp(-5.f * dt);
        for (int i = 0; i < 3; i++) wrf(object + 0xA8 + u32(i) * 4, at.v[i] + (to.v[i] - at.v[i]) * k);
        float rot[9];
        for (u32 i = 0; i < 9; i++) rot[i] = rdf(object + 0x84 + i * 4);
        turnToward(rot, o.turned, k);
        for (u32 i = 0; i < 9; i++) wrf(object + 0x84 + i * 4, rot[i]);
    }
}

// --- the partner's craft ---
void movePartner(Ctx& c, bool cinematic, double t, float dt) {
    const u32 craft = partnerCraft(c);
    if (!craft) return;
    const float age = float(t - s_p.at);
    const bool seen = together() && !cinematic && !(s_p.flags & Cinematic) && (s_p.flags & Flying) && s_p.state == 0 && age < 3;
    if (seen) {
        Vec to = s_p.pos;
        for (int i = 0; i < 3; i++) to.v[i] += s_p.vel.v[i] * std::min(age, 0.3f);
        const float k = !s_p.shown || distance(s_p.showPos, to) > kSnap ? 1.f : 1.f - std::exp(-12.f * dt);
        for (int i = 0; i < 3; i++) {
            if (k < 1) s_p.showPos.v[i] += s_p.vel.v[i] * dt;
            s_p.showPos.v[i] += (to.v[i] - s_p.showPos.v[i]) * k;
        }
        if (k >= 1)
            for (int i = 0; i < 9; i++) s_p.showRot[i] = float(s_p.turned.r[i]) / 32767.f;
        else turnToward(s_p.showRot, s_p.turned, 1.f - std::exp(-15.f * dt));
    } else {  // out of the way: far below the level
        const u32 me = playerCraftNow();
        s_p.showPos = me ? rdVec(me + 0xA8) : Vec{};
        s_p.showPos.v[1] -= 3500;
        static const float kLevel[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
        memcpy(s_p.showRot, kLevel, sizeof kLevel);
    }
    if (seen != s_p.shown) logf("coop", "the partner's craft is %s", seen ? "here" : "out of sight");
    s_p.shown = seen;
    placeCraft(c, craft, s_p.showPos.v, s_p.showRot);
    for (u32 i = 0; i < 3; i++) wrf(craft + 0xB4 + i * 4, seen ? s_p.vel.v[i] : 0.f);
    wrf(craft + 0x6F4, 1000);  // (its own game counts its health)
}

// --- the level's scripts: counters and event bits, the host's against ours ---
void readValues(s32* v) {
    for (u32 i = 0; i < kCounters; i++) v[i] = s32(rd32(GA(0x7FDE82A4u) + i * 4));
    for (u32 i = 0; i < kEventWords; i++) v[kCounters + i] = s32(rd32(GA(0x7FDE8294u) + i * 4));
}
void takeValues(const std::string& message) {
    In in(message);
    in.get<u32>();
    s32 now[kCounters + kEventWords], theirs[kCounters + kEventWords];
    readValues(now);
    for (s32& v : theirs) v = in.get<s32>();
    if (!in.ok) return;
    for (u32 i = 0; i < std::size(now); i++) {
        const bool same = theirs[i] == now[i], still = theirs[i] == s_theirValues[i] && now[i] == s_ourValues[i];
        s_differs[i] = same ? 0 : still ? s_differs[i] + 1 : 1;
        s_theirValues[i] = theirs[i], s_ourValues[i] = now[i];
        if (s_differs[i] < 3) continue;
        s_differs[i] = 0;
        const u32 at = i < kCounters ? GA(0x7FDE82A4u) + i * 4 : GA(0x7FDE8294u) + (i - kCounters) * 4;
        wr32(at, u32(theirs[i]));
        logf("coop", "%s %u was %d here, %d in the host's game: put right", i < kCounters ? "counter" : "event word", i < kCounters ? i : i - kCounters, now[i], theirs[i]);
    }
}

void endMission(bool won, u32 reason, bool aborted) {  // as the script's action does (0x2F), or the pause screen's ABORT
    s_endFromThem = true;
    if (rd8(GA(0x7FDE821Au))) return;
    wr8(GA(0x7FDE8271u), won ? 1 : 0);
    wr32(GA(0x7FDE8274u), reason);
    if (aborted) wr32(GA(0x7FDE8254u), 2), wr8(GA(0x7FDE8270u), 1);
    wr8(GA(0x7FDE821Au), 1);
    logf("coop", "the mission ends with the partner's: %s", aborted ? "aborted" : won ? "won" : "failed");
}

// false: keep it, this game is not that far yet
bool takeMessage(Ctx& c, const std::string& m) {
    In in(m);
    const u32 tag = in.get<u32>();
    if (!in.ok) return true;
    if (s_next.have && tag >> 8 == s_next.attempt) return false;  // (this game is not in it yet)
    if (tag >> 8 != s_attempt || tag < s_tag) return true;        // (over)
    if (!s_inLoop || tag != s_tag) return false;
    switch (m[0]) {
    case MsgCraft:
        if (const u32 type = in.get<u32>(); in.ok && type < 15) s_p.craft = int(type), s_p.craftTag = tag;
        break;
    case MsgHit:
    case MsgTrip:
    case MsgDead: {
        if (m.size() < 8) break;
        Name name;
        name.record = in.get<u16>(), name.nth = in.get<u8>();
        if (!takeHit(c, m)) s_waiting.push_back({name, m, seconds() + 60});
        break;
    }
    case MsgBolt:
    case MsgTorpedo:
    case MsgFlash: takeShot(c, m); break;
    case MsgSkip:
        s_skipScene = int(in.get<u32>());
        s_skipUntil = seconds() + 4;
        break;
    case MsgLife:
        if (const u8 lives = rd8(GA(0x800962EEu)); lives > 1) {
            wr8(GA(0x800962EEu), u8(lives - 1));
            coop::note("YOUR PARTNER TOOK ONE OF YOUR SHIPS");
        }
        break;
    case MsgEnd: {
        const u8 won = in.get<u8>(), aborted = in.get<u8>();
        const u32 reason = in.get<u32>();
        if (in.ok) endMission(won != 0, reason, aborted != 0);
        break;
    }
    case MsgScript: takeValues(m); break;
    }
    return true;
}

static bool inHangar() {
    const u32 scene = rd32(GA(0x7FDE822Cu));
    return rd32(GA(0x7FDE8254u)) == 1 && scene >= 18 && scene <= 21;
}
void sendState(bool cinematic, double t) {
    const u32 me = playerCraftNow();
    const bool paused = rd32(GA(0x7FDE8668u)) == 2;
    u8 flags = 0;
    if (s_inLoop && s_attempt) flags |= Loaded;
    if (s_inLoop && paused) flags |= Paused;
    if (cinematic) flags |= Cinematic;
    if (s_inLoop && me) flags |= Flying;
    if (inHangar()) flags |= InHangar;
    Out m('p');
    m << s_tag << ++s_seq << flags << u8(rd8(GA(0x800962EEu)));
    const bool craft = s_inLoop && me;
    m << u8(craft ? rd32(me + 0x370) : 0) << (craft ? rdf(me + 0x6F4) : 0.f);
    Vec speed = craft ? rdVec(me + 0xB4) : Vec{};
    if (!sane(speed)) speed = Vec{};  // (junk until the craft's first update)
    m << (craft ? rdVec(me + 0xA8) : Vec{}) << speed << (craft ? rdTurned(me + 0x84) : Turned{});
    coopnet::sendState(m.s.data(), int(m.s.size()));
    s_sentAt = t;
}
void takeState(const std::string& message, double t) {
    In in(message);
    const u32 tag = in.get<u32>(), seq = in.get<u32>();
    if (s32(seq - s_p.seq) <= 0 && s_p.seq) return;  // (overtaken)
    const u8 flags = in.get<u8>(), lives = in.get<u8>(), state = in.get<u8>();
    const float health = in.get<float>();
    const Vec pos = in.get<Vec>(), vel = in.get<Vec>();
    const Turned turned = in.get<Turned>();
    if (!in.ok || !sane(pos) || !sane(vel)) return;
    s_p.tag = tag, s_p.seq = seq, s_p.flags = flags, s_p.lives = lives, s_p.state = state, s_p.health = health;
    s_p.pos = pos, s_p.vel = vel, s_p.turned = turned, s_p.at = t;
}

void newPartner() {
    s_partnerSeen = coopnet::partner();
    s_p = Partner{};
    s_partnerName.clear();
    s_attempt = 0, s_tag = 0, s_next.have = false;
    s_early.clear(), s_waiting.clear();
    Out m(MsgHello);
    m.s += settings::get().coopName;
    tell(m);
}
// The menus' loop may end: the movie behind them is stopped and gone. Every way out the game has waits for that (LeaveSetup
// 0x7FD73690 and LeaveUpdate: 0x7FD30A38, 0x7FD30AC0). Ended at once, the movie stayed: each mission started that way left
// 1 MB less memory, and the next screen with a movie could crash on the old one (#119). The front end is kept from
// changing screens or movies meanwhile (+0x00 the next screen, 38 none; +0x6791 the next movie, 20 none).
constexpr u8 kNoScreen = 38, kNoMovie = 20;
bool menusOver(Ctx& c) {
    const u32 mode = rd32(GA(0x7FDE8254u)), menus = mode == 6 || mode == 7 ? rd32(GA(0x800962E8u)) : 0;
    if (menus) wr8(menus, kNoScreen), wr8(menus + 0x6791, kNoMovie);
    callGame(c, GA(0x7FD30A38u));
    return callGame(c, GA(0x7FD30AC0u)) & 0xFF;
}
void startMission(u32 mission, u32 start, u32 craft) {
    // From the front end straight into a mission: what its own ways in write (the hangar, REPLAY MISSION 0x7FD73690) -
    // mission mode, the mission, its start point, the craft (an index into the table at 0x7FDBEA78; -1: the mission's
    // own) - and the byte that ends the front end's loop (0x7FC02128)
    wr32(GA(0x7FDE8254u), 3);
    wr32(GA(0x7FDE8258u), mission);
    wr32(GA(0x7FDE825Cu), start);
    wr32(GA(0x7FDE826Cu), craft);
    wr8(GA(0x7FDE8219u), 1);
    logf("coop", "mission %u starts (start point %u, craft %d)", mission, start, int(craft));
}
// As SELECT MISSION does (0x7FD806C0): 0x7FD8057C gives the mission's way in - through a hangar (mode 1, which one) or
// straight (mode 3, the craft)
void enterMission(Ctx& c, u32 mission) {
    const u32 mode = GA(0x7FDE8254u);
    wr32(GA(0x7FDE8258u), mission);
    c.r[6] = GA(0x7FDE826Cu);
    const u32 start = callGame(c, GA(0x7FD8057Cu), mission, mode, GA(0x7FDE8264u));
    wr32(GA(0x7FDE825Cu), start);
    wr8(GA(0x7FDE8219u), 1);
    logf("coop", "to mission %u: %s", mission, rd32(mode) == 1 ? "its hangar" : "straight");
}
u32 s_count = 0;  // attempts at missions so far (the host's)
std::string s_note;
double s_noteUntil = 0;

void tests(Ctx& c) {
    static const char* what = getenv("R2_COOP_TEST");
    static bool opened = false;
    if (what && !opened) {
        opened = true;
        coopnet::Link link;
        link.host = !strcmp(what, "host");
        link.code = "FILE";
        link.direct = !envFlag("R2_COOP_RELAY");
        link.name = what;
        link.listed = envFlag("R2_COOP_LISTED");
        coopnet::open(link);
    }
    static const char* own = getenv("R2_COOP_CRAFT");
    if (own && *own && !host() && !s_inLoop && s_next.have) s_last = {s_next.mission, u32(atoi(own))};
    static const char* todo = getenv("R2_COOP_DO");
    if (todo && *todo && s_inLoop && together() && !s_held && viXfbLines() >= 400 && rd32(playerCraftNow() + 0x370) == 0) {
        static double played = 0, last = 0;
        const double now = seconds();
        if (now - last < 0.5) played += now - last;
        last = now;
        if (played >= atof(todo)) {
            const char* act = strchr(todo, ':');
            act = act ? act + 1 : "";
            const Vec at = rdVec(playerCraftNow() + 0xA8);
            logf("test", "R2_COOP_DO: %s; part %X, me %.0f %.0f %.0f, partner %.0f %.0f %.0f",
                 std::string(act, strcspn(act, ",")).c_str(), s_tag, at.v[0], at.v[1], at.v[2], s_p.pos.v[0], s_p.pos.v[1], s_p.pos.v[2]);
            if (!strncmp(act, "craft", 5)) {  // (CraftChange, from CraftSelectUpdate)
                callGame(c, GA(0x7FC44664u), GA(0x7FDEFE14u), u32(atoi(act + 5)));
                callGame(c, GA(0x7FC45838u), GA(0x7FDEFE14u), u32(atoi(act + 5)), 1);
            } else if (!strncmp(act, "win", 3)) {
                wr8(GA(0x7FDE8271u), 1), wr32(GA(0x7FDE8274u), 1), wr8(GA(0x7FDE821Au), 1);
            } else if (!strncmp(act, "hits", 4)) {  // (as 1.6 sent a missile's: with an id of its own; no damage)
                u32 k = 1;
                for (int i = 0; i < 40; i++)
                    for (const auto& [name, o] : s_things) {
                        k = k * 1664525u + 1013904223u;
                        Out m(MsgHit);
                        m << s_tag << name.record << name.nth << u8(1) << (k & 0x00010FFFu) << 1u << 4u << 0u << Vec{{0, 0, 1}} << u8(0);
                        tell(m);
                    }
            }
            if (!strncmp(act, "dead", 4)) {
                Out m(MsgDead);
                m << s_tag << u16(atoi(act + 4)) << u8(0) << u8(0);
                tell(m);
            }
            if (float x, y, z; sscanf(act, "go%f/%f/%f", &x, &y, &z) == 3) {
                const u32 me = playerCraftNow();
                float pos[3] = {x, y, z}, rot[9];
                for (u32 i = 0; i < 9; i++) rot[i] = rdf(me + 0x84 + i * 4);
                placeCraft(c, me, pos, rot);
            }
            if (!strncmp(act, "kill", 4) || !strncmp(act, "look", 4) || !strncmp(act, "trip", 4) || !strncmp(act, "quiet", 5)) {
                const bool quiet = act[0] == 'q', trip = quiet || act[0] == 't', look = act[0] == 'l';
                // (the nearest walker is known by the USA disc's table: a walker's record, trip88, works on every disc)
                const bool byRecord = !trip || (!quiet && isdigit(u8(act[4])));
                u32 best = 0;
                for (const auto& [name, o] : s_things) {
                    const u32 object = objectOf(c, o);
                    if (!object || (byRecord ? name.record != atoi(act + 4) : rd32(object + 0x80) != NATIVE(0x7FDD5824u)) || (trip && rd8(object + kFalling))) continue;
                    if (!best || distance(rdVec(object + 0xA8), at) < distance(rdVec(best + 0xA8), at)) best = object;
                }
                const Name* name = best ? nameOf(rd32(best + 0x14)) : nullptr;
                logf("test", "%s object %u/%u (table %08X, %d left)", trip ? "trips" : look ? "looks at" : "kills", name ? name->record : 0, name ? name->nth : 0,
                     best ? rd32(best + 0x80) : 0, best ? int(rd32(best + 0xE4)) : 0);
                if (best && trip) {
                    s_replay = quiet;
                    callGame(c, GA(0x7FD118DCu), best);
                    s_replay = false;
                } else if (best && !look) {
                    for (u32 i = 0; i < 0x90; i += 4) wr32(kHit + i, 0);
                    wr32(kHit, 0xFFFFFFFFu), wr32(kHit + 4, 0xFFFFFFFFu), wr32(kHit + 16, 0x00FFFFFF), wr32(kHit + 20, kHitWay), wr32(kHit + 24, kHitPlace);
                    for (u32 i = 0; i < 12; i += 4) wr32(kHitPlace + i, rd32(best + 0xA8 + i));
                    wr32(kHitPlace + 88, rd32(best + 0x14));
                    callGame(c, GA(0x7FC6D64Cu), kHit, best);
                }
            }
            const char* next = strchr(todo, ',');
            todo = next ? next + 1 : "";
        }
    }
    // (the joining game goes on by itself, as with a pilot chosen: R2_COOP_TEST)
    static const char* t = getenv("R2_COOP_MISSION");
    static int frames = 0;
    if (!t || !*t || frames < 0) return;
    const bool hangar = strstr(t, ":h") != nullptr;  // (from SELECT MISSION, as :s without the hangar)
    const bool straight = strstr(t, ":s") != nullptr;
    if ((hangar || straight ? rd32(GA(0x7FDE8254u)) == 2 && rd32(GA(0x7FDE8668u)) == 0 : rd32(GA(0x7FDE8254u)) == 6 && rd8(GA(0x800962EFu)) == 4) && (!what || coopnet::linked()) && ++frames >= 60 && menusOver(c)) {
        frames = -1;
        const char* colon = strchr(t, ':');
        if (hangar) enterMission(c, u32(atoi(t)));
        else startMission(u32(atoi(t)), 0, colon && !straight ? u32(atoi(colon + 1)) : ~0u);
    }
}
}  // namespace

// --- The game's side of it -------------------------------------------------------------------------
constexpr float kApart = 30;  // between the two craft where the game has one start
// a place (three axes, then the position) moved back along one of its axes (row 0 its side, 6 the way it faces)
static void moveApart(u32 place, u32 row) {
    for (u32 i = 0; i < 3; i++) wrf(place + 0x24 + i * 4, rdf(place + 0x24 + i * 4) - kApart * rdf(place + (row + i) * 4));
}

void hle_LevelObjectSpawn(Ctx& c) {
    const u32 record = c.r[3];
    ORIG(LevelObjectSpawn)(c);
    if (!s_attempt) return;
    newPart();
    const u32 id = c.r[3], number = recordNumber(record);
    if (id == 0xFFFFFFFFu || !number) return;
    // Its name: the record and the first number that is free. A destroyed one keeps its number, one that only went away
    // gives it back: the Death Star's turrets and the soldiers in a group are made and dropped as each player comes and
    // goes, and by a mere count the same turret had another name in each game
    Thing o;
    o.name.record = u16(number);
    {
        Frame f(c);
        for (auto it = s_things.find(o.name); it != s_things.end() && o.name.nth < 255; it = s_things.find(o.name)) {
            if (!it->second.died && !objectOf(c, it->second)) {
                s_names.erase(it->second.id);
                break;
            }
            o.name.nth++;
        }
    }
    o.id = id;
    s_names[id] = o.name;
    s_things[o.name] = o;
}

// every hit there is goes through one of these two (hit, object) / (hit, object's id)
void hle_HitObject(Ctx& c) {
    if (hitCounts(c, c.r[3], c.r[4])) ORIG(HitObject)(c);
    else c.r[3] = 0xFFFFFFFFu;  // (as for one's own side: no damage)
}
void hle_HitObjectId(Ctx& c) {
    if (s_attempt && !s_replay) {
        u32 object;
        {
            Frame f(c);
            object = objectById(c, c.r[4]);
        }
        if (!hitCounts(c, c.r[3], object)) {
            c.r[3] = 0xFFFFFFFFu;
            return;
        }
    }
    ORIG(HitObjectId)(c);
}

// (stats, object, its record, the hit)
void hle_StatsObjectDestroyed(Ctx& c) {
    const u32 stats = c.r[3], object = c.r[4], hit = c.r[6];
    ORIG(StatsObjectDestroyed)(c);
    if (!s_attempt || !object) return;
    if (const Name* name = nameOf(rd32(object + 0x14))) s_things[*name].died = true;
    const u32 from = hit ? rd32(hit + 4) : 0xFFFFFFFFu;
    if (s_replay && from != 0xFFFFFFFFu && from == partnerId()) {  // the partner's kills count for both
        const u32 us = rd32(rd32(kManager) + 8), them = rd32(object + 8);
        if ((us == 1 && them == 2) || (us == 2 && them == 1)) wr32(stats + 0x14, rd32(stats + 0x14) + 1);
    }
    if (s_replay || !together()) return;
    if (const Name* name = nameOf(rd32(object + 0x14))) {
        Out m(MsgDead);
        m << s_tag << name->record << name->nth << u8(isPlayerId(from));
        tell(m);
    }
}

// A walker with a tow cable round its legs, three times (TowCableEnd, MiniTowCableEnd: a wingman's). It is no hit, and
// the other game was told nothing: its walkers stood and went on to the generator (#119). Once it is down in this game,
// a cable of the player's that is still round it does not bring it down again.
void hle_AtatTrip(Ctx& c) {
    const u32 walker = c.r[3];
    const Name* known = s_attempt && walker ? nameOf(rd32(walker + 0x14)) : nullptr;
    if (!known) return ORIG(AtatTrip)(c);
    if (rd8(walker + kFalling)) return;
    const Name name = *known;
    ORIG(AtatTrip)(c);
    if (s_replay || !together()) return;
    Out m(MsgTrip);
    m << s_tag << name.record << name.nth;
    tell(m);
    logf("coop", "walker %u/%u is brought down", name.record, name.nth);
}

// A mission script's new start for the craft (manager, level object), for after a scene and for its next lives: the same
// place in both games. In Strike at the Core, after the turn at the core, the two craft were put inside each other (#119):
// the joining game's goes behind the other's.
void hle_CraftSetStart(Ctx& c) {
    const u32 mgr = c.r[3], start = c.r[4];
    ORIG(CraftSetStart)(c);
    if (!start || mgr != GA(0x7FDEFE14u) || !s_attempt || !coopnet::linked()) return;
    if (!host()) moveApart(mgr + 0x70, 6);
    const Vec at = rdVec(mgr + 0x94);
    logf("coop", "the mission's script gives a new start: %.0f %.0f %.0f", at.v[0], at.v[1], at.v[2]);
}

// (owner's id, hardpoint, kind; size, ?, seconds)
void hle_MuzzleFlash(Ctx& c) {
    if (!s_replay && together() && c.r[3] == playerId()) sendShot(c, MsgFlash, c.r[4], c.r[5], 0);
    ORIG(MuzzleFlash)(c);
}

void hle_MissionLoop(Ctx& c) {
    newPart();
    s_inLoop = true;
    s_loadedAt = seconds();
    s_p.shown = false;
    ORIG(MissionLoop)(c);
    s_inLoop = false;
    s_held = false;
    s_p.shown = false;
}

// the end of the world's update
void hle_StatsTick(Ctx& c) {
    const float dt = std::clamp(float(c.f[1]), 0.f, 0.25f);
    ORIG(StatsTick)(c);
    if (!s_attempt) return;
    Frame f(c);
    const double t = seconds();
    movePartner(c, viXfbLines() < 400, t, dt);
    if (!together()) return;
    moveThings(c, t, dt);
    for (size_t i = 0; i < s_waiting.size();) {
        const Waiting& w = s_waiting[i];
        const bool late = t > w.until;
        if (late && w.message[0] == MsgDead) s_things[w.name].died = true;  // (never made here: its number is used up)
        if (takeHit(c, w.message) || late) s_waiting.erase(s_waiting.begin() + long(i));
        else i++;
    }
}

static u32 s_ownCraft = ~0u;  // the class of this player's craft, as the partner was told
static void tellCraft() {
    s_ownCraft = rd32(GA(0x7FDEFE14u) + 8);
    Out m(MsgCraft);
    m << s_tag << s_ownCraft;
    tell(m);
}

namespace coop {
bool isPartner(u32 craft) { return craft && rd8(kManager + 0xCC) && craft == rd32(kManager); }
bool session() { return coopnet::active(); }
bool replaying() { return s_replay; }

void playerCreated(Ctx& c) {
    if (!s_attempt || !coopnet::linked()) return;
    newPart();
    const u32 mgr = GA(0x7FDEFE14u);
    if (const u32 me = rd32(mgr); me && !host()) {  // side by side, not one inside the other
        Frame f(c);
        // (the Death Star's trench and the second one's tunnel, the parts the game's own craft code tells apart too:
        // one behind the other. Beside it, the wall is there: the craft never came out of it, #116)
        const u32 mission = rd32(GA(0x7FDE822Cu)), part = rd32(GA(0x7FDE8230u));
        const u32 row = (mission == 1 && part == 2) || (mission == 10 && part > 0) ? 6 : 0;
        float pos[3], rot[9];
        for (u32 i = 0; i < 9; i++) rot[i] = rdf(me + 0x84 + i * 4);
        for (u32 i = 0; i < 3; i++) pos[i] = rdf(me + 0xA8 + i * 4) - kApart * rot[row + i];
        for (u32 i = 0; i < 3; i++) wrf(mgr + 0x94 + i * 4, rdf(mgr + 0x94 + i * 4) - kApart * rot[row + i]);
        placeCraft(c, me, pos, rot);
    }
    tellCraft();
}

void missionStart() {
    if (rd32(GA(0x7FDE8254u)) != 3 || rd8(GA(0x800962EFu)) == 5) {  // (5: the attract demo)
        s_attempt = 0;
        return;
    }
    if (!coopnet::linked()) {
        s_attempt = 0, s_next.have = false;
    } else if (host()) {
        // (Strike at the Core starts at its last part for the Millennium Falcon: with two craft, at its first)
        if (rd32(GA(0x7FDE8258u)) == 10 && rd32(GA(0x7FDE825Cu)) == 2) wr32(GA(0x7FDE825Cu), 0);
        s_attempt = s_next.have && s_next.mission == rd32(GA(0x7FDE8258u)) ? s_next.attempt : ++s_count;
        s_next.have = false;
        Out m(MsgMission);
        m << s_attempt << rd32(GA(0x7FDE8258u)) << rd32(GA(0x7FDE825Cu));
        tell(m);
        coopnet::setAbout("Mission " + std::to_string(rd32(GA(0x7FDE8258u))));
        logf("coop", "mission %u, start point %u, with the partner (attempt %u)", rd32(GA(0x7FDE8258u)), rd32(GA(0x7FDE825Cu)), s_attempt);
    } else if (s_next.have) {
        if (rd32(GA(0x7FDE8258u)) != s_next.mission) wr32(GA(0x7FDE826Cu), ~0u);
        wr32(GA(0x7FDE8258u), s_next.mission);
        wr32(GA(0x7FDE825Cu), s_next.start);
        s_attempt = s_next.attempt;
        s_next.have = false;
        logf("coop", "the host's mission %u, start point %u (attempt %u)", s_next.mission, s_next.start, s_attempt);
    } else {
        s_attempt = 0;
    }
    s_tag = 0;
    s_p.craft = -1;
    s_last = {rd32(GA(0x7FDE8258u)), rd32(GA(0x7FDE826Cu))};
}

bool lifeLost() {
    if (!together() || rd8(GA(0x800962EEu)) != 1 || s_p.lives <= 1) return false;
    s_p.lives--;
    Out m(MsgLife);
    m << s_tag;
    tell(m);
    note("YOU TOOK ONE OF YOUR PARTNER'S SHIPS");
    return true;
}

bool skipWanted(u32 scene) {
    if (s_skipScene < 0 || seconds() > s_skipUntil || u32(s_skipScene) != scene || !s_attempt) return false;
    s_skipScene = -1;
    return true;
}
void skipped(u32 scene) {
    if (!s_attempt || !coopnet::linked()) return;
    Out m(MsgSkip);
    m << s_tag << scene;
    tell(m);
}

void boltFired(Ctx& c) {
    if (!s_replay && together()) sendShot(c, MsgBolt, c.r[4], c.r[5], c.r[7] < 0x10000 ? c.r[7] : 0);
}
void torpedoFired(Ctx& c) {
    if (!s_replay && together() && isPlayerId(c.r[5])) sendShot(c, MsgTorpedo, c.r[4], 0, c.r[6] < 0x10000 ? c.r[6] : 0);
}

// The level's area triggers (AreaTriggerUpdate: record, position) with two players: a trigger is entered by the first
// and left by the last. Its list has one mark for "inside", so each trigger is looked at for one player at a time: the
// partner while they are in it, else this one.
bool areaTriggers(Ctx& c, void (*original)(Ctx&)) {
    const u32 record = c.r[3], list = rd32(record + 0x34);
    if (!list || !together() || !s_p.shown) return false;
    const u32 level = rd32(GA(0x7FDECF10u)), table = level ? rd32(level + 84) : 0, count = level ? rd32(level + 80) : 0;
    u32 n = 0;
    while (n < kTriggersMax && rd32(list + n * 4) != 0xFFFFFFFFu) n++;
    if (!table || !n || n == kTriggersMax) return false;
    const auto inside = [&](u32 entry) {
        const u32 k = entry & 0xFFFF;
        if (!k || k > count) return false;
        const u32 r = rd32(table + (k - 1) * 4), kind = rd16(r);
        if (kind != 30 && kind != 31) return false;
        const bool flat = rd32(r + (kind == 31 ? 0x3C : 0x28) + 12) != 0;
        const Vec at = rdVec(r + 0x10), &p = s_p.pos;
        if (rd8(r + 2) == 7) {
            const float dx = at.v[0] - p.v[0], dy = flat ? 0 : at.v[1] - p.v[1], dz = at.v[2] - p.v[2], radius = rdf(r + 0x1C);
            return dx * dx + dy * dy + dz * dz <= radius * radius;
        }
        if (rd8(r + 2) != 6) return false;
        const Vec size = rdVec(r + 0x28);
        for (int i = 0; i < 3; i++)
            if (!(i == 1 && flat) && !(p.v[i] >= at.v[i] && p.v[i] <= at.v[i] + size.v[i])) return false;
        return true;
    };
    std::vector<u32> whose[2];
    for (u32 i = 0; i < n; i++) whose[inside(rd32(list + i * 4))].push_back(i);
    if (whose[1].empty()) return false;
    Frame f(c);
    const u32 position = kMatrix + 0x60, own = c.r[4];
    for (u32 i = 0; i < 3; i++) wrf(position + i * 4, s_p.pos.v[i]);
    for (int who = 0; who < 2; who++) {
        if (whose[who].empty()) continue;
        for (size_t i = 0; i < whose[who].size(); i++) wr32(kTriggers + u32(i) * 4, rd32(list + whose[who][i] * 4));
        wr32(kTriggers + u32(whose[who].size()) * 4, 0xFFFFFFFFu);
        wr32(record + 0x34, kTriggers);
        c.r[3] = record, c.r[4] = who ? position : own;
        original(c);
        for (size_t i = 0; i < whose[who].size(); i++) wr32(list + whose[who][i] * 4, rd32(kTriggers + u32(i) * 4));
        wr32(record + 0x34, list);
    }
    return true;
}

void note(const std::string& text) {
    s_note = text;
    s_noteUntil = seconds() + 4;
    logf("coop", "%s", text.c_str());
}

Overlay overlay() {
    Overlay o;
    if (!coopnet::active()) return o;
    const double t = seconds();
    o.name = s_partnerName.empty() ? "PARTNER" : s_partnerName;
    const bool menus = !s_inLoop && rd32(GA(0x7FDE8254u)) != 1 && rd32(GA(0x7FDE8254u)) != 3 && rd8(GA(0x800962EFu)) != 0x15;
    if (s_held) {
        o.center = (s_p.flags & Loaded) && s_p.tag == s_tag ? "PAUSED BY " + o.name
                   : (s_p.flags & InHangar)                 ? o.name + " IS CHOOSING A CRAFT"
                                                            : "WAITING FOR " + o.name;
    } else if (t < s_noteUntil) {
        o.center = s_note;
    } else if (menus && !coopnet::linked()) {
        if (const std::string code = coopnet::code(); host() && !code.empty()) o.line = "CO-OP GAME OPEN: CODE " + code;
    } else if (menus) {
        o.line = host()     ? o.name + " FLIES WITH YOU: CHOOSE A MISSION"
                 : (s_p.flags & Flying) && !s_next.have ? o.name + " IS IN A MISSION: YOU FLY THE NEXT ONE WITH THEM"
                 : s_pilot ? o.name + " CHOOSES THE MISSION"
                           : "CHOOSE YOUR PILOT, THEN " + o.name + " CHOOSES THE MISSION";
    }
    o.together = together();
    o.lives = s_p.lives;
    // where their craft is on the screen (the camera [0x80095D80]: rows left, up, forward, the position, the projection
    // shown +0xA4)
    const u32 eye = rd32(GA(0x80095D80u));
    if (o.together && s_p.shown && !s_held && rd32(GA(0x7FDE8668u)) == 0 && eye >= 0x7FC00000u && eye < 0x82000000u) {
        const Vec from = rdVec(eye + 0x24);
        float side = 0, up = 0, ahead = 0;
        for (u32 i = 0; i < 3; i++) {
            const float d = s_p.showPos.v[i] - from.v[i];
            side -= d * rdf(eye + i * 4), up += d * rdf(eye + 0x0C + i * 4), ahead += d * rdf(eye + 0x18 + i * 4);
        }
        const float px = rdf(eye + 0xA4), py = rdf(eye + 0xA4 + 0x14), depth = std::max(std::abs(ahead), 1.f);
        if (px > 0.05f && py > 0.05f && px < 50 && py < 50) {
            o.placed = true;
            o.behind = ahead < 1;
            o.x = side * px / depth, o.y = up * py / depth;
            const u32 me = playerCraftNow();
            o.away = me ? distance(rdVec(me + 0xA8), s_p.showPos) : 0;
        }
    }
    return o;
}
std::string partnerName() { return s_partnerName; }

void frame(Ctx& c, bool cinematic) {
    {
        Frame f(c);
        tests(c);
    }
    if (coopnet::partner() != s_partnerSeen) newPartner();
    const double t = seconds();
    if (!coopnet::linked()) {
        if (s_attempt) {
            note("YOUR PARTNER IS GONE: THE MISSION GOES ON");
            s_attempt = 0, s_next.have = false;
            s_early.clear();
        }
        if (s_held) wr8(GA(0x7FDE8218u), 0), s_held = false;
        for (std::string m; coopnet::hear(m) || coopnet::receiveState(m);) {}
        if (s_inLoop && rd8(kManager + 0xCC) && playerCraftNow()) {
            Frame f(c);
            movePartner(c, cinematic, t, 0);  // (out of sight)
        }
        return;
    }
    Frame f(c);
    for (std::string m; coopnet::receiveState(m);) {
        if (m.empty()) continue;
        if (m[0] == 'p') takeState(m, t);
        else if (m[0] == 'o' && together()) takeThings(m, t);
    }
    for (std::string m; coopnet::hear(m);) {
        if (m.empty()) continue;
        if (m[0] == MsgHello) {
            s_partnerName.clear();
            for (const char ch : m.substr(1, 16))
                if (u8(ch) >= 0x20 && u8(ch) < 0x7F) s_partnerName += char(toupper(u8(ch)));
            logf("coop", "the partner is there");
        } else if (m[0] == MsgMission) {
            In in(m);
            const u32 attempt = in.get<u32>(), mission = in.get<u32>(), start = in.get<u32>();
            if (in.ok && !host() && mission < 18 && start < 16 && attempt != s_attempt) {
                s_next = {true, true, s_next.have && s_next.sent && s_next.attempt == attempt, attempt, mission, start};
                logf("coop", "the host starts mission %u", mission);
            }
        } else if (m[0] == MsgHangar) {
            In in(m);
            const u32 attempt = in.get<u32>(), mission = in.get<u32>();
            if (in.ok && !host() && mission < 18) {
                s_next = {true, false, false, attempt, mission, 0};
                logf("coop", "the host is in the hangar for mission %u", mission);
            }
        } else if (m[0] == MsgLeft) {
            In in(m);
            if (in.get<u32>() >> 8 == s_attempt && s_attempt) {
                note("YOUR PARTNER LEFT THE MISSION");
                s_attempt = 0;
            }
        } else {
            s_early.push_back(m);
        }
    }
    for (size_t n = s_early.size(); n; n--) {
        const std::string m = std::move(s_early.front());
        s_early.pop_front();
        if (!takeMessage(c, m)) s_early.push_back(m);
    }

    if (const u32 me = s_inLoop ? rd32(GA(0x7FDEFE14u)) : 0; me && envFlag("R2_COOP_LOG")) {
        static u32 was = ~0u;
        if (const u32 st = rd32(me + 0x370); st != was) {
            const Vec at = rdVec(me + 0xA8);
            logf("coop", "my craft's state %d -> %u at %.0f %.0f %.0f", int(was), st, at.v[0], at.v[1], at.v[2]);
            was = st;
        }
    }
    // the host's mission, here
    static int settled = 0;
    const u32 mode = rd32(GA(0x7FDE8254u));
    const u8 screen = u8(rd8(GA(0x800962EFu)));
    static const bool test = getenv("R2_COOP_TEST") != nullptr;
    if (!s_inLoop && (mode == 2 || mode == 1)) s_pilot = true;
    settled = !s_inLoop && rd32(GA(0x7FDE8668u)) == 0 && (mode == 2 || ((mode == 6 || mode == 7) && screen != 0x15)) && (s_pilot || test) ? settled + 1 : 0;
    if (host()) {
        if (!s_inLoop && inHangar()) {
            if (!s_next.have) {
                s_next = {true, false, true, ++s_count, rd32(GA(0x7FDE8258u)), 0};
                Out m(MsgHangar);
                m << s_next.attempt << s_next.mission;
                tell(m);
                logf("coop", "in the hangar for mission %u with the partner (attempt %u)", s_next.mission, s_next.attempt);
            }
        } else if (s_next.have && settled > 30) {  // back out of it: what the partner has begun ends
            Out m(MsgEnd);
            m << (s_next.attempt << 8) << u8(0) << u8(1) << u32(0);
            tell(m);
            s_next.have = false;
        }
    } else if (s_next.have) {
        const bool leaves = s_next.started || (!s_next.sent && s_pilot);
        if (settled > 30 && leaves && !menusOver(c)) {
            // (the movie behind the menu ends first)
        } else if (settled > 30) {
            if (s_next.started && mode == 6 && s_pilot) {  // (from the title some missions do not fit in memory)
                settled = 0;
                wr32(GA(0x7FDE8254u), 2);
                wr8(GA(0x7FDE8219u), 1);
            } else if (s_next.started) {
                settled = 0;
                startMission(s_next.mission, s_next.start, s_last.mission == s_next.mission ? s_last.craft : ~0u);
            } else if (!s_next.sent && s_pilot) {
                settled = 0;
                if (mode == 2) {
                    s_next.sent = true;
                    enterMission(c, s_next.mission);
                } else {  // (the hangar is entered from SELECT MISSION only)
                    wr32(GA(0x7FDE8254u), 2);
                    wr8(GA(0x7FDE8219u), 1);
                }
            }
        } else if (s_inLoop && !rd8(GA(0x7FDE821Au)) && rd32(GA(0x7FDE8668u)) == 0) {
            // in a mission still: out of it, to the menus (2), or (as Retry mission does, 4) MissionStart comes again
            wr32(GA(0x7FDE8254u), s_next.started ? 4 : 2);
            wr8(GA(0x7FDE8270u), 1);
            wr8(GA(0x7FDE821Au), 1);
            s_endFromThem = true;
        }
    }

    if (s_inLoop && s_attempt) {
        // the partner's craft, once theirs is known; another one when they change theirs in the mission, as here (CraftSelect)
        const u32 me = playerCraftNow();
        if (me && rd32(GA(0x7FDEFE14u) + 8) != s_ownCraft) tellCraft();
        if (s_p.craft >= 0 && s_p.craftTag == s_tag && me && (!rd8(kManager + 0xCC) || rd32(kManager + 8) != u32(s_p.craft)) &&
            partnerFiles(c, u32(s_p.craft))) {
            dropPartner(c);
            makePartner(c, u32(s_p.craft));
        }
        // both loaded, neither in the pause screen: else the world stands still
        const bool here = s_p.tag == s_tag && (s_p.flags & Loaded);
        const bool passed = s_p.tag > s_tag && s_p.tag >> 8 == s_attempt;
        const bool choosing = (s_p.flags & InHangar) && t - s_p.at < 5;
        const bool wait = !here && !passed && (choosing || t - s_loadedAt < kWaitMost);
        const bool hold = !s_over && !rd8(GA(0x7FDE821Au)) && (wait || (here && (s_p.flags & Paused) && t - s_p.at < 3));
        if (hold != s_held) {
            logf("coop", "%s", hold ? wait ? "waiting for the partner's game" : "the partner paused" : "both play");
            s_held = hold;
        }
        wr8(GA(0x7FDE8218u), hold ? 1 : 0);
        // the end
        if (const bool over = rd8(GA(0x7FDE821Au)) != 0; over && !s_over) {
            s_over = true;
            const bool aborted = rd8(GA(0x7FDE8270u)) != 0;
            if (!s_endFromThem) {
                if (aborted && !host()) {
                    Out m(MsgLeft);
                    m << s_tag;
                    tell(m);
                } else {
                    Out m(MsgEnd);
                    m << s_tag << u8(rd8(GA(0x7FDE8271u))) << u8(aborted) << rd32(GA(0x7FDE8274u));
                    tell(m);
                }
            }
        }
        if (together() && !hold) {
            if (t - s_thingsAt >= 1.0 / 15) s_thingsAt = t, sendThings(c, t);
            if (host() && t - s_scriptAt >= 2) {
                s_scriptAt = t;
                s32 v[kCounters + kEventWords];
                readValues(v);
                Out m(MsgScript);
                m << s_tag;
                for (const s32 k : v) m << k;
                tell(m);
            }
        }
    }
    if (t - s_sentAt >= 1.0 / 31) sendState(cinematic, t);
    static double said = 0;
    if (s_inLoop && s_attempt && t - said >= 15) {
        said = t;
        int moving = 0, told = 0, there = 0;
        float off = 0;
        for (const auto& [name, o] : s_things) {
            there += t - o.lookedAt < 1;
            moving += t - o.movedAt < 1.5;
            if (t - o.toldAt < 0.5) told++, off = std::max(off, distance(o.last, o.at));
        }
        const u32 me = playerCraftNow();
        const Vec p = me ? rdVec(me + 0xA8) : Vec{};
        logf("coop", "together %d, part %X / %X; %d objects, %d moving, %d from the partner's game (at most %.0f off); me %.0f %.0f %.0f state %u lives %u; partner %.0f %.0f %.0f state %u lives %u, %.0f ms ago; round trip %d ms; %zu hits waiting",
             together(), s_tag, s_p.tag, there, moving, told, off, p.v[0], p.v[1], p.v[2], me ? rd32(me + 0x370) : 99, rd8(GA(0x800962EEu)),
             s_p.pos.v[0], s_p.pos.v[1], s_p.pos.v[2], s_p.state, s_p.lives, 1000 * (t - s_p.at), coopnet::roundTripMs(), s_waiting.size());
    }
}
}  // namespace coop
}  // namespace rt
