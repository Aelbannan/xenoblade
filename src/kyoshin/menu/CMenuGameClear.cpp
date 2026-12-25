#include "kyoshin/menu/CMenuGameClear.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfPadData.hpp"

#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <nw4r/lyt/lyt_drawInfo.h>
#include <revolution/GX.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

#include "kyoshin/CSysWin.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/CPcKizunagram.hpp"
#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/menu/CMenuSave.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "monolib/core/CPadManager.hpp"

#include <string.h>
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/menu/CMenuGCItem.hpp"

CMenuGameClear* CMenuGameClear::sInstance;

CMenuGameClear::~CMenuGameClear() {}

// Prepares the data to be saved: some awards and the key items are taken back, character 3 gets four arts and
// the ability points and passive skill points of character 8.
void CMenuGameClear::Init() {
    CTaskGame::deleteLoad();
    cf::CfGameManager::setPresentationFlag(1);
    cf::CfGameManager::enablePadFlags(-1, true);
    setGameFlag(FLAG_GAME_CLEAR, 1);
    cf::CtrlObjectParamWork::clearItemBits();

    BdatHeader* fp = CBdat::getFP("JNL_playaward");
    int awardCount = CBdat::getMaxRow(fp);
    for (u8 i = 1; i <= awardCount; i++) {
        bool cleared = BdatGetU8Direct(fp, "clear_flg", i) != 0;
        if (cleared) {
            u8 bit = i % 200;
            setGameFlag(bit + FLAG_AWARD, 0);
            setGameFlag(bit + FLAG_AWARD_COUNT, 0);
        }
    }

    int itemCount = CItemBlock::countKindSlots(ITEM_KIND_VALUABLE);
    for (u16 j = 0; j < itemCount; j++) {
        CItemData* item = CItemBlock::getKindItem(ITEM_KIND_VALUABLE, j);
        if (item != NULL && item->mBits != 0) {
            item->getImpl()->clear(item);
        }
    }

    cf::CtrlObjectParamEntry* entry3 = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_FIORA);
    u8 row = entry3->getCurrentRowKey();
    u8 keys[4] = {37, 38, 39, 40};
    u8 k;
    cf::CtrlObjectParamArtsRow* artsRow = &entry3->artsTable.rows[row];
    for (k = 0; k < 4; k++) {
        u8 arts = BdatGetU8ByTableKey("pc_arts", "idx", keys[k]);
        artsRow->arts[arts].mFlags |= 0xC0;
    }

    cf::CtrlObjectParamEntry* src = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_FIORA_MECHON);
    cf::CtrlObjectParamEntry* dst = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_FIORA);
    dst->mStatusTable.SetActiveSlot(src->mStatusTable.mActiveSlot);
    for (u8 m = 0; m < 5; m++) {
        dst->mStatusTable.SetRowSp(m, src->mStatusTable.mRowSp[m]);
    }
    dst->mParam.setAp(src->mParam.getAp());

    // Snapshot the item block and the 14 character entries (header words and
    // the CtrlObjectParam block) so declining the clear save can restore them.
    memcpy(mItemBlock, spItemBlock, sizeof(mItemBlock));
    for (u8 i = 0; i < 14; i++) {
        cf::CtrlObjectParamEntry* entry = cf::CtrlObjectParamWork::getCharEntry(i);
        memcpy(mCharHeads[i], entry->mItemIds, sizeof(mCharHeads[i]));
        memcpy(&mParams[i], &entry->equip, sizeof(mParams[i]));
    }

    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
    mSysWin.loadSystemArc();
    mMemRegion.createRegion((int)mtl::MemManager::getHandleMEM2(), 0x1000, "CMenuGameClear", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);
    mCursor = CCur18(CUICfManager::getArcResourceAccessor());
    mCursor.initLayout();
    mMemRegion.validateHeap();
    mScene->addRenderCB(this, 13, 0);
}

void CMenuGameClear::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mSysWin.termLayout();
    mCursor.cleanup();
    mMemRegion.deleteRegion();

    sInstance = nullptr;

    cf::CfGameManager::enablePadFlags(-1, false);
    cf::CfGameManager::setPresentationFlag(0);
}

// Confirm stroke of the current pad (A on the Wii remote, a on the classic controller).
static inline u32 isConfirmPressed() {
    CPad* pad = cf::CfGameManager::getCurrentPad();
    return cf::CfGameManager::isClassicController(-1) ? (pad->mPressedButtonFlags >> 21) & 1
                                                      : (pad->mPressedButtonFlags >> 4) & 1;
}

