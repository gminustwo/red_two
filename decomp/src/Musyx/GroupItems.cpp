#include "Musyx/Groups.hpp"
#include "Musyx/SoundData.hpp"

// Adds or removes what a group uses, one item at a time. The items' data lies in the group's pool.

struct PoolItem {
    u32 mNext;                          // from this one; 0xFFFFFFFF: the last
    u16 mId;
    u16 x06_;                           // the data follow
};

struct Pool {                           // offsets of the first items from the pool's start
    u32 mMacros;
    u32 mTables;
    u32 mKeymaps;
    u32 mLayers;
};

struct LayerItem {
    u32 mNext;
    u16 mId;
    u32 mCount;                         // +0x08
    LayerEntry mEntries[1];
};

enum { kKeymapNumber = 0x4000, kLayerNumber = 0x8000 };         // how these are told from macros

static inline PoolItem* Find(u16 id, Pool* pool, u8 kind) {
    PoolItem* item;
    if (pool == nullptr) return nullptr;
    switch (kind) {
    case kItemMacro: item = reinterpret_cast<PoolItem*>(reinterpret_cast<u8*>(pool) + pool->mMacros); break;
    case kItemTable: item = reinterpret_cast<PoolItem*>(reinterpret_cast<u8*>(pool) + pool->mTables); break;
    case kItemKeymap: item = reinterpret_cast<PoolItem*>(reinterpret_cast<u8*>(pool) + pool->mKeymaps); break;
    case kItemLayer: item = reinterpret_cast<PoolItem*>(reinterpret_cast<u8*>(pool) + pool->mLayers); break;
    }
    while (item->mNext != 0xFFFFFFFFUL) {
        if (item->mId == id) return item;
        item = reinterpret_cast<PoolItem*>(reinterpret_cast<u8*>(item) + item->mNext);
    }
    return nullptr;
}

static inline void* Data(PoolItem* item) { return item + 1; }

void GroupsInit() { gGroupCount = 0; }

void GroupItem(u16 id, void* data, u8 kind, u32 remove) {
    Pool* const pool = static_cast<Pool*>(data);
    PoolItem* item;
    switch (kind) {
    case kItemMacro:
        if (!remove) {
            item = Find(id, pool, kItemMacro);
            if (item) {
                DataAddMacro(id, Data(item));
            } else {
                DataAddMacro(id, nullptr);
            }
        } else {
            DataRemoveMacro(id);
        }
        break;
    case kItemKeymap:
        id |= kKeymapNumber;
        if (!remove) {
            item = Find(id, pool, kItemKeymap);
            if (item) {
                DataAddKeymap(id, Data(item));
            } else {
                DataAddKeymap(id, nullptr);
            }
        } else {
            DataRemoveKeymap(id);
        }
        break;
    case kItemLayer:
        id |= kLayerNumber;
        if (!remove) {
            item = Find(id, pool, kItemLayer);
            if (item) {
                LayerItem* const layer = reinterpret_cast<LayerItem*>(item);
                DataAddLayer(id, layer->mEntries, layer->mCount);
            } else {
                DataAddLayer(id, nullptr, 0);
            }
        } else {
            DataRemoveLayer(id);
        }
        break;
    case kItemTable:
        if (!remove) {
            item = Find(id, pool, kItemTable);
            if (item) {
                DataAddCurve(id, Data(item));
            } else {
                DataAddCurve(id, nullptr);
            }
        } else {
            DataRemoveCurve(id);
        }
        break;
    case kItemSample:
        if (!remove) {
            DataAddSample(id);
        } else {
            DataRemoveSample(id);
        }
        break;
    }
}
