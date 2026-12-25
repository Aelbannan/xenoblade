#pragma once

#include <types.h>

namespace cf {
    class CfObjectActor;

    class IBattleEvent {
    public:
        virtual ~IBattleEvent();
        virtual void onActorRegister(CfObjectActor* actor); // 0xC
        virtual void onActorUnregister(CfObjectActor* actor); // 0x10 - remove-path notify (unregisterBattleActor), mirrors onActorRegister
    };
}
