
#include "kyoshin/cf/CfBdat.hpp"
#include <types.h>

#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"

#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/MemManager.hpp"
#include <nw4r/lyt.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include <revolution/gx/GXPixel.h>
#include <revolution/gx/GXTypes.h>

#include "kyoshin/menu/CMenuQstCnt.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/menu/CMenuPTChangeNotice.hpp"
#include "kyoshin/menu/CMenuQuestLog.hpp"
#include "kyoshin/menu/CMenuGetItemMulti.hpp"
#include "kyoshin/CSystemWindow.hpp"

CMenuQstCnt* CMenuQstCnt::sInstance;

CMenuQstCnt::CMenuQstCnt(CScn* scene, u16 questId, u16 targetId, u8 count, u8 goal, u8 targetKind)
    : mScene(scene), mMemRegion(), mInAnim(nullptr), mState(QST_CNT_STATE_WAIT), mOpenFrames(0.0f),
      mReady(0) {
    for (u8 i = 0; i < 32; i++) {
        mEntries[i] = QstEntry(0, 0, 0, 0, 0);
    }
    mCurrent = QstEntry(questId, targetId, count, goal, targetKind);
}

QstEntry::QstEntry(int questId, int targetId, u8 count, u8 goal, u8 targetKind) {
    this->questId = questId;
    this->targetId = targetId;
    this->count = count;
    this->goal = goal;
    this->targetKind = targetKind;
}

QstEntry& QstEntry::operator=(const QstEntry& other) {
    questId = other.questId;
    targetId = other.targetId;
    count = other.count;
    goal = other.goal;
    targetKind = other.targetKind;
    return *this;
}

CMenuQstCnt::~CMenuQstCnt() {}

void CMenuQstCnt::Init() {
    mMemRegion.createRegion((int)mtl::MemManager::getHandleMEM2(), 0x4000,
                            "CMenuQstCnt", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);

    buildLayout(&mLayout, CUICfManager::getArcResourceAccessor(),
                "mf70_cf60_qst_cunt.brlyt");
    bindLayoutAnimTransform(mLayout, &mInAnim, CUICfManager::getArcResourceAccessor(),
                            "mf70_cf60_qst_cunt_in.brlan");

    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
    ApplyFontToTxtPanes(rootPane, fontObj->getFont());

    // The numbers use the battle font.
    setLayoutTextBoxFont(mLayout, "txt_value00", CUICfManager::getBattleFont01());
    setLayoutTextBoxFont(mLayout, "txt_value01", CUICfManager::getBattleFont01());
    setLayoutTextBoxFont(mLayout, "txt_para00", CUICfManager::getBattleFont01());

    LayoutSetTextBoxFmtValue(mLayout, "txt_questtitle", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_en", "", nullptr);

    // Row 12 is read and not used here; showEntry sets the text.
    BdatGetStrByTableKey("MNU_quest", "name", 12);
    LayoutSetTextBoxFmtValue(mLayout, "txt_num", "", nullptr);

    char* text = BdatGetStrByTableKey("MNU_quest", "name", 11);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para00", text, nullptr);

    mLayout->SetAnimationEnable(mInAnim, true);
    mInAnim->SetFrame(0.0f);
    mLayout->Animate(0);

    mIsBlocking = false;
    showEntry();

    mScene->addRenderCB(this, 0xa, 0);

    mMemRegion.validateHeap();
    mReady = 1;
}

void CMenuQstCnt::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->removeRenderCB(this);
    if (mLayout) {
        delete mLayout;
        mLayout = nullptr;
    }
    mMemRegion.deleteRegion();
    CMenuQstCnt::sInstance = nullptr;
}

void CMenuQstCnt::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) return;
    if (!isMenuEnabled()) return;
    if (!gmTestGameFlags(GAME_FLAG_TALK_EVENT) && gmTestGameFlags(GAME_MASK_BUSY | GAME_FLAG_EVENT)) return;
    if (cf::CfGameManager::isSceneStopped()) return;
    if (gmGameFlags & GAME_FLAG_GAME_OVER) return;
    {
        ml::CCol4* fade = gmScene->getFadeColor();
        f32 alpha = fade->a;
        f32 visible = 1.0f - alpha;
        if (visible < 1.0f) return;
    }
    if (CMenuQuestLog::isCreated()) return;
    if (CMenuPTChangeNotice::isCreated()) return;
    if (CMenuTutorial::isCreated()) return;
    if (CMenuGetItemMulti::isActive()) return;
    if (CSystemWindow::getInstance()) return;
    switch ((s32)mState) {
    case QST_CNT_STATE_WAIT: stepWait(); break;
    case QST_CNT_STATE_OPENING: stepOpening(); break;
    case QST_CNT_STATE_OPEN: stepOpen(); break;
    case QST_CNT_STATE_CLOSING: stepClosing(); break;
    }
    mLayout->Animate(0);
}

