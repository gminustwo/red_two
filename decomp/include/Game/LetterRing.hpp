#pragma once

#include "Game/FrontEnd.hpp"

// (0x7FD7B720 on) The ring of letters for the passcodes and the pilots' names; struct LetterRing is in Game/FrontEnd.hpp.

char LetterRingLetter(const LetterRing* ring, s32 letter);          // A to Z, then ! and ?
