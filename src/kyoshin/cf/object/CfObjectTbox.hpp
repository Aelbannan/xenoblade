#pragma once

#include <types.h>
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/TBoxInfo.hpp"
#include "monolib/math/CVec3.hpp"

namespace cf {
    //size: 0x740
    class CfObjectTbox : public CfObjectObj {
    public:
        TboxInfo mTbox;     // 0x720-0x73B
        u32 mDropperId; // 0x73C object id of the beaten enemy that left the box
    CfObjectTbox();
    virtual ~CfObjectTbox();
    // Hides the box during an event.
    virtual void update();
    // name-guess: see CfObjectImplTbox::setGlowSignal.
    void setGlowSignal(s16 signal);
    TboxInfo* getTboxInfo() { return &mTbox; }
    // Settings of the box, for gmCreateTbox.
    void setTboxId(u32 id) { mTbox.mObjectId = id; }
    void setTboxRank(u32 rank) { mTbox.mRank = rank; }
    void setTboxRow(u32 row) { mTbox.mRow = row; }
    void setTboxPos(const ml::CVec3* pos) { mTbox.mPos = *pos; }
    void setTboxRotY(float val) { mTbox.mRotY = val; }
    void setTboxArea(u16 a, u16 b) { mTbox.mMapId = a; mTbox.mAreaId = b; }
    };
}

