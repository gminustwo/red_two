#include "Sdk/Stdio.hpp"

enum { kNeither, kBytes, kWide };

// Decides once whether a file holds bytes (mode < 0) or wide characters (mode > 0). Returns which it is, in the same way.
int fn_80053368(CFile* file, int mode) {
    int result;
    if (!file->mKind) return 0;
    switch (file->mOrientation) {
    case kNeither:
        if (mode > 0)
            file->mOrientation = kWide;
        else if (mode < 0)
            file->mOrientation = kBytes;
        result = mode;
        break;
    case kWide:
        result = 1;
        break;
    case kBytes:
        result = -1;
        break;
    }
    return result;
}
