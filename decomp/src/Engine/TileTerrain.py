@shape('TileTerrain')
def tile_terrain(w, cls, at, depth):
    """A patch's byte can name any of 32 kinds of tile, so all of them are there, each with its list of towers."""
    kinds, tile, towers = 32, w.cxx.size('TerrainTile'), w.cxx.size('TerrainTowerList')
    tiles, lists = w.alloc(kinds * tile), w.alloc(kinds * towers)
    for i in range(kinds):
        w.fill('TerrainTile', tiles + i * tile, 2)
        w.fill('TerrainTowerList', lists + i * towers, 2)
    w.put(at + w.field(cls, 'mKinds'), '>I', tiles)
    w.put(at + w.field(cls, 'mTowerLists'), '>I', lists)
