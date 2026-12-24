#pragma once

#include "Game/Hud.hpp"
#include "types.h"

// The menu with the player's orders, chosen with the control pad (part of the HUD).

typedef u32 StateRef;           // as in Game/Level.hpp: a number, and above it what it numbers

void OrdersUpdate(Hud* hud, f32 dt);
void fn_7FCD0BB4(Hud* hud, s32 troops);                     // opens the menu for the ground troops (1) or the wingmen
void fn_7FCD0BE8(Hud* hud, s32 button, bool on);            // lets one of the wingmen's directions be chosen, or not
bool fn_7FCD0C30(Hud* hud, bool on);                        // offers to repair the shield, or no longer; false
void OrdersOfferLocked(Hud* hud, bool on);                  // the same for an attack on what the missiles are locked on
void OrdersSetOpen(Hud* hud, bool open);
void OrdersShow(Hud* hud, s32 page);                        // or kNoPage, which goes back to a page that still waits
void fn_7FCD10B0(Hud* hud);                                 // the menu as each level begins with it
void OrdersFindTargets(Hud* hud);                           // the usual ones: what the level has of certain kinds
void fn_7FCD12F8(Hud* hud, bool wing, StateRef target, bool left, bool wholeKind);     // adds a target
void fn_7FCD14F0(Hud* hud, StateRef troops);                // adds some who take the troops' orders
void OrdersForgetTroops(Hud* hud);
void OrdersTellTroops(Hud* hud, s32 order);                 // 0 defend, 1 attack to the right, 2 retreat, 3 attack to the left
bool OrdersMarkTargets(Hud* hud, bool wing, bool left);     // makes them the kind of object to attack; whether there are any
bool OrdersMarkLocked(Hud* hud);                            // the same with what the missiles are locked on
void fn_7FCD1A94(Hud* hud, s32 troops, const s32* lines);   // sets the voice lines
void OrdersSpeak(Hud* hud, s32 troops, s32 answer);         // up, right, down, left
void OrdersRunScript(Hud* hud);                             // the level's own reaction to an order
void fn_7FCD1C4C(Hud* hud, const void* action);             // a script's action for the HUD
