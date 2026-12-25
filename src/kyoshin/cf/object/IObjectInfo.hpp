#pragma once

#include <types.h>

namespace cf {
    class CfObjectEff;

    // Interface of those who are told when something of theirs goes away.
    class IObjectInfo {
    public:
        virtual ~IObjectInfo(){}
        // name-guess: an effect tells its owner (CfObjectEff::mListener) that it ends; the owner forgets it.
        virtual void releaseEffect(CfObjectEff* eff) = 0;
    };
}
