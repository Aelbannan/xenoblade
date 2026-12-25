#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/CMenuLandTelop.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CSaveLoad.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkSystem.hpp"
#include "monolib/lib/CLibHbm.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include <types.h>
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include <string.h>
#include <revolution/os/OSCache.h>
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "kyoshin/menu/CMenuUpdate.hpp"
#include "kyoshin/menu/CMenuQstCnt.hpp"
#include "kyoshin/menu/CMenuGetItem.hpp"
#include "kyoshin/CSysWinScenarioLog.hpp"
#include "kyoshin/cf/CfNandManager.hpp"

#include "kyoshin/cf/CfAward.hpp"

s32 gSaveSlotCount = 3;
u32 gSelectedSaveSlot = -1;
u32 gSaveLoadOperation = -1;
CSLData* gCSLDataInstance;
CSaveLoad* gCSaveLoadInstance;

CSLData::CSLData() {
    mBuf[0] = nullptr;
    mBuf[1] = nullptr;
    mBuf[2] = nullptr;
    mRead[0] = 1;
    mRead[1] = 1;
    mRead[2] = 1;
    mValid[0] = 0;
    mValid[1] = 0;
    mValid[2] = 0;
}

CSLData::~CSLData() {}

void CSLData::allocBufs() {
    gCSLDataInstance = this;
    mBuf[0] = static_cast<CfNandSaveBlock*>(mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM2(), 0xA000, 0x40));
    mBuf[1] = static_cast<CfNandSaveBlock*>(mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM2(), 0xA000, 0x40));
    mBuf[2] = static_cast<CfNandSaveBlock*>(mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM2(), 0xA000, 0x40));
}

void CSLData::freeBufs() {
    mtl::MemManager::deallocate(mBuf[0]);
    mtl::MemManager::deallocate(mBuf[1]);
    mtl::MemManager::deallocate(mBuf[2]);
    gCSLDataInstance = nullptr;
}

void CSLData::bindSlots() {
    cf::CfNandManager::queueSlotRead(mBuf[0], 1, onSlotRead);
    cf::CfNandManager::queueSlotRead(mBuf[1], 2, onSlotRead);
    cf::CfNandManager::queueSlotRead(mBuf[2], 3, onSlotRead);
    mRead[0] = 0;
    mRead[1] = 0;
    mRead[2] = 0;
    mValid[0] = 0;
    mValid[1] = 0;
    mValid[2] = 0;
}

int CSLData::isReady() {
    int result = 0;
    if (mRead[0] != 0) {
        if (mRead[1] != 0) {
            if (mRead[2] != 0) {
                result = 1;
            }
        }
    }
    return result;
}

// Save data of the slot when the slot holds valid data.
CfNandSaveBuf* CSLData::getSlot(u8 index) {
    if (index >= 3) return nullptr;
    CfNandSaveBlock* buf = mBuf[index];
    if (buf == nullptr) return nullptr;
    if (mValid[index] != 0) {
        return &buf->slot;
    }
    return nullptr;
}

// NAND read callback: slot numbers are 1-based.
void CSLData::onSlotRead(u32 type, u32 slot, u32 ok, s32 result, void* payload) {
    if (gCSLDataInstance == nullptr) return;
    (gCSLDataInstance->mRead - 1)[slot] = 1;
    (gCSLDataInstance->mValid - 1)[slot] = ok;
}

CSLCur::CSLCur(nw4r::lyt::ArcResourceAccessor* accessor)
    : mAccessor(accessor), mLayout(nullptr), mAnimLoop(nullptr), mAnimPush(nullptr), mVisible(0),
      mState(0) {}

CSLCur::~CSLCur() {}

void CSLCur::createLayout() {
    buildLayout(&mLayout, mAccessor, "mf00_reg00_curs13.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimLoop, mAccessor, "mf00_reg00_curs13_roop.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimPush, mAccessor, "mf00_reg00_curs13_on.brlan");
    mLayout->UnbindAllAnimation();
    bindPane();
}

void CSLCur::update() {
    if (mLayout == nullptr) return;

    switch (mState) {
    case STATE_LOOP:
        advanceAnimTransform(mAnimLoop, 1.0f);
        break;
    case STATE_PUSH:
        tickAnim();
        break;
    }

    mLayout->Animate(0);
}

void CSLCur::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLayout == nullptr) return;
    if (mVisible == 0) return;
    drawLayout(mLayout, drawInfo, 0, 1);
}

void CSLCur::destroy() {
    mVisible = 0;
    mAnimLoop = nullptr;
    mAnimPush = nullptr;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
}

void CSLCur::setPos(const nw4r::math::VEC3* pos) {
    mLayout->GetRootPane()->SetTranslate(*pos);
}

void CSLCur::tickAnim() {
    if (advanceAnimTransform(mAnimPush, 1.0f) != 0) {
        mState = STATE_LOOP;
        bindPane();
    }
}

void CSLCur::bindPane() {
    mLayout->UnbindAnimation(mAnimPush);
    mLayout->BindAnimation(mAnimLoop);
    mLayout->SetAnimationEnable(mAnimLoop, true);
    mAnimLoop->SetFrame(0.0f);
    mLayout->Animate(0);
}

CSLSub::CSLSub(nw4r::lyt::ArcResourceAccessor* accessor)
    : mAccessor(accessor), mLayout(nullptr), mAnimTrans(nullptr), mState(0), mShown(0), mIdle(1) {}

CSLSub::~CSLSub() {}

