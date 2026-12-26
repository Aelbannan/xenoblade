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

cf::CfObjectTbox::CfObjectTbox() {
    mDropperId = 0;
    if (mRes != nullptr) {
        delete mRes;
        mRes = nullptr;
    }
    mTbox.mTag = 1;
    mTbox.mRow = 0;
    mTbox.mObjectId = 0;
    mRes = new (CfRes::getAllocHandle()) CfResTboxImpl(this);
}

cf::CfObjectTbox::~CfObjectTbox() {
    release();
}

void cf::CfObjectTbox::update() {
    // Not shown during an event.
    this->setVisible(!(gmGameFlags & GAME_FLAG_EVENT));
    CfObjectObj::update();
}

void cf::CfObjectTbox::setGlowSignal(s16 signal) {
    if (mImpl != nullptr) static_cast<cf::CfObjectImplTbox*>(mImpl)->setGlowSignal(signal);
}
