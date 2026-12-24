#include "Sdk/Trk.hpp"

void TrkHandleRequest(TrkEvent* event) { TrkDispatch(TrkGetBuffer(event->mBuffer)); }

void TrkHandleSupport(TrkEvent*) { fn_8004C74C(); }

void TrkIdle() {
    if (!fn_8004C878()) fn_8004D4EC();
}

void TrkMainLoop() {
    TrkEvent event;
    s32 done = 0;
    s32 polled = 0;
    while (!done) {
        if (TrkGetEvent(&event)) {
            polled = 0;
            switch (event.mKind) {
            case kTrkNothing:
                break;
            case kTrkRequest:
                TrkHandleRequest(&event);
                break;
            case kTrkQuit:
                done = 1;
                break;
            case kTrkBreakpoint:
            case kTrkExceptionStop:
                TrkOnStopped(&event);
                break;
            case kTrkSupport:
                TrkHandleSupport(&event);
                break;
            }
            TrkFreeEvent(&event);
        } else if (!polled || *gTrkInputPending) {
            polled = 1;
            TrkPollInput();
        } else {
            TrkIdle();
            polled = 0;
        }
    }
}