void CMenuQstCnt::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() ||
        (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;
    if (!gmTestGameFlags(GAME_FLAG_TALK_EVENT) && gmTestGameFlags(GAME_MASK_BUSY | GAME_FLAG_EVENT)) return;
    if (cf::CfGameManager::isSceneStopped()) return;
    {
        ml::CCol4* fade = gmScene->getFadeColor();
        f32 alpha = fade->a;
        f32 visible = 1.0f - alpha;
        if (visible < 1.0f) return;
    }
    if (CMenuPTChangeNotice::isCreated()) return;
    if (CMenuTutorial::isCreated()) return;
    if (CMenuGetItemMulti::isActive()) return;
    if (CSystemWindow::getInstance()) return;
    if (mRemoveRequest) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

// Opens the message, or gives the open one another quest.
CMenuQstCnt* CMenuQstCnt::create(CProcess* parent, CScn* scene, u16 questId, u16 targetId, u8 count, u8 goal, u8 targetKind) {
    if (sInstance != nullptr && !sInstance->mRemoveRequest) {
        int changed = 0;
        if (sInstance->mCurrent.questId == questId) {
            if (sInstance->mCurrent.targetId != targetId) {
                changed = 1;
            }
            if (!changed) {
                switch (sInstance->mState) {
                case QST_CNT_STATE_WAIT:
                    sInstance->mCurrent.count = count;
                    if (CMenuQstCnt::sInstance->mReady) CMenuQstCnt::sInstance->showEntry();
                    break;
                case QST_CNT_STATE_OPENING:
                    sInstance->mCurrent.count = count;
                    CMenuQstCnt::sInstance->showEntry();
                    break;
                case QST_CNT_STATE_OPEN:
                    sInstance->mCurrent.count = count;
                    CMenuQstCnt::sInstance->mOpenFrames = 0.0f;
                    CMenuQstCnt::sInstance->showEntry();
                    break;
                default:
                    changed = 1;
                    break;
                }
            }
        } else {
            changed = 1;
        }
        if (changed) {
            for (u8 i = 0; i < 0x20; i++) {
                if (CMenuQstCnt::sInstance->mEntries[i].questId == 0) {
                    CMenuQstCnt::sInstance->mEntries[i] = QstEntry(questId, targetId, count, goal, targetKind);
                    break;
                }
            }
        }
        return nullptr;
    }
    CMenuQstCnt* obj = new (CWorkThreadSystem::getWorkMem()) CMenuQstCnt(scene, questId, targetId, count, goal, targetKind);
    CMenuQstCnt::sInstance = obj;
    obj->Regist(parent, false);
    return CMenuQstCnt::sInstance;
}

bool CMenuQstCnt::isCreated() { return sInstance != nullptr; }

void CMenuQstCnt::requestClose() {
    if (CMenuQstCnt::sInstance != nullptr) {
        CMenuQstCnt::sInstance->mRemoveRequest = true;
    }
}

// Starts to open, with a sound.
void CMenuQstCnt::stepWait() {
    if (!CMenuLandTelop::isSysWin() || cf::CfGameManager::isSceneStopped() || CMenuLandTelop::isQstCntActive()) {
        playUISound(0x1f);
        mState = QST_CNT_STATE_OPENING;
    }
}

void CMenuQstCnt::stepOpening() {
    if (advanceAnimTransform(mInAnim, 1.0f) != 0) {
        mState = QST_CNT_STATE_OPEN;
    }
}

// Stays open for 90 frames.
void CMenuQstCnt::stepOpen() {
    mOpenFrames += 1.0f;
    if (mOpenFrames >= 90.0f) {
        mState = QST_CNT_STATE_CLOSING;
    }
}

// The message has gone: the next queued quest follows.
void CMenuQstCnt::stepClosing() {
    if (AnimRewindFrame(mInAnim, 1.0f) == 0) return;
    if (mEntries[0].questId == 0) {
        mRemoveRequest = true;
        return;
    }
    mOpenFrames = 0.0f;
    mState = QST_CNT_STATE_WAIT;
    mCurrent = QstEntry(mEntries[0]);
    mEntries[0] = QstEntry(0, 0, 0, 0, 0);
    showEntry();

    QstEntry scratch[32];
    u8 i;
    for (i = 0; i < 32; i++) {
        scratch[i] = QstEntry(0, 0, 0, 0, 0);
    }
    u8 j;
    for (i = 0, j = 0; i < 32; i++) {
        if (mEntries[i].questId != 0) {
            scratch[j++] = QstEntry(mEntries[i]);
        }
    }
    for (j = 0; j < 32; j++) {
        mEntries[j] = QstEntry(scratch[j]);
    }
}

QstEntry::QstEntry(const QstEntry& other) {
    questId = other.questId;
    targetId = other.targetId;
    count = other.count;
    goal = other.goal;
    targetKind = other.targetKind;
}

void CMenuQstCnt::showEntry() {
    if (mCurrent.questId == 0) return;
    if (mCurrent.count > mCurrent.goal) {
        mCurrent.count = mCurrent.goal;
    }
    u32 mapId = getQuestMapId(mCurrent.questId);
    char* text = BdatGetStrDirect(gQuestBdatTables[mapId], "title", mCurrent.questId);
    LayoutSetTextBoxFmtValue(mLayout, "txt_questtitle", text, nullptr);
    if (mCurrent.targetKind == 0) {
        text = BdatGetStrDirect(::cf::CfBdat::spBtlEneListFileData, "name", mCurrent.targetId);
    } else {
        text = BuildItemNameStr(mCurrent.targetId);
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_en", text, nullptr);
    if (mCurrent.targetKind == 0) {
        text = BdatGetStrByTableKey("MNU_quest", "name", 12);
    } else {
        text = BdatGetStrByTableKey("MNU_quest", "name", 13);
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_num", text, nullptr);
    setLayoutTextBoxNumber(mLayout, "txt_value00", mCurrent.count);
    setLayoutTextBoxNumber(mLayout, "txt_value01", mCurrent.goal);
}
