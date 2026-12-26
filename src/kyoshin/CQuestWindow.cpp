#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
#include "kyoshin/CQuestWindow.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/cf/CfPadTask.hpp"
#include "kyoshin/CTagProcessor.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <new>
#include <revolution/gx/GXPixel.h>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/menu/CMenuPTChangeNotice.hpp"
#include "kyoshin/menu/CMenuPTState.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/CCol6System.hpp"
#include "kyoshin/menu/CMenuGetItemMulti.hpp"

const char* gQuestWindowArcPath = "menu/jp/QstWin.arc";

// Quest-text archives, one per quest-journal table.
const char* gQuestCommonArcNames[] = {
    "/common/jp/bdat_qs0000.bin",
    "/common/jp/bdat_qs0101.bin",
    "/common/jp/bdat_qs0201.bin",
    "/common/jp/bdat_qs0301.bin",
    "/common/jp/bdat_qs0401.bin",
    "/common/jp/bdat_qs0402.bin",
    "/common/jp/bdat_qs0501.bin",
    "/common/jp/bdat_qs0601.bin",
    "/common/jp/bdat_qs0701.bin",
    "/common/jp/bdat_qs0801.bin",
    "/common/jp/bdat_qs0901.bin",
    "/common/jp/bdat_qs1001.bin",
    "/common/jp/bdat_qs1101.bin",
    "/common/jp/bdat_qs1201.bin",
    "/common/jp/bdat_qs1202.bin",
    "/common/jp/bdat_qs1301.bin",
    "/common/jp/bdat_qs1401.bin",
    "/common/jp/bdat_qs1501.bin",
    "/common/jp/bdat_qs1601.bin",
    "/common/jp/bdat_qs1601.bin",
    "/common/jp/bdat_qs1701.bin",
    "/common/jp/bdat_qs1801.bin",
    "/common/jp/bdat_qs1901.bin",
    "/common/jp/bdat_qs2001.bin",
    "/common/jp/bdat_qs2101.bin",
    "/common/jp/bdat_qs2201.bin",
    "/common/jp/bdat_qs2301.bin",
    "/common/jp/bdat_qs2401.bin",
    nullptr,
};

// Table name inside each quest-text archive.
const char* gQuestBdatTableNames[] = {
    "MNU_qt0000",
    "MNU_qt0101",
    "MNU_qt0201",
    "MNU_qt0301",
    "MNU_qt0401",
    "MNU_qt0402",
    "MNU_qt0501",
    "MNU_qt0601",
    "MNU_qt0701",
    "MNU_qt0801",
    "MNU_qt0901",
    "MNU_qt1001",
    "MNU_qt1101",
    "MNU_qt1201",
    "MNU_qt1202",
    "MNU_qt1301",
    "MNU_qt1401",
    "MNU_qt1501",
    "MNU_qt1601",
    "MNU_qt1601",
    "MNU_qt1701",
    "MNU_qt1801",
    "MNU_qt1901",
    "MNU_qt2001",
    "MNU_qt2101",
    "MNU_qt2201",
    "MNU_qt2301",
    "MNU_qt2401",
    nullptr,
};

// The quests of the battles for Colony 6. name-guess
enum { QUEST_COL6_BATTLE = 0x100, QUEST_COL6_BATTLE_LAST = 0x104 };

u32 gQuestWindowRefCount;
CQuestWindow* spQuestWindow;

// Counts the window, leaves only the window's own buttons enabled and waits in
// waitUntilReady until it may open.
CQuestWindow::CQuestWindow(CScn* scn, u32 id, u32 reportOnly)
    : mpScn(scn), mMemRegion(), mpWindowArcFile(nullptr), mpCommonArcFile(nullptr), mpTagProcessor(nullptr),
      mpArcAccessor(nullptr), mAnimIn(nullptr), mAnimLoop(nullptr), mCursor() {
    mQuestId = id;
    mWindowState = QUEST_WINDOW_STATE_INIT;
    mCursorIndex = 0;
    mForce = 0;
    mReportOnly = (u8)reportOnly;
    mCloseEffectIndex = 0;
    mQuestFileDataPtr = nullptr;
    mRewardExp = 0;
    mRewardMoney = 0;
    mRewardMesKind = 0;
    mSavedPadFlags = 0;
    mRewardItemIds[0] = 0;
    mRewardItemIds[1] = 0;
    mRewardItemIds[2] = 0;
    mRewardItemCount = 0;

    gQuestWindowRefCount = gQuestWindowRefCount + 1;
    cf::CfGameManager::setTimeStop(true);
    pushMenuDepth();
    mSavedPadFlags = cf::CfGameManager::getEnabledInputFlags();

    // Only up, down, A and B.
    s32 isClassic = cf::CfGameManager::isClassicController(-1);
    u32 padFlags = isClassic != 0 ? PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_UP |
                                        PAD_INPUT_FLAG_LSTICK_DOWN | PAD_INPUT_FLAG_CLASSIC_A | PAD_INPUT_FLAG_CLASSIC_B
                                  : PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_UP |
                                        PAD_INPUT_FLAG_LSTICK_DOWN | PAD_INPUT_FLAG_CORE_A | PAD_INPUT_FLAG_CORE_B;
    cf::CfGameManager::enablePadFlags(-1, 0);
    cf::CfGameManager::enablePadFlags(padFlags, 1);

    mMoveFunc = static_cast<MoveFunc>(&CQuestWindow::waitUntilReady);
}

