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

void CErrMesEntry::clear() {
    mOwnerId = 0;
    mState = 0;
    mIsPc = 0;
    sub.clearSubIfActive();
}

void CErrMesEntry::refreshSub() {
    int flag = 0;
    if (mIsPc != 0 && mState == 2) {
        flag = 1;
    }
    sub.Win_UpdateSub(flag);
}

// A new owner gets camera 0x29, or 0x24 if it is no playable character.
void CErrMesEntry::regEntryS1(cf::CfObjectActor* owner) {
    CErrMesEntry* entry = this;
    int flag;
    if (entry->mState == 1 && entry->mOwnerId == owner->mObjectId) {
        flag = 0;
    } else {
        entry->mOwnerId = owner->mObjectId;
        entry->mState = 1;
        entry->mIsPc = (u8)((owner->mKindFlags >> 1) & 1);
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
void CErrMesEntry::regEntryS2(cf::CfObjectActor* owner) {
    CErrMesEntry* entry = this;
    int flag;
    if (entry->mState == 2 && entry->mOwnerId == owner->mObjectId) {
        flag = 0;
    } else {
        entry->mOwnerId = owner->mObjectId;
        entry->mState = 2;
        entry->mIsPc = (u8)((owner->mKindFlags >> 1) & 1);
        flag = 1;
    }
    if (flag != 0) {
        if (owner->mKindFlags & cf::CfObject::KIND_PC) {
            cf::CfObjectActor* src =
                MapFx_ResolveOwner(findObjectById(owner->CObjectParam_getTargetId()));
            int isBig;
            if (src != 0) {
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
void CErrMesEntry::regEntryS3(cf::CfObjectActor* owner) {
    CErrMesEntry* entry = this;
    int flag;
    if (entry->mState == 3 && entry->mOwnerId == owner->mObjectId) {
        flag = 0;
    } else {
        entry->mOwnerId = owner->mObjectId;
        entry->mState = 3;
        entry->mIsPc = (u8)((owner->mKindFlags >> 1) & 1);
        flag = 1;
    }
    if (flag != 0) {
        if (owner->mKindFlags & cf::CfObject::KIND_PC) {
            cf::CfObjectActor* src =
                MapFx_ResolveOwner(findObjectById(owner->CObjectParam_getTargetId()));
            int isBig;
            if (src != 0) {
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

void CErrMesEntry::resetRecord() {
    CErrMesEntry* entry = this;
    cf::CfGameManager::createFollowCamera(0, 0, 0);
    entry->mOwnerId = 0;
    entry->mState = 0;
    entry->mIsPc = 0;
    entry->sub.clearSubIfActive();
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
    spErrMesWin = 0;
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
CUIErrMesWin* ErrWin_Create(CProcess* parent, CScn* scene, u16 msgId, u8 kind) {
    if (spErrMesWin != 0) {
        return 0;
    }
    CUIErrMesWin* obj =
        new (CWorkThreadSystem::getWorkMem()) CUIErrMesWin(scene, msgId, kind);
    spErrMesWin = obj;
    obj->Regist(parent, false);
    return spErrMesWin;
}

void CUIErrMesWin::stepInit() { mState = ERR_MES_STATE_LOADING; }

void CUIErrMesWin::stepLoading() {
    CUIErrMesWin* win = this;
    if (win->mSysWin.isReady()) {
        win->mState = ERR_MES_STATE_OPEN;
    }
}

void CUIErrMesWin::stepOpen() {
    CUIErrMesWin* win = this;
    char* msg = BdatTouchStringCell("MNU_sysmes", "name", win->mMsgId);
    win->mSysWin.setKindContent(msg, 0);
    win->mSysWin.applyKind(win->mKind);
    win->mSysWin.openPhase1();
    win->mState = ERR_MES_STATE_OPENING;
}

void CUIErrMesWin::stepOpening() {
    CUIErrMesWin* win = this;
    if (win->mSysWin.isIdle()) {
        win->mState = ERR_MES_STATE_INPUT;
    }
}

void CUIErrMesWin::stepInput() {
    CUIErrMesWin* win = this;
    CPad* pad = cf::CfGameManager::getCurrentPad();
    if (pad->mPressedButtonFlags & (cf::CfGameManager::isClassicController(-1) ? 0x200000 : 0x10)) {
        win->mSysWin.advancePhase3();
        win->mState = ERR_MES_STATE_CLOSING;
    }
}

void CUIErrMesWin::stepClosing() {
    CUIErrMesWin* win = this;
    if (win->mSysWin.isIdle()) {
        win->mState = ERR_MES_STATE_REMOVE;
    }
}

void CUIErrMesWin::stepRemove() { SetRemove(); }
