#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/CMenuLandTelop.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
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
#include <types.h>
#include "kyoshin/MenuUtil.hpp"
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
    mRead[0] = true;
    mRead[1] = true;
    mRead[2] = true;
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

void CSLData::readSlots() {
    cf::CfNandManager::queueSlotRead(mBuf[0], 1, onSlotRead);
    cf::CfNandManager::queueSlotRead(mBuf[1], 2, onSlotRead);
    cf::CfNandManager::queueSlotRead(mBuf[2], 3, onSlotRead);
    mRead[0] = false;
    mRead[1] = false;
    mRead[2] = false;
    mValid[0] = 0;
    mValid[1] = 0;
    mValid[2] = 0;
}

bool CSLData::isReady() {
    bool result = false;
    if (mRead[0]) {
        if (mRead[1]) {
            if (mRead[2]) {
                result = true;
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
    (gCSLDataInstance->mRead - 1)[slot] = true;
    (gCSLDataInstance->mValid - 1)[slot] = ok;
}

CSLCur::CSLCur(nw4r::lyt::ArcResourceAccessor* accessor)
    : mArcResAcc(accessor), mLayout(nullptr), mAnimLoop(nullptr), mAnimPush(nullptr), mVisible(0),
      mState(0) {}

CSLCur::~CSLCur() {}

void CSLCur::createLayout() {
    buildLayout(&mLayout, mArcResAcc, "mf00_reg00_curs13.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimLoop, mArcResAcc, "mf00_reg00_curs13_roop.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimPush, mArcResAcc, "mf00_reg00_curs13_on.brlan");
    mLayout->UnbindAllAnimation();
    enableLoopAnim();
}

void CSLCur::update() {
    if (mLayout == nullptr) return;

    switch (mState) {
    case STATE_LOOP:
        advanceAnimTransform(mAnimLoop, 1.0f);
        break;
    case STATE_PUSH:
        stepPush();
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

void CSLCur::stepPush() {
    if (advanceAnimTransform(mAnimPush, 1.0f) != 0) {
        mState = STATE_LOOP;
        enableLoopAnim();
    }
}

void CSLCur::enableLoopAnim() {
    mLayout->UnbindAnimation(mAnimPush);
    mLayout->BindAnimation(mAnimLoop);
    mLayout->SetAnimationEnable(mAnimLoop, true);
    mAnimLoop->SetFrame(0.0f);
    mLayout->Animate(0);
}

CSLSub::CSLSub(nw4r::lyt::ArcResourceAccessor* accessor)
    : mArcResAcc(accessor), mLayout(nullptr), mAnimIn(nullptr), mState(0), mShown(false), mIdle(1) {}

CSLSub::~CSLSub() {}

void CSLSub::create() {
    buildLayout(&mLayout, mArcResAcc, "mf70_cf60_syswin16.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimIn, mArcResAcc, "mf70_cf60_syswin16_in.brlan");
    ApplyFontToTxtPanes(mLayout->GetRootPane(),
                        CDeviceFont::getFontInfo(1)->getFont());
    enableInAnim();
}

void CSLSub::update() {
    if (mLayout == nullptr) return;

    switch (mState) {
    case STATE_IN:
        stepIn();
        break;
    case STATE_OUT:
        stepOut();
        break;
    }

    mLayout->Animate(0);
}

void CSLSub::destroy() {
    if (mLayout == nullptr) return;
    delete mLayout;
    mLayout = nullptr;
}

void CSLSub::open() {
    mState = STATE_IN;
    mShown = true;
    mIdle = 0;
}

void CSLSub::stepIn() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mState = STATE_SHOWN;
        mIdle = 1;
    }
}

void CSLSub::stepOut() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mState = STATE_IDLE;
        mShown = false;
        mIdle = 1;
    }
}

void CSLSub::enableInAnim() {
    mLayout->SetAnimationEnable(mAnimIn, true);
    mAnimIn->SetFrame(0.0f);
    mLayout->Animate(0);
}

CSaveLoad::CSaveLoad(u8 loadMode, u8 isEventSave)
    : mArcFile(nullptr), mArcResAcc(nullptr), mLayout(nullptr), mAnimIn(nullptr),
      mAnimInfoIn(nullptr), mSlotCursor(nullptr), mCursor(nullptr), mScrollBar(0), mConfirmWin(0),
      mResultWin(0), mBusyWin(nullptr), mLoaded(false), mState(SAVE_LOAD_STATE_CLOSED), mReady(false), mIdle(true),
      mCursorRow(0), mTopRow(0), mConfirmCursor(1), mLoadMode(loadMode), mDone(false), mIsEventSave(isEventSave),
      mDeleteMode(0), mLoadConfirmed(0), mErrorPending(0), mErrorKind(0) {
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

void CSaveLoad::load() {
    mArcFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                        "menu/jp/SaveLoad.arc", this, 0, 0);
    mScrollBar.loadLayoutArc();
    mConfirmWin.loadSystemArc();
    mResultWin.loadSystemArc();
    mReady = false;
    gCSaveLoadInstance = this;
    gSaveLoadOperation = -1;
}

void CSaveLoad::update() {
    if (!mLoaded) return;

    switch (mState) {
    case SAVE_LOAD_STATE_OPENING:
        stepIn();
        break;
    case SAVE_LOAD_STATE_OPENING_SLOTS:
        stepInfoIn();
        break;
    case SAVE_LOAD_STATE_CLOSING_SLOTS:
        stepInfoOut();
        break;
    case SAVE_LOAD_STATE_CLOSING:
        stepOut();
        break;
    case SAVE_LOAD_STATE_OPENING_CONFIRM:
        waitConfirmOpen();
        break;
    case SAVE_LOAD_STATE_ANSWERED:
        startOperation();
        break;
    case SAVE_LOAD_STATE_OPENING_RESULT:
        if (mResultWin.isIdle()) {
            mState = SAVE_LOAD_STATE_SELECT;
        }
        break;
    case SAVE_LOAD_STATE_CLOSING_RESULT:
        waitResultClose();
        break;
    case SAVE_LOAD_STATE_OPENING_BUSY:
        waitBusyOpen();
        break;
    case SAVE_LOAD_STATE_CLOSING_BUSY:
        openResult();
        break;
    case SAVE_LOAD_STATE_READING_SLOTS:
        waitSlotsRead();
        break;
    }

    mLayout->Animate(0);
    mSlotCursor.update();
    mScrollBar.UpdateDispatch();
    mConfirmWin.dispatchPhase();
    mCursor.Update();
    mResultWin.dispatchPhase();
    mBusyWin.update();
}

void CSaveLoad::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (!mLoaded) return;

    drawLayout(mLayout, drawInfo, 0, 1);
    mScrollBar.draw(drawInfo);

    // The slot cursor is hidden behind a window.
    if (!mConfirmWin.isOpened() && !mResultWin.isOpened() &&
        !mBusyWin.mShown && mState <= SAVE_LOAD_STATE_CLOSING) {
        mSlotCursor.draw(drawInfo);
    }

    mConfirmWin.drawLayout(drawInfo);
    mCursor.DrawLayout(drawInfo);
    mResultWin.drawLayout(drawInfo);

    if (mBusyWin.mLayout != nullptr) {
        drawLayout(mBusyWin.mLayout, drawInfo, 0, 1);
    }
}

// Unloads the file, the layout and the windows.
void CSaveLoad::teardown() {
    CWorkSystem::setSaveLoadInvalidReset(false);
    CDeviceFile::setDriveCheck(true);
    CLibHbm::setHbmStopFlag(false);
    closeFileHandle(&mArcFile);
    mLoaded = false;
    mData.freeBufs();

    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }

    releaseArcResourceAccessor(mArcResAcc);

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

    mSlotCursor.destroy();
    mScrollBar.Teardown();
    mConfirmWin.termLayout();
    mCursor.cleanup();
    mResultWin.termLayout();
    mBusyWin.destroy();
    mMemRegion.deleteRegion();
    gCSaveLoadInstance = nullptr;
}