void CSLSub::create() {
    buildLayout(&mLayout, mAccessor, "mf70_cf60_syswin16.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimTrans, mAccessor, "mf70_cf60_syswin16_in.brlan");
    ApplyFontToTxtPanes(mLayout->GetRootPane(),
                        CDeviceFont::getFontInfo(1)->getFont());
    bindPane();
}

void CSLSub::update() {
    if (mLayout == nullptr) return;

    switch (mState) {
    case STATE_IN:
        tickIn();
        break;
    case STATE_OUT:
        tickOut();
        break;
    }

    mLayout->Animate(0);
}

void CSLSub::destroy() {
    if (mLayout == nullptr) return;
    delete mLayout;
    mLayout = nullptr;
}

void CSLSub::setBusy() {
    mState = STATE_IN;
    mShown = 1;
    mIdle = 0;
}

void CSLSub::tickIn() {
    if (advanceAnimTransform(mAnimTrans, 1.0f) != 0) {
        mState = STATE_SHOWN;
        mIdle = 1;
    }
}

void CSLSub::tickOut() {
    if (AnimRewindFrame(mAnimTrans, 1.0f) != 0) {
        mState = STATE_IDLE;
        mShown = 0;
        mIdle = 1;
    }
}

void CSLSub::bindPane() {
    mLayout->SetAnimationEnable(mAnimTrans, true);
    mAnimTrans->SetFrame(0.0f);
    mLayout->Animate(0);
}

CSaveLoad::CSaveLoad(u8 loadMode, u8 cantCancel)
    : mFileHandle(nullptr), mArcAccessor(nullptr), mLayout(nullptr), mAnimTransA(nullptr),
      mAnimTransB(nullptr), mCur(nullptr), mCursor(nullptr), mScrollBar(0), mConfirmWin(0),
      mResultWin(0), mSub(nullptr), mIsOpen(0), mState(SAVE_LOAD_STATE_CLOSED), mReady(0), mIdle(1),
      mCursorRow(0), mScrollTop(0), mConfirmCursor(1), mLoadMode(loadMode), mDone(0), mCantCancel(cantCancel),
      mDeleteMode(0), mLoadConfirmed(0), mErrorPending(0), mMsgKind(0) {
    mSlotTex[0] = nullptr;
    mSlotTex[1] = nullptr;
    mSlotTex[2] = nullptr;
    {
        CScrollBar bar(1);
        mScrollBar = bar;
    }
    {
        CSysWin win(2);
        mConfirmWin = win;
    }
    {
        CSysWin win(0);
        mResultWin = win;
    }
}

CSaveLoad::~CSaveLoad() {}

void CSLSub::setMessage(const char* msg) {
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes01", msg, nullptr);
}

void CSaveLoad::loadSaveData() {
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                        "menu/jp/SaveLoad.arc", this, 0, 0);
    mScrollBar.loadLayoutArc();
    mConfirmWin.loadSystemArc();
    mResultWin.loadSystemArc();
    mReady = 0;
    gCSaveLoadInstance = this;
    gSaveLoadOperation = -1;
}

void CSaveLoad::update() {
    if (mIsOpen == 0) return;

    switch (mState) {
    case SAVE_LOAD_STATE_OPENING:
        tickOpenA();
        break;
    case SAVE_LOAD_STATE_OPENING_SLOTS:
        tickOpenB();
        break;
    case SAVE_LOAD_STATE_CLOSING_SLOTS:
        tickCloseB();
        break;
    case SAVE_LOAD_STATE_CLOSING:
        tickCloseA();
        break;
    case SAVE_LOAD_STATE_OPENING_CONFIRM:
        tickConf();
        break;
    case SAVE_LOAD_STATE_ANSWERED:
        execOp();
        break;
    case SAVE_LOAD_STATE_OPENING_RESULT:
        // Second window finished: drop back to the selection state
        if (mResultWin.isIdle() != 0) {
            mState = SAVE_LOAD_STATE_SELECT;
        }
        break;
    case SAVE_LOAD_STATE_CLOSING_RESULT:
        finish();
        break;
    case SAVE_LOAD_STATE_OPENING_BUSY:
        tickWait();
        break;
    case SAVE_LOAD_STATE_CLOSING_BUSY:
        tickWindow();
        break;
    case SAVE_LOAD_STATE_READING_SLOTS:
        tickSlot();
        break;
    }

    mLayout->Animate(0);
    mCur.update();
    mScrollBar.UpdateDispatch();
    mConfirmWin.dispatchPhase();
    mCursor.Update();
    mResultWin.dispatchPhase();
    mSub.update();
}

// Draw the save/load screen layout and all sub-windows.
void CSaveLoad::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mIsOpen == 0) return;

    drawLayout(mLayout, drawInfo, 0, 1);
    mScrollBar.draw(drawInfo);

    // Cursor pane is only drawn while both windows are idle
    if (mConfirmWin.isOpened() == 0 && mResultWin.isOpened() == 0 &&
        mSub.mShown == 0 && mState <= SAVE_LOAD_STATE_CLOSING) {
        mCur.draw(drawInfo);
    }

    mConfirmWin.drawLayout(drawInfo);
    mCursor.DrawLayout(drawInfo);
    mResultWin.drawLayout(drawInfo);

    if (mSub.mLayout != nullptr) {
        drawLayout(mSub.mLayout, drawInfo, 0, 1);
    }
}

// Cleanup/reset function for CSaveLoad
void CSaveLoad::reset() {
    CWorkSystem::setSaveLoadInvalidReset(false);
    CDeviceFile::setDriveCheck(1);
    CLibHbm::setHbmStopFlag(false);
    closeFileHandle(&mFileHandle);
    mIsOpen = 0;
    mData.freeBufs();
    
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    
    releaseArcResourceAccessor(mArcAccessor);
    
    if (mSlotTex[0] != nullptr) {
        mtl::MemManager::deallocate(mSlotTex[0]);
        mSlotTex[0] = nullptr;
    }
    if (mSlotTex[1] != nullptr) {
        mtl::MemManager::deallocate(mSlotTex[1]);
        mSlotTex[1] = nullptr;
    }
    if (mSlotTex[2] != nullptr) {
        mtl::MemManager::deallocate(mSlotTex[2]);
        mSlotTex[2] = nullptr;
    }
    
    mCur.destroy();
    mScrollBar.Teardown();
    mConfirmWin.termLayout();
    mCursor.cleanup();
    mResultWin.termLayout();
    mSub.destroy();
    mMemRegion.deleteRegion();
    gCSaveLoadInstance = nullptr;
}

