#pragma once

#include <types.h>
#include "kyoshin/cf/object/CfObjectObj.hpp"

namespace cf {
    //size: 0x738
    class CfObjectTbox : public CfObjectObj {
    public:
        //0x0: vtable
        //0x0-71F: CfObjectObj (0x71C base + u16 field_71C, padded to 0x720)
        u32 field_720;      // 0x720
        u32 field_724;      // 0x724-0x727: x word
        u32 field_728;      // 0x728-0x72B: y word
        u32 field_72C;      // 0x72C-0x72F: z word
        f32 field_730;      // 0x730-0x733
        u32 field_734;      // 0x734
        u16 field_738;      // 0x738
        u8 _73A[2];         // 0x73A-0x73B
        u32 field_73C;      // 0x73C
    CfObjectTbox();
    virtual ~CfObjectTbox();
    void initTbox();
    };
}

// Retail vtable data for CfObjectTbox (.data @0x80534FB8); stored at +0x00 by
// the ctor over the base's novtable placeholder.
extern u8 lbl_eu_80534FB8[];

namespace cf {
class CfResTboxImpl;  // full def in kyoshin/cf/CfResTboxImpl.hpp
}

// C-ABI import (retail unmangled name): constructs the 0x1C-byte textbox
// resource object in place and returns it (defined in CfResTboxImpl.cpp).
extern "C" cf::CfResTboxImpl* __ct__cf_CfResTboxImpl(cf::CfResTboxImpl* self, cf::CfObjectMove* parent);