bool CSaveLoad::isReady() {
    if (!mScrollBar.isReady()) return false;
    if (!mConfirmWin.isReady()) return false;
    if (!mResultWin.isReady()) return false;
    if (!mData.isReady()) return false;
    if (mBusyWin.mShown) return false;
    return mReady;
}

bool CSaveLoad::isIdle() { return mIdle; }

// 0 while the player can choose a slot.
bool CSaveLoad::isBusy() {
    if (mState != SAVE_LOAD_STATE_SELECT) return true;
    if (mConfirmWin.isOpened()) return true;
    if (mResultWin.isOpened()) return true;
    return mBusyWin.mShown;
}

void CSaveLoad::open() {
    if (mState != SAVE_LOAD_STATE_CLOSED) return;

    mState = SAVE_LOAD_STATE_OPENING;
    mIdle = false;
    enableInAnim();
    selectNewestSlot();
    moveCursor();

    nw4r::math::VEC3 vec;
    vec.x = 210.0f;
    vec.y = 118.0f;
    vec.z = 0.0f;
    mScrollBar.setRootPaneTranslate(&vec);

    int val = (u16)gSaveSlotCount;
    mScrollBar.UpdateThumb(3, val);

    updateSlots();
}

void CSaveLoad::close() {
    if (mState != SAVE_LOAD_STATE_SELECT) return;
    mState = SAVE_LOAD_STATE_CLOSING_SLOTS;
    mIdle = false;
    enableInfoAnim();
    mSlotCursor.mVisible = 0;
    mScrollBar.requestScrollOut();
    playUISound(6);
}

