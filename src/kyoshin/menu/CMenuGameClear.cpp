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

#include "kyoshin/CSysWin.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
#include "kyoshin/CPcKizunagram.hpp"
#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/menu/CMenuSave.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "monolib/core/CPadManager.hpp"

#include <string.h>

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/menu/CMenuGCItem.hpp"

CMenuGameClear* CMenuGameClear::sInstance;

CMenuGameClear::~CMenuGameClear() {}

// Prepares the data to be saved: some awards and the key items are taken back, Fiora gets four arts and the
// ability points and passive skill points of her Mechon form.
void CMenuGameClear::Init() {
    CTaskGame::deleteLoad();
    cf::CfGameManager::setTimeStop(1);
    cf::CfGameManager::enablePadFlags(-1, true);
    setGameFlag(FLAG_GAME_CLEAR, 1);
    cf::CtrlObjectParamWork::clearQuestAndMapBits();

    BdatHeader* awards = CBdat::getFP("JNL_playaward");
    int awardCount = CBdat::getMaxRow(awards);
    for (u8 i = 1; i <= awardCount; i++) {
        bool cleared = BdatGetU8Direct(awards, "clear_flg", i) != 0;
        if (cleared) {
            u8 bit = i % 200;
            setGameFlag(bit + FLAG_AWARD, 0);
            setGameFlag(bit + FLAG_AWARD_COUNT, 0);
        }
    }

    int itemCount = CItemBlock::countPlaces(ITEM_KIND_VALUABLE);
    for (u16 j = 0; j < itemCount; j++) {
        CItemData* item = CItemBlock::getKindItem(ITEM_KIND_VALUABLE, j);
        if (item != nullptr && item->mBits != 0) {
            item->getImpl()->clear(item);
        }
    }

    cf::CtrlObjectParamEntry* entry3 = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_FIORA);
    u8 row = entry3->getWeaponType();
    u8 keys[4] = {37, 38, 39, 40};
    u8 k;
    cf::CtrlObjectParamArtsRow* artsRow = &entry3->artsTable.rows[row];
    for (k = 0; k < 4; k++) {
        u8 arts = BdatGetU8ByTableKey("pc_arts", "idx", keys[k]);
        artsRow->arts[arts].mFlags |= cf::CtrlObjectParamArtsState::UNLOCK_LEVEL_7 | cf::CtrlObjectParamArtsState::UNLOCK_LEVEL_10;
    }

    cf::CtrlObjectParamEntry* src = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_FIORA_MECHON);
    cf::CtrlObjectParamEntry* dst = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_FIORA);
    dst->mSkillTable.SetActiveSlot(src->mSkillTable.mActiveSlot);
    for (u8 m = 0; m < 5; m++) {
        dst->mSkillTable.SetRowSp(m, src->mSkillTable.mRowSp[m]);
    }
    dst->mParam.setAp(src->mParam.getAp());

    // Kept for a no to the last question.
    memcpy(mItemBlock, spItemBlock, sizeof(mItemBlock));
    for (u8 i = 0; i < 14; i++) {
        cf::CtrlObjectParamEntry* entry = cf::CtrlObjectParamWork::getCharEntry(i);
        memcpy(mCharItemIds[i], entry->mItemIds, sizeof(mCharItemIds[i]));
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
    cf::CfGameManager::setTimeStop(0);
}

