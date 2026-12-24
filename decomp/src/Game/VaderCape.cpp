#include "Game/VaderCape.hpp"

#include "Engine/Cloth.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftEdge.hpp"
#include "Game/HangarPilot.hpp"
#include "Game/ObjBalloonCloth.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"

#ifndef __MWERKS__              // operator new is MemNew, which may return null; and the game's destructor
void* operator new(unsigned long size) { return MemNew(size); }
LargeVector::~LargeVector() { fn_7FC2BC10(this, -1); }
#endif

enum {
    kNetColumns = 25,           // how the cloth starts, a square of points; the cape uses only the first ones
    kNetRows = 21,
    kNumNetPoints = kNetColumns * kNetRows,
    kCapeColumns = 13,
    kCapeRows = 11,
    kNumCapePoints = kCapeColumns * kCapeRows,
    kNumHeld = 2 * kCapeColumns,
    kNumSpheres = 32
};

// The game has the tables of a smaller cape in front of the ones it uses: 5 by 4 points.
extern const u32 kSmallCapeBones[20] = {
    230, 234, 238, 242, 246, 231, 235, 239, 243, 247, 232, 236, 240, 244, 248, 233, 237, 241, 245, 249,
};
extern const u32 kSmallCapeParentBones[20] = {
    kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, 230, 234, 238, 242, 246, 231, 235, 239, 243, 247, 232, 236, 240, 244, 248,
};
extern const u32 kSmallCapeParents[20] = {
    kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14,
};
extern const u32 kSmallCapeHeld[10] = {
    0, 5, 1, 6, 2, 7, 3, 8, 4, 9,
};
extern const u32 kSmallCapeBeside[20][2] = {
    {kNoBone, 1}, {0, 2}, {1, 3}, {2, 4}, {3, kNoBone}, {kNoBone, 6}, {5, 7}, {6, 8}, {7, 9}, {8, kNoBone}, {kNoBone, 11},
    {10, 12}, {11, 13}, {12, 14}, {13, kNoBone}, {kNoBone, 16}, {15, 17}, {16, 18}, {17, 19}, {18, kNoBone},
};
extern const ClothPair kSmallCapeStretch[31] = {
    {0, 1}, {1, 2}, {2, 3}, {3, 4}, {0, 5}, {1, 6}, {5, 6}, {2, 7}, {6, 7}, {3, 8}, {7, 8}, {4, 9}, {8, 9}, {5, 10}, {6, 11},
    {10, 11}, {7, 12}, {11, 12}, {8, 13}, {12, 13}, {9, 14}, {13, 14}, {10, 15}, {11, 16}, {15, 16}, {12, 17}, {16, 17},
    {13, 18}, {17, 18}, {14, 19}, {18, 19},
};
extern const ClothPair kSmallCapeShear[24] = {
    {5, 1}, {6, 2}, {7, 3}, {8, 4}, {0, 6}, {10, 6}, {1, 7}, {11, 7}, {2, 8}, {12, 8}, {3, 9}, {13, 9}, {5, 11}, {15, 11},
    {6, 12}, {16, 12}, {7, 13}, {17, 13}, {8, 14}, {18, 14}, {10, 16}, {11, 17}, {12, 18}, {13, 19},
};
extern const ClothPair kSmallCapeBend[22] = {
    {0, 10}, {0, 2}, {1, 11}, {1, 3}, {2, 12}, {2, 4}, {3, 13}, {4, 14}, {5, 15}, {5, 7}, {6, 16}, {6, 8}, {7, 17}, {7, 9},
    {8, 18}, {9, 19}, {10, 12}, {11, 13}, {12, 14}, {15, 17}, {16, 18}, {17, 19},
};

