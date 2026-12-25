
#include "kyoshin/cf/CfBdat.hpp"
#include <types.h>

#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CTaskGameImports.hpp"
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

CMenuQstCnt::CMenuQstCnt(CScn* scene, u16 a, u16 b, u8 c, u8 d, u8 e)
    : mScene(scene), mMemRegion(), mInAnim(nullptr), mState(QST_CNT_STATE_WAIT), mOpenFrames(0.0f),
      mReady(0) {
    for (u8 i = 0; i < 32; i++) {
        mEntries[i] = QstEntry(0, 0, 0, 0, 0);
    }
    mSelEntry = QstEntry(a, b, c, d, e);
}

QstEntry::QstEntry(int a, int b, u8 c, u8 d, u8 e) {
    questId = a;
    targetId = b;
    count = c;
    goal = d;
    targetKind = e;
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

    // First three text fields are filled straight from the message table.
    setLayoutTextBoxFont(mLayout, "txt_value00", CUICfManager::getBattleFont01());
    setLayoutTextBoxFont(mLayout, "txt_value01", CUICfManager::getBattleFont01());
    setLayoutTextBoxFont(mLayout, "txt_para00", CUICfManager::getBattleFont01());

    LayoutSetTextBoxFmtValue(mLayout, "txt_questtitle", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_en", "", nullptr);

    // Helper returns formatted text for the two quest-log fields (the first,
    // 12-entry form, is computed and discarded); the remaining field uses it.
    BdatTouchStringCell("MNU_quest", "name", 12);
    LayoutSetTextBoxFmtValue(mLayout, "txt_num", "", nullptr);

    char* text = BdatTouchStringCell("MNU_quest", "name", 11);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para00", text, nullptr);

    // Start the open animation from frame 0 and tick it once.
    mLayout->SetAnimationEnable(mInAnim, true);
    mInAnim->SetFrame(0.0f);
    mLayout->Animate(0);

    mIsBlocking = 0;
    RefreshDisplay();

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
        f32 camDist = fade->a;
        f32 result = 1.0f - camDist;
        if (result < 1.0f) return;
    }
    if (CMenuQuestLog::isCreated()) return;
    if (CMenuPTChangeNotice::isCreated()) return;
    if (CMenuTutorial::isCreated()) return;
    if (CMenuGetItemMulti::isActive()) return;
    if (CSystemWindow::getInstance()) return;
    switch ((s32)mState) {
    case QST_CNT_STATE_WAIT: SignalReady(); break;
    case QST_CNT_STATE_OPENING: AdvanceToOpen(); break;
    case QST_CNT_STATE_OPEN: TickToOpened(); break;
    case QST_CNT_STATE_CLOSING: FinishAnim(); break;
    }
    mLayout->Animate(0);
}

void CMenuQstCnt::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() ||
        (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0) return;
    if (!gmTestGameFlags(GAME_FLAG_TALK_EVENT) && gmTestGameFlags(GAME_MASK_BUSY | GAME_FLAG_EVENT)) return;
    if (cf::CfGameManager::isSceneStopped()) return;
    {
        ml::CCol4* fade = gmScene->getFadeColor();
        f32 camDist = fade->a;
        f32 result = 1.0f - camDist;
        if (result < 1.0f) return;
    }
    if (CMenuPTChangeNotice::isCreated()) return;
    if (CMenuTutorial::isCreated()) return;
    if (CMenuGetItemMulti::isActive()) return;
    if (CSystemWindow::getInstance()) return;
    if (mRemoveRequest != 0) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

