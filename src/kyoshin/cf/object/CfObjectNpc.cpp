// An NPC.
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/object/CfObjectNpc.hpp"
#include "kyoshin/cf/CfResPcImpl.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CVisionSub.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include <string.h>
#include "kyoshin/cf/CfGameManager.hpp"

#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"


namespace cf {

class CfResReloadImpl;  // pointer type only; its ctor decl stays in the reserved header

// heapFlag: with all files of a character (CfResPcImpl) or only the model (CfResReloadImpl).
CfObjectNpc::CfObjectNpc(int heapFlag) {
    if (heapFlag != 0) {
        mRes = new (CfRes::getAllocHandle()) cf::CfResPcImpl(this);
    } else {
        mRes = new (CfRes::getAllocHandle()) cf::CfResReloadImpl(this);
    }

    f32 timerInit = 0.0f;
    s16 invalid = -1;
    mTargetId = 0;
    mIconType = (u8)0;
    mRltMeet = invalid;
    mTimer = timerInit;
}

CfObjectNpc::~CfObjectNpc() {
    this->release();
}

int CfObjectNpc::initialize(CfObjectImpl* impl) {
    this->CfObjectModel::initialize(impl);
    mObjectFlags |= OBJ_VISIBLE;
    this->setShadowVisible(1);
    setColiEnabled(1);
    mColi.setBodyColumn(0, 0.6f, 1.8f);
    mColi.mLevel = 0x15E;
    return 1;
}

// Per-frame update. During a talk or an event the NPCs that have no part in it stand still. The NPC that talks goes
// back to idle a moment after the last window has closed.
void CfObjectNpc::update() {
    this->savePrevObjState();

    bool resetTimer = true;

    if ((gmGameFlags & (GAME_MASK_TALK | GAME_FLAG_EVENT_STARTED)) != 0 ||
        this->checkObjState(cf::ACTOR_STATE_TALK) != 0) {
        if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_EVENT_STARTED) &&
            this->checkObjState(cf::ACTOR_STATE_TALK) == 0 &&
            this->checkObjFlags(cf::ACTOR_WANTS_TALK) == 0 &&
            this->checkObjFlags(cf::ACTOR_KEEPS_TALK) == 0) {
            CScnItemModelNw4r* model = this->mModel;
            if (model != nullptr) {
                model->mFlags.set(SCN_MODEL_STOP_ONE_FRAME);
            }
            this->updateResource();
            this->updateFade();
            this->mTimer = 0.0f;
            return;
        }

        if (gmScene->getFrameDelta() > 0.0f &&
            this->checkObjState(cf::ACTOR_STATE_TALK) != 0 &&
            this->checkObjFlags(cf::ACTOR_WANTS_TALK) == 0 &&
            this->checkObjFlags(cf::ACTOR_KEEPS_TALK) == 0 &&
            !CUIWindowManager::isBlocking(1)) {
            if (this->mTimer > 0.1f) {
                this->setObjState(cf::ACTOR_STATE_IDLE);
                static_cast<cf::CObjectParam*>(this)->setTargetId(0);
                static_cast<cf::CfObjectModel*>(this)->lookAtNode(nullptr, "JUhead");
                this->mTimer = 0.0f;
            } else {
                // Read in front of the call.
                CScn* scene = gmScene;
                this->mTimer += scene->getFrameDelta() *
                                static_cast<cf::CfObject*>(this)->getActSpeed() / 30.0f;
            }
            resetTimer = false;
        }
    }

    if (resetTimer) {
        this->mTimer = 0.0f;
    }
    this->CfObjectMove::update();
}

// The values of the NPC from its row in the table.
void CfObjectNpc::loadRow() {
    BdatHeader* fp = CBdat::getInstance()->getFP(mObjectName);

    // A name that is too long is replaced.
    if (strlen(getBdatStringColumnValue(
            fp, "name", mDataIndex).str) > 0x1F) {
        static_cast<cf::CObjectParam*>(this)->setObjectName("OVER");
    } else {
        static_cast<cf::CObjectParam*>(this)->setObjectName(getBdatStringColumnValue(fp, "name", mDataIndex).str);
    }

    static_cast<cf::CfObject*>(this)->setRunSpeed(25.0f);
    static_cast<cf::CfObjectMove*>(this)->setWalkSpeed(12.5f);

    BdatValue moveSpeed = getBdatStringColumnValue(
        fp, "move_speed", mDataIndex);
    static_cast<cf::CfObject*>(this)->setMoveSpeedRate(
        (f32)moveSpeed.b /
        *static_cast<cf::CfObject*>(this)->getRunSpeed());

    BdatValue scale = getBdatStringColumnValue(
        fp, "scale", mDataIndex);
    static_cast<cf::CfObject*>(this)->setObjScale(
        (f32)scale.h / 100.0f);

    loadIconType();
}

void CfObjectNpc::loadIconType() {
    BdatHeader* fp = CBdat::getInstance()->getFP(mObjectName);
    mIconType = getBdatStringColumnValue(fp, "icon_type", mDataIndex).b;
}

int CfObjectNpc::getRltMeet() {
    if (mRltMeet == -1) {
        BdatHeader* fp = CBdat::getInstance()->getFP(mObjectName);
        // Read on the first call.
        mRltMeet = getBdatStringColumnValue(fp, "rlt_meet", mDataIndex).s;
    }
    return mRltMeet;
}

// icon_type of the BDAT row.
int CfObjectNpc::getIconType() {
    return mIconType;
}

} // namespace cf
