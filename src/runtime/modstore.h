// The player's mods, and the list of them on https://gminustwo.github.io/mods/red_two/ (the MODS tab).
//
// A mod is a folder of its own in the user folder, mods\<id>\, as its .zip holds it:
//   mod.ini       [mod] id, name, author, version, kind, about (one line), not_with (ids of mods it
//                 can't be on with, commas between), text (a paragraph of its description; any number)
//   textures\     replacement textures with Dolphin's names (tex1_..., .png or .dds)
//   codes.ini     Gecko / Action Replay codes and patches as in Dolphin, for the USA disc;
//                 codes_<game ID>.ini for another one. All of them run while the mod is on.
//   picture.png   its picture in the menu (from the site, where the .zip has none)
// It needs textures or codes, or both. Nothing in a mod is a program: nothing else is taken from a
// .zip. Which ones are on is in the settings (mods_on).
//
// Everything here is called on the game's (the menu's) thread; downloads and pictures are read on
// one of their own and come in through poll().
//
// Automated runs have no mods unless R2_MODS_DIR names a folder of them. R2_MODS_LIST=<address of a
// catalog.json> reads another list (and lets an automated run ask for one).
// R2_MODS_TEST="<seconds>:<get|on|off|remove>:<id>;..." does that at those times after the first frame.
#pragma once
#include <map>
#include <string>
#include <vector>

#include "runtime.h"

namespace rt::modstore {

constexpr const char* kSite = "https://gminustwo.github.io/mods/red_two/";

struct Mod {
    std::string id, name, author, version, kind, about;
    std::string text;  // the paragraphs, a line each
    std::vector<std::string> notWith;
    std::string dir;  // its folder (UTF-8, a separator at the end)
    bool textures = false;
    std::map<std::string, std::string> codes;  // the releases it has codes for (game IDs) and each one's file
    bool on = false;
    bool forDisc(const std::string& gameId) const;  // something of it works with that disc
};

// one in the list on the site
struct Offer {
    std::string id, name, author, version, kind, date, about, url, sha256, thumb;
    u64 size = 0;
};

enum class List { Not, Looking, Here, Failed };
enum class Get { No, Loading, Installing };

void init();          // after the settings: which mods are there
void discKnown();     // the disc's release is chosen: the codes of the mods that are on
std::string dir();    // the mods' folder ("" in automated runs)
const std::vector<Mod>& mods();
const Mod* find(const std::string& id);

// On or off, at once. On: those it can't be on with go off. Returns what there is to say ("" nothing).
std::string setOn(const std::string& id, bool on);
std::string remove(const std::string& id);  // its folder too

void look();  // ask for the list (once; again after a failure)
List listState();
const std::vector<Offer>& offers();
const Offer* newer(const Mod& mod);  // a later version of it in the list
void get(const std::string& id);     // download, check, unpack and switch on
Get getting(const std::string& id, float* part = nullptr);
std::string takeMessage();  // how the last download went, once ("" nothing new)

// A mod's picture (an ImGui texture) once it is read, else nullptr; asks for it
void* picture(const std::string& id, bool offer, float* aspect);

void poll();  // once a frame (the menu's, open or not)

}  // namespace rt::modstore