int CSaveLoad::isReady() {
    if (!mScrollBar.isVisible()) return 0;
    if (!mConfirmWin.isReady()) return 0;
    if (!mResultWin.isReady()) return 0;
    if (!mData.isReady()) return 0;
    if (mSub.mShown != 0) return 0;
    return mReady;
}

int CSaveLoad::getIdle() { return mIdle; }

// 0 while the player can choose a slot.
int CSaveLoad::isBusy() {
    if (mState != SAVE_LOAD_STATE_SELECT) return 1;
    if (mConfirmWin.isOpened() != 0) return 1;
    if (mResultWin.isOpened() != 0) return 1;
    return mSub.mShown;
}

void CSaveLoad::open() {
    if (mState != SAVE_LOAD_STATE_CLOSED) return;

    mState = SAVE_LOAD_STATE_OPENING;
    mIdle = 0;
    enAnimA();
    bestSlot();
    refresh();

    // Set up float array for scrollbar init
    nw4r::math::VEC3 vec;
    vec.x = 210.0f;
    vec.y = 118.0f;
    vec.z = 0.0f;
    mScrollBar.InitRootPane(&vec);

    int val = (u16)gSaveSlotCount;
    mScrollBar.UpdateThumb(3, val);

    renderSlots();
}

void CSaveLoad::close() {
    if (mState != SAVE_LOAD_STATE_SELECT) return;
    mState = SAVE_LOAD_STATE_CLOSING_SLOTS;
    mIdle = 0;
    enAnimB();
    mCur.mVisible = 0;
    mScrollBar.requestScrollOut();
    playUISound(6);
}

// One row up; before the first slot comes the last one.
void CSaveLoad::curUp() {
    if (mState != SAVE_LOAD_STATE_SELECT) return;
    if (mResultWin.isOpened() != 0) return;
    if (mSub.mShown != 0) return;
    
    if (mConfirmWin.isOpened() != 0) {
        if (mConfirmWin.isIdle() == 0) return;
        
        // Decrement mConfirmCursor with wrap from 0 to 1
        mConfirmCursor--;
        if ((s8)mConfirmCursor < 0) {
            mConfirmCursor = 1;
        }
        
        refresh();
        playUISound(1);
        return;
    }
    
    // Decrement mCursorRow
        // Above the first row the list scrolls.
    mCursorRow--;
    if ((s8)mCursorRow < 0) {
        mCursorRow = 0;
        if (--mScrollTop < 0) {
            // Underflow again: wrap to last row
            if (gSaveSlotCount >= 3) {
                mCursorRow = 2;
                mScrollTop = gSaveSlotCount - 3;
            } else {
                mCursorRow = gSaveSlotCount - 1;
                mScrollTop = 0;
                if ((s8)mCursorRow < 0) {
                    mCursorRow = 0;
                }
            }
        }
    }

    refresh();
    mScrollBar.PlaceThumb(mScrollTop);
    playUISound(1);
}

// One row down; after the last slot comes the first one.
void CSaveLoad::curDown() {
    if (mState != SAVE_LOAD_STATE_SELECT) return;
    if (mResultWin.isOpened() != 0) return;
    if (mSub.mShown != 0) return;
    
    if (mConfirmWin.isOpened() != 0) {
        if (mConfirmWin.isIdle() == 0) return;
        
        mConfirmCursor++;
        if ((s8)mConfirmCursor > 1) {
            mConfirmCursor = 0;
        }
        
        refresh();
        playUISound(1);
        return;
    }
    
    // Main scrollbar path
    if (gSaveSlotCount >= 3) {
        mCursorRow++;
        if ((s8)mCursorRow >= 3) {
            mCursorRow = 2;
            if (++mScrollTop > (gSaveSlotCount - 3)) {
                mCursorRow = 0;
                mScrollTop = 0;
            }
        }
    } else {
        u8 row = mCursorRow + 1;
        mCursorRow = row;
        if ((s8)row >= gSaveSlotCount) {
            mCursorRow = 0;
            mScrollTop = 0;
        }
    }

    refresh();
    mScrollBar.PlaceThumb(mScrollTop);
    playUISound(1);
}

// Three slots back.
void CSaveLoad::pageUp() {
    if (mState != SAVE_LOAD_STATE_SELECT) return;
    if (mConfirmWin.isOpened() != 0) return;
    if (mResultWin.isOpened() != 0) return;
    if (mSub.mShown != 0) return;

    if (gSaveSlotCount >= 3) {
        mScrollTop -= 3;
        if (mScrollTop < 0) {
            int adj = mScrollTop + 2;
            mCursorRow = adj;
            mScrollTop = 0;
            if ((s8)(u8)adj < 0) {
                mCursorRow = 0;
            }
        }
    } else {
        mCursorRow = 0;
        mScrollTop = 0;
    }

    refresh();
    mScrollBar.PlaceThumb(mScrollTop);
    playUISound(1);
}

// One slot on.
void CSaveLoad::pageDown() {
    if (mState != SAVE_LOAD_STATE_SELECT) return;
    if (mConfirmWin.isOpened() != 0) return;
    if (mResultWin.isOpened() != 0) return;
    if (mSub.mShown != 0) return;

    if (gSaveSlotCount >= 3) {
        // Advance row cursor by 3; clamp/wrap when past the last page
        mScrollTop += 3;
        if (mScrollTop > gSaveSlotCount - 3) {
            // Wrapped past the final row: derive column and clamp to 2
            u8 diff = mScrollTop - (gSaveSlotCount - 3);
            mCursorRow = diff;
            mScrollTop = gSaveSlotCount - 3;
            if ((s8)diff >= 3) {
                mCursorRow = 2;
            }
        }
    } else {
        // Decrement last column; wrap to previous row on underflow
        int prev = gSaveSlotCount - 1;
        u8 prevU8 = prev;
        mCursorRow = prev;
        mScrollTop = 0;
        if ((s8)prevU8 < 0) {
            mCursorRow = 0;
        }
    }

    refresh();
    mScrollBar.PlaceThumb(mScrollTop);
    playUISound(1);
}

