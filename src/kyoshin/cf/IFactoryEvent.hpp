#pragma once

#include <types.h>

namespace cf{

    class CfObject;

    // Told about objects that were created or removed.
    class IFactoryEvent{
    public:
        virtual ~IFactoryEvent(){}
        virtual void FactoryEvent1(CfObject* obj) {} // +0x0C: createObject notifies each queued event with the new object
        virtual void FactoryEvent2(CfObject* obj) = 0;
        virtual void FactoryEvent3() {}
        virtual void FactoryEvent4() {}
    };

}