// Opens the message, or gives the open one another quest.
CMenuQstCnt* CMenuQstCnt::create(CProcess* parent, CScn* scene, u16 a, u16 b, u8 c, u8 d, u8 e) {
    if (sInstance != nullptr && sInstance->mRemoveRequest == 0) {
        int changed = 0;
        if (sInstance->mSelEntry.questId == a) {
            if (sInstance->mSelEntry.targetId != b) {
                changed = 1;
            }
            if (!changed) {
                switch (sInstance->mState) {
                case QST_CNT_STATE_WAIT:
                    sInstance->mSelEntry.count = c;
                    if (CMenuQstCnt::sInstance->mReady) CMenuQstCnt::sInstance->RefreshDisplay();
                    break;
                case QST_CNT_STATE_OPENING:
                    sInstance->mSelEntry.count = c;
                    CMenuQstCnt::sInstance->RefreshDisplay();
                    break;
                case QST_CNT_STATE_OPEN:
                    sInstance->mSelEntry.count = c;
                    CMenuQstCnt::sInstance->mOpenFrames = 0.0f;
                    CMenuQstCnt::sInstance->RefreshDisplay();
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
                    CMenuQstCnt::sInstance->mEntries[i] = QstEntry(a, b, c, d, e);
                    break;
                }
            }
        }
        return nullptr;
    }
    CMenuQstCnt* obj = new (CWorkThreadSystem::getWorkMem()) CMenuQstCnt(scene, a, b, c, d, e);
    CMenuQstCnt::sInstance = obj;
    obj->Regist(parent, false);
    return CMenuQstCnt::sInstance;
}

int CMenuQstCnt::isCreated() { return sInstance != nullptr; }

void CMenuQstCnt::requestClose() {
    if (CMenuQstCnt::sInstance != nullptr) {
        CMenuQstCnt::sInstance->mRemoveRequest = 1;
    }
}

// Starts to open, with a sound.
void CMenuQstCnt::SignalReady() {
    if (CMenuLandTelop::isIdle() == 0 || cf::CfGameManager::isSceneStopped() || CMenuLandTelop::isQstCntActive()) {
        playUISound(0x1f);
        mState = QST_CNT_STATE_OPENING;
    }
}

void CMenuQstCnt::AdvanceToOpen() {
    if (advanceAnimTransform(mInAnim, 1.0f) != 0) {
        mState = QST_CNT_STATE_OPEN;
    }
}

// Stays open for 90 frames.
void CMenuQstCnt::TickToOpened() {
    mOpenFrames += 1.0f;
    if (mOpenFrames >= 90.0f) {
        mState = QST_CNT_STATE_CLOSING;
    }
}

// The message has gone: the next queued quest follows.
void CMenuQstCnt::FinishAnim() {
    if (AnimRewindFrame(mInAnim, 1.0f) == 0) return;
    if (mEntries[0].questId == 0) {
        mRemoveRequest = 1;
        return;
    }
    mOpenFrames = 0.0f;
    mState = QST_CNT_STATE_WAIT;
    mSelEntry = QstEntry(mEntries[0]);
    mEntries[0] = QstEntry(0, 0, 0, 0, 0);
    RefreshDisplay();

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

void CMenuQstCnt::RefreshDisplay() {
    if (mSelEntry.questId == 0) return;
    if (mSelEntry.count > mSelEntry.goal) {
        mSelEntry.count = mSelEntry.goal;
    }
    u32 v = getQuestMapId(mSelEntry.questId);
    char* s = BdatGetPtrDirect(gQuestBdatTables[v], "title", mSelEntry.questId);
    LayoutSetTextBoxFmtValue(mLayout, "txt_questtitle", s, nullptr);
    if (mSelEntry.targetKind == 0) {
        s = BdatGetPtrDirect(::cf::CfBdat::spBtlEneListFileData, "name", mSelEntry.targetId);
    } else {
        s = BuildItemNameStr(mSelEntry.targetId);
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_en", s, nullptr);
    if (mSelEntry.targetKind == 0) {
        s = BdatTouchStringCell("MNU_quest", "name", 12);
    } else {
        s = BdatTouchStringCell("MNU_quest", "name", 13);
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_num", s, nullptr);
    setLayoutTextBoxNumber(mLayout, "txt_value00", mSelEntry.count);
    setLayoutTextBoxNumber(mLayout, "txt_value01", mSelEntry.goal);
}
