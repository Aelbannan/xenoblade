#pragma once

#include <types.h>

namespace cf {
    class CfObjectEff;

    // Root interface of the cf object/gimmick hierarchies (RTTI name
    // "cf::IObjectInfo", __RTTI__Q22cf11IObjectInfo). Retail has no
    // IObjectInfo vtable object at all (only the RTTI record and the
    // out-of-line dtor copy), hence novtable.
    class __declspec(novtable) IObjectInfo {
    public:
        virtual ~IObjectInfo(){}
        // name-guess: slot 1 (+0x0C). An effect object keeps its owner
        // interface at +0xB0 (CfObjectEff::mFieldB0) and calls this when it
        // is torn down; owners drop their link to it (CVision, CChainEffect,
        // CfGimmick, CSuddenCommu, cf::CfObjectImplMove at its +0x10 base,
        // whose secondary table holds the -0x10 thunk).
        virtual void releaseEffect(CfObjectEff* eff) = 0;
    };
}