// Keeps the game's input off a little longer.
CQuestWindow::~CQuestWindow() {
    cf::CfPadTask::setInputDisableTime(2.0f);
}

u32 getQuestWindowCount(void) {
    return gQuestWindowRefCount;
}

bool hasQuestWindow() { return gQuestWindowRefCount != 0; }

void resetQuestWindow(){ gQuestWindowRefCount = 0; }

// Whether the quest that is reported gives items.
bool CQuestWindow::hasRewards() {
    if (spQuestWindow != nullptr) {
        return spQuestWindow->mRewardItemCount != 0;
    }
    return false;
}

// Starts reading the archive with the quest names and the window's own archive.
void CQuestWindow::Init() {
    mpCommonArcFile = CDeviceFile::readFileToBuffer(
        KyoshinHeap::getMenuBdatBuffer(),
        gQuestCommonArcNames[getQuestMapId(mQuestId)], this, 0, 0);
    mpWindowArcFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), gQuestWindowArcPath, this, 0, 0);
}

// Waits for the frame in progress to be drawn, then gives everything back.
void CQuestWindow::Term() {
    CDeviceVI::waitForDrawDone();
    mpScn->removeRenderCB(this);
    closeFileHandle(&mpWindowArcFile);
    closeFileHandle(&mpCommonArcFile);
    CBdat::clearEntry(2);
    mCursor.cleanup();
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    if (mpTagProcessor != nullptr) {
        delete mpTagProcessor;
        mpTagProcessor = nullptr;
    }
    releaseArcResourceAccessor(mpArcAccessor);
    mpArcAccessor = nullptr;
    spQuestWindow = nullptr;
    mMemRegion.deleteRegion();
    cf::CfGameManager::enablePadFlags(-1, 0);
    cf::CfGameManager::enablePadFlags(mSavedPadFlags, 1);
    popMenuDepth();
    if (!CMenuGetItemMulti::isActive()) {
        if (getMenuDepth() == 0) {
            cf::CfGameManager::setTimeStop(false);
        }
        CUICfManager::startMapSelectWait();
    }
    gQuestWindowRefCount = gQuestWindowRefCount - 1;
}

// Installs the Move hook only while no party change notice or party state menu is open
// and the window has nothing left to load.
void CQuestWindow::waitUntilReady() {
    if (!CMenuPTChangeNotice::isCreated() && !CMenuPTState::isCreated() &&
        mpWindowArcFile == nullptr && mpCommonArcFile == nullptr) {
        mMoveFunc = static_cast<MoveFunc>(&CQuestWindow::updateWindow);
    }
}

// Runs the current window state, then advances the layout and the cursor.
// Nothing moves while the menus are disabled.
void CQuestWindow::updateWindow() {
    if (!isMenuEnabled()) return;
    switch (mWindowState) {
    case QUEST_WINDOW_STATE_INIT:
        cf::CfGameManager::setTimeStop(true);
        mWindowState = QUEST_WINDOW_STATE_OPEN_ANIM;
        mCursor.SetVisible(0);
        placeQuestCursor();
        break;
    case QUEST_WINDOW_STATE_OPEN_ANIM:
        completeWindowOpen();
        break;
    case QUEST_WINDOW_STATE_RUNNING:
        handleQuestInput();
        break;
    case QUEST_WINDOW_STATE_CLOSING:
        close();
        break;
    }
    mLayout->Animate(0);
    mCursor.Update();
}