// Confirm button: answers the open window, or asks whether to load or save.
void CSaveLoad::confirm() {
    if (mConfirmWin.isOpened() != 0) {
        if (mConfirmWin.isIdle() != 0) {
            if ((s8)mConfirmCursor == 0) {
                playUISound(3);
            } else {
                playUISound(6);
                mDeleteMode = 0;
            }
            mConfirmWin.close();
            mCursor.SetVisible(0);
            mState = SAVE_LOAD_STATE_ANSWERED;
        }
        return;
    }

    if (mResultWin.isOpened() != 0) {
        if (mResultWin.isIdle() != 0) {
            mResultWin.close();
            mState = SAVE_LOAD_STATE_CLOSING_RESULT;
            if (mDeleteMode != 0) {
                mDeleteMode = 0;
            }
            playUISound(3);
        }
        return;
    }

    if (mState != SAVE_LOAD_STATE_SELECT) return;

    char* question;
    char* choiceA;
    char* choiceB;
    if (mData.getSlot(mCursorRow) != nullptr) {
        if (mLoadMode != 0) {
            question = BdatTouchStringCell("MNU_sysmes", "name", 0x43);
            choiceA = BdatTouchStringCell("MNU_sysmes", "name", 0x44);
            choiceB = BdatTouchStringCell("MNU_sysmes", "name", 0x45);
        } else {
            question = BdatTouchStringCell("MNU_sysmes", "name", 0x33);
            choiceA = BdatTouchStringCell("MNU_sysmes", "name", 0x34);
            choiceB = BdatTouchStringCell("MNU_sysmes", "name", 0x35);
        }
    } else {
        if (mLoadMode != 0) return;
        question = BdatTouchStringCell("MNU_sysmes", "name", 0x38);
        choiceA = BdatTouchStringCell("MNU_sysmes", "name", 0x39);
        choiceB = BdatTouchStringCell("MNU_sysmes", "name", 0x3a);
    }

    mConfirmWin.setKindContent(question, nullptr);
    mConfirmWin.setTwoTextValues(choiceA, choiceB);
    mConfirmWin.applyKind(0);
    mConfirmWin.open();
    mConfirmCursor = 1;
    mState = SAVE_LOAD_STATE_OPENING_CONFIRM;
    playUISound(3);
}

// Back button: closes the question.
void CSaveLoad::cancel() {
    if (mConfirmWin.isOpened() == 0) return;
    if (mConfirmWin.isIdle() == 0) return;

    mConfirmWin.close();
    mCursor.SetVisible(0);

    mState = SAVE_LOAD_STATE_ANSWERED;
    mConfirmCursor = 1;
    mDeleteMode = 0;
}

int CSaveLoad::getDone() { return mDone; }

// Asks before the selected slot is deleted.
void CSaveLoad::openDel() {
    if (mState != SAVE_LOAD_STATE_SELECT) return;
    if (mConfirmWin.isOpened() != 0) return;
    if (mResultWin.isOpened() != 0) return;
    if (mSub.mShown != 0) return;
    if (mData.getSlot(mCursorRow) == nullptr) return;

    char* question = BdatTouchStringCell("MNU_sysmes", "name", 0x3b);
    char* choiceA = BdatTouchStringCell("MNU_sysmes", "name", 0x3c);
    char* choiceB = BdatTouchStringCell("MNU_sysmes", "name", 0x3d);
    mConfirmWin.setKindContent(question, nullptr);
    mConfirmWin.setTwoTextValues(choiceA, choiceB);
    mConfirmWin.applyKind(0);
    mConfirmWin.open();
    mConfirmCursor = 1;
    mDeleteMode = 1;
    mState = SAVE_LOAD_STATE_OPENING_CONFIRM;
    playUISound(3);
}

// Number of the button help.
u8 CSaveLoad::getHelpKind() {
    if (mState != SAVE_LOAD_STATE_SELECT) return 0;
    if (mConfirmWin.isOpened() != 0) return 0;
    if (mResultWin.isOpened() != 0) return 0;
    if (mSub.mShown != 0) return 0;

    u8 kind;
    if (mLoadMode != 0) {
        kind = mData.getSlot(mCursorRow) != nullptr ? 0x6B : 0;
    } else if (mData.getSlot(mCursorRow) != nullptr) {
        kind = 0x6A;
    } else {
        kind = 0x69;
    }
    return kind;
}

void CSaveLoad::tickOpenA() {
    if (advanceAnimTransform(mAnimTransA, 1.0f) != 0) {
        mState = SAVE_LOAD_STATE_OPENING_SLOTS;
        enAnimB();
    }
}

void CSaveLoad::tickOpenB() {
    if (advanceAnimTransform(mAnimTransB, 1.0f) != 0) {
        mState = SAVE_LOAD_STATE_SELECT;
        mCur.mVisible = 1;
        refresh();
        mIdle = 1;
    }
}

void CSaveLoad::tickCloseB() {
    if (AnimRewindFrame(mAnimTransB, 1.0f) != 0) {
        mState = SAVE_LOAD_STATE_CLOSING;
        enAnimA();
    }
}

void CSaveLoad::tickCloseA() {
    if (AnimRewindFrame(mAnimTransA, 1.0f) != 0) {
        mState = SAVE_LOAD_STATE_CLOSED;
        mIdle = 1;
    }
}

void CSaveLoad::tickConf() {
    if (mConfirmWin.isIdle() != 0) {
        mState = SAVE_LOAD_STATE_SELECT;
        mCursor.SetVisible(1);
        refresh();
    }
}

