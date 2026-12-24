#include "System/ResourceRead.hpp"

#include "System/Heap.hpp"
#include "System/Resource.hpp"

static inline bool Loaded(const Resource* resource) { return u32(resource) != 0xFFFFFFFF; }

u32 ResourceSize(const char* name) {
    u32 size = 0;
    if (ResourceExists(name, ResourceAnyFile()) == 1) {
        Resource* resource = gsysLoadResource(name, nullptr, 0, ResourceAnyFile());
        if (Loaded(resource)) {
            size = gsysGetResourceLength(resource, false);
            gsysUnloadResource(resource, nullptr);
        }
    }
    return size;
}

void* ResourceRead(const char* name, u32 heapFlags, u32 skip) {
    void* data = nullptr;
    u32 size;
    if (ResourceExists(name, ResourceAnyFile()) == 1) {
        Resource* resource = gsysLoadResource(name, nullptr, 0, ResourceAnyFile());
        if (Loaded(resource)) {
            size = gsysGetResourceLength(resource, false) - skip;
            if ((data = HeapAlloc(size, heapFlags))) {
                if (size != gsysGetData(resource, skip, size, data, nullptr)) {
                    HeapFree(data);
                    data = nullptr;
                }
            }
            gsysUnloadResource(resource, nullptr);
        }
    }
    return data;
}

bool ResourceReadPart(const char* name, void* to, u32 start, s32 length) {
    bool ok = false;
    if (ResourceExists(name, ResourceAnyFile()) == 1) {
        Resource* resource = gsysLoadResource(name, nullptr, 0, ResourceAnyFile());
        if (Loaded(resource)) {
            if (start + length <= gsysGetResourceLength(resource, false)) {
                if (length == gsysGetData(resource, start, length, to, nullptr)) ok = true;
            }
            gsysUnloadResource(resource, nullptr);
        }
    }
    return ok;
}
