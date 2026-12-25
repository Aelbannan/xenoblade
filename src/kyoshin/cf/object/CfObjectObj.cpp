#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfResObjImpl.hpp"

#include "kyoshin/cf/object/CfObjectTbox.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/CfRes.hpp"

// A CfObjectTbox creates its resource itself.
cf::CfObjectObj::CfObjectObj() {
    field_71C = 0;
    if (dynamic_cast<CfObjectTbox*>(this) == 0) {
        mRes = new (CfRes::getAllocHandle()) CfResObjImpl(this);
    }
}

cf::CfObjectObj::~CfObjectObj() {
    release();
}

int cf::CfObjectObj::initialize(CfObjectImpl* impl) {
    // Qualified call forces direct (non-virtual) dispatch to the CfObjectModel impl.
    this->CfObjectModel::initialize(impl);
    return 1;
}

void cf::CfObjectObj::CObjectParam_loadRow() {}

int cf::CfObjectObj::setup(u32 arg4, u32 arg5) {
    // 0x17c then 0x178 virtual init calls on the model.
    releaseMotion();
    releaseModel();
    // Clear the resource handle / object type pair.
    mModelData = 0;
    mMotionData = 0;
    setResId(1, arg4);
    setResId(0, arg5);
    // Mark the sub-object active (+0xB0 is CfResObjImpl*; field_08 is u16).
    static_cast<cf::CfResObjImpl*>(mRes)->mState = 1;
    if (arg4 != 0)
        mLoadFlags |= LOAD_MODEL;
    if (arg5 != 0)
        mLoadFlags |= LOAD_MOTION;
    return 1;
}

// Starts the motion that setMoveId kept, once that is possible.
void cf::CfObjectObj::update() {
    this->CfObjectMove::update();
    if (this->isReady() != 0 && this->field_71C != 0) {
        static_cast<CfObjectImplObj*>(this->mImpl)->syncSlotState(this->field_71C);
        this->field_71C = 0;
    }
}

// Starts the motion, or keeps its id until the object is ready. Without mImpl it does nothing.
void cf::CfObjectObj::setMoveId(u16 id) {
    if (mImpl != 0) {
        if (isReady() != 0) {
            static_cast<CfObjectImplObj*>(mImpl)->syncSlotState(id);
            field_71C = 0;
        } else {
            field_71C = id;
        }
    }
}

// The PC that the object is, null for all others.
cf::CfObjectPc* getCfObjectPc(cf::CfObjectMove* objMove) {
    if (objMove != 0 && (objMove->mKindFlags & cf::CfObject::KIND_PC) != 0) {
        return static_cast<cf::CfObjectPc*>(objMove);
    }
    return 0;
}