// The question is answered: starts to delete, load or save, or goes back to the slots.
void CSaveLoad::execOp() {
    if (mConfirmWin.isIdle() == 0) return;

    mState = SAVE_LOAD_STATE_SELECT;
    if ((s8)mConfirmCursor != 0) return;

    mState = SAVE_LOAD_STATE_OPENING_BUSY;

    if (mDeleteMode != 0) {
        // Delete/overwrite path
        CWorkSystem::setSaveLoadInvalidReset(true);
        CDeviceFile::setDriveCheck(0);
        CLibHbm::setHbmStopFlag(true);

        char* msgText = BdatTouchStringCell("MNU_sysmes", "name", 0x52);
        mSub.setMessage(msgText);

        mSub.setBusy();

        cf::CfNandManager::queueSlotClear((s8)mCursorRow + 1, onFile);

        gSaveLoadOperation = 0;
    } else if (mLoadMode != 0) {
        // Load path
        char* msgText = BdatTouchStringCell("MNU_sysmes", "name", 0x46);
        mSub.setMessage(msgText);

        mSub.setBusy();

        cf::CfNandManager::queueLoadCheck((s8)mCursorRow + 1, onFile);

        gSaveLoadOperation = 2;

        if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0) {
            CfNandSaveBuf* result = mData.getSlot(mCursorRow);
            cf::CfGameManager::preloadMap(result->mMapId, result->mAreaId, 1);
        }
    } else {
        // Save path
        if (mCantCancel != 0) {
            setGameFlag(0x3213, 1);
        }

        CWorkSystem::setSaveLoadInvalidReset(true);
        CDeviceFile::setDriveCheck(0);
        CLibHbm::setHbmStopFlag(true);

        char* msgText = BdatTouchStringCell("MNU_sysmes", "name", 0x36);
        mSub.setMessage(msgText);

        mSub.setBusy();

        cf::CfNandManager::queueSaveCheck((s8)mCursorRow + 1, onFile, mCantCancel);

        gSaveLoadOperation = 3;
    }

    playUISound(0x80);
}

void CSaveLoad::finish() {
    if (!mResultWin.isIdle()) return;

    if (mLoadMode != 0 && mLoadConfirmed != 0) {
        mDone = 1;
        CMenuLandTelop::requestClose();
        CMenuUpdate::requestRemove();
        CMenuGetItem::requestRemove();
        CMenuQstCnt::requestClose();

        if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) {
            CTaskGame::getInstance();
            CTaskGame::offerLoadCap();
        } else {
            cf::CfGameManager::resetBattlePresentation();
        }
    } else {
        mState = SAVE_LOAD_STATE_SELECT;
    }
}

void CSaveLoad::tickWait() {
    if (mSub.mIdle != 0) {
        mState = SAVE_LOAD_STATE_SELECT;
    }
}

// The "now saving" window has gone: shows an error with the offer to delete the slot, or the end of the operation.
void CSaveLoad::tickWindow() {
    if (mSub.mIdle == 0) return;

    mState = SAVE_LOAD_STATE_OPENING_RESULT;

    char* message;
    if (mErrorPending != 0) {
        switch (mMsgKind) {
        case 1:
            message = BdatTouchStringCell("MNU_sysmes", "name", 0x54);
            mResultWin.setKindContent(message, nullptr);
            mResultWin.applyKind(1);
            mResultWin.open();
            break;
        case 2:
            message = BdatTouchStringCell("MNU_sysmes", "name", 0x55);
            mResultWin.setKindContent(message, nullptr);
            mResultWin.applyKind(1);
            mResultWin.open();
            break;
        case 3:
        case 4:
            // Confirm window with two choices.
            message = BdatTouchStringCell("MNU_sysmes", "name", 0x56);
            char* choiceA = BdatTouchStringCell("MNU_sysmes", "name", 0x59);
            char* choiceB = BdatTouchStringCell("MNU_sysmes", "name",
                                     mLoadMode != 0 ? SYSMES_ROW_58 : SYSMES_ROW_57);
            mConfirmWin.setKindContent(message, nullptr);
            mConfirmWin.setTwoTextValues(choiceA, choiceB);
            mConfirmWin.applyKind(0);
            mConfirmWin.open();
            mConfirmCursor = 1;
            mDeleteMode = 1;
            mState = SAVE_LOAD_STATE_OPENING_CONFIRM;
            break;
        }
        mErrorPending = 0;
        return;
    }

    if (mDeleteMode != 0) {
        CWorkSystem::setSaveLoadInvalidReset(false);
        CDeviceFile::setDriveCheck(1);
        CLibHbm::setHbmStopFlag(false);
        message = BdatTouchStringCell("MNU_sysmes", "name", 0x3E);
        mResultWin.setKindContent(message, nullptr);
        mResultWin.applyKind(1);
        mResultWin.open();
        playUISound(0x7A);
        return;
    }

    if (mLoadMode != 0) {
        message = BdatTouchStringCell("MNU_sysmes", "name", 0x47);
        mResultWin.setKindContent(message, nullptr);
        mResultWin.applyKind(1);
        mResultWin.open();
        gSelectedSaveSlot = (s8)mCursorRow;
        mLoadConfirmed = 1;
        playUISound(0x28);
        return;
    }

    if (mCantCancel != 0) {
        setGameFlag(0x3213, 0);
    }

    CWorkSystem::setSaveLoadInvalidReset(false);
    CDeviceFile::setDriveCheck(1);
    CLibHbm::setHbmStopFlag(false);
    message = BdatTouchStringCell("MNU_sysmes", "name", 0x37);
    mResultWin.setKindContent(message, nullptr);
    mResultWin.applyKind(1);
    mResultWin.open();
    gSelectedSaveSlot = (s8)mCursorRow;
    playUISound(0x28);
}