// Confirm stroke of the current pad (A on the Wii remote, a on the classic controller).
static inline bool isConfirmPressed() {
    CPad* pad = cf::CfGameManager::getCurrentPad();
    return cf::CfGameManager::isClassicController(-1) ? (pad->mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1
                                                      : (pad->mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
}

// name-guess: shows a row of "MNU_sysmes".
void CMenuGameClear::openMessage(int row) {
    mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
    char* text = BdatGetStrByTableKey("MNU_sysmes", "name", row);
    mSysWin.setTexts(text, nullptr);
    mSysWin.setButtonHelp(1);
    mSysWin.open();
}

// name-guess: puts the cursor on the chosen answer.
inline void CMenuGameClear::placeCursor() {
    nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mAnswer);
    mCursor.setRootPaneTranslate(&pos);
}

// Asks whether to start and, after a no, whether to end; a no there leads back to the first question, with the items as
// they were. After the start the items to take over are chosen kind by kind, then the game is saved.
void CMenuGameClear::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) {
        return;
    }

    switch (mState) {
    case GAME_CLEAR_START:
        if (mSysWin.isReady()) {
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
            char* titleText = BdatGetStrByTableKey("MNU_sysmes", "name", 101);
            char* yesText = BdatGetStrByTableKey("MNU_sysmes", "name", 102);
            char* noText = BdatGetStrByTableKey("MNU_sysmes", "name", 103);
            mSysWin.setTexts(titleText, nullptr);
            mSysWin.setAnswers(yesText, noText);
            mSysWin.setButtonHelp(0);
            mSysWin.open();
            mAnswer = 0;
            mState = GAME_CLEAR_START_ASK_OPENING;
        }
        break;
    case GAME_CLEAR_END:
        mRemoveRequest = true;
        break;
    case GAME_CLEAR_START_ASK_OPENING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_START_ASK;
            mCursor.SetVisible(1);
            placeCursor();
        }
        break;
    case GAME_CLEAR_START_ASK:
        handleStartAsk();
        break;
    case GAME_CLEAR_START_ASK_CLOSING:
        if (mSysWin.isIdle()) {
            if (mAnswer == 0) {
                mState = GAME_CLEAR_HINT;
                cf::CHelpManager::sInstance->fireArtsLearnedHint();
            } else {
                mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
                char* titleText = BdatGetStrByTableKey("MNU_sysmes", "name", 104);
                char* yesText = BdatGetStrByTableKey("MNU_sysmes", "name", 105);
                char* noText = BdatGetStrByTableKey("MNU_sysmes", "name", 106);
                mSysWin.setTexts(titleText, nullptr);
                mSysWin.setAnswers(yesText, noText);
                mSysWin.setButtonHelp(0);
                mSysWin.open();
                mAnswer = 1;
                mState = GAME_CLEAR_END_ASK_OPENING;
            }
        }
        break;
    case GAME_CLEAR_HINT:
        if (CMenuTutorial::isCreated()) {
            break;
        }
        if (mAnswer != 0) {
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
            char* titleText = BdatGetStrByTableKey("MNU_sysmes", "name", 104);
            char* yesText = BdatGetStrByTableKey("MNU_sysmes", "name", 105);
            char* noText = BdatGetStrByTableKey("MNU_sysmes", "name", 106);
            mSysWin.setTexts(titleText, nullptr);
            mSysWin.setAnswers(yesText, noText);
            mSysWin.setButtonHelp(0);
            mSysWin.open();
            mAnswer = 1;
            mState = GAME_CLEAR_END_ASK_OPENING;
        } else {
            openMessage(107);
            mState = GAME_CLEAR_WEAPON_MESSAGE_OPENING;
        }
        break;
    case GAME_CLEAR_END_ASK_OPENING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_END_ASK;
            mCursor.SetVisible(1);
            placeCursor();
        }
        break;
    case GAME_CLEAR_END_ASK:
        handleEndAsk();
        break;
    case GAME_CLEAR_END_ASK_CLOSING:
        if (mSysWin.isIdle()) {
            if (mAnswer != 0) {
                mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
                char* titleText = BdatGetStrByTableKey("MNU_sysmes", "name", 101);
                char* yesText = BdatGetStrByTableKey("MNU_sysmes", "name", 102);
                char* noText = BdatGetStrByTableKey("MNU_sysmes", "name", 103);
                mSysWin.setTexts(titleText, nullptr);
                mSysWin.setAnswers(yesText, noText);
                mSysWin.setButtonHelp(0);
                mSysWin.open();
                mAnswer = 0;
                mState = GAME_CLEAR_START_ASK_OPENING;
                // The items and characters as Init left them.
                memcpy(spItemBlock, mItemBlock, sizeof(mItemBlock));
                for (u8 i = 0; i < 14; i++) {
                    cf::CtrlObjectParamEntry* entry = cf::CtrlObjectParamWork::getCharEntry(i);
                    memcpy(entry->mItemIds, mCharItemIds[i], sizeof(mCharItemIds[i]));
                    memcpy(&entry->equip, &mParams[i], sizeof(mParams[i]));
                }
            } else {
                mState = GAME_CLEAR_END;
            }
        }
        break;
    case GAME_CLEAR_WEAPON_MESSAGE_OPENING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_WEAPON_MESSAGE;
        }
        break;
    case GAME_CLEAR_WEAPON_MESSAGE:
        if (isConfirmPressed()) {
            mState = GAME_CLEAR_WEAPON_MESSAGE_CLOSING;
            mSysWin.close();
            playUISound(3);
        }
        break;
    case GAME_CLEAR_WEAPON_MESSAGE_CLOSING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_WEAPON_MENU;
            CUICfManager::createGCItemMenu(ITEM_KIND_WEAPON);
        }
        break;
    case GAME_CLEAR_WEAPON_MENU:
        if (!CMenuGCItem::isCreated()) {
            openMessage(108);
            mState = GAME_CLEAR_HEAD_MESSAGE_OPENING;
        }
        break;
    case GAME_CLEAR_HEAD_MESSAGE_OPENING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_HEAD_MESSAGE;
        }
        break;
    case GAME_CLEAR_HEAD_MESSAGE:
        if (isConfirmPressed()) {
            mState = GAME_CLEAR_HEAD_MESSAGE_CLOSING;
            mSysWin.close();
            playUISound(3);
        }
        break;
    case GAME_CLEAR_HEAD_MESSAGE_CLOSING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_HEAD_MENU;
            CUICfManager::createGCItemMenu(ITEM_KIND_HEAD);
        }
        break;
    case GAME_CLEAR_HEAD_MENU:
        if (!CMenuGCItem::isCreated()) {
            openMessage(109);
            mState = GAME_CLEAR_BODY_MESSAGE_OPENING;
        }
        break;
    case GAME_CLEAR_BODY_MESSAGE_OPENING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_BODY_MESSAGE;
        }
        break;
    case GAME_CLEAR_BODY_MESSAGE:
        if (isConfirmPressed()) {
            mState = GAME_CLEAR_BODY_MESSAGE_CLOSING;
            mSysWin.close();
            playUISound(3);
        }
        break;
    case GAME_CLEAR_BODY_MESSAGE_CLOSING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_BODY_MENU;
            CUICfManager::createGCItemMenu(ITEM_KIND_BODY);
        }
        break;
    case GAME_CLEAR_BODY_MENU:
        if (!CMenuGCItem::isCreated()) {
            openMessage(110);
            mState = GAME_CLEAR_ARM_MESSAGE_OPENING;
        }
        break;
    case GAME_CLEAR_ARM_MESSAGE_OPENING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_ARM_MESSAGE;
        }
        break;
    case GAME_CLEAR_ARM_MESSAGE:
        if (isConfirmPressed()) {
            mState = GAME_CLEAR_ARM_MESSAGE_CLOSING;
            mSysWin.close();
            playUISound(3);
        }
        break;
    case GAME_CLEAR_ARM_MESSAGE_CLOSING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_ARM_MENU;
            CUICfManager::createGCItemMenu(ITEM_KIND_ARM);
        }
        break;
    case GAME_CLEAR_ARM_MENU:
        if (!CMenuGCItem::isCreated()) {
            openMessage(111);
            mState = GAME_CLEAR_WAIST_MESSAGE_OPENING;
        }
        break;
    case GAME_CLEAR_WAIST_MESSAGE_OPENING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_WAIST_MESSAGE;
        }
        break;
    case GAME_CLEAR_WAIST_MESSAGE:
        if (isConfirmPressed()) {
            mState = GAME_CLEAR_WAIST_MESSAGE_CLOSING;
            mSysWin.close();
            playUISound(3);
        }
        break;
    case GAME_CLEAR_WAIST_MESSAGE_CLOSING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_WAIST_MENU;
            CUICfManager::createGCItemMenu(ITEM_KIND_WAIST);
        }
        break;
    case GAME_CLEAR_WAIST_MENU:
        if (!CMenuGCItem::isCreated()) {
            openMessage(112);
            mState = GAME_CLEAR_LEGG_MESSAGE_OPENING;
        }
        break;
    case GAME_CLEAR_LEGG_MESSAGE_OPENING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_LEGG_MESSAGE;
        }
        break;
    case GAME_CLEAR_LEGG_MESSAGE:
        if (isConfirmPressed()) {
            mState = GAME_CLEAR_LEGG_MESSAGE_CLOSING;
            mSysWin.close();
            playUISound(3);
        }
        break;
    case GAME_CLEAR_LEGG_MESSAGE_CLOSING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_LEGG_MENU;
            CUICfManager::createGCItemMenu(ITEM_KIND_LEGG);
        }
        break;
    case GAME_CLEAR_LEGG_MENU:
        if (!CMenuGCItem::isCreated()) {
            openMessage(113);
            mState = GAME_CLEAR_MATERIAL_MESSAGE_OPENING;
        }
        break;
    case GAME_CLEAR_MATERIAL_MESSAGE_OPENING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_MATERIAL_MESSAGE;
        }
        break;
    case GAME_CLEAR_MATERIAL_MESSAGE:
        if (isConfirmPressed()) {
            mState = GAME_CLEAR_MATERIAL_MESSAGE_CLOSING;
            mSysWin.close();
            playUISound(3);
        }
        break;
    case GAME_CLEAR_MATERIAL_MESSAGE_CLOSING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_MATERIAL_MENU;
            CUICfManager::createGCItemMenu(ITEM_KIND_MATERIAL);
        }
        break;
    case GAME_CLEAR_MATERIAL_MENU:
        if (!CMenuGCItem::isCreated()) {
            openMessage(114);
            mState = GAME_CLEAR_SAVE_MESSAGE_OPENING;
            CItemBlock::compactAllKinds();
            CItemBlock::clearItemLimit();
        }
        break;
    case GAME_CLEAR_SAVE_MESSAGE_OPENING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_SAVE_MESSAGE;
        }
        break;
    case GAME_CLEAR_SAVE_MESSAGE:
        if (isConfirmPressed()) {
            mState = GAME_CLEAR_SAVE_MESSAGE_CLOSING;
            mSysWin.close();
            playUISound(3);
        }
        break;
    case GAME_CLEAR_SAVE_MESSAGE_CLOSING:
        if (mSysWin.isIdle()) {
            mState = GAME_CLEAR_SAVE_MENU;
            CUICfManager::createSaveMenu(1, 0);
        }
        break;
    case GAME_CLEAR_SAVE_MENU:
        if (!CMenuSave::isCreated()) {
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
            char* titleText = BdatGetStrByTableKey("MNU_sysmes", "name", 104);
            char* yesText = BdatGetStrByTableKey("MNU_sysmes", "name", 105);
            char* noText = BdatGetStrByTableKey("MNU_sysmes", "name", 106);
            mSysWin.setTexts(titleText, nullptr);
            mSysWin.setAnswers(yesText, noText);
            mSysWin.setButtonHelp(0);
            mSysWin.open();
            mAnswer = 1;
            mState = GAME_CLEAR_END_ASK_OPENING;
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
    if (isMenuEnabled()) {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);
        mSysWin.drawLayout(&drawInfo);
        mCursor.DrawLayout(&drawInfo);
    }
}

