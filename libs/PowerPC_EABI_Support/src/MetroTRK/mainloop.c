#include "PowerPC_EABI_Support/MetroTRK/msgbuf.h"
#include "PowerPC_EABI_Support/MetroTRK/dispatch.h"
#include "PowerPC_EABI_Support/MetroTRK/nubevent.h"
#include "PowerPC_EABI_Support/MetroTRK/mainloop.h"
#include "PowerPC_EABI_Support/MetroTRK/serpoll.h"

void TRK_NubMainLoop(void) {
    MessageBuffer* msg;
    NubEvent event;
    bool shutdown = false;
    bool inputTested = false;

    while(shutdown == false) {
        if(TRKGetNextEvent(&event) != false) {
            inputTested = false;
            switch(event.fType) {
                case kNullEvent:
                    break;
                case kRequestEvent:
                    msg = TRKGetBuffer(event.fMessageBufferID);
                    TRK_DispatchMessage(msg);
                    break;
                case kShutdownEvent:
                    shutdown = true;
                    break;
                case kBreakpointEvent:
                case kExceptionEvent:
                    TRKTargetInterrupt(&event);
                    break;
                case kSupportEvent:
                    TRKTargetSupportRequest();
                    break;
            }
            TRKDestructEvent(&event);
        } else if(inputTested == false || *(ui8*)gTRKInputPendingPtr != 0) {
            inputTested = true;
            TRKGetInput();
        } else {
            if(TRKTargetStopped() == false) {
                TRKTargetContinue();
            }
            inputTested = false;
        }
    }
}