void CSaveLoad::tickSlot() {
    if (mData.isReady() != 0) {
        mState = SAVE_LOAD_STATE_CLOSING_BUSY;
        mSub.mState = CSLSub::STATE_OUT;
        mSub.mIdle = 0;
        renderSlots();
    }
}

void CSaveLoad::enAnimA() {
    // Enable animation B, disable animation A
    mLayout->SetAnimationEnable(mAnimTransB, false);
    mLayout->SetAnimationEnable(mAnimTransA, true);
}

void CSaveLoad::enAnimB() {
    // Enable animation A, disable animation B
    mLayout->SetAnimationEnable(mAnimTransA, false);
    mLayout->SetAnimationEnable(mAnimTransB, true);
}

// Refresh cursor/button display state for the save/load screen.
void CSaveLoad::refresh() {
    if (mConfirmWin.isOpened() != 0) {
        // Window open: refresh the L/R button highlight on the cursor object
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mConfirmWin, mConfirmCursor);
        mCursor.setRootPaneTranslate(&pos);
    } else {
        char numBuf[0x18];

        sprintf(numBuf, "pic_shbs%02d", (s8)mCursorRow + 1);
        nw4r::lyt::Pane* paneA = mLayout->GetRootPane()->FindPaneByName(numBuf, 1);
        nw4r::lyt::Pane* paneB = mLayout->GetRootPane()->FindPaneByName(
            "nul_proportion", 1);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(paneA, paneB, mLayout->GetRootPane());
        mCur.setPos(&pos);
    }
}

