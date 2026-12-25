#pragma once

namespace cf{

    // Told about changes of the flags.
    class IFlagEvent{
    public:
        virtual ~IFlagEvent() {}

        virtual void FlagEvent1(int arg1, int arg2, int arg3) = 0;
    };

} //namespace cf
