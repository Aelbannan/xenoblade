#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectTbox.hpp"
#include "kyoshin/cf/CfResTboxImpl.hpp"  // complete type for delete below
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/CfRes.hpp"

namespace cf {}
using namespace cf;

// Global presentation event/presentation bitfield shared across kyoshin.

// ctor: the CfObjectObj base ctor runs first (it allocates a
// CfResObjImpl at +0xB0), then the Tbox vtable is stored and the base
// resource is replaced by a CfResTboxImpl.
cf::CfObjectTbox::CfObjectTbox() {
    field_73C = 0;
    // The +0xB0 resource is a CfResTboxImpl (vptr at +0x10, deleting dtor at
    // slot +0x08); delete emits the retail li r4,1 + virtual dispatch, and
    // its null guard is retail's second beq (single cmpwi, two beqs).
    if (mRes != 0) {
        delete mRes;
        mRes = 0;
    }
    mTbox.mTag = 1;
    mTbox.mRow = 0;
    mTbox.mObjectId = 0;
    mRes = new (CfRes::getAllocHandle()) CfResTboxImpl(this);
}

// Member dtor: MWCC emits the vtable restore, the CfObjectObj base dtor
// call and the delete-flag wrapper.
cf::CfObjectTbox::~CfObjectTbox() {
    // Run the CfObject cleanup routine; MWCC then emits the base dtor + deletion.
    release();
}

void cf::CfObjectTbox::update() {
    // Pull the eventFlags bit 22 (0x400000); pass its inverse as the arg.
    this->setVisible(!(gmGameFlags & 0x400000));
    CfObjectObj::update();
}

void cf::CfObjectTbox::syncChildState(s16 flag) {
    cf::CfObjectImpl* ptr = mImpl;
    if (ptr != 0) static_cast<cf::CfObjectImplTbox*>(ptr)->syncChildState(flag);
}
