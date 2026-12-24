#pragma once

#include "types.h"

// (0x7FD7D514 to 0x7FD7F450) SHA-1 by Steve Reid, who placed his code in the public domain, and the passcodes' use of it.

struct Sha1Context {
    u32 mState[5];
    u32 mCount[2];                  // +0x14: of bits, the lower half first
    u8 mBuffer[64];                 // +0x1C
};
CHECK_SIZEOF(Sha1Context, 0x5C);

const int kSha1Size = 20;

void Sha1Transform(u32* state, const u8* buffer);           // 64 bytes
void Sha1Update(Sha1Context* context, const u8* data, u32 size);
void Sha1Final(u8* digest, Sha1Context* context);           // digest may be null
const u8* PasscodeHash(const char* code, s32 length);      // SHA-1 a thousand times over, so that nobody finds the codes by trying