// The cape: 13 by 11 points. For each point its bone, the bone above that points at it, and the point of that one
extern const u32 kCapeBones[143] = {
    107, 96, 85, 118, 129, 140, 151, 162, 173, 184, 195, 206, 217, 108, 97, 86, 119, 130, 141, 152, 163, 174, 185, 196, 207,
    218, 109, 98, 87, 120, 131, 142, 153, 164, 175, 186, 197, 208, 219, 110, 99, 88, 121, 132, 143, 154, 165, 176, 187, 198,
    209, 220, 111, 100, 89, 122, 133, 144, 155, 166, 177, 188, 199, 210, 221, 112, 101, 90, 123, 134, 145, 156, 167, 178, 189,
    200, 211, 222, 113, 102, 91, 124, 135, 146, 157, 168, 179, 190, 201, 212, 223, 114, 103, 92, 125, 136, 147, 158, 169, 180,
    191, 202, 213, 224, 115, 104, 93, 126, 137, 148, 159, 170, 181, 192, 203, 214, 225, 116, 105, 94, 127, 138, 149, 160, 171,
    182, 193, 204, 215, 226, 117, 106, 95, 128, 139, 150, 161, 172, 183, 194, 205, 216, 227,
};
extern const u32 kCapeParentBones[143] = {
    kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, 107,
    96, 85, 118, 129, 140, 151, 162, 173, 184, 195, 206, 217, 108, 97, 86, 119, 130, 141, 152, 163, 174, 185, 196, 207, 218,
    109, 98, 87, 120, 131, 142, 153, 164, 175, 186, 197, 208, 219, 110, 99, 88, 121, 132, 143, 154, 165, 176, 187, 198, 209,
    220, 111, 100, 89, 122, 133, 144, 155, 166, 177, 188, 199, 210, 221, 112, 101, 90, 123, 134, 145, 156, 167, 178, 189, 200,
    211, 222, 113, 102, 91, 124, 135, 146, 157, 168, 179, 190, 201, 212, 223, 114, 103, 92, 125, 136, 147, 158, 169, 180, 191,
    202, 213, 224, 115, 104, 93, 126, 137, 148, 159, 170, 181, 192, 203, 214, 225, 116, 105, 94, 127, 138, 149, 160, 171, 182,
    193, 204, 215, 226,
};
extern const u32 kCapeParents[143] = {
    kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, kNoBone, 0, 1,
    2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34,
    35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65,
    66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96,
    97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121,
    122, 123, 124, 125, 126, 127, 128, 129,
};
// The points that hang on him: the first two rows
extern const u32 kCapeHeld[26] = {
    0, 13, 1, 14, 2, 15, 3, 16, 4, 17, 5, 18, 6, 19, 7, 20, 8, 21, 9, 22, 10, 23, 11, 24, 12, 25,
};
// The points to the left and to the right in the same row
extern const u32 kCapeBeside[143][2] = {
    {kNoBone, 1}, {0, 2}, {1, 3}, {2, 4}, {3, 5}, {4, 6}, {5, 7}, {6, 8}, {7, 9}, {8, 10}, {9, 11}, {10, 12}, {11, kNoBone},
    {kNoBone, 14}, {13, 15}, {14, 16}, {15, 17}, {16, 18}, {17, 19}, {18, 20}, {19, 21}, {20, 22}, {21, 23}, {22, 24}, {23, 25},
    {24, kNoBone}, {kNoBone, 27}, {26, 28}, {27, 29}, {28, 30}, {29, 31}, {30, 32}, {31, 33}, {32, 34}, {33, 35}, {34, 36},
    {35, 37}, {36, 38}, {37, kNoBone}, {kNoBone, 40}, {39, 41}, {40, 42}, {41, 43}, {42, 44}, {43, 45}, {44, 46}, {45, 47},
    {46, 48}, {47, 49}, {48, 50}, {49, 51}, {50, kNoBone}, {kNoBone, 53}, {52, 54}, {53, 55}, {54, 56}, {55, 57}, {56, 58},
    {57, 59}, {58, 60}, {59, 61}, {60, 62}, {61, 63}, {62, 64}, {63, kNoBone}, {kNoBone, 66}, {65, 67}, {66, 68}, {67, 69},
    {68, 70}, {69, 71}, {70, 72}, {71, 73}, {72, 74}, {73, 75}, {74, 76}, {75, 77}, {76, kNoBone}, {kNoBone, 79}, {78, 80},
    {79, 81}, {80, 82}, {81, 83}, {82, 84}, {83, 85}, {84, 86}, {85, 87}, {86, 88}, {87, 89}, {88, 90}, {89, kNoBone},
    {kNoBone, 92}, {91, 93}, {92, 94}, {93, 95}, {94, 96}, {95, 97}, {96, 98}, {97, 99}, {98, 100}, {99, 101}, {100, 102},
    {101, 103}, {102, kNoBone}, {kNoBone, 105}, {104, 106}, {105, 107}, {106, 108}, {107, 109}, {108, 110}, {109, 111},
    {110, 112}, {111, 113}, {112, 114}, {113, 115}, {114, 116}, {115, kNoBone}, {kNoBone, 118}, {117, 119}, {118, 120},
    {119, 121}, {120, 122}, {121, 123}, {122, 124}, {123, 125}, {124, 126}, {125, 127}, {126, 128}, {127, 129}, {128, kNoBone},
    {kNoBone, 131}, {130, 132}, {131, 133}, {132, 134}, {133, 135}, {134, 136}, {135, 137}, {136, 138}, {137, 139}, {138, 140},
    {139, 141}, {140, 142}, {141, kNoBone},
};
// The springs
extern const ClothPair kCapeStretch[262] = {
    {0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 5}, {5, 6}, {6, 7}, {7, 8}, {8, 9}, {9, 10}, {10, 11}, {11, 12}, {0, 13}, {1, 14},
    {13, 14}, {2, 15}, {14, 15}, {3, 16}, {15, 16}, {4, 17}, {16, 17}, {5, 18}, {17, 18}, {6, 19}, {18, 19}, {7, 20}, {19, 20},
    {8, 21}, {20, 21}, {9, 22}, {21, 22}, {10, 23}, {22, 23}, {11, 24}, {23, 24}, {12, 25}, {24, 25}, {13, 26}, {14, 27},
    {26, 27}, {15, 28}, {27, 28}, {16, 29}, {28, 29}, {17, 30}, {29, 30}, {18, 31}, {30, 31}, {19, 32}, {31, 32}, {20, 33},
    {32, 33}, {21, 34}, {33, 34}, {22, 35}, {34, 35}, {23, 36}, {35, 36}, {24, 37}, {36, 37}, {25, 38}, {37, 38}, {26, 39},
    {27, 40}, {39, 40}, {28, 41}, {40, 41}, {29, 42}, {41, 42}, {30, 43}, {42, 43}, {31, 44}, {43, 44}, {32, 45}, {44, 45},
    {33, 46}, {45, 46}, {34, 47}, {46, 47}, {35, 48}, {47, 48}, {36, 49}, {48, 49}, {37, 50}, {49, 50}, {38, 51}, {50, 51},
    {39, 52}, {40, 53}, {52, 53}, {41, 54}, {53, 54}, {42, 55}, {54, 55}, {43, 56}, {55, 56}, {44, 57}, {56, 57}, {45, 58},
    {57, 58}, {46, 59}, {58, 59}, {47, 60}, {59, 60}, {48, 61}, {60, 61}, {49, 62}, {61, 62}, {50, 63}, {62, 63}, {51, 64},
    {63, 64}, {52, 65}, {53, 66}, {65, 66}, {54, 67}, {66, 67}, {55, 68}, {67, 68}, {56, 69}, {68, 69}, {57, 70}, {69, 70},
    {58, 71}, {70, 71}, {59, 72}, {71, 72}, {60, 73}, {72, 73}, {61, 74}, {73, 74}, {62, 75}, {74, 75}, {63, 76}, {75, 76},
    {64, 77}, {76, 77}, {65, 78}, {66, 79}, {78, 79}, {67, 80}, {79, 80}, {68, 81}, {80, 81}, {69, 82}, {81, 82}, {70, 83},
    {82, 83}, {71, 84}, {83, 84}, {72, 85}, {84, 85}, {73, 86}, {85, 86}, {74, 87}, {86, 87}, {75, 88}, {87, 88}, {76, 89},
    {88, 89}, {77, 90}, {89, 90}, {78, 91}, {79, 92}, {91, 92}, {80, 93}, {92, 93}, {81, 94}, {93, 94}, {82, 95}, {94, 95},
    {83, 96}, {95, 96}, {84, 97}, {96, 97}, {85, 98}, {97, 98}, {86, 99}, {98, 99}, {87, 100}, {99, 100}, {88, 101}, {100, 101},
    {89, 102}, {101, 102}, {90, 103}, {102, 103}, {91, 104}, {92, 105}, {104, 105}, {93, 106}, {105, 106}, {94, 107},
    {106, 107}, {95, 108}, {107, 108}, {96, 109}, {108, 109}, {97, 110}, {109, 110}, {98, 111}, {110, 111}, {99, 112},
    {111, 112}, {100, 113}, {112, 113}, {101, 114}, {113, 114}, {102, 115}, {114, 115}, {103, 116}, {115, 116}, {104, 117},
    {105, 118}, {117, 118}, {106, 119}, {118, 119}, {107, 120}, {119, 120}, {108, 121}, {120, 121}, {109, 122}, {121, 122},
    {110, 123}, {122, 123}, {111, 124}, {123, 124}, {112, 125}, {124, 125}, {113, 126}, {125, 126}, {114, 127}, {126, 127},
    {115, 128}, {127, 128}, {116, 129}, {128, 129}, {117, 130}, {118, 131}, {130, 131}, {119, 132}, {131, 132}, {120, 133},
    {132, 133}, {121, 134}, {133, 134}, {122, 135}, {134, 135}, {123, 136}, {135, 136}, {124, 137}, {136, 137}, {125, 138},
    {137, 138}, {126, 139}, {138, 139}, {127, 140}, {139, 140}, {128, 141}, {140, 141}, {129, 142}, {141, 142},
};
extern const ClothPair kCapeShear[240] = {
    {13, 1}, {14, 2}, {15, 3}, {16, 4}, {17, 5}, {18, 6}, {19, 7}, {20, 8}, {21, 9}, {22, 10}, {23, 11}, {24, 12}, {0, 14},
    {26, 14}, {1, 15}, {27, 15}, {2, 16}, {28, 16}, {3, 17}, {29, 17}, {4, 18}, {30, 18}, {5, 19}, {31, 19}, {6, 20}, {32, 20},
    {7, 21}, {33, 21}, {8, 22}, {34, 22}, {9, 23}, {35, 23}, {10, 24}, {36, 24}, {11, 25}, {37, 25}, {13, 27}, {39, 27},
    {14, 28}, {40, 28}, {15, 29}, {41, 29}, {16, 30}, {42, 30}, {17, 31}, {43, 31}, {18, 32}, {44, 32}, {19, 33}, {45, 33},
    {20, 34}, {46, 34}, {21, 35}, {47, 35}, {22, 36}, {48, 36}, {23, 37}, {49, 37}, {24, 38}, {50, 38}, {26, 40}, {52, 40},
    {27, 41}, {53, 41}, {28, 42}, {54, 42}, {29, 43}, {55, 43}, {30, 44}, {56, 44}, {31, 45}, {57, 45}, {32, 46}, {58, 46},
    {33, 47}, {59, 47}, {34, 48}, {60, 48}, {35, 49}, {61, 49}, {36, 50}, {62, 50}, {37, 51}, {63, 51}, {39, 53}, {65, 53},
    {40, 54}, {66, 54}, {41, 55}, {67, 55}, {42, 56}, {68, 56}, {43, 57}, {69, 57}, {44, 58}, {70, 58}, {45, 59}, {71, 59},
    {46, 60}, {72, 60}, {47, 61}, {73, 61}, {48, 62}, {74, 62}, {49, 63}, {75, 63}, {50, 64}, {76, 64}, {52, 66}, {78, 66},
    {53, 67}, {79, 67}, {54, 68}, {80, 68}, {55, 69}, {81, 69}, {56, 70}, {82, 70}, {57, 71}, {83, 71}, {58, 72}, {84, 72},
    {59, 73}, {85, 73}, {60, 74}, {86, 74}, {61, 75}, {87, 75}, {62, 76}, {88, 76}, {63, 77}, {89, 77}, {65, 79}, {91, 79},
    {66, 80}, {92, 80}, {67, 81}, {93, 81}, {68, 82}, {94, 82}, {69, 83}, {95, 83}, {70, 84}, {96, 84}, {71, 85}, {97, 85},
    {72, 86}, {98, 86}, {73, 87}, {99, 87}, {74, 88}, {100, 88}, {75, 89}, {101, 89}, {76, 90}, {102, 90}, {78, 92}, {104, 92},
    {79, 93}, {105, 93}, {80, 94}, {106, 94}, {81, 95}, {107, 95}, {82, 96}, {108, 96}, {83, 97}, {109, 97}, {84, 98},
    {110, 98}, {85, 99}, {111, 99}, {86, 100}, {112, 100}, {87, 101}, {113, 101}, {88, 102}, {114, 102}, {89, 103}, {115, 103},
    {91, 105}, {117, 105}, {92, 106}, {118, 106}, {93, 107}, {119, 107}, {94, 108}, {120, 108}, {95, 109}, {121, 109},
    {96, 110}, {122, 110}, {97, 111}, {123, 111}, {98, 112}, {124, 112}, {99, 113}, {125, 113}, {100, 114}, {126, 114},
    {101, 115}, {127, 115}, {102, 116}, {128, 116}, {104, 118}, {130, 118}, {105, 119}, {131, 119}, {106, 120}, {132, 120},
    {107, 121}, {133, 121}, {108, 122}, {134, 122}, {109, 123}, {135, 123}, {110, 124}, {136, 124}, {111, 125}, {137, 125},
    {112, 126}, {138, 126}, {113, 127}, {139, 127}, {114, 128}, {140, 128}, {115, 129}, {141, 129}, {117, 131}, {118, 132},
    {119, 133}, {120, 134}, {121, 135}, {122, 136}, {123, 137}, {124, 138}, {125, 139}, {126, 140}, {127, 141}, {128, 142},
};
extern const ClothPair kCapeBend[238] = {
    {0, 26}, {0, 2}, {1, 27}, {1, 3}, {2, 28}, {2, 4}, {3, 29}, {3, 5}, {4, 30}, {4, 6}, {5, 31}, {5, 7}, {6, 32}, {6, 8},
    {7, 33}, {7, 9}, {8, 34}, {8, 10}, {9, 35}, {9, 11}, {10, 36}, {10, 12}, {11, 37}, {12, 38}, {13, 39}, {13, 15}, {14, 40},
    {14, 16}, {15, 41}, {15, 17}, {16, 42}, {16, 18}, {17, 43}, {17, 19}, {18, 44}, {18, 20}, {19, 45}, {19, 21}, {20, 46},
    {20, 22}, {21, 47}, {21, 23}, {22, 48}, {22, 24}, {23, 49}, {23, 25}, {24, 50}, {25, 51}, {26, 52}, {26, 28}, {27, 53},
    {27, 29}, {28, 54}, {28, 30}, {29, 55}, {29, 31}, {30, 56}, {30, 32}, {31, 57}, {31, 33}, {32, 58}, {32, 34}, {33, 59},
    {33, 35}, {34, 60}, {34, 36}, {35, 61}, {35, 37}, {36, 62}, {36, 38}, {37, 63}, {38, 64}, {39, 65}, {39, 41}, {40, 66},
    {40, 42}, {41, 67}, {41, 43}, {42, 68}, {42, 44}, {43, 69}, {43, 45}, {44, 70}, {44, 46}, {45, 71}, {45, 47}, {46, 72},
    {46, 48}, {47, 73}, {47, 49}, {48, 74}, {48, 50}, {49, 75}, {49, 51}, {50, 76}, {51, 77}, {52, 78}, {52, 54}, {53, 79},
    {53, 55}, {54, 80}, {54, 56}, {55, 81}, {55, 57}, {56, 82}, {56, 58}, {57, 83}, {57, 59}, {58, 84}, {58, 60}, {59, 85},
    {59, 61}, {60, 86}, {60, 62}, {61, 87}, {61, 63}, {62, 88}, {62, 64}, {63, 89}, {64, 90}, {65, 91}, {65, 67}, {66, 92},
    {66, 68}, {67, 93}, {67, 69}, {68, 94}, {68, 70}, {69, 95}, {69, 71}, {70, 96}, {70, 72}, {71, 97}, {71, 73}, {72, 98},
    {72, 74}, {73, 99}, {73, 75}, {74, 100}, {74, 76}, {75, 101}, {75, 77}, {76, 102}, {77, 103}, {78, 104}, {78, 80},
    {79, 105}, {79, 81}, {80, 106}, {80, 82}, {81, 107}, {81, 83}, {82, 108}, {82, 84}, {83, 109}, {83, 85}, {84, 110},
    {84, 86}, {85, 111}, {85, 87}, {86, 112}, {86, 88}, {87, 113}, {87, 89}, {88, 114}, {88, 90}, {89, 115}, {90, 116},
    {91, 117}, {91, 93}, {92, 118}, {92, 94}, {93, 119}, {93, 95}, {94, 120}, {94, 96}, {95, 121}, {95, 97}, {96, 122},
    {96, 98}, {97, 123}, {97, 99}, {98, 124}, {98, 100}, {99, 125}, {99, 101}, {100, 126}, {100, 102}, {101, 127}, {101, 103},
    {102, 128}, {103, 129}, {104, 130}, {104, 106}, {105, 131}, {105, 107}, {106, 132}, {106, 108}, {107, 133}, {107, 109},
    {108, 134}, {108, 110}, {109, 135}, {109, 111}, {110, 136}, {110, 112}, {111, 137}, {111, 113}, {112, 138}, {112, 114},
    {113, 139}, {113, 115}, {114, 140}, {114, 116}, {115, 141}, {116, 142}, {117, 119}, {118, 120}, {119, 121}, {120, 122},
    {121, 123}, {122, 124}, {123, 125}, {124, 126}, {125, 127}, {126, 128}, {127, 129}, {130, 132}, {131, 133}, {132, 134},
    {133, 135}, {134, 136}, {135, 137}, {136, 138}, {137, 139}, {138, 140}, {139, 141}, {140, 142},
};

