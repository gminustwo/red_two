#include "Sdk/GX.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

// (0x7FD2AA6C) A flat view from -1 to 1 each way. Nothing is known to use it.

Mtx44* gScreenMatrix;

void fn_7FD2AA6C() {
    Mtx44* const matrix = static_cast<Mtx44*>(HeapAlloc(sizeof(Mtx44), 0));
    MemClear(matrix, sizeof(Mtx44));
    fn_8002FF74(matrix, 1.0f, -1.0f, -1.0f, 1.0f, 0.0f, 1.0f);
    gScreenMatrix = matrix;
}
