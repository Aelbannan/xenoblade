#pragma once

#include <types.h>

namespace cf {
    //size: 0xC
    template <typename T>
    class Flusher {
    public:

        T* mObject;     // 0x0
        s16 mCounter;   // 0x4 (retail lha/sth)
        //0x8: vtable

        // Retail ctor zeroes only the object pointer (CChainState ctor 0x8027F56C).
        Flusher() : mObject(0) {
        }
        virtual ~Flusher(){}
    };
}