// What the cape falls on: spheres around his bones
struct CapeSphere {
    s32 mBone;
    f32 mRadius;
};
extern CapeSphere kCapeSpheres[32] = {
    {6, 0.07f}, {7, 0.1f}, {8, 0.115f}, {9, 0.1f}, {10, 0.125f}, {11, 0.12f}, {12, 0.11f}, {17, 0.07f}, {18, 0.1f},
    {19, 0.115f}, {20, 0.1f}, {21, 0.125f}, {22, 0.12f}, {23, 0.11f}, {31, 0.17f}, {46, 0.05f}, {53, 0.08f}, {54, 0.08f},
    {55, 0.08f}, {56, 0.08f}, {57, 0.08f}, {58, 0.12f}, {73, 0.05f}, {80, 0.08f}, {81, 0.08f}, {82, 0.08f}, {83, 0.08f},
    {84, 0.08f}, {85, 0.12f}, {229, 0.19f}, {230, 0.185f}, {251, 0.155f},
};


static inline void VecSet(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline f32 PosX(const Mtx34* m) { return m->m[0][3]; }
static inline f32 PosY(const Mtx34* m) { return m->m[1][3]; }
static inline f32 PosZ(const Mtx34* m) { return m->m[2][3]; }
static inline void MtxGetPos(Vec3* pos, const Mtx34* m) { VecSet(pos, m->m[0][3], m->m[1][3], m->m[2][3]); }
static inline void MtxGetX(Vec3* x, const Mtx34* m) { VecSet(x, m->m[0][0], m->m[1][0], m->m[2][0]); }

static inline Vec3& PosOf(ParticleSystem* system, u32 i) { return system->mPos.mData[i]; }
static inline Vec3& SpeedOf(ParticleSystem* system, u32 i) { return system->mSpeed.mData[i]; }
static inline Vec3& InvMassOf(ParticleSystem* system, u32 i) { return system->mInvMasses.mData[i]; }
static inline const u32& Particles(const ParticleSystem* system) { return system->mCount; }

static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

static inline f32 Distance(const Vec3* a, const Vec3* b) {
    Vec3 way;
    VecSub(&way, a, b);
    if (IsZero(&way, 1e-6f)) return 0.0f;
    return fn_7FC90A9C(&way);
}

static inline void SetNumber(f32* to, f32 number) { *to = number; }

static inline void ListAdd(PhysicsList<PhysicsCollider*>* list, PhysicsCollider* one) {
    if (list->Count() == list->Capacity()) PhysicsColliderListResize(list, list->mGrow + list->Capacity(), true);
    list->mData[list->Count()] = one;
    list->mCount++;
}
static inline void AddCollider(ParticleSystem* system, PhysicsCollider* collider) { ListAdd(&system->mColliders, collider); }
static inline void AddCollider(Cloth* cloth, PhysicsCollider* collider) { AddCollider(cloth->GetSystem(), collider); }

static inline void SetPos(PhysicsCollider* collider, const Vec3* pos) { collider->mTable->SetPos(collider, pos); }
static inline void SetSpeed(PhysicsCollider* collider, const Vec3* speed) { collider->mTable->SetSpeed(collider, speed); }
static inline const Vec3* GetPos(PhysicsCollider* collider) { return collider->mTable->GetPos(collider); }

void VaderCapeOpen(ObjHangarPilot* pilot) {
    f32 width = 100.0f;
    pilot->mCape = new Cloth(kNumNetPoints);
    LargeVector net(kNumNetPoints);
    pilot->mHeld = new LargeVector(kNumNetPoints);
    Vec3 middle, size;
    VecSet(&middle, 0.0f, 0.0f, 0.0f);
    VecSet(&size, 25.0f, 21.0f, 1.0f);
    ClothSetSize(pilot->mCape, &size);
    u32 k = 0;
    for (u32 row = 0; row < kNetRows; row++) {
        for (u32 column = 0; column < kNetColumns; column++) {
            At(&net, k).x = middle.x + width * (f32(column) / 24.0f - 0.5f);
            At(&net, k).y = 0.0f;
            At(&net, k).z = middle.z + width * (0.5f - f32(row) / 20.0f);
            k++;
        }
    }
    ClothSetStart(pilot->mCape, &net);
    ClothSetMass(pilot->mCape, 10.0f);
    for (u32 row = 0; row < kNetRows; row++) {
        for (u32 column = 0; column < kNetColumns; column++) {
        }
    }
    ClothHold(pilot->mCape, kNumHeld, kCapeHeld);
    ClothDefaults(pilot->mCape);
    pilot->mCape->mSystem.mMethod = ParticleSystem::kExplicit;
    PhysicsListResize(&pilot->mCape->mSystem.mForces, 742, false);
    SetNumber(&pilot->mCape->mStretch, 500.0f);
    SetNumber(&pilot->mCape->mStretchDamping, 0.1f);
    SetNumber(&pilot->mCape->mShear, 1000.0f);
    SetNumber(&pilot->mCape->mShearDamping, 0.1f);
    SetNumber(&pilot->mCape->mBend, 1000.0f);
    SetNumber(&pilot->mCape->mBendDamping, 0.1f);
    SetNumber(&pilot->mCape->mMaxStretch, 1.02f);
    VaderCapeFindBones(pilot);

    // Behind the points with bones, one in the middle of each square
    u32 middles = kNumCapePoints;
    for (u32 row = 0; row < kCapeRows - 1; row++) {
        for (u32 column = 0; column < kCapeColumns - 1; column++) {
            const Vec3& b = At(&pilot->mCape->mSystem.mPos, column + ((row + 1) * kCapeColumns + 1));
            const Vec3& a = At(&pilot->mCape->mSystem.mPos, column + row * kCapeColumns);
            Vec3 mid;
            mid.x = Lerp(a.x, b.x, 0.5f);
            mid.y = Lerp(a.y, b.y, 0.5f);
            mid.z = Lerp(a.z, b.z, 0.5f);
            PosOf(pilot->mCape->GetSystem(), column + middles) = mid;
        }
        middles += kCapeColumns;
    }

    // The springs' lengths: those of a cape that stands out behind him
    LargeVector rest(Particles(pilot->mCape->GetSystem()));
    LargeVector start(Particles(pilot->mCape->GetSystem()));
    LargeVectorCopy(&start, pilot->mCape->GetSystem()->GetPos());
    for (u32 column = 0; column < kCapeColumns; column++) {
        Vec3 first = PosOf(pilot->mCape->GetSystem(), column);
        Vec3 way;
        Vec3 from = first;
        f32 length = 0.0f;
        for (u32 row = 0; row < kCapeRows; row++) {
            const u32 i = column + row * kCapeColumns;
            Vec3 pos = PosOf(pilot->mCape->GetSystem(), i);
            if (0.0f == InvMassOf(pilot->mCape->GetSystem(), i).x) {
                At(&rest, i) = pos;
                from = pos;
            } else {
                VecSub(&way, &PosOf(pilot->mCape->GetSystem(), i), &from);
                fn_7FC90D50(&way);
                Vec3 axis;
                fn_7FC8FC40(&axis, &way, &lbl_7FDCA040);
                fn_7FC90F94(&way, &way, &axis, -70.0f);
                fn_7FC90D50(&way);
                const f32 step = 0.9f * Distance(&from, &pos);
                length += step;             // nothing uses it
                Vec3 out;
                VecAddScaled(&out, &from, &way, step);
                out.x = Lerp(pos.x, out.x, 1.0f);
                out.y = Lerp(pos.y, out.y, 1.0f);
                out.z = Lerp(pos.z, out.z, 1.0f);
                At(&rest, i) = out;
            }
        }
    }
    u32 restMiddles = kNumCapePoints;
    for (u32 row = 0; row < kCapeRows - 1; row++) {
        for (u32 column = 0; column < kCapeColumns - 1; column++) {
            const Vec3& b = At(&rest, column + ((row + 1) * kCapeColumns + 1));
            const Vec3& a = At(&rest, column + row * kCapeColumns);
            Vec3 mid;
            mid.x = Lerp(a.x, b.x, 0.5f);
            mid.y = Lerp(a.y, b.y, 0.5f);
            mid.z = Lerp(a.z, b.z, 0.5f);
            At(&rest, column + restMiddles) = mid;
        }
        restMiddles += kCapeColumns;
    }
    LargeVectorCopy(pilot->mHeld, &rest);
    ClothSetStart(pilot->mCape, &rest);
    ClothAddSprings(pilot->mCape, 262, kCapeStretch, 240, kCapeShear, 238, kCapeBend, &rest);
    SetNumber(&pilot->mCape->mStretch, 1000.0f);
    Mtx34 to;
    u32 springMiddles = kNumCapePoints;
    for (u32 row = 0; row < kCapeRows - 1; row++) {
        for (u32 column = 0; column < kCapeColumns - 1; column++) {
            const u32 middleOf = column + springMiddles;
            ClothPair pairs[4];
            pairs[0].mA = middleOf;
            pairs[0].mB = column + row * kCapeColumns;
            pairs[1].mA = middleOf;
            pairs[1].mB = column + (row * kCapeColumns + 1);
            pairs[2].mA = middleOf;
            pairs[2].mB = column + (row + 1) * kCapeColumns;
            pairs[3].mA = middleOf;
            pairs[3].mB = column + ((row + 1) * kCapeColumns + 1);
            ClothAddSprings(pilot->mCape, 4, pairs, 0, nullptr, 0, nullptr, &rest);
        }
        springMiddles += kCapeColumns;
    }
    SetNumber(&pilot->mCape->mStretch, 500.0f);
    ClothSetStart(pilot->mCape, &start);
    Vec3 pull;
    VecSet(&pull, 0.0f, -39.2f, 0.0f);
    ClothSetGravity(pilot->mCape, &pull);
    VecSet(&pull, 10.0f, 0.0f, 0.0f);       // nothing uses it
    ClothSetDrag(pilot->mCape, 0.5f);
    ClothPrepare(pilot->mCape);
    pilot->mCape->x195_ = true;
    pilot->mCape->x194_ = true;
    Placement place;
    PlacementReset(&place);
    pilot->mCape->mPlace = place;
    PlacementMatrix(&pilot->mPlace, &to);
    ClothTransform(pilot->mCape, &to);
    pilot->mGround = nullptr;
    pilot->mCape->mSystem.mMaxPasses = 1;
    VaderCapeAddSpheres(pilot);
    for (u32 i = 0; i < 120; i++) ClothStep(pilot->mCape, 1.0f / 60.0f);
}

static inline SphereCollider* SphereOf(ObjHangarPilot* pilot, u32 i) { return pilot->mSpheres[i]; }

void VaderCapeAddSpheres(ObjHangarPilot* pilot) {
    pilot->mSpheres = static_cast<SphereCollider**>(MemNewArray(kNumSpheres * sizeof(SphereCollider*)));
    for (u32 i = 0; i < kNumSpheres; i++) {
        pilot->mSpheres[i] = new SphereCollider;
        SetNumber(&SphereOf(pilot, i)->mSlide, 1.0f);
        SetNumber(&SphereOf(pilot, i)->mBounce, -0.2f);
        SphereOf(pilot, i)->x42_ = true;
        SphereOf(pilot, i)->x41_ = false;
        SphereOf(pilot, i)->mRadius = kCapeSpheres[i].mRadius;
        Vec3 pos;
        ModelBonePos(&pos, pilot->mModel, &pilot->mPlace, kCapeSpheres[i].mBone);
        SetPos(pilot->mSpheres[i], &pos);
        AddCollider(pilot->mCape, pilot->mSpheres[i]);
    }
}

void VaderCapeClose(ObjHangarPilot* pilot) {
    if (pilot->mCape) {
        if (pilot->mCape) pilot->mCape->mTable->Delete(pilot->mCape, 1);
        pilot->mCape = nullptr;
    }
    if (pilot->mBones) {
        MemDeleteArray(pilot->mBones);
        pilot->mBones = nullptr;
    }
    if (pilot->mBoneParents) {
        MemDeleteArray(pilot->mBoneParents);
        pilot->mBoneParents = nullptr;
    }
    if (pilot->mHeld) {
        if (pilot->mHeld) pilot->mHeld->mTable->Delete(pilot->mHeld, 1);
        pilot->mHeld = nullptr;
    }
    if (pilot->mSpheres) {                  // but not the spheres themselves
        MemDeleteArray(pilot->mSpheres);
        pilot->mSpheres = nullptr;
    }
}

void VaderCapeUpdate(ObjHangarPilot* pilot) {
    if (!pilot->mCape) return;
    if (pilot->mModel) ModelPoseFor(pilot, pilot->mModel);
    VaderCapeHold(pilot);
    if (pilot->mGround) {
        Vec3 next;
        VecAddScaled(&next, &pilot->mPlace.mPos, &pilot->mPlace.x30_, gObjectDelta);
        pilot->mGround->mTable->SetPos(pilot->mGround, &next);
        pilot->mGround->mTable->SetSpeed(pilot->mGround, &pilot->mPlace.x30_);
    }
    for (u32 i = 0; i < kNumSpheres; i++) {
        Vec3 speed, pos;
        ModelBonePos(&pos, pilot->mModel, &pilot->mPlace, kCapeSpheres[i].mBone);
        fn_7FD6506C(&speed, &pos, GetPos(pilot->mSpheres[i]), 60.0f);
        SetPos(pilot->mSpheres[i], &pos);
        SetSpeed(pilot->mSpheres[i], &speed);
    }
    ClothStep(pilot->mCape, 1.0f / 60.0f);
    VaderCapePose(pilot);
    pilot->mCape->mPlace = pilot->mPlace;
}

void fn_7FD6506C(Vec3* out, const Vec3* a, const Vec3* b, f32 scale) { VecScaledDiff(out, a, b, scale); }

void VaderCapeFindBones(ObjHangarPilot* pilot) {
    for (u32 i = 0; i < pilot->mCape->mSystem.mCount; i++) ClothSetBone(pilot->mCape, i, kNoBone);
    if (pilot->mModel == 0) return;
    pilot->mBones = static_cast<Mtx34**>(MemNewArray(kNumCapePoints * sizeof(Mtx34*)));
    pilot->mBoneParents = static_cast<Mtx34**>(MemNewArray(kNumCapePoints * sizeof(Mtx34*)));
    for (u32 i = 0; i < kNumCapePoints; i++) {
        pilot->mBones[i] = const_cast<Mtx34*>(ModelBoneInModel(pilot->mModel, kCapeBones[i], nullptr));
        if (kCapeParentBones[i] != kNoBone)
            pilot->mBoneParents[i] = const_cast<Mtx34*>(ModelBoneInModel(pilot->mModel, kCapeParentBones[i], nullptr));
        else
            pilot->mBoneParents[i] = nullptr;
    }
    for (u32 i = 0; i < kNumCapePoints; i++) ClothSetBone(pilot->mCape, i, kCapeBones[i]);
    for (u32 i = 0; i < kNumCapePoints; i++) {
        const u32 particle = ClothFindBone(pilot->mCape, kCapeBones[i]);
        if (particle != kNoBone) {
            Vec3 pos;
            pos.x = PosX(pilot->mBones[i]);
            pos.y = PosY(pilot->mBones[i]);
            pos.z = PosZ(pilot->mBones[i]);
            Mtx34 matrix;                   // nothing uses it
            Placement place = pilot->mPlace;
            PlacementMatrix(&place, &matrix);
            PosOf(pilot->mCape->GetSystem(), particle) = pos;
        }
    }
}

// The points that hang on him follow his bones.
void VaderCapeHold(ObjHangarPilot* pilot) {
    if (pilot->mModel == 0) return;
    for (u32 i = 0; i < kNumCapePoints; i++) {
        const u32 particle = ClothFindBone(pilot->mCape, kCapeBones[i]);
        if (particle != kNoBone && 0.0f == InvMassOf(pilot->mCape->GetSystem(), particle).x) {
            Vec3 pos;
            MtxGetPos(&pos, pilot->mBones[i]);
            Mtx34 matrix;
            Placement place = pilot->mPlace;
            PlacementMatrix(&place, &matrix);
            fn_7FC8F9F0(&pos, &matrix, &pos);
            Vec3 speed;
            VecSub(&speed, &pos, &At(&pilot->mCape->GetSystem()->mPos, particle));
            VecScale(&speed, &speed, 60.0f);
            SpeedOf(pilot->mCape->GetSystem(), particle) = speed;
        }
    }
}

void VaderCapePose(ObjHangarPilot* pilot) {
    if (pilot->mModel == 0) return;
    for (u32 i = 0; i < kNumCapePoints; i++) {
        const u32 particle = ClothFindBone(pilot->mCape, kCapeBones[i]);
        if (particle == kNoBone || 0.0f == InvMassOf(pilot->mCape->GetSystem(), particle).x) continue;
        Vec3 pos = PosOf(pilot->mCape->GetSystem(), particle);
        Mtx34 back;
        Placement place = pilot->mPlace;
        PlacementMatrix(&place, &back);
        fn_7FC9025C(&back, &back);
        fn_7FC8F9F0(&pos, &back, &pos);
        // Mostly where the cloth is, a little where it was at the start
        const Vec3& held = At(pilot->mHeld, i);
        pos.x = Lerp(held.x, pos.x, 0.9f);
        pos.y = Lerp(held.y, pos.y, 0.9f);
        pos.z = Lerp(held.z, pos.z, 0.9f);
        pilot->mBones[i]->m[0][3] = pos.x;
        pilot->mBones[i]->m[1][3] = pos.y;
        pilot->mBones[i]->m[2][3] = pos.z;
        Mtx34 to;
        PlacementMatrix(&place, &to);
        PosOf(pilot->mCape->GetSystem(), particle) = pos;
        fn_7FC8F9F0(&PosOf(pilot->mCape->GetSystem(), particle), &to, &PosOf(pilot->mCape->GetSystem(), particle));

        // The bone above points at this one; its other axis is the middle of those across the lines to its neighbors
        if (pilot->mBoneParents[i] && kCapeParents[i] != kNoBone) {
            Mtx34* const parent = pilot->mBoneParents[i];
            Vec3 from;
            MtxGetPos(&from, parent);
            Vec3 dir;
            VecSub(&dir, &pos, &from);
            fn_7FC90D50(&dir);
            Placement turned;
            PlacementReset(&turned);
            turned.mAxis.x = dir;
            Vec3 out;
            VecZero(&out);
            f32 count = 0.0f;
            const u32 left = kCapeBeside[kCapeParents[particle]][0];
            if (left != kNoBone) {
                Vec3 at;
                MtxGetPos(&at, pilot->mBones[left]);
                Vec3 along;
                VecSub(&along, &from, &at);
                if (!IsZero(&along, 0.01f)) {
                    count += 1.0f;
                    fn_7FC90D50(&along);
                    Vec3 across;
                    fn_7FC8FC40(&across, &dir, &along);
                    VecAdd(&out, &out, &across);
                }
            }
            const u32 right = kCapeBeside[kCapeParents[particle]][1];
            if (right != kNoBone) {
                Vec3 at;
                MtxGetPos(&at, pilot->mBones[right]);
                Vec3 along;
                VecSub(&along, &at, &from);
                if (!IsZero(&along, 1e-6f)) {
                    count += 1.0f;
                    fn_7FC90D50(&along);
                    Vec3 across;
                    fn_7FC8FC40(&across, &dir, &along);
                    VecAdd(&out, &out, &across);
                }
            }
            if (count > 0.0f) {
                VecScale(&out, &out, 1.0f / count);
                turned.mAxis.z = out;
                turned.mPos = from;
                PlacementSquareAround(&turned, 2);
                PlacementMatrix(&turned, parent);
            }
        }
    }
    // The last row's bones have nothing to point at: they go on like those above
    for (u32 i = (kCapeRows - 1) * kCapeColumns; i < kNumCapePoints; i++) {
        if (!pilot->mBoneParents[i]) continue;
        Mtx34* const bone = pilot->mBones[i];
        Vec3 from;
        MtxGetPos(&from, bone);
        Vec3 dir;
        MtxGetX(&dir, pilot->mBoneParents[i]);
        fn_7FC90D50(&dir);
        if (IsZero(&dir, 1e-6f)) continue;
        Placement turned;
        PlacementReset(&turned);
        turned.mAxis.x = dir;
        Vec3 out;
        VecZero(&out);
        f32 count = 0.0f;
        const u32 left = kCapeBeside[i][0];
        if (left != kNoBone) {
            Vec3 at;
            MtxGetPos(&at, pilot->mBones[left]);
            Vec3 along;
            VecSub(&along, &from, &at);
            if (!IsZero(&along, 0.01f)) {
                count += 1.0f;
                fn_7FC90D50(&along);
                Vec3 across;
                fn_7FC8FC40(&across, &dir, &along);
                VecAdd(&out, &out, &across);
            }
        }
        const u32 right = kCapeBeside[i][1];
        if (right != kNoBone) {
            Vec3 at;
            MtxGetPos(&at, pilot->mBones[right]);
            Vec3 along;
            VecSub(&along, &at, &from);
            if (!IsZero(&along, 0.01f)) {
                count += 1.0f;
                fn_7FC90D50(&along);
                Vec3 across;
                fn_7FC8FC40(&across, &dir, &along);
                VecAdd(&out, &out, &across);
            }
        }
        if (count > 0.0f) {
            VecScale(&out, &out, 1.0f / count);
            turned.mAxis.z = out;
            turned.mPos = from;
            PlacementSquareAround(&turned, 2);
            PlacementMatrix(&turned, bone);
        }
    }
}