// One row up; before the first slot comes the last one.
void CSaveLoad::cursorUp() {
    if (mState != SAVE_LOAD_STATE_SELECT) return;
    if (mResultWin.isOpened()) return;
    if (mBusyWin.mShown) return;

    if (mConfirmWin.isOpened()) {
        if (!mConfirmWin.isIdle()) return;

        mConfirmCursor--;
        if ((s8)mConfirmCursor < 0) {
            mConfirmCursor = 1;
        }

        moveCursor();
        playUISound(1);
        return;
    }

    // Above the first row the list scrolls.
    mCursorRow--;
    if ((s8)mCursorRow < 0) {
        mCursorRow = 0;
        if (--mTopRow < 0) {
            if (gSaveSlotCount >= 3) {
                mCursorRow = 2;
                mTopRow = gSaveSlotCount - 3;
            } else {
                mCursorRow = gSaveSlotCount - 1;
                mTopRow = 0;
                if ((s8)mCursorRow < 0) {
                    mCursorRow = 0;
                }
            }
        }
    }

    moveCursor();
    mScrollBar.PlaceThumb(mTopRow);
    playUISound(1);
}

// One row down; after the last slot comes the first one.
void CSaveLoad::cursorDown() {
    if (mState != SAVE_LOAD_STATE_SELECT) return;
    if (mResultWin.isOpened()) return;
    if (mBusyWin.mShown) return;

    if (mConfirmWin.isOpened()) {
        if (!mConfirmWin.isIdle()) return;

        mConfirmCursor++;
        if ((s8)mConfirmCursor > 1) {
            mConfirmCursor = 0;
        }

        moveCursor();
        playUISound(1);
        return;
    }

    if (gSaveSlotCount >= 3) {
        mCursorRow++;
        if ((s8)mCursorRow >= 3) {
            mCursorRow = 2;
            if (++mTopRow > (gSaveSlotCount - 3)) {
                mCursorRow = 0;
                mTopRow = 0;
            }
        }
    } else {
        u8 row = mCursorRow + 1;
        mCursorRow = row;
        if ((s8)row >= gSaveSlotCount) {
            mCursorRow = 0;
            mTopRow = 0;
        }
    }

    moveCursor();
    mScrollBar.PlaceThumb(mTopRow);
    playUISound(1);
}

// Three slots back.
void CSaveLoad::pageUp() {
    if (mState != SAVE_LOAD_STATE_SELECT) return;
    if (mConfirmWin.isOpened()) return;
    if (mResultWin.isOpened()) return;
    if (mBusyWin.mShown) return;

    if (gSaveSlotCount >= 3) {
        mTopRow -= 3;
        if (mTopRow < 0) {
            int adj = mTopRow + 2;
            mCursorRow = adj;
            mTopRow = 0;
            if ((s8)(u8)adj < 0) {
                mCursorRow = 0;
            }
        }
    } else {
        mCursorRow = 0;
        mTopRow = 0;
    }

    moveCursor();
    mScrollBar.PlaceThumb(mTopRow);
    playUISound(1);
}