// Shows the three slots.
void CSaveLoad::renderSlots() {
    char* timeSeparator = BdatTouchStringCell("MNU_sysmes", "name", 0x4a);
    char* dateSeparator = BdatTouchStringCell("MNU_sysmes", "name", 0x4b);
    char* levelLabel = BdatTouchStringCell("MNU_sysmes", "name", 0x4c);
    char* noDigit = BdatTouchStringCell("MNU_sysmes", "name", 0x4d);

    bool isJapanese = CDeviceSC::getLanguage() == SC_LANG_JP;
    bool isGerman = CDeviceSC::getLanguage() == SC_LANG_DE;

    for (u8 slot = 0; slot < 3; slot++) {
        u8 slotNum = slot + 1;

        char slotNameBuf[0x20];
        sprintf(slotNameBuf, "txt_lv%02d", slotNum);

        LayoutSetTextBoxFmtValue(mLayout, slotNameBuf, levelLabel, nullptr);

        CfNandSaveBuf* slotData = mData.getSlot(slot);
        char textBuf[0x20];
        if (slotData == nullptr) {
            sprintf(textBuf, "%s%s", noDigit, noDigit);
            sprintf(slotNameBuf, "txt_lvpara%02d", slotNum);
            LayoutSetTextBoxText(mLayout, slotNameBuf, textBuf, nullptr);

            sprintf(slotNameBuf, "txt_pc%02d", slotNum);
            LayoutSetTextBoxFmtValue(mLayout, slotNameBuf, "", nullptr);

            sprintf(textBuf, "%s%s%s%s%s", noDigit, noDigit, timeSeparator, noDigit, noDigit);
            sprintf(slotNameBuf, "txt_tm%02d_00", slotNum);
            LayoutSetTextBoxText(mLayout, slotNameBuf, textBuf, nullptr);

            // Language-specific formatting
            if (isJapanese != 0) {
                sprintf(textBuf, "%s%s%s%s%s%s%s%s%s%s",
                        noDigit, noDigit, noDigit, noDigit, dateSeparator,
                        noDigit, noDigit, dateSeparator, noDigit, noDigit);
            } else if (isGerman != 0) {
                sprintf(textBuf, "%s%s.%s%s.%s%s%s%s",
                        noDigit, noDigit, noDigit, noDigit, noDigit, noDigit, noDigit, noDigit);
            } else {
                sprintf(textBuf, "%s%s%s%s%s%s%s%s%s%s",
                        noDigit, noDigit, dateSeparator, noDigit, noDigit,
                        dateSeparator, noDigit, noDigit, noDigit, noDigit);
            }

            sprintf(slotNameBuf, "txt_date%02d", slotNum);
            LayoutSetTextBoxText(mLayout, slotNameBuf, textBuf, nullptr);

            sprintf(textBuf, "%s%s%s%s%s", noDigit, noDigit, timeSeparator, noDigit, noDigit);
            sprintf(slotNameBuf, "txt_date%02d_01", slotNum);
            LayoutSetTextBoxText(mLayout, slotNameBuf, textBuf, nullptr);

            for (u8 btn = 0; btn < 7; btn++) {
                char emptyBtnBuf[0x20];
                sprintf(emptyBtnBuf, "pic_facebs%02d_%02d", slotNum, btn + 1);
                nw4r::lyt::Pane* pane =
                    mLayout->GetRootPane()->FindPaneByName(emptyBtnBuf, 1);
                if (pane != nullptr) {
                    pane->SetVisible(false);
                }
            }

            sprintf(slotNameBuf, "txt_map%02d", slotNum);
            LayoutSetTextBoxFmtValue(mLayout, slotNameBuf, "", nullptr);

            // Check for award data
            TPLPalette* awardData = static_cast<TPLPalette*>(
                mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf95_sys10_new.tpl", nullptr));
            if (awardData != nullptr) {
                sprintf(slotNameBuf, "pic_sh16_%02d", slotNum);
                PaneSetTexPaletteByName(mLayout, slotNameBuf, awardData);
            }

            sprintf(slotNameBuf, "nul_comp%02d", slotNum);
            nw4r::lyt::Pane* pane =
                mLayout->GetRootPane()->FindPaneByName(slotNameBuf, 1);
            pane->SetVisible(false);
        } else {
            sprintf(textBuf, "%02d", slotData->mLevel);
            sprintf(slotNameBuf, "txt_lvpara%02d", slotNum);
            LayoutSetTextBoxText(mLayout, slotNameBuf, textBuf, nullptr);

            sprintf(slotNameBuf, "txt_pc%02d", slotNum);
            LayoutSetTextBoxText(mLayout, slotNameBuf, slotData->mName, nullptr);

            // Format time played string (three-digit hours from 100 up)
            u16 hours = slotData->mPlayHours;
            if (hours > 99) {
                sprintf(textBuf, "%03d%s%02d", hours > 999 ? 999 : hours, timeSeparator,
                        hours > 999 || slotData->mPlayMinutes > 59 ? 59 : slotData->mPlayMinutes);
            } else {
                sprintf(textBuf, "%02d%s%02d", hours > 99 ? 99 : hours, timeSeparator,
                        hours > 99 || slotData->mPlayMinutes > 59 ? 59 : slotData->mPlayMinutes);
            }

            sprintf(slotNameBuf, "txt_tm%02d_00", slotNum);
            LayoutSetTextBoxText(mLayout, slotNameBuf, textBuf, nullptr);

            // The date is written as the language does.
            if (isJapanese != 0) {
                sprintf(textBuf, "%04d%s%02d%s%02d",
                        slotData->mYear, dateSeparator,
                        slotData->mMonth, dateSeparator,
                        slotData->mDayOfMonth);
            } else if (isGerman != 0) {
                sprintf(textBuf, "%02d.%02d.%04d",
                        slotData->mDayOfMonth,
                        slotData->mMonth,
                        slotData->mYear);
            } else {
                sprintf(textBuf, "%02d%s%02d%s%04d",
                        slotData->mDayOfMonth, dateSeparator,
                        slotData->mMonth, dateSeparator,
                        slotData->mYear);
            }

            sprintf(slotNameBuf, "txt_date%02d", slotNum);
            LayoutSetTextBoxText(mLayout, slotNameBuf, textBuf, nullptr);

            sprintf(textBuf, "%02d%s%02d",
                    slotData->mHour, timeSeparator, slotData->mMinute);
            sprintf(slotNameBuf, "txt_date%02d_01", slotNum);
            LayoutSetTextBoxText(mLayout, slotNameBuf, textBuf, nullptr);

            // The faces of the first seven party members
            for (u8 btn = 0; btn < 7; btn++) {
                char dataBtnBuf[0x20];
                sprintf(dataBtnBuf, "pic_facebs%02d_%02d", slotNum, btn + 1);
                nw4r::lyt::Pane* pane =
                    mLayout->GetRootPane()->FindPaneByName(dataBtnBuf, 1);

                u8 rec = slotData->mParty.getId(btn);
                if (rec != 0) {
                    if (pane != nullptr) {
                        pane->SetVisible(true);
                    }
                    // The member's icon
                    char* iconName = MakeTplNameSysFile(
                        BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "tag_icon", rec));
                    TPLPalette* awardRes = static_cast<TPLPalette*>(
                        CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, iconName, nullptr));
                    if (awardRes != nullptr) {
                        sprintf(textBuf, "pic_face%02d_%02d", slotNum, btn + 1);
                        mLayout->GetRootPane()->FindPaneByName(textBuf, 1);
                        PaneSetTexPaletteByName(mLayout, textBuf, awardRes);
                    }
                } else {
                    if (pane != nullptr) {
                        pane->SetVisible(false);
                    }
                }
            }

            // Name of the place
            u8 charResult = cf::CfBdat::lookupRes(slotData->mMapId, slotData->mAreaId);
            char* slotIndicator;
            if (slotData->mIsEventSave != 0) {
                slotIndicator = BdatTouchStringCell("MNU_sysmes", "name", 0x53);
            } else {
                slotIndicator = BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", charResult);
            }

            if (slotData->mGameClear != 0 && charResult == 1) {
                slotIndicator = BdatTouchStringCell("MNU_sysmes", "name", 0x30);
            }

            sprintf(slotNameBuf, "txt_map%02d", slotNum);
            LayoutSetTextBoxFmtValue(mLayout, slotNameBuf, slotIndicator, nullptr);

            memcpy(mSlotTex[slot], &slotData->tex, 0x9C00);
            DCStoreRange(mSlotTex[slot], 0x9C00);

            // The picture of the save, or a fixed one for a save during an event
            TPLPalette* classData;
            if (slotData->mIsEventSave != 0) {
                classData = static_cast<TPLPalette*>(
                    mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf95_sys10_sys.tpl", nullptr));
            } else {
                classData = mSlotTex[slot];
            }

            if (classData != nullptr) {
                sprintf(slotNameBuf, "pic_sh16_%02d", slotNum);
                PaneSetTexPaletteByName(mLayout, slotNameBuf, classData);
            }

            // The mark of a finished game
            sprintf(slotNameBuf, "nul_comp%02d", slotNum);
            nw4r::lyt::Pane* pane =
                mLayout->GetRootPane()->FindPaneByName(slotNameBuf, 1);
            pane->SetVisible((slotData->mGameClear != 0) ? 1u : 0u);
        }
    }
}

// Puts the cursor on the slot that was chosen before, or on the one with the highest values.
void CSaveLoad::bestSlot() {
    s32 globalVal = gSelectedSaveSlot;
    if (globalVal >= 0) {
        mCursorRow = globalVal;
        return;
    }

    s32 best = -1;
    for (u8 i = 0; i < 3; i++) {
        CfNandSaveBuf* slot = mData.getSlot(i);
        if (slot == nullptr) continue;

        if (best >= 0) {
            CfNandSaveBuf* bestSlot = mData.getSlot(best);
            if (bestSlot->mYear < slot->mYear) {
                best = i;
            } else if (bestSlot->mYear == slot->mYear) {
                if (bestSlot->mMonth < slot->mMonth) {
                    best = i;
                } else if (bestSlot->mMonth == slot->mMonth) {
                    if (bestSlot->mDayOfMonth < slot->mDayOfMonth) {
                        best = i;
                    } else if (bestSlot->mDayOfMonth == slot->mDayOfMonth) {
                        if (bestSlot->mHour < slot->mHour) {
                            best = i;
                        } else if (bestSlot->mHour == slot->mHour) {
                            if (bestSlot->mMinute < slot->mMinute) {
                                best = i;
                                continue;
                            }
                            // The original tests >= here, so mSecond is never compared.
                            if (bestSlot->mMinute >= slot->mMinute) continue;
                            if (bestSlot->mSecond < slot->mSecond) {
                                best = i;
                            }
                        }
                    }
                }
            }
        } else {
            best = i;
        }
    }

    if (best != -1) {
        mCursorRow = best;
    }
}

