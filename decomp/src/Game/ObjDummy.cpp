#include "Game/ObjDummy.hpp"

#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/ObjectRegistry.hpp"

#include "Game/NewObject.hpp"

extern const u32 lbl_7FDCF6E0[];    // OBJdummy

struct NewDummy : NewMoving {
    TABLE(NewDummy)

    NewDummy() { SET_TABLE(lbl_7FDCF6E0); }
};

WObject* ObjDummyNew() {
    NewDummy* const dummy = new NewDummy;
    return reinterpret_cast<WObject*>(dummy);
}

bool ObjDummyInit(WObject* object, LevelObject* record) {
    AiObjectAddKinds(static_cast<ObjDummy*>(object), record, 0, 1, 0, false);
    AiMovingInit(static_cast<ObjDummy*>(object), "", nullptr, record, 0);
    return true;
}

void ObjDummyDestroy(ObjDummy* dummy) { AiMovingDestroy(dummy); }

void ObjDummyUpdate(ObjDummy* dummy) { AiMovingUpdate(dummy); }

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjDummy* ObjDummyDelete(ObjDummy* dummy, s16 how) {
    if (dummy) {
        SetTable(dummy, 0x80, lbl_7FDCF6E0);
        CloseMoving(reinterpret_cast<AiMovingObject*>(reinterpret_cast<ObjectFront*>(dummy)));
        if (how > 0) WObjectFree(dummy);
    }
    return dummy;
}