// Files read for the window. The window archive builds the whole layout: resources,
// both animations, fonts, pane tags and the cursor. The common archive holds the quest
// names. Each of them refreshes the content afterwards.
bool CQuestWindow::OnFileEvent(CEventFile* event) {
    CFileHandle* evt = event->mFileHandle;
    if (mpWindowArcFile == evt) {
        u32 mem2 = mtl::MemManager::getHandleMEM2();
        mMemRegion.createRegion(mem2, 0x10000, "CQuestWindow", 0);
        CLayoutRegionScope guard(&mMemRegion);

        u8* fileData = mpWindowArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mpTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();
        mpArcAccessor = CLibLayout::createArcResourceAccessor();
        mpArcAccessor->Attach(fileData, "arc");
        buildLayout(&mLayout, mpArcAccessor, "mf70_cf60_qst_acp.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimIn, mpArcAccessor,
                      "mf70_cf60_qst_acp_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimLoop, mpArcAccessor,
                      "mf70_cf60_qst_acp_roop.brlan");

        // Bind the font handle into the layout's root pane.
        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* fontInfo =
            CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(rootPane, fontInfo->getFont());

        nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
        if (battleFont02 != nullptr) {
            setLayoutTextBoxFont(mLayout, "txt_gold00", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_gold01", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_exp", battleFont02);
        }
        char* s =
            BdatGetStrByTableKey("MNU_item", "name", 3);
        LayoutSetTextBoxFmtValue(mLayout, "txt_gold01", s, nullptr);

        nw4r::lyt::TextBox* nextText =
            static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName("txt_next", true));
        nextText->SetTagProcessor(mpTagProcessor);
        nw4r::lyt::TextBox* purposeText =
            static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName("txt_purpose", true));
        purposeText->SetTagProcessor(mpTagProcessor);

        enableAnimIn();
        mAnimIn->SetFrame(0.0f);
        mLayout->Animate(0);

        mCursor = CCur18(CUICfManager::getArcResourceAccessor());
        mCursor.initLayout();

        refreshQuestContent();
        mpWindowArcFile = nullptr;
        mMemRegion.validateHeap();
        // The guard's scoped destructor restores the heap before returning.
        return true;
    }
    if (mpCommonArcFile == evt) {
        u8* fileData = mpCommonArcFile->getData();
        CBdat::setBdatEntry(2, fileData);
        mQuestFileDataPtr =
            CBdat::getInstance()->getFP(gQuestBdatTableNames[getQuestMapId(mQuestId)]);
        refreshQuestContent();
        mpCommonArcFile = nullptr;
        return true;
    }
    return false;
}

// Draws the window, and its cursor when a row is selected.
void CQuestWindow::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) return;
    if (!isMenuEnabled()) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
    if (mCursorIndex >= 0) {
        mCursor.DrawLayout(&drawInfo);
    }
}

// Creates the quest window. Only one exists at a time.
CQuestWindow* CQuestWindow::create(CProcess* parent, CScn* scene, u32 id, u32 reportOnly) {
    if (spQuestWindow != nullptr) {
        return nullptr;
    }
    mtl::ALLOC_HANDLE mem = CWorkThreadSystem::getWorkMem();
    spQuestWindow = new (mem)
        CQuestWindow(scene, id, reportOnly);
    spQuestWindow->Regist(parent, 0);
    return spQuestWindow;
}

// Once the opening animation has ended the looping one follows, the cursor shows and the window takes input.
void CQuestWindow::completeWindowOpen() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        enableAnimLoop();
        mCursor.SetVisible(1);
        mWindowState = QUEST_WINDOW_STATE_RUNNING;
    }
}

