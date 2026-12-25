// kyoshin/CSysWinBuff - system window "buff" process (singleton).

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CSysWinBuff.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

CSysWinBuff* CSysWinBuff::sInstance = nullptr;
// name-guess: CBdat::getFP("MNU_buff") result, used by Move for the two BDAT lookups
BdatHeader* sBuffMenuBdat = nullptr;
#include "monolib/scn/CScn.hpp"
class CEventFile;
#include "kyoshin/CTaskGame.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <new>
#include <revolution/gx/GXPixel.h>
#include "kyoshin/menu/CMenuTutorial.hpp"

CSysWinBuff::~CSysWinBuff() {}

void CSysWinBuff::Init() {
    mScene->addRenderCB(this, 0xd, 0);

    mFileHandle = CDeviceFile::readCommonArchiveFile(
        KyoshinHeap::getMenuBdatBuffer(), "/common/jp/bdat_menu_mes.bin", this, 0, 0);

    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
    mSysWin.loadSystemArc();
}

void CSysWinBuff::Term() {
    CDeviceVI::waitForDrawDone();
    closeFileHandle(&mFileHandle);
    mSysWin.termLayout();
    CBdat::clearEntry(2);
    sBuffMenuBdat = nullptr;
    sInstance = nullptr;
    mScene->removeRenderCB(this);
    popMenuDepth();
    if (getMenuDepth() == 0)
        cf::CfGameManager::setTimeStop(false);
}

void CSysWinBuff::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0) return;
    if (CMenuTutorial::isCreated() != 0) return;
    if ((gmGameFlags & GAME_FLAG_VISION_EVENT) != 0) {
        mRemoveRequest = 1;
        return;
    }

    switch (mState) {
    case SYS_WIN_BUFF_STATE_WAIT_READY:
        if (mSysWin.isReady()) {
            if (sBuffMenuBdat == nullptr) break;
            mState = SYS_WIN_BUFF_STATE_WAIT_ACTIVE;
            u16 index = BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData, "help", mBuffId);
            char* text = BdatGetPtrDirect(sBuffMenuBdat, "help", index);
            mSysWin.setKindContent(text, nullptr);
            mSysWin.applyKind(1);
            mSysWin.open();
        }
        break;
    case SYS_WIN_BUFF_STATE_WAIT_ACTIVE:
        if (mSysWin.isIdle()) {
            mState = SYS_WIN_BUFF_STATE_WAIT_CONFIRM;
        }
        break;
    case SYS_WIN_BUFF_STATE_WAIT_CONFIRM: {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        bool pressed = cf::CfGameManager::isClassicController(-1)
            ? (pad->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0
            : (pad->mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0;
        if (pressed) {
            mState = SYS_WIN_BUFF_STATE_CLOSING;
            mSysWin.close();
        }
        break;
    }
    case SYS_WIN_BUFF_STATE_CLOSING:
        if (mSysWin.isIdle()) {
            mIsBlocking = 0;
            mRemoveRequest = 1;
        }
        break;
    }

    mSysWin.dispatchPhase();
}

void CSysWinBuff::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;
    if (CMenuTutorial::isCreated() != 0) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mSysWin.drawLayout(&drawInfo);
}

CSysWinBuff* CSysWinBuff::create(CProcess* registerParent, CScn* scene, u16 buffId) {
    if (sInstance != nullptr)
        return nullptr;
    CSysWinBuff* obj = new (CWorkThreadSystem::getWorkMem())
        CSysWinBuff(scene, buffId);
    sInstance = obj;
    obj->Regist(registerParent, false);
    return sInstance;
}

CSysWinBuff* CSysWinBuff::getInstance() { return sInstance; }

bool CSysWinBuff::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        CBdat::setBdatEntry(2, mFileHandle->getData());
        sBuffMenuBdat = CBdat::getInstance()->getFP("MNU_buff");
        mFileHandle = nullptr;
        return true;
    }
    return false;
}
