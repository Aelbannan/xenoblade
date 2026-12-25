#pragma once

namespace cf{

    // Told about changes of the flags. The destructor is inline, its only copy stands in CUICfManager.cpp.
    class IFlagEvent{
    public:
        virtual ~IFlagEvent() {}

        virtual void FlagEvent1(int arg1, int arg2, int arg3) = 0;
    };

} //namespace cf