// Input of the open window. A report closes with the confirm button, an offer lets the
// cursor choose between its two rows. The looping animation always advances.
void CQuestWindow::handleQuestInput() {
    if (mReportOnly != 0) {
        // Report-only window: the confirm button closes it.
        const CPad* pad = cf::CfGameManager::getCurrentPad();
        u32 confirm;
        if (cf::CfGameManager::isClassicController(-1)) {
            confirm = (pad->mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        } else {
            confirm = (pad->mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        }
        if (confirm) {
            enableAnimIn();
            playUISound(3);
            mWindowState = QUEST_WINDOW_STATE_CLOSING;
            mCursor.SetVisible(0);
        }
    } else if (mForce == 0) {
        // Two-choice window: the cursor wraps between rows 0 and 1.
        const cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
        u32 confirm;
        u32 up;
        u32 down;
        if (cf::CfGameManager::isClassicController(-1)) {
            up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
            down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
            confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        } else {
            up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
            down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
            confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        }
        if (confirm) {
            if (mCursorIndex >= 0) {
                mSelectNum = mCursorIndex + 1;
                if (mCursorIndex != 0) {
                    refuseQuestAffinity();
                }
                playUISound(3);
                mWindowState = QUEST_WINDOW_STATE_CLOSING;
                mCursor.SetVisible(0);
                enableAnimIn();
            }
        } else if (up) {
            mCursorIndex--;
            if (mCursorIndex < 0) {
                mCursorIndex = 1;
            }
            placeQuestCursor();
            playUISound(1);
        } else if (down) {
            mCursorIndex++;
            if (mCursorIndex > 1) {
                mCursorIndex = 0;
            }
            placeQuestCursor();
            playUISound(1);
        }
    } else {
        // Single-choice window: the cursor stays on row 0.
        const cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
        u32 confirm;
        u32 up;
        u32 down;
        if (cf::CfGameManager::isClassicController(-1)) {
            up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
            down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
            confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        } else {
            up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
            down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
            confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        }
        if (confirm) {
            if (mCursorIndex >= 0) {
                mCursorIndex = 0;
                mSelectNum = 1;
                playUISound(3);
                mWindowState = QUEST_WINDOW_STATE_CLOSING;
                mCursor.SetVisible(0);
                enableAnimIn();
            }
        } else if (up) {
            mCursorIndex--;
            if (mCursorIndex < 0) {
                mCursorIndex = 0;
            }
            placeQuestCursor();
            playUISound(1);
        } else if (down) {
            mCursorIndex++;
            if (mCursorIndex > 0) {
                mCursorIndex = 0;
            }
            placeQuestCursor();
            playUISound(1);
        }
    }
    advanceAnimTransform(mAnimLoop, 1.0f);
}

// Close transition: once the open animation has run back, the window asks to be
// removed. A report also gives the experience, money and items, counts the quest
// for the awards and passes Colony 6 progress on.
void CQuestWindow::close() {
    if (AnimRewindFrame(mAnimIn, 1.0f) == 0) return;
    if ((s32)mCloseEffectIndex > 0) {
        CTaskGameEff::createCasterEffect(mCloseEffectIndex, cf::CfGameManager::getPlayer(0));
    }
    mRemoveRequest = true;
    if (mReportOnly == 0) return;
    if (mRewardExp != 0) {
        for (int i = 1; i <= 8; i++) {
            cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry((u16)i);
            if (cf::CfGameManager::isCharJoined(i) ||
                (i == cf::CHARA_DUNBAN && obj->getWeaponType() != 0)) {
                int v = 0x64;
                obj->mSkillTable.ApplyBonusPercent(cf::SKILL_QUEST_EXP_UP, v);
                obj->gainExpApSp(ml::math::round((f32)(mRewardExp * v) * 0.01f), 0, 0);
            }
        }
    }
    u32 money = CItemBlock::getMoney();
    CItemBlock::setMoney(money + mRewardMoney);
    if (mRewardMesKind != 1 && mRewardItemIds[0] != 0) {
        CUIWindowManager::createGetItemMulti(mRewardItemIds[0], mRewardItemIds[1], mRewardItemIds[2],
                      0, 1, 1, 0, 1, 0);
    }
    int qIdx = getQuestMapId(mQuestId);
    u8 genre = BdatGetU8Direct(gQuestBdatTables[qIdx],
                         "qst_genre", mQuestId);
    if (genre == QUEST_GENRE_NORMAL || genre == 3) {
        countPlayAward(AWARD_QUESTS_1);
        countPlayAward(AWARD_QUESTS_10);
        countPlayAward(AWARD_QUESTS_100);
        countPlayAward(AWARD_QUESTS_200);
        countPlayAward(AWARD_QUESTS_300);
    }
    if (mQuestId - QUEST_COL6_BATTLE <= QUEST_COL6_BATTLE_LAST - QUEST_COL6_BATTLE) {
        setGameFlag(mQuestId + (FLAG_COL6_BATTLE - QUEST_COL6_BATTLE), 2);
        char* msg = BdatGetStrByTableKey("MNU_col6", "name",
                                  0x81);
        CUIWindowManager::createSystemWindow(msg, nullptr, 0);
        const s8 data[5] = { 3, 6, 9, 12, 15 };
        s16 s = (s16)getGameFlag(FLAG_COL6_POINTS);
        u32 idx = mQuestId - QUEST_COL6_BATTLE;
        s += data[idx];
        setGameFlag(FLAG_COL6_POINTS, s);
        if (CCol6System::isBattleDue()) {
            CCol6System::reserveBattle();
            CUIWindowManager::createCol6CheckBat();
        }
    }
}

// Rows of the MNU_quest text table (names are guesses).
enum { QUEST_TEXT_REPORT = 0x2f, QUEST_TEXT_YES = 0x30 };

// Fills the window from the quest's Bdat row: texts, the panes the quest type shows,
// the cursor's textures and the name of each target slot.
void CQuestWindow::refreshQuestContent() {
    if (mpArcAccessor == nullptr || mQuestFileDataPtr == nullptr) return;
    BdatHeader* questRow;
    u8 routeB;
    char* cur;
    u32 questId = mQuestId;
    int table = getQuestMapId(questId);
    questRow = gQuestBdatTables[table];

    mRewardExp =
        (BdatGetU16Direct(questRow, "reward_exp", questId) & 0xFFFF) * 10;
    mRewardMoney =
        (BdatGetU16Direct(questRow, "reward_money", questId) & 0xFFFF) * 10;
    mRewardMesKind = BdatGetU8Direct(questRow, "reward_mes", questId);
    u8 genre = BdatGetU8Direct(gQuestBdatTables[table], "qst_genre", questId);
    if (genre == QUEST_GENRE_STORY) {
        mLayout->GetRootPane()->FindPaneByName("win_main", true)->SetVisible(false);
        mLayout->GetRootPane()->FindPaneByName("pic_head", true)->SetVisible(false);
        mLayout->GetRootPane()->FindPaneByName("win_main01", true)->SetVisible(true);
        mLayout->GetRootPane()->FindPaneByName("pic_head01", true)->SetVisible(true);
    } else {
        mLayout->GetRootPane()->FindPaneByName("win_main", true)->SetVisible(true);
        mLayout->GetRootPane()->FindPaneByName("pic_head", true)->SetVisible(true);
        mLayout->GetRootPane()->FindPaneByName("win_main01", true)->SetVisible(false);
        mLayout->GetRootPane()->FindPaneByName("pic_head01", true)->SetVisible(false);
    }
    TPLPalette* res = nullptr;
    switch (genre) {
    case QUEST_GENRE_NORMAL:
        res = static_cast<TPLPalette*>(mpArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_qt01.tpl", nullptr));
        break;
    case QUEST_GENRE_STORY:
        res = static_cast<TPLPalette*>(mpArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_qt02.tpl", nullptr));
        break;
    case 3:
        res = static_cast<TPLPalette*>(mpArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_qt03.tpl", nullptr));
        break;
    }
    if (res != nullptr) {
        PaneSetTexPaletteByName(mLayout, "pic_tit", res);
    }
    if (mQuestId - QUEST_COL6_BATTLE <= QUEST_COL6_BATTLE_LAST - QUEST_COL6_BATTLE) {
        if ((getGameFlag(mQuestId + FLAG_QUEST) & 0xFF) == QUEST_STATE_NONE) {
            setGameFlag(mQuestId + FLAG_QUEST, QUEST_STATE_ACCEPTED);
        }
    }
    mForce = BdatGetU8Direct(questRow, "force", questId);
    const char* s;
    if (mReportOnly != 0) {
        s = BdatGetStrByTableKey("MNU_quest", "name", 0x38);
    } else {
        s = BdatGetStrByTableKey("MNU_quest", "name", 0x2e);
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_head", s, nullptr);
    s = BdatGetStrDirect(questRow, "title", questId);
    LayoutSetTextBoxFmtValue(mLayout, "txt_questtitle", s, nullptr);
    u16 npcId = BdatGetU16Direct(questRow, "npc_id", questId);
    s = GetBdatNameByNumId(BdatGetStrDirect(cf::CfBdat::spFldNpcListFileData, "name", npcId));
    LayoutSetTextBoxFmtValue(mLayout, "txt_irai", s, nullptr);
    s = BdatGetStrDirect(mQuestFileDataPtr, "purpose", questId);
    LayoutSetTextBoxFmtValue(mLayout, "txt_purpose", s, mpTagProcessor);
    if (mReportOnly != 0) {
        if ((getGameFlag(mQuestId + FLAG_QUEST) & 1) != 0) {
            cur = BdatGetStrDirect(mQuestFileDataPtr, "info_end_B", questId);
        } else {
            cur = BdatGetStrDirect(mQuestFileDataPtr, "info_end_A", questId);
        }
    } else {
        u8 inOrder = BdatGetU8Direct(questRow, "order_succ_A", questId);
        // Conditions met one after another show the present one, others a common text.
        if (inOrder != 0) {
            cur = BdatGetStrDirect(mQuestFileDataPtr, "info_prog", questId);
        } else {
            cur = BdatGetStrByTableKey("MNU_quest", "name", 0x34);
        }
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_next", cur, mpTagProcessor);
    LayoutSetTextBoxFmtValue(mLayout, "txt_reward01", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_reward02", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_reward03", "", nullptr);
    if (mReportOnly != 0) {
        if (mQuestId == cf::CtrlObjectParamWork::getActiveQuest()) {
            cf::CtrlObjectParamWork::setActiveQuest(0);
        }
        u8 message = BdatGetU8Direct(questRow, "reward_mes", questId);
        if (message == 1) {
            s = BdatGetStrByTableKey("MNU_quest", "name", 0x33);
            LayoutSetTextBoxFmtValue(mLayout, "txt_reward01", s, nullptr);
            setLayoutTextBoxNumber(mLayout, "txt_gold00", 0);
            setLayoutTextBoxNumber(mLayout, "txt_exp", 0);
        } else {
            setLayoutTextBoxNumber(mLayout, "txt_gold00", mRewardMoney);
            setLayoutTextBoxNumber(mLayout, "txt_exp", mRewardExp);
            ml::FixStr<32> text(false);
            text.clear();
            routeB = getGameFlag(mQuestId + FLAG_QUEST) & 1;
            for (u8 i = 0; i < 3; i++) {
                char buf[0x20];
                if (routeB) {
                    sprintf(buf, "reward_B%d", i + 1);
                } else {
                    sprintf(buf, "reward_A%d", i + 1);
                }
                u16 item = BdatGetU16Direct(questRow, buf, questId);
                if (item != 0) {
                    u16 type = BdatGetItemType(item);
                    u16 id = BdatGetItemId(item);
                    switch (type) {
                    case ITEM_KIND_WEAPON:
                        cur = BdatGetStrDirect(cf::CfBdat::spItmWpnListFileData, "name", id);
                        break;
                    case ITEM_KIND_GEM:
                        cur = BdatGetStrDirect(cf::CfBdat::spBtlSkillListFileData, "name", id);
                        break;
                    case ITEM_KIND_HEAD:
                    case ITEM_KIND_BODY:
                    case ITEM_KIND_ARM:
                    case ITEM_KIND_WAIST:
                    case ITEM_KIND_LEGG:
                        cur = BdatGetStrDirect(cf::CfBdat::spItmEquipListFileData, "name", id);
                        break;
                    case ITEM_KIND_CRYSTAL:
                        cur = BdatGetStrDirect(cf::CfBdat::spItmCrystalListFileData, "name", id);
                        break;
                    case ITEM_KIND_COLLECT:
                        cur = BdatGetStrDirect(cf::CfBdat::spItmCollectListFileData, "name", id);
                        break;
                    case ITEM_KIND_MATERIAL:
                        cur = BdatGetStrDirect(cf::CfBdat::spItmMaterialListFileData, "name", id);
                        break;
                    case ITEM_KIND_VALUABLE:
                        cur = BdatGetStrDirect(cf::CfBdat::spItmValuableListFileData, "name", id);
                        break;
                    case ITEM_KIND_ARTS:
                        cur = BdatGetStrDirect(cf::CfBdat::spItmArtsListFileData, "name", id);
                        break;
                    }
                    sprintf(buf, "txt_reward%02d", i + 1);
                    if (type == ITEM_KIND_GEM) {
                        u8 rank = BdatGetU8Direct(cf::CfBdat::spItmItemListFileData, "rankType", item);
                        text.format("%s%s", cur, BdatGetStrByTableKey("MNU_item", "name", 0x1e - (rank - 1)));
                    } else {
                        text.format("%s", cur);
                    }
                    LayoutSetTextBoxFmtValue(mLayout, buf, text.mString, nullptr);
                    mRewardItemIds[mRewardItemCount++] = item;
                } else if (i == 0) {
                    cur = BdatGetStrByTableKey("MNU_quest", "name", 0x33);
                    LayoutSetTextBoxFmtValue(mLayout, "txt_reward01", cur, nullptr);
                }
            }
        }
    } else {
        u8 message = BdatGetU8Direct(questRow, "reward_mes", questId);
        if (message == 3) {
            s = BdatGetStrByTableKey("MNU_quest", "name", 0x32);
            LayoutSetTextBoxFmtValue(mLayout, "txt_reward01", s, nullptr);
            setLayoutTextBoxNumber(mLayout, "txt_gold00", mRewardMoney);
            setLayoutTextBoxNumber(mLayout, "txt_exp", mRewardExp);
        } else if (message == 1) {
            s = BdatGetStrByTableKey("MNU_quest", "name", 0x33);
            LayoutSetTextBoxFmtValue(mLayout, "txt_reward01", s, nullptr);
            setLayoutTextBoxNumber(mLayout, "txt_gold00", 0);
            setLayoutTextBoxNumber(mLayout, "txt_exp", 0);
        } else {
            setLayoutTextBoxNumber(mLayout, "txt_gold00", mRewardMoney);
            setLayoutTextBoxNumber(mLayout, "txt_exp", mRewardExp);
            ml::FixStr<32> text(false);
            text.clear();
            // The route bit is read here too, but the A rewards are always shown.
            getGameFlag(mQuestId + FLAG_QUEST);
            for (u8 i = 0; i < 3; i++) {
                char buf[0x20];
                sprintf(buf, "reward_A%d", i + 1);
                u16 item = BdatGetU16Direct(questRow, buf, questId);
                if (item != 0) {
                    u16 type = BdatGetItemType(item);
                    u16 id = BdatGetItemId(item);
                    switch (type) {
                    case ITEM_KIND_WEAPON:
                        cur = BdatGetStrDirect(cf::CfBdat::spItmWpnListFileData, "name", id);
                        break;
                    case ITEM_KIND_GEM:
                        cur = BdatGetStrDirect(cf::CfBdat::spBtlSkillListFileData, "name", id);
                        break;
                    case ITEM_KIND_HEAD:
                    case ITEM_KIND_BODY:
                    case ITEM_KIND_ARM:
                    case ITEM_KIND_WAIST:
                    case ITEM_KIND_LEGG:
                        cur = BdatGetStrDirect(cf::CfBdat::spItmEquipListFileData, "name", id);
                        break;
                    case ITEM_KIND_CRYSTAL:
                        cur = BdatGetStrDirect(cf::CfBdat::spItmCrystalListFileData, "name", id);
                        break;
                    case ITEM_KIND_COLLECT:
                        cur = BdatGetStrDirect(cf::CfBdat::spItmCollectListFileData, "name", id);
                        break;
                    case ITEM_KIND_MATERIAL:
                        cur = BdatGetStrDirect(cf::CfBdat::spItmMaterialListFileData, "name", id);
                        break;
                    case ITEM_KIND_VALUABLE:
                        cur = BdatGetStrDirect(cf::CfBdat::spItmValuableListFileData, "name", id);
                        break;
                    case ITEM_KIND_ARTS:
                        cur = BdatGetStrDirect(cf::CfBdat::spItmArtsListFileData, "name", id);
                        break;
                    }
                    sprintf(buf, "txt_reward%02d", i + 1);
                    if (type == ITEM_KIND_GEM) {
                        u8 rank = BdatGetU8Direct(cf::CfBdat::spItmItemListFileData, "rankType", item);
                        text.format("%s%s", cur, BdatGetStrByTableKey("MNU_item", "name", 0x1e - (rank - 1)));
                    } else {
                        text.format("%s", cur);
                    }
                    LayoutSetTextBoxFmtValue(mLayout, buf, text.mString, nullptr);
                } else if (i == 0) {
                    cur = BdatGetStrByTableKey("MNU_quest", "name", 0x33);
                    LayoutSetTextBoxFmtValue(mLayout, "txt_reward01", cur, nullptr);
                }
            }
        }
    }
    // Common tail: button labels, classic-pad hint, timg resource panes.
    s = BdatGetStrByTableKey("MNU_quest", "name", 0x30);
    LayoutSetTextBoxFmtValue(mLayout, "txt_yes", s, nullptr);
    s = BdatGetStrByTableKey("MNU_quest", "name", 0x31);
    LayoutSetTextBoxFmtValue(mLayout, "txt_no", s, nullptr);
    s = BdatGetStrByTableKey("MNU_quest", "name", mReportOnly != 0 ? QUEST_TEXT_REPORT : QUEST_TEXT_YES);
    LayoutSetTextBoxFmtValue(mLayout, "txt_yes2", s, nullptr);
    s = BdatGetStrByTableKey("MNU_kyeassign", "help", 0x2b);
    LayoutSetTextBoxFmtValue(mLayout, "txt_close1", s, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_close2", s, nullptr);
    const char* column = cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1";
    char* texName = MakeTplNameSysFile(BdatGetU16ByTableKey("MNU_kyeassign", column, 0x2b));
    TPLPalette* tex = static_cast<TPLPalette*>(
        CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
    if (tex != nullptr) {
        PaneSetTexPaletteByName(mLayout, "pic_btn1", tex);
        PaneSetTexPaletteByName(mLayout, "pic_btn2", tex);
        u16 width = tex->descriptorArray->textureHeader->width;
        u16 height = tex->descriptorArray->textureHeader->height;
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("pic_btn1", true);
        if (pane != nullptr) {
            pane->SetSize(nw4r::lyt::Size(width, height));
        }
        pane = mLayout->GetRootPane()->FindPaneByName("pic_btn2", true);
        if (pane != nullptr) {
            pane->SetSize(nw4r::lyt::Size(width, height));
        }
    }
    if (mReportOnly != 0) {
        routeB = getGameFlag(mQuestId + FLAG_QUEST) & 1;
        for (u8 i = 0; i < 4; i++) {
            char buf[0x20];
            if (routeB) {
                sprintf(buf, "flg_relate_B%d", i + 1);
            } else {
                sprintf(buf, "flg_relate_A%d", i + 1);
            }
            u16 relation = BdatGetU16Direct(questRow, buf, questId);
            if (routeB) {
                sprintf(buf, "up_relate_B%d", i + 1);
            } else {
                sprintf(buf, "up_relate_A%d", i + 1);
            }
            u8 step = BdatGetU8Direct(questRow, buf, questId);
            if (relation != 0) {
                setGameFlag(relation + FLAG_RELATE, step);
            }
            if (i == 0) {
                if (routeB) {
                    sprintf(buf, "up_famous_B");
                } else {
                    sprintf(buf, "up_famous_A");
                }
                u16 fame = BdatGetU16Direct(questRow, buf, questId);
                u32 town = getNpcTown(BdatGetU16Direct(questRow, "npc_id", questId));
                if (fame != 0) {
                    int flag = (u8)town + FLAG_POPULAR;
                    int total = getGameFlag(flag);
                    total += fame;
                    if (total < 0) total = 0;
                    if (total > 10000) total = 10000;
                    setGameFlag(flag, total);
                    CUIWindowManager::createMenuUpdate(CUIWindowManager::NOTICE_TOWN_AFFINITY,
                        cf::CfGameManager::getPlayer(0)->mDataIndex, (u8)town, fame);
                    if (fame != 0) {
                        mCloseEffectIndex = 0xc6;
                        playUISound(0x34);
                    }
                }
            }
        }
    }
    mLayout->GetRootPane()->FindPaneByName("nul_select", true)->SetVisible(false);
    mLayout->GetRootPane()->FindPaneByName("nul_select2", true)->SetVisible(false);
    mLayout->GetRootPane()->FindPaneByName("pic_comp", true)->SetVisible(false);
    mLayout->GetRootPane()->FindPaneByName("pic_chbx01", true)->SetVisible(false);
    if (mReportOnly == 0) {
        if (mForce == 0) {
            mLayout->GetRootPane()->FindPaneByName("nul_select", true)->SetVisible(true);
        } else {
            mLayout->GetRootPane()->FindPaneByName("nul_select2", true)->SetVisible(true);
        }
        mLayout->GetRootPane()->FindPaneByName("pic_chbx01", true)->SetVisible(true);
        playUISound(0x19);
    } else {
        mLayout->GetRootPane()->FindPaneByName("nul_select2", true)->SetVisible(true);
        mLayout->GetRootPane()->FindPaneByName("pic_comp", true)->SetVisible(true);
        playUISound(0x1c);
        mCursorIndex = 0;
    }
    mpScn->addRenderCB(this, 0x10, 0);
}

void CQuestWindow::enableAnimIn() {
    mLayout->SetAnimationEnable(mAnimLoop, false);
    mLayout->SetAnimationEnable(mAnimIn, true);
}

// Switches the layout from the opening animation to the looping one.
void CQuestWindow::enableAnimLoop() {
    mLayout->SetAnimationEnable(mAnimIn, false);
    mLayout->SetAnimationEnable(mAnimLoop, true);
}

// Puts the cursor on the pane of the selected answer. Windows with a single answer
// use nul_yes2.
void CQuestWindow::placeQuestCursor() {
    if (mCursorIndex < 0) return;
    if (mReportOnly == 0) {
        if (mForce == 0) {
            const char* names[2] = {"nul_yes", "nul_no"};
            nw4r::lyt::Pane* targetPane = mLayout->GetRootPane()->FindPaneByName(names[mCursorIndex], true);
            nw4r::lyt::Pane* proportionPane = mLayout->GetRootPane()->FindPaneByName(
                "nul_proportion", true);
            nw4r::math::VEC3 pos = ScalePaneWorldPos(targetPane, proportionPane, mLayout->GetRootPane());
            mCursor.setRootPaneTranslate(&pos);
        } else {
            nw4r::lyt::Pane* targetPane = mLayout->GetRootPane()->FindPaneByName(
                "nul_yes2", true);
            nw4r::lyt::Pane* proportionPane = mLayout->GetRootPane()->FindPaneByName(
                "nul_proportion", true);
            nw4r::math::VEC3 pos = ScalePaneWorldPos(targetPane, proportionPane, mLayout->GetRootPane());
            mCursor.setRootPaneTranslate(&pos);
        }
    } else {
        nw4r::lyt::Pane* targetPane = mLayout->GetRootPane()->FindPaneByName(
            "nul_yes2", true);
        nw4r::lyt::Pane* proportionPane = mLayout->GetRootPane()->FindPaneByName(
            "nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(targetPane, proportionPane, mLayout->GetRootPane());
        mCursor.setRootPaneTranslate(&pos);
    }
}