inline CMenuGameClear::CMenuGameClear(CScn* scene)
    : mScene(scene), mMemRegion(), mState(GAME_CLEAR_START), mAnswer(0), mSysWin(0), mCursor(nullptr) {
    cf::CtrlObjectParamEquipStats* p = &mParams[0];
    cf::CtrlObjectParamEquipStats* end = &mParams[14];
    do {
        p->init();
        p++;
    } while (p < end);
}

CMenuGameClear* CMenuGameClear::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuGameClear* menu = new (CWorkThreadSystem::getWorkMem()) CMenuGameClear(scene);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

bool CMenuGameClear::isCreated() {
    return sInstance != nullptr;
}

// name-guess: A, up and down of the controller in use.
static inline void readAnswerButtons(cf::CfPadData* pad, int& confirm, int& up, int& down) {
    if (cf::CfGameManager::isClassicController(-1)) {
        u32 buttons = pad->mTurboPressButtonFlags;
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        up = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
    } else {
        u32 buttons = pad->mTurboPressButtonFlags;
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        up = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
    }
}

// name-guess: a button was pressed that ends the question.
inline void CMenuGameClear::closeQuestion() {
    mSysWin.close();
    mCursor.SetVisible(0);
    playUISound(3);
}

// Input of the two questions: confirm, or move the cursor up and down.
void CMenuGameClear::handleStartAsk() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int confirm;
    int up;
    int down;
    readAnswerButtons(pad, confirm, up, down);

    if (confirm != 0) {
        mState = GAME_CLEAR_START_ASK_CLOSING;
        closeQuestion();
    } else if (up != 0) {
        if ((s8)(u8)(mAnswer = mAnswer - 1) < 0) {
            mAnswer = 1;
        }
        placeCursor();
        playUISound(1);
    } else if (down != 0) {
        if ((s8)(u8)(mAnswer = mAnswer + 1) > 1) {
            mAnswer = 0;
        }
        placeCursor();
        playUISound(1);
    }
}

void CMenuGameClear::handleEndAsk() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int confirm;
    int up;
    int down;
    readAnswerButtons(pad, confirm, up, down);

    if (confirm != 0) {
        mState = GAME_CLEAR_END_ASK_CLOSING;
        closeQuestion();
    } else if (up != 0) {
        if ((s8)(u8)(mAnswer = mAnswer - 1) < 0) {
            mAnswer = 1;
        }
        placeCursor();
        playUISound(1);
    } else if (down != 0) {
        if ((s8)(u8)(mAnswer = mAnswer + 1) > 1) {
            mAnswer = 0;
        }
        placeCursor();
        playUISound(1);
    }
}
