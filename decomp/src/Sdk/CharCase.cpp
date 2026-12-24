#include "Sdk/String.hpp"

extern const u8 gLowerCase[256];        // 80061CD8

int fn_80050D2C(int c) {
    return c == -1 ? -1 : gLowerCase[static_cast<u8>(c)];
}
