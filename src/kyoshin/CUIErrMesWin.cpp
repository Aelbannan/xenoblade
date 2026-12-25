#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"

#include "kyoshin/CUIErrMesWin.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfGimmick.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <revolution/gx/GXPixel.h>

void CChainCamera::clear() {
    mOwnerId = 0;
    mState = 0;
    mIsPc = 0;
    sub.release();
}

void CChainCamera::updateBlockers() {
    int flag = 0;
    if (mIsPc != 0 && mState == 2) {
        flag = 1;
    }
    sub.update(flag);
}

// A new owner gets camera 0x29, or 0x24 if it is no playable character.
void CChainCamera::startWaitCamera(cf::CfObjectActor* owner) {
    int flag;
    if (mState == 1 && mOwnerId == owner->mObjectId) {
        flag = 0;
    } else {
        mOwnerId = owner->mObjectId;
        mState = 1;
        mIsPc = (u8)((owner->mKindFlags >> 1) & 1);
        flag = 1;
    }
    if (flag != 0) {
        if (owner->mKindFlags & cf::CfObject::KIND_PC) {
            cf::CfGameManager::createCamera(0x29, owner);
        } else {
            cf::CfGameManager::createCamera(0x24, owner);
        }
    }
}

// A new playable owner gets camera 0x27, or 0x11 when its target is smaller than size 4.
void CChainCamera::startSelectCamera(cf::CfObjectActor* owner) {
    int flag;
    if (mState == 2 && mOwnerId == owner->mObjectId) {
        flag = 0;
    } else {
        mOwnerId = owner->mObjectId;
        mState = 2;
        mIsPc = (u8)((owner->mKindFlags >> 1) & 1);
        flag = 1;
    }
    if (flag != 0) {
        if (owner->mKindFlags & cf::CfObject::KIND_PC) {
            cf::CfObjectActor* src = getObjectActor(findObjectById(owner->getTargetId()));
            int isBig;
            if (src != nullptr) {
                isBig = src->mSize >= 4;
            } else {
                isBig = 0;
            }
            if (isBig == 0) {
                cf::CfGameManager::createCamera(0x11, owner);
            } else {
                cf::CfGameManager::createCamera(0x27, owner);
            }
        }
    }
}

// A new playable owner gets camera 0x28, or 0x12 when its target is smaller than size 4; any other owner camera 0x25.
void CChainCamera::startActionCamera(cf::CfObjectActor* owner) {
    int flag;
    if (mState == 3 && mOwnerId == owner->mObjectId) {
        flag = 0;
    } else {
        mOwnerId = owner->mObjectId;
        mState = 3;
        mIsPc = (u8)((owner->mKindFlags >> 1) & 1);
        flag = 1;
    }
    if (flag != 0) {
        if (owner->mKindFlags & cf::CfObject::KIND_PC) {
            cf::CfObjectActor* src = getObjectActor(findObjectById(owner->getTargetId()));
            int isBig;
            if (src != nullptr) {
                isBig = src->mSize >= 4;
            } else {
                isBig = 0;
            }
            if (isBig == 0) {
                cf::CfGameManager::createCamera(0x12, owner);
            } else {
                cf::CfGameManager::createCamera(0x28, owner);
            }
        } else {
            cf::CfGameManager::createCamera(0x25, owner);
        }
    }
}

void CChainCamera::restoreFollowCamera() {
    cf::CfGameManager::createFollowCamera(0, 0, 0);
    mOwnerId = 0;
    mState = 0;
    mIsPc = 0;
    sub.release();
}

CUIErrMesWin::CUIErrMesWin(CScn* scene, u16 msgId, u8 kind)
    : mScene(scene), mSysWin(0), mState(ERR_MES_STATE_INIT), mMsgId(msgId), mKind(kind) {}

CUIErrMesWin::~CUIErrMesWin() {}

CUIErrMesWin* spErrMesWin;

void (CUIErrMesWin::*CUIErrMesWin::sStateFuncs[7])() = {
    &CUIErrMesWin::stepInit,
    &CUIErrMesWin::stepLoading,
    &CUIErrMesWin::stepOpen,
    &CUIErrMesWin::stepOpening,
    &CUIErrMesWin::stepInput,
    &CUIErrMesWin::stepClosing,
    &CUIErrMesWin::stepRemove,
};

void CUIErrMesWin::Init() {
    mScene->addRenderCB(this, 0xd, 1);
    mSysWin.loadSystemArc();
}

void CUIErrMesWin::Term() {
    mScene->removeRenderCB(this);
    mSysWin.termLayout();
    spErrMesWin = nullptr;
}

void CUIErrMesWin::Move() {
    (this->*sStateFuncs[mState])();
    mSysWin.dispatchPhase();
}

void CUIErrMesWin::cbRenderBefore(CScn*) {
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mSysWin.drawLayout(&drawInfo);
}

// Returns 0 when the window is open already.
CUIErrMesWin* CUIErrMesWin::create(CProcess* parent, CScn* scene, u16 msgId, u8 kind) {
    if (spErrMesWin != nullptr) {
        return nullptr;
    }
    CUIErrMesWin* obj =
        new (CWorkThreadSystem::getWorkMem()) CUIErrMesWin(scene, msgId, kind);
    spErrMesWin = obj;
    obj->Regist(parent, false);
    return spErrMesWin;
}

void CUIErrMesWin::stepInit() { mState = ERR_MES_STATE_LOADING; }

void CUIErrMesWin::stepLoading() {
    if (mSysWin.isReady()) {
        mState = ERR_MES_STATE_OPEN;
    }
}

void CUIErrMesWin::stepOpen() {
    char* msg = BdatTouchStringCell("MNU_sysmes", "name", mMsgId);
    mSysWin.setKindContent(msg, nullptr);
    mSysWin.applyKind(mKind);
    mSysWin.open();
    mState = ERR_MES_STATE_OPENING;
}

void CUIErrMesWin::stepOpening() {
    if (mSysWin.isIdle()) {
        mState = ERR_MES_STATE_INPUT;
    }
}

void CUIErrMesWin::stepInput() {
    CPad* pad = cf::CfGameManager::getCurrentPad();
    if (pad->mPressedButtonFlags & (cf::CfGameManager::isClassicController(-1) ? PAD_INPUT_FLAG_CLASSIC_A : PAD_INPUT_FLAG_CORE_A)) {
        mSysWin.close();
        mState = ERR_MES_STATE_CLOSING;
    }
}

void CUIErrMesWin::stepClosing() {
    if (mSysWin.isIdle()) {
        mState = ERR_MES_STATE_REMOVE;
    }
}

void CUIErrMesWin::stepRemove() { SetRemove(); }
