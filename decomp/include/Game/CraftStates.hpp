#pragma once

#include "Game/Craft.hpp"
#include "types.h"

// The end of the base craft's file: what sends a craft somewhere without the player, and what craft leave out.
void CraftSendOver(Craft* craft);                                       // it is on its way: no weapons, a guess
void CraftSendTo(Craft* craft, u32 what, const Placement* to);          // the base craft's x1ec_
void CraftHold(Craft* craft);
bool CraftIsSent(Craft* craft);
void CraftSendOnto(Craft* craft, u32 object, const Placement* to);      // from right above or below, seen from the object
void CraftSetGoTo(Craft* craft, const Placement* to);
void CraftFree(Craft* craft);                                           // the player flies it again