// Three slots on.
void CSaveLoad::pageDown() {
    if (mState != SAVE_LOAD_STATE_SELECT) return;
    if (mConfirmWin.isOpened()) return;
    if (mResultWin.isOpened()) return;
    if (mBusyWin.mShown) return;

    if (gSaveSlotCount >= 3) {
        mTopRow += 3;
        if (mTopRow > gSaveSlotCount - 3) {
            u8 diff = mTopRow - (gSaveSlotCount - 3);
            mCursorRow = diff;
            mTopRow = gSaveSlotCount - 3;
            if ((s8)diff >= 3) {
                mCursorRow = 2;
            }
        }
    } else {
        int prev = gSaveSlotCount - 1;
        u8 prevU8 = prev;
        mCursorRow = prev;
        mTopRow = 0;
        if ((s8)prevU8 < 0) {
            mCursorRow = 0;
        }
    }

    moveCursor();
    mScrollBar.PlaceThumb(mTopRow);
    playUISound(1);
}

// Confirm button: answers the open window, or asks whether to load or save.
void CSaveLoad::confirm() {
    if (mConfirmWin.isOpened()) {
        if (mConfirmWin.isIdle()) {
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

    if (mResultWin.isOpened()) {
        if (mResultWin.isIdle()) {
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
            question = BdatGetStrByTableKey("MNU_sysmes", "name", 0x43);
            choiceA = BdatGetStrByTableKey("MNU_sysmes", "name", 0x44);
            choiceB = BdatGetStrByTableKey("MNU_sysmes", "name", 0x45);
        } else {
            question = BdatGetStrByTableKey("MNU_sysmes", "name", 0x33);
            choiceA = BdatGetStrByTableKey("MNU_sysmes", "name", 0x34);
            choiceB = BdatGetStrByTableKey("MNU_sysmes", "name", 0x35);
        }
    } else {
        if (mLoadMode != 0) return;
        question = BdatGetStrByTableKey("MNU_sysmes", "name", 0x38);
        choiceA = BdatGetStrByTableKey("MNU_sysmes", "name", 0x39);
        choiceB = BdatGetStrByTableKey("MNU_sysmes", "name", 0x3a);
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
    if (!mConfirmWin.isOpened()) return;
    if (!mConfirmWin.isIdle()) return;

    mConfirmWin.close();
    mCursor.SetVisible(0);

    mState = SAVE_LOAD_STATE_ANSWERED;
    mConfirmCursor = 1;
    mDeleteMode = 0;
}

bool CSaveLoad::isDone() { return mDone; }

// Asks before the selected slot is deleted.
void CSaveLoad::askDelete() {
    if (mState != SAVE_LOAD_STATE_SELECT) return;
    if (mConfirmWin.isOpened()) return;
    if (mResultWin.isOpened()) return;
    if (mBusyWin.mShown) return;
    if (mData.getSlot(mCursorRow) == nullptr) return;

    char* question = BdatGetStrByTableKey("MNU_sysmes", "name", 0x3b);
    char* choiceA = BdatGetStrByTableKey("MNU_sysmes", "name", 0x3c);
    char* choiceB = BdatGetStrByTableKey("MNU_sysmes", "name", 0x3d);
    mConfirmWin.setKindContent(question, nullptr);
    mConfirmWin.setTwoTextValues(choiceA, choiceB);
    mConfirmWin.applyKind(0);
    mConfirmWin.open();
    mConfirmCursor = 1;
    mDeleteMode = 1;
    mState = SAVE_LOAD_STATE_OPENING_CONFIRM;
    playUISound(3);
}

// Row of the button help.
u8 CSaveLoad::getKeyHelpId() {
    if (mState != SAVE_LOAD_STATE_SELECT) return 0;
    if (mConfirmWin.isOpened()) return 0;
    if (mResultWin.isOpened()) return 0;
    if (mBusyWin.mShown) return 0;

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

void CSaveLoad::stepIn() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mState = SAVE_LOAD_STATE_OPENING_SLOTS;
        enableInfoAnim();
    }
}

void CSaveLoad::stepInfoIn() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mState = SAVE_LOAD_STATE_SELECT;
        mSlotCursor.mVisible = 1;
        moveCursor();
        mIdle = true;
    }
}

void CSaveLoad::stepInfoOut() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mState = SAVE_LOAD_STATE_CLOSING;
        enableInAnim();
    }
}

void CSaveLoad::stepOut() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mState = SAVE_LOAD_STATE_CLOSED;
        mIdle = true;
    }
}

// The question can be answered.
void CSaveLoad::waitConfirmOpen() {
    if (mConfirmWin.isIdle()) {
        mState = SAVE_LOAD_STATE_SELECT;
        mCursor.SetVisible(1);
        moveCursor();
    }
}