// The answer of the save file queue.
void CSaveLoad::onFile(u32 type, u32 slot, u32 ok, s32 result, void* payload) {
    if (gCSaveLoadInstance == nullptr) return;

    if (ok != 0) {
        if (gCSaveLoadInstance->mDeleteMode != 0) {
            gCSaveLoadInstance->mState = SAVE_LOAD_STATE_READING_SLOTS;
            gCSaveLoadInstance->mData.bindSlots();
        } else if (gCSaveLoadInstance->mLoadMode != 0) {
            gCSaveLoadInstance->mState = SAVE_LOAD_STATE_CLOSING_BUSY;
            CSaveLoad* q = gCSaveLoadInstance;
            q->mSub.mState = CSLSub::STATE_OUT;
            q->mSub.mIdle = 0;
        } else {
            gCSaveLoadInstance->mState = SAVE_LOAD_STATE_READING_SLOTS;
            gCSaveLoadInstance->mData.bindSlots();
        }
        stopSoundSlots(0x80);
    } else {
        gCSaveLoadInstance->mState = SAVE_LOAD_STATE_CLOSING_BUSY;
        CSaveLoad* q = gCSaveLoadInstance;
        q->mSub.mState = CSLSub::STATE_OUT;
        q->mSub.mIdle = 0;
        gCSaveLoadInstance->mErrorPending = 1;
        gCSaveLoadInstance->mMsgKind = result;
    }
}

bool CSaveLoad::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion(handle, 0x10000, "CSaveLoad", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);

    u8* fileData = mFileHandle->getData();
    mtl::MemManager::setMemInitFlag(false);

    nw4r::lyt::ArcResourceAccessor* accessor = CLibLayout::createArcResourceAccessor();
    mArcAccessor = accessor;
    accessor->Attach(fileData, "arc");

    buildLayout(&mLayout, mArcAccessor, "mf95_sys10_sv00.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimTransA, mArcAccessor, "mf95_sys10_sv00_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimTransB, mArcAccessor, "mf95_sys10_sv00_info_in.brlan");

    ApplyFontToTxtPanes(mLayout->GetRootPane(),
                        CDeviceFont::getFontInfo(1)->getFont());

    // Japanese-only caption strings applied to fixed pane names
    nw4r::ut::PackedFont* battleFont03 = CUICfManager::getBattleFont03();
    if (battleFont03 != nullptr) {
        setLayoutTextBoxFont(mLayout, "txt_lv01", battleFont03);
        setLayoutTextBoxFont(mLayout, "txt_lvpara01", battleFont03);
        setLayoutTextBoxFont(mLayout, "txt_lv02", battleFont03);
        setLayoutTextBoxFont(mLayout, "txt_lvpara02", battleFont03);
        setLayoutTextBoxFont(mLayout, "txt_lv03", battleFont03);
        setLayoutTextBoxFont(mLayout, "txt_lvpara03", battleFont03);
    }

    // Localized caption strings applied to fifteen fixed pane names
    nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
    if (battleFont02 != nullptr) {
        setLayoutTextBoxFont(mLayout, "txt_tm01_00", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_tm01_01", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_tm01_02", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_date01", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_date01_01", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_tm02_00", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_tm02_01", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_tm02_02", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_date02", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_date02_01", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_tm03_00", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_tm03_01", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_tm03_02", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_date03", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_date03_01", battleFont02);
    }

    enAnimA();
    mLayout->Animate(0);

    // L/R button labels for all three rows
    char* str31 = BdatTouchStringCell("MNU_sysmes", "name", 0x31);
    char* str32 = BdatTouchStringCell("MNU_sysmes", "name", 0x32);
    LayoutSetTextBoxFmtValue(mLayout, "txt_datetit01_00", str32, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_datetit01_01", str31, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_datetit02_00", str32, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_datetit02_01", str31, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_datetit03_00", str32, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_datetit03_01", str31, nullptr);

    mLayout->GetRootPane()->FindPaneByName("pic_sh43_01", true)->SetVisible(false);
    mLayout->GetRootPane()->FindPaneByName("pic_sh43_02", true)->SetVisible(false);
    mLayout->GetRootPane()->FindPaneByName("pic_sh43_03", true)->SetVisible(false);

    mCur = CSLCur(mArcAccessor);
    mCur.createLayout();

    mCursor = CCur18(CUICfManager::getArcResourceAccessor());
    mCursor.initLayout();

    mSub = CSLSub(mArcAccessor);
    mSub.create();

    mData = CSLData();
    mData.allocBufs();
    mData.bindSlots();

    mReady = 1;
    mIsOpen = 1;
    mFileHandle = nullptr;
    mMemRegion.validateHeap();

    mSlotTex[0] = static_cast<TPLPalette*>(mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM2(), 0x9C00, 0x20));
    mSlotTex[1] = static_cast<TPLPalette*>(mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM2(), 0x9C00, 0x20));
    mSlotTex[2] = static_cast<TPLPalette*>(mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM2(), 0x9C00, 0x20));
    return true;
    }
    return false;
}

int getSaveLoadOp(void) {
    return gSaveLoadOperation;
}

