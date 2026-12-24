@shape('RenderState')
def render_state(w, cls, at, depth):
    """The game's file starts with 0xCDCDCDCD in the pointer to the free stages; the renderer's start sets it."""
    w.put(0x80095428, '>I', at + w.field(cls, 'mStages'))