// The question is answered: starts to delete, load or save, or goes back to the slots.
void CSaveLoad::startOperation() {
    if (!mConfirmWin.isIdle()) return;

    mState = SAVE_LOAD_STATE_SELECT;
    if ((s8)mConfirmCursor != 0) return;

    mState = SAVE_LOAD_STATE_OPENING_BUSY;

    if (mDeleteMode != 0) {
        CWorkSystem::setSaveLoadInvalidReset(true);
        CDeviceFile::setDriveCheck(false);
        CLibHbm::setHbmStopFlag(true);

        char* msgText = BdatGetStrByTableKey("MNU_sysmes", "name", 0x52);
        mBusyWin.setMessage(msgText);

        mBusyWin.open();

        cf::CfNandManager::queueSlotClear((s8)mCursorRow + 1, onOperationDone);

        gSaveLoadOperation = OPERATION_DELETE;
    } else if (mLoadMode != 0) {
        char* msgText = BdatGetStrByTableKey("MNU_sysmes", "name", 0x46);
        mBusyWin.setMessage(msgText);

        mBusyWin.open();

        cf::CfNandManager::queueLoad((s8)mCursorRow + 1, onOperationDone);

        gSaveLoadOperation = OPERATION_LOAD;

        if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0) {
            CfNandSaveBuf* result = mData.getSlot(mCursorRow);
            cf::CfGameManager::preloadMap(result->mMapId, result->mAreaId, 1);
        }
    } else {
        if (mIsEventSave != 0) {
            setGameFlag(0x3213, 1);
        }

        CWorkSystem::setSaveLoadInvalidReset(true);
        CDeviceFile::setDriveCheck(false);
        CLibHbm::setHbmStopFlag(true);

        char* msgText = BdatGetStrByTableKey("MNU_sysmes", "name", 0x36);
        mBusyWin.setMessage(msgText);

        mBusyWin.open();

        cf::CfNandManager::queueSave((s8)mCursorRow + 1, onOperationDone, mIsEventSave);

        gSaveLoadOperation = OPERATION_SAVE;
    }

    playUISound(0x80);
}

// The result has been read: after loading the menus close and the loaded game starts, else back to the slots.
void CSaveLoad::waitResultClose() {
    if (!mResultWin.isIdle()) return;

    if (mLoadMode != 0 && mLoadConfirmed != 0) {
        mDone = true;
        CMenuLandTelop::requestClose();
        CMenuUpdate::requestRemove();
        CMenuGetItem::requestRemove();
        CMenuQstCnt::requestClose();

        if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) {
            CTaskGame::getInstance();
            CTaskGame::startLoadedGame();
        } else {
            cf::CfGameManager::continueSavedGame();
        }
    } else {
        mState = SAVE_LOAD_STATE_SELECT;
    }
}

void CSaveLoad::waitBusyOpen() {
    if (mBusyWin.mIdle != 0) {
        mState = SAVE_LOAD_STATE_SELECT;
    }
}

