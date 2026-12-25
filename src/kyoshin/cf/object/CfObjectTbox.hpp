#pragma once

#include <types.h>
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/TBoxInfo.hpp"
#include "monolib/math/CVec3.hpp"

namespace cf {
    //size: 0x738
    class CfObjectTbox : public CfObjectObj {
    public:
        //0x0: vtable
        //0x0-71F: CfObjectObj (0x71C base + u16 field_71C, padded to 0x720)
        TboxInfo mTbox;     // 0x720-0x73B
        u32 field_73C;      // 0x73C
    CfObjectTbox();
    virtual ~CfObjectTbox();
    // name-guess (slot 0x60): update. Sets the point enabled from the
    // global event flag, then runs the CfObjectObj update.
    virtual void update();
    // name-guess: forwards to the Tbox impl's syncChildState.
    void syncChildState(s16 flag);
    TboxInfo* getTboxInfo() { return &mTbox; }
    // Box record setters (inline: gmCreateTbox calls them out of line and
    // retail emits the copies right after it, in call order).
    void setTboxId(u32 id) { mTbox.mObjectId = id; }
    void setTboxTag(u32 tag) { mTbox.mTag = tag; }
    void setTboxRow(u32 row) { mTbox.mRow = row; }
    void setTboxPos(const ml::CVec3* pos) { mTbox.mPos = *pos; }
    void setTboxRotY(float val) { mTbox.mRotY = val; }
    void setTboxArea(u16 a, u16 b) { mTbox.mMapId = a; mTbox.mAreaId = b; }
    };
}

namespace cf {
class CfResTboxImpl;  // full def in kyoshin/cf/CfResTboxImpl.hpp
}

