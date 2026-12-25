#pragma once

namespace cf{

    // Told about changes of the flags.
    class IFlagEvent{
    public:
        virtual ~IFlagEvent() {}

        virtual void FlagEvent1(int id, int value, int oldValue) = 0;
    };

} //namespace cf