// The busy window has gone: shows an error with the offer to delete the slot, or the end of the operation.
void CSaveLoad::openResult() {
    if (mBusyWin.mIdle == 0) return;

    mState = SAVE_LOAD_STATE_OPENING_RESULT;

    char* message;
    if (mErrorPending != 0) {
        switch (mErrorKind) {
        case 1:
            message = BdatGetStrByTableKey("MNU_sysmes", "name", 0x54);
            mResultWin.setKindContent(message, nullptr);
            mResultWin.applyKind(1);
            mResultWin.open();
            break;
        case 2:
            message = BdatGetStrByTableKey("MNU_sysmes", "name", 0x55);
            mResultWin.setKindContent(message, nullptr);
            mResultWin.applyKind(1);
            mResultWin.open();
            break;
        case 3:
        case 4:
            message = BdatGetStrByTableKey("MNU_sysmes", "name", 0x56);
            char* choiceA = BdatGetStrByTableKey("MNU_sysmes", "name", 0x59);
            char* choiceB = BdatGetStrByTableKey("MNU_sysmes", "name",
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
        CDeviceFile::setDriveCheck(true);
        CLibHbm::setHbmStopFlag(false);
        message = BdatGetStrByTableKey("MNU_sysmes", "name", 0x3E);
        mResultWin.setKindContent(message, nullptr);
        mResultWin.applyKind(1);
        mResultWin.open();
        playUISound(0x7A);
        return;
    }

    if (mLoadMode != 0) {
        message = BdatGetStrByTableKey("MNU_sysmes", "name", 0x47);
        mResultWin.setKindContent(message, nullptr);
        mResultWin.applyKind(1);
        mResultWin.open();
        gSelectedSaveSlot = (s8)mCursorRow;
        mLoadConfirmed = 1;
        playUISound(0x28);
        return;
    }

    if (mIsEventSave != 0) {
        setGameFlag(0x3213, 0);
    }

    CWorkSystem::setSaveLoadInvalidReset(false);
    CDeviceFile::setDriveCheck(true);
    CLibHbm::setHbmStopFlag(false);
    message = BdatGetStrByTableKey("MNU_sysmes", "name", 0x37);
    mResultWin.setKindContent(message, nullptr);
    mResultWin.applyKind(1);
    mResultWin.open();
    gSelectedSaveSlot = (s8)mCursorRow;
    playUISound(0x28);
}

// The slots have been read again: the busy window closes.
void CSaveLoad::waitSlotsRead() {
    if (mData.isReady()) {
        mState = SAVE_LOAD_STATE_CLOSING_BUSY;
        mBusyWin.mState = CSLSub::STATE_OUT;
        mBusyWin.mIdle = 0;
        updateSlots();
    }
}

void CSaveLoad::enableInAnim() {
    mLayout->SetAnimationEnable(mAnimInfoIn, false);
    mLayout->SetAnimationEnable(mAnimIn, true);
}

void CSaveLoad::enableInfoAnim() {
    mLayout->SetAnimationEnable(mAnimIn, false);
    mLayout->SetAnimationEnable(mAnimInfoIn, true);
}

// Puts the cursor on the answer of the question or on the slot.
void CSaveLoad::moveCursor() {
    if (mConfirmWin.isOpened()) {
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mConfirmWin, mConfirmCursor);
        mCursor.setRootPaneTranslate(&pos);
    } else {
        char numBuf[0x18];

        sprintf(numBuf, "pic_shbs%02d", (s8)mCursorRow + 1);
        nw4r::lyt::Pane* paneA = mLayout->GetRootPane()->FindPaneByName(numBuf, 1);
        nw4r::lyt::Pane* paneB = mLayout->GetRootPane()->FindPaneByName(
            "nul_proportion", 1);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(paneA, paneB, mLayout->GetRootPane());
        mSlotCursor.setPos(&pos);
    }
}

// Shows the three slots.
void CSaveLoad::updateSlots() {
    char* timeSeparator = BdatGetStrByTableKey("MNU_sysmes", "name", 0x4a);
    char* dateSeparator = BdatGetStrByTableKey("MNU_sysmes", "name", 0x4b);
    char* levelLabel = BdatGetStrByTableKey("MNU_sysmes", "name", 0x4c);
    char* noDigit = BdatGetStrByTableKey("MNU_sysmes", "name", 0x4d);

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

            if (isJapanese) {
                sprintf(textBuf, "%s%s%s%s%s%s%s%s%s%s",
                        noDigit, noDigit, noDigit, noDigit, dateSeparator,
                        noDigit, noDigit, dateSeparator, noDigit, noDigit);
            } else if (isGerman) {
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

            for (u8 face = 0; face < 7; face++) {
                char faceBuf[0x20];
                sprintf(faceBuf, "pic_facebs%02d_%02d", slotNum, face + 1);
                nw4r::lyt::Pane* pane =
                    mLayout->GetRootPane()->FindPaneByName(faceBuf, 1);
                if (pane != nullptr) {
                    pane->SetVisible(false);
                }
            }

            sprintf(slotNameBuf, "txt_map%02d", slotNum);
            LayoutSetTextBoxFmtValue(mLayout, slotNameBuf, "", nullptr);

            // The picture of an empty slot
            TPLPalette* emptyPicture = static_cast<TPLPalette*>(
                mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf95_sys10_new.tpl", nullptr));
            if (emptyPicture != nullptr) {
                sprintf(slotNameBuf, "pic_sh16_%02d", slotNum);
                PaneSetTexPaletteByName(mLayout, slotNameBuf, emptyPicture);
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

            // The time played, with three digits for the hours from 100 up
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
            if (isJapanese) {
                sprintf(textBuf, "%04d%s%02d%s%02d",
                        slotData->mYear, dateSeparator,
                        slotData->mMonth, dateSeparator,
                        slotData->mDayOfMonth);
            } else if (isGerman) {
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
            for (u8 face = 0; face < 7; face++) {
                char faceBuf[0x20];
                sprintf(faceBuf, "pic_facebs%02d_%02d", slotNum, face + 1);
                nw4r::lyt::Pane* pane =
                    mLayout->GetRootPane()->FindPaneByName(faceBuf, 1);

                u8 pcId = slotData->mParty.getId(face);
                if (pcId != 0) {
                    if (pane != nullptr) {
                        pane->SetVisible(true);
                    }
                    // The member's icon
                    char* iconName = MakeTplNameSysFile(
                        BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "tag_icon", pcId));
                    TPLPalette* icon = static_cast<TPLPalette*>(
                        CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, iconName, nullptr));
                    if (icon != nullptr) {
                        sprintf(textBuf, "pic_face%02d_%02d", slotNum, face + 1);
                        mLayout->GetRootPane()->FindPaneByName(textBuf, 1);
                        PaneSetTexPaletteByName(mLayout, textBuf, icon);
                    }
                } else {
                    if (pane != nullptr) {
                        pane->SetVisible(false);
                    }
                }
            }

            // Name of the place
            u8 mapId = cf::CfBdat::findMapRow(slotData->mMapId, slotData->mAreaId);
            char* place;
            if (slotData->mIsEventSave != 0) {
                place = BdatGetStrByTableKey("MNU_sysmes", "name", 0x53);
            } else {
                place = BdatGetStrDirect(::cf::CfBdat::spFldMapListFileData, "name", mapId);
            }

            if (slotData->mGameClear != 0 && mapId == 1) {
                place = BdatGetStrByTableKey("MNU_sysmes", "name", 0x30);
            }

            sprintf(slotNameBuf, "txt_map%02d", slotNum);
            LayoutSetTextBoxFmtValue(mLayout, slotNameBuf, place, nullptr);

            memcpy(mSlotTex[slot], &slotData->tex, 0x9C00);
            DCStoreRange(mSlotTex[slot], 0x9C00);

            // The picture of the save, or a fixed one for a save during an event
            TPLPalette* picture;
            if (slotData->mIsEventSave != 0) {
                picture = static_cast<TPLPalette*>(
                    mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf95_sys10_sys.tpl", nullptr));
            } else {
                picture = mSlotTex[slot];
            }

            if (picture != nullptr) {
                sprintf(slotNameBuf, "pic_sh16_%02d", slotNum);
                PaneSetTexPaletteByName(mLayout, slotNameBuf, picture);
            }

            // The mark of a finished game
            sprintf(slotNameBuf, "nul_comp%02d", slotNum);
            nw4r::lyt::Pane* pane =
                mLayout->GetRootPane()->FindPaneByName(slotNameBuf, 1);
            pane->SetVisible((slotData->mGameClear != 0) ? 1u : 0u);
        }
    }
}

// Puts the cursor on the slot that was chosen before, or on the newest one.
void CSaveLoad::selectNewestSlot() {
    s32 lastSlot = gSelectedSaveSlot;
    if (lastSlot >= 0) {
        mCursorRow = lastSlot;
        return;
    }

    s32 best = -1;
    for (u8 i = 0; i < 3; i++) {
        CfNandSaveBuf* slot = mData.getSlot(i);
        if (slot == nullptr) continue;

        if (best >= 0) {
            CfNandSaveBuf* selectNewestSlot = mData.getSlot(best);
            if (selectNewestSlot->mYear < slot->mYear) {
                best = i;
            } else if (selectNewestSlot->mYear == slot->mYear) {
                if (selectNewestSlot->mMonth < slot->mMonth) {
                    best = i;
                } else if (selectNewestSlot->mMonth == slot->mMonth) {
                    if (selectNewestSlot->mDayOfMonth < slot->mDayOfMonth) {
                        best = i;
                    } else if (selectNewestSlot->mDayOfMonth == slot->mDayOfMonth) {
                        if (selectNewestSlot->mHour < slot->mHour) {
                            best = i;
                        } else if (selectNewestSlot->mHour == slot->mHour) {
                            if (selectNewestSlot->mMinute < slot->mMinute) {
                                best = i;
                                continue;
                            }
                            // The original tests >= here, so mSecond is never compared.
                            if (selectNewestSlot->mMinute >= slot->mMinute) continue;
                            if (selectNewestSlot->mSecond < slot->mSecond) {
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

// The save file queue has done the operation.
void CSaveLoad::onOperationDone(u32 type, u32 slot, u32 ok, s32 result, void* payload) {
    if (gCSaveLoadInstance == nullptr) return;

    if (ok != 0) {
        if (gCSaveLoadInstance->mDeleteMode != 0) {
            gCSaveLoadInstance->mState = SAVE_LOAD_STATE_READING_SLOTS;
            gCSaveLoadInstance->mData.readSlots();
        } else if (gCSaveLoadInstance->mLoadMode != 0) {
            gCSaveLoadInstance->mState = SAVE_LOAD_STATE_CLOSING_BUSY;
            CSaveLoad* saveLoad = gCSaveLoadInstance;
            saveLoad->mBusyWin.mState = CSLSub::STATE_OUT;
            saveLoad->mBusyWin.mIdle = 0;
        } else {
            gCSaveLoadInstance->mState = SAVE_LOAD_STATE_READING_SLOTS;
            gCSaveLoadInstance->mData.readSlots();
        }
        stopSoundSlots(0x80);
    } else {
        gCSaveLoadInstance->mState = SAVE_LOAD_STATE_CLOSING_BUSY;
        CSaveLoad* saveLoad = gCSaveLoadInstance;
        saveLoad->mBusyWin.mState = CSLSub::STATE_OUT;
        saveLoad->mBusyWin.mIdle = 0;
        gCSaveLoadInstance->mErrorPending = 1;
        gCSaveLoadInstance->mErrorKind = result;
    }
}

bool CSaveLoad::OnFileEvent(CEventFile* pEventFile) {
    if (mArcFile == pEventFile->mFileHandle) {
        mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
        mMemRegion.createRegion(handle, 0x10000, "CSaveLoad", 0);
        CLayoutRegionScope regionGuard(&mMemRegion);

        u8* fileData = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);

        nw4r::lyt::ArcResourceAccessor* accessor = CLibLayout::createArcResourceAccessor();
        mArcResAcc = accessor;
        accessor->Attach(fileData, "arc");

        buildLayout(&mLayout, mArcResAcc, "mf95_sys10_sv00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimIn, mArcResAcc, "mf95_sys10_sv00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimInfoIn, mArcResAcc, "mf95_sys10_sv00_info_in.brlan");

        ApplyFontToTxtPanes(mLayout->GetRootPane(),
                            CDeviceFont::getFontInfo(1)->getFont());

        // The levels
        nw4r::ut::PackedFont* battleFont03 = CUICfManager::getBattleFont03();
        if (battleFont03 != nullptr) {
            setLayoutTextBoxFont(mLayout, "txt_lv01", battleFont03);
            setLayoutTextBoxFont(mLayout, "txt_lvpara01", battleFont03);
            setLayoutTextBoxFont(mLayout, "txt_lv02", battleFont03);
            setLayoutTextBoxFont(mLayout, "txt_lvpara02", battleFont03);
            setLayoutTextBoxFont(mLayout, "txt_lv03", battleFont03);
            setLayoutTextBoxFont(mLayout, "txt_lvpara03", battleFont03);
        }

        // The times and dates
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

        enableInAnim();
        mLayout->Animate(0);

        // The captions of the times
        char* caption01 = BdatGetStrByTableKey("MNU_sysmes", "name", 0x31);
        char* caption00 = BdatGetStrByTableKey("MNU_sysmes", "name", 0x32);
        LayoutSetTextBoxFmtValue(mLayout, "txt_datetit01_00", caption00, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_datetit01_01", caption01, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_datetit02_00", caption00, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_datetit02_01", caption01, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_datetit03_00", caption00, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_datetit03_01", caption01, nullptr);

        mLayout->GetRootPane()->FindPaneByName("pic_sh43_01", true)->SetVisible(false);
        mLayout->GetRootPane()->FindPaneByName("pic_sh43_02", true)->SetVisible(false);
        mLayout->GetRootPane()->FindPaneByName("pic_sh43_03", true)->SetVisible(false);

        mSlotCursor = CSLCur(mArcResAcc);
        mSlotCursor.createLayout();

        mCursor = CCur18(CUICfManager::getArcResourceAccessor());
        mCursor.initLayout();

        mBusyWin = CSLSub(mArcResAcc);
        mBusyWin.create();

        mData = CSLData();
        mData.allocBufs();
        mData.readSlots();

        mReady = true;
        mLoaded = true;
        mArcFile = nullptr;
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

