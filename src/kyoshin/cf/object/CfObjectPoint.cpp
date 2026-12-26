#include "monolib/scn/ScnColi.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnIdMan.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/CArtsSelectContainer.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"

// The point that the object is, null for all others.
cf::CfObjectPoint* getObjectPoint(cf::CfObject* object) {
    if (object != nullptr) {
        if (object->mKindFlags & cf::CfObject::KIND_POINT) {
            return static_cast<cf::CfObjectPoint*>(object);
        }
    }
    return nullptr;
}

namespace cf {

int CfObjectPoint::initialize(CfObjectImpl* impl) {
    setImpl(impl);
    return 1;
}

CfObjectPoint::~CfObjectPoint() {
    if (mObjectFlags & OBJ_IN_SCRIPT) {
        CScriptObjectTable::getInstance()->remove(this);
    }
    release();
}

void CfObjectPoint::resetState() {
    setVisible(1);
    mKind = cf::CfObjectPoint::CF_OBJECT_POINT_KIND_NONE;
    mIsGimmick = 0;
}

void CfObjectPoint::loadRow() {
    BdatHeader* fp = CBdat::getInstance()->getFP(mObjectName);
    setObjectName(getBdatStringColumnValue(fp, "name", mDataIndex).str);
    mKind = getBdatStringColumnValue(fp, "icon_type", mDataIndex).b;
}

} // namespace cf

// Gives the point a name.
void cf::CfObjectPoint::setName(const char* name, int val) {
    setObjectName(name);
    mKind = val;
}

namespace cf {

void CfObjectPoint::release() {
    if (mImpl != nullptr) {
        mImpl->release();
        if (mImpl != nullptr) {
            delete mImpl;
            mImpl = nullptr;
        }
    }
    mResToken = 0;
    mObjectFlags &= OBJ_IN_SCRIPT;
}

void CfObjectPoint::update() {
    savePrevObjState();

    if ((gmGameFlags & GAME_FLAG_TALK_EVENT) != 0) {
        if (checkObjState(cf::ACTOR_STATE_TALK) == 0 && checkObjFlags(cf::ACTOR_WANTS_TALK) == 0) {
            return;
        }
    }

    if (gmScene->getFrameDelta() > 0.0f) {
        if (checkObjState(cf::ACTOR_STATE_TALK) != 0) {
            if (checkObjFlags(cf::ACTOR_WANTS_TALK) == 0) {
                if (!CUIWindowManager::isBlocking(1)) {
                    clearObjState(cf::ACTOR_STATE_TALK);
                }
            }
        }
    }

    if (checkObjFlags(cf::ACTOR_WANTS_TALK) != 0) {
        setObjState(cf::ACTOR_STATE_TALK);
        clearObjFlags(cf::ACTOR_WANTS_TALK);
    }

    if (mImpl != nullptr) {
        mImpl->update();
    }
}

// Forwards the position to the impl.
void CfObjectPoint::vfunc6C(const ml::CVec3* vec) {
    if (mImpl == nullptr)
        return;
    mImpl->vfuncA8(vec);
}

void CfObjectPoint::setImpl(CfObjectImpl* impl) {
    if (mImpl != nullptr) {
        delete mImpl;
        mImpl = nullptr;
    }
    mImpl = impl;
    if (impl != nullptr) {
        impl->setObject(this);
        mImpl->init();
    }
}

void CfObjectPoint::setVisible(int enable) {
    if (enable != 0) {
        mObjectFlags |= OBJ_VISIBLE;
    } else {
        mObjectFlags &= ~OBJ_VISIBLE;
    }
}

// Places the point at (x, z). It was to go on the ground there, but the test for the scene is the wrong way round, a
// mistake of the original: the height stays -1.
void CfObjectPoint::setPosXZ(float x, float z) {
    ml::CVec3 pos;
    ml::CVec3 hitPos;
    ml::CVec3 hitNormal;
    pos.x = x;
    pos.y = -1.0f;
    pos.z = z;

    if (gmScene == nullptr) {
        if (gmScene->mIdMan->isEmpty() != 0) {
            if (ScnColi_QueryVertical(&pos, 5.0f, 0.0f, 0, 0, 0) != 0) {
                ScnColi_CopyHitPos(&hitPos, 0);
                ScnColi_CopyHitNormal(&hitNormal, 0);
                pos = hitPos;
            }
        }
    }

    mPos = pos;
}

} // namespace cf
