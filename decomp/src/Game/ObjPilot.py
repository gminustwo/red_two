"""The four kinds of pilots, with the game's own tables."""


@shape('AsianPilot', 'BlackPilot', 'WhitePilot', 'SullustanPilot')
def pilot_data(w, cls, at, depth):
    tables = {'AsianPilot': 0x7FDE74A0, 'BlackPilot': 0x7FDE7478, 'WhitePilot': 0x7FDE7450, 'SullustanPilot': 0x7FDE7428}
    w.put(at + w.field('DataPilot', 'mTable'), '>I', tables[cls])