// Asks whether to keep the cleared data, hands items over kind by kind, then saves.
void CMenuGameClear::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) {
        return;
    }

    switch (mState) {
    case CMenuGameClear::GAME_CLEAR_START:
        if (mSysWin.isReady()) {
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
            char* titleText = BdatTouchStringCell("MNU_sysmes", "name", 101);
            char* yesText = BdatTouchStringCell("MNU_sysmes", "name", 102);
            char* noText = BdatTouchStringCell("MNU_sysmes", "name", 103);
            mSysWin.setKindContent(titleText, NULL);
            mSysWin.setTwoTextValues(yesText, noText);
            mSysWin.applyKind(0);
            mSysWin.openPhase1();
            mAnswer = 0;
            mState = CMenuGameClear::GAME_CLEAR_START_ASK_OPENING;
        }
        break;
    case CMenuGameClear::GAME_CLEAR_END:
        mRemoveRequest = 1;
        break;
    case CMenuGameClear::GAME_CLEAR_START_ASK_OPENING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_START_ASK;
            mCursor.SetVisible(1);
            nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mAnswer);
            mCursor.setRootPaneTranslate(&pos);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_START_ASK:
        confirmInput();
        break;
    case CMenuGameClear::GAME_CLEAR_START_ASK_CLOSING:
        if (mSysWin.isIdle()) {
            if (mAnswer == 0) {
                mState = CMenuGameClear::GAME_CLEAR_HINT;
                cf::CHelpManager::sInstance->fireArtsLearnedHint();
            } else {
                mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
                char* titleText = BdatTouchStringCell("MNU_sysmes", "name", 104);
                char* yesText = BdatTouchStringCell("MNU_sysmes", "name", 105);
                char* noText = BdatTouchStringCell("MNU_sysmes", "name", 106);
                mSysWin.setKindContent(titleText, NULL);
                mSysWin.setTwoTextValues(yesText, noText);
                mSysWin.applyKind(0);
                mSysWin.openPhase1();
                mAnswer = 1;
                mState = CMenuGameClear::GAME_CLEAR_END_ASK_OPENING;
            }
        }
        break;
    case CMenuGameClear::GAME_CLEAR_HINT:
        if (CMenuTutorial::isCreated()) {
            break;
        }
        if (mAnswer != 0) {
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
            char* titleText = BdatTouchStringCell("MNU_sysmes", "name", 104);
            char* yesText = BdatTouchStringCell("MNU_sysmes", "name", 105);
            char* noText = BdatTouchStringCell("MNU_sysmes", "name", 106);
            mSysWin.setKindContent(titleText, NULL);
            mSysWin.setTwoTextValues(yesText, noText);
            mSysWin.applyKind(0);
            mSysWin.openPhase1();
            mAnswer = 1;
            mState = CMenuGameClear::GAME_CLEAR_END_ASK_OPENING;
        } else {
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            char* text = BdatTouchStringCell("MNU_sysmes", "name", 107);
            mSysWin.setKindContent(text, NULL);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            mState = CMenuGameClear::GAME_CLEAR_ITEM2_MESSAGE_OPENING;
        }
        break;
    case CMenuGameClear::GAME_CLEAR_END_ASK_OPENING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_END_ASK;
            mCursor.SetVisible(1);
            nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mAnswer);
            mCursor.setRootPaneTranslate(&pos);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_END_ASK:
        cancelInput();
        break;
    case CMenuGameClear::GAME_CLEAR_END_ASK_CLOSING:
        if (mSysWin.isIdle()) {
            if (mAnswer != 0) {
                mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
                char* titleText = BdatTouchStringCell("MNU_sysmes", "name", 101);
                char* yesText = BdatTouchStringCell("MNU_sysmes", "name", 102);
                char* noText = BdatTouchStringCell("MNU_sysmes", "name", 103);
                mSysWin.setKindContent(titleText, NULL);
                mSysWin.setTwoTextValues(yesText, noText);
                mSysWin.applyKind(0);
                mSysWin.openPhase1();
                mAnswer = 0;
                mState = CMenuGameClear::GAME_CLEAR_START_ASK_OPENING;
                // Put back the item block and character entries saved by Init.
                memcpy(spItemBlock, mItemBlock, sizeof(mItemBlock));
                for (u8 i = 0; i < 14; i++) {
                    cf::CtrlObjectParamEntry* entry = cf::CtrlObjectParamWork::getCharEntry(i);
                    memcpy(entry->mItemIds, mCharHeads[i], sizeof(mCharHeads[i]));
                    memcpy(&entry->equip, &mParams[i], sizeof(mParams[i]));
                }
            } else {
                mState = CMenuGameClear::GAME_CLEAR_END;
            }
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM2_MESSAGE_OPENING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM2_MESSAGE;
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM2_MESSAGE:
        if (isConfirmPressed()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM2_MESSAGE_CLOSING;
            mSysWin.advancePhase3();
            playUISound(3);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM2_MESSAGE_CLOSING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM2_MENU;
            CUICfManager::queueGCItemMenu(2);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM2_MENU:
        if (!CMenuGCItem::isCreated()) {
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            char* text = BdatTouchStringCell("MNU_sysmes", "name", 108);
            mSysWin.setKindContent(text, NULL);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            mState = CMenuGameClear::GAME_CLEAR_ITEM4_MESSAGE_OPENING;
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM4_MESSAGE_OPENING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM4_MESSAGE;
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM4_MESSAGE:
        if (isConfirmPressed()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM4_MESSAGE_CLOSING;
            mSysWin.advancePhase3();
            playUISound(3);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM4_MESSAGE_CLOSING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM4_MENU;
            CUICfManager::queueGCItemMenu(4);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM4_MENU:
        if (!CMenuGCItem::isCreated()) {
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            char* text = BdatTouchStringCell("MNU_sysmes", "name", 109);
            mSysWin.setKindContent(text, NULL);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            mState = CMenuGameClear::GAME_CLEAR_ITEM5_MESSAGE_OPENING;
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM5_MESSAGE_OPENING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM5_MESSAGE;
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM5_MESSAGE:
        if (isConfirmPressed()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM5_MESSAGE_CLOSING;
            mSysWin.advancePhase3();
            playUISound(3);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM5_MESSAGE_CLOSING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM5_MENU;
            CUICfManager::queueGCItemMenu(5);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM5_MENU:
        if (!CMenuGCItem::isCreated()) {
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            char* text = BdatTouchStringCell("MNU_sysmes", "name", 110);
            mSysWin.setKindContent(text, NULL);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            mState = CMenuGameClear::GAME_CLEAR_ITEM6_MESSAGE_OPENING;
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM6_MESSAGE_OPENING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM6_MESSAGE;
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM6_MESSAGE:
        if (isConfirmPressed()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM6_MESSAGE_CLOSING;
            mSysWin.advancePhase3();
            playUISound(3);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM6_MESSAGE_CLOSING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM6_MENU;
            CUICfManager::queueGCItemMenu(6);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM6_MENU:
        if (!CMenuGCItem::isCreated()) {
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            char* text = BdatTouchStringCell("MNU_sysmes", "name", 111);
            mSysWin.setKindContent(text, NULL);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            mState = CMenuGameClear::GAME_CLEAR_ITEM7_MESSAGE_OPENING;
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM7_MESSAGE_OPENING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM7_MESSAGE;
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM7_MESSAGE:
        if (isConfirmPressed()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM7_MESSAGE_CLOSING;
            mSysWin.advancePhase3();
            playUISound(3);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM7_MESSAGE_CLOSING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM7_MENU;
            CUICfManager::queueGCItemMenu(7);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM7_MENU:
        if (!CMenuGCItem::isCreated()) {
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            char* text = BdatTouchStringCell("MNU_sysmes", "name", 112);
            mSysWin.setKindContent(text, NULL);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            mState = CMenuGameClear::GAME_CLEAR_ITEM8_MESSAGE_OPENING;
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM8_MESSAGE_OPENING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM8_MESSAGE;
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM8_MESSAGE:
        if (isConfirmPressed()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM8_MESSAGE_CLOSING;
            mSysWin.advancePhase3();
            playUISound(3);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM8_MESSAGE_CLOSING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM8_MENU;
            CUICfManager::queueGCItemMenu(8);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM8_MENU:
        if (!CMenuGCItem::isCreated()) {
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            char* text = BdatTouchStringCell("MNU_sysmes", "name", 113);
            mSysWin.setKindContent(text, NULL);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            mState = CMenuGameClear::GAME_CLEAR_ITEM11_MESSAGE_OPENING;
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM11_MESSAGE_OPENING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM11_MESSAGE;
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM11_MESSAGE:
        if (isConfirmPressed()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM11_MESSAGE_CLOSING;
            mSysWin.advancePhase3();
            playUISound(3);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM11_MESSAGE_CLOSING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_ITEM11_MENU;
            CUICfManager::queueGCItemMenu(11);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_ITEM11_MENU:
        if (!CMenuGCItem::isCreated()) {
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            char* text = BdatTouchStringCell("MNU_sysmes", "name", 114);
            mSysWin.setKindContent(text, NULL);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            mState = CMenuGameClear::GAME_CLEAR_SAVE_MESSAGE_OPENING;
            CItemBlock::rebuildTables();
            CItemBlock::clearSlotCount();
        }
        break;
    case CMenuGameClear::GAME_CLEAR_SAVE_MESSAGE_OPENING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_SAVE_MESSAGE;
        }
        break;
    case CMenuGameClear::GAME_CLEAR_SAVE_MESSAGE:
        if (isConfirmPressed()) {
            mState = CMenuGameClear::GAME_CLEAR_SAVE_MESSAGE_CLOSING;
            mSysWin.advancePhase3();
            playUISound(3);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_SAVE_MESSAGE_CLOSING:
        if (mSysWin.isIdle()) {
            mState = CMenuGameClear::GAME_CLEAR_SAVE_MENU;
            CUICfManager::queueSaveMenu(1, 0);
        }
        break;
    case CMenuGameClear::GAME_CLEAR_SAVE_MENU:
        if (!CMenuSave::isCreated()) {
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
            char* titleText = BdatTouchStringCell("MNU_sysmes", "name", 104);
            char* yesText = BdatTouchStringCell("MNU_sysmes", "name", 105);
            char* noText = BdatTouchStringCell("MNU_sysmes", "name", 106);
            mSysWin.setKindContent(titleText, NULL);
            mSysWin.setTwoTextValues(yesText, noText);
            mSysWin.applyKind(0);
            mSysWin.openPhase1();
            mAnswer = 1;
            mState = CMenuGameClear::GAME_CLEAR_END_ASK_OPENING;
        }
        break;
    }

    mSysWin.dispatchPhase();
    mCursor.Update();
}

void CMenuGameClear::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() != 0) {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);
        mSysWin.drawLayout(&drawInfo);
        mCursor.DrawLayout(&drawInfo);
    }
}

inline CMenuGameClear::CMenuGameClear(CScn* scene)
    : mScene(scene), mMemRegion(), mState(CMenuGameClear::GAME_CLEAR_START), mAnswer(0), mSysWin(0), mCursor(nullptr) {
    cf::CtrlObjectParamEquipStats* p = &mParams[0];
    cf::CtrlObjectParamEquipStats* end = &mParams[14];
    do {
        p->init();
        p++;
    } while (p < end);
}

CMenuGameClear* CMenuGameClear::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return 0;
    }

    CMenuGameClear* menu = new (CWorkThreadSystem::getWorkMem()) CMenuGameClear(scene);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

u32 CMenuGameClear::isCreated() {
    return sInstance != nullptr;
}

// Answers of the two questions: confirm, or move the cursor up and down.
void CMenuGameClear::confirmInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 buttons;
    int dirBit;
    int up;
    int down;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        buttons = pad->mTurboPressButtonFlags;
        dirBit = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        up = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
    } else {
        buttons = pad->mTurboPressButtonFlags;
        dirBit = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        up = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
    }

    if (dirBit != 0) {
        mState = GAME_CLEAR_START_ASK_CLOSING;
        mSysWin.advancePhase3();
        mCursor.SetVisible(0);
        playUISound(3);
    } else if (up != 0) {
        if ((s8)(u8)(mAnswer = mAnswer - 1) < 0) {
            mAnswer = 1;
        }
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mAnswer);
        mCursor.setRootPaneTranslate(&pos);
        playUISound(1);
    } else if (down != 0) {
        if ((s8)(u8)(mAnswer = mAnswer + 1) > 1) {
            mAnswer = 0;
        }
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mAnswer);
        mCursor.setRootPaneTranslate(&pos);
        playUISound(1);
    }
}

void CMenuGameClear::cancelInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 buttons;
    int dirBit;
    int up;
    int down;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        buttons = pad->mTurboPressButtonFlags;
        dirBit = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        up = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
    } else {
        buttons = pad->mTurboPressButtonFlags;
        dirBit = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        up = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
    }

    if (dirBit != 0) {
        mState = GAME_CLEAR_END_ASK_CLOSING;
        mSysWin.advancePhase3();
        mCursor.SetVisible(0);
        playUISound(3);
    } else if (up != 0) {
        if ((s8)(u8)(mAnswer = mAnswer - 1) < 0) {
            mAnswer = 1;
        }
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mAnswer);
        mCursor.setRootPaneTranslate(&pos);
        playUISound(1);
    } else if (down != 0) {
        if ((s8)(u8)(mAnswer = mAnswer + 1) > 1) {
            mAnswer = 0;
        }
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mAnswer);
        mCursor.setRootPaneTranslate(&pos);
        playUISound(1);
    }
}
