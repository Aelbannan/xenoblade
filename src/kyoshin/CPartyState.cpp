
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CPartyState.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/CEquipItemBox.hpp"

#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/CUICfManager.hpp"

static const char sPartyStateArcPath[] = "menu/jp/PartyState.arc";
static const char* sPartyStateArcPathPtr = sPartyStateArcPath;
// name-guess: places of the panes on the page.
static const CPartyStateFiveFloats sPartyPanePositions = { { 0.0f, 17.0f, 34.0f, 51.0f, 68.0f } };

// The layout is loaded later.
CPartyState::CPartyState()
    : mFileHandle(0), mArcResAcc(0), mLayout(0),
      mAnimTrans1(0), mAnimTrans0(0),
      mPanelActive(0), mPanelState(0), mIsPartySettled(0), mIsPartyIdle(1), mCur22(nullptr) {
    mPartySelectIndex = 0;
    mHighlightIndex = -1;
    mCloseRequested = 0;
    mIsPartyReady = 0;
}

CPartyState::~CPartyState() {
}

// Start the async read of the party-state layout arc. The alloc region is
// picked by file size: MEM1 when small, the common-archive MEM2 region for
// mid sizes, plain MEM2 otherwise.
void CPartyState::loadLayoutArc() {
    int fileSize = CDeviceFile::getFileSize(sPartyStateArcPathPtr, 1);
    int mem1Max = (int)mtl::MemManager::getMaxAllocSize(mtl::MemManager::getHandleMEM1());
    int mem2Max = (int)mtl::MemManager::getMaxAllocSize(gmScene->getBaseHandle());
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    if (fileSize < mem1Max - 0x10000) {
        handle = mtl::MemManager::getHandleMEM1();
    } else if (fileSize < mem2Max - 0x80000) {
        handle = gmScene->getBaseHandle();
    }
    mFileHandle = CDeviceFile::readFile(handle, sPartyStateArcPathPtr,
        this, 0, 0);
    CDeviceFile::setHandleTailAlloc(mFileHandle);
}

// Steps the state of the page and its animations.
void CPartyState::advancePanel() {
    if (mPanelActive != 0) {
        refreshHeader();
        switch (mPanelState) {
        case 1:
            stepOpenAnim();
            break;
        case 2:
            finishIntroAnim();
            break;
        case 4:
            stepCloseAnim();
            break;
        case 5:
            finishClose();
            break;
        }
        mLayout->Animate(0);
        mCur22.Update();
    }
}

// Draws the page and its cursor.

void CPartyState::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mPanelActive != 0) {
        drawLayout(mLayout, drawInfo, 0, 1);
        mCur22.DrawLayout(drawInfo);
    }
}

// Unloads the file, the layout and the cursor.
void CPartyState::term() {
    closeFileHandle(&mFileHandle);
    nw4r::lyt::Layout* layout = mLayout;
    mPanelActive = 0;
    if (layout != 0) {
        delete layout;
        mLayout = 0;
    }
    releaseArcResourceAccessor(mArcResAcc);
    mCur22.cleanup();
    mMemRegion.deleteRegion();
}

int CPartyState::isPartySettled() { return mIsPartySettled; }

int CPartyState::isPartyIdle() { return mIsPartyIdle; }

int CPartyState::isPartyReady() { return mIsPartyReady; }

// Opens the page.
void CPartyState::setupSelect() {
    if (mPanelState != 0)
        return;
    mPanelState = 1;
    mIsPartyIdle = 0;
    mCloseRequested = 0;
    rebuildSelect();
}

// Closes the page, with the cancel sound unless it was asked to close.
void CPartyState::startClose() {
    if (mPanelState == 3) {
        mPanelState = 4;
        mIsPartyIdle = 0;
        mCur22.HighlightPane(0xff);
        if (mCloseRequested == 0) {
            playUISound(6);
        }
    }
}

// Selection change: wrap the current selection by one step based on the party
// member count, then run the shared refresh and play the cursor sound.
void CPartyState::stepSelectBack() {
    u8 memberCount = getPartyCount();
    u8 cur = mPartySelectIndex;
    s8 s = (s8)cur;
    u8 next = (u8)(memberCount - 1);
    if ((u32)(s - 4) > 2u) {
        if (s == 3) {
            mPartySelectIndex = next;
        }
    } else {
        mPartySelectIndex = (u8)(cur - 1);
    }
    refreshCursor();
    playUISound(1);
}

// Selection advance: if the current member index is within the party range,
// step forward by one (clamping to 3 once it passes the last member), then
// run the shared refresh and play the confirm sound.
void CPartyState::stepSelectForward() {
    u8 memberCount = getPartyCount();
    u8 cur = mPartySelectIndex;
    s8 s = (s8)cur;
    u8 next = (u8)(memberCount - 1);
    if ((u32)(s - 3) <= 3u) {
        if (s < next) {
            mPartySelectIndex = (u8)(cur + 1);
        } else {
            mPartySelectIndex = 3;
        }
    }
    refreshCursor();
    playUISound(1);
}

// Selection page-down / left input: clamp the current member index against
// the party size (2/3-per-row page clamp), then refresh and cue the cursor.
void CPartyState::pageDown() {
    u8 memberCount = getPartyCount();
    u8 cur = mPartySelectIndex;
    s8 s = (s8)cur;
    u8 next = (u8)(memberCount - 1);
    if ((u32)(s - 3) > 3u) {
        switch (s) {
        case 0:
            if (s < next) {
                mPartySelectIndex = 1;
            }
            break;
        case 1:
            if (next >= 3u) {
                mPartySelectIndex = 3;
            } else if (next >= 2u) {
                mPartySelectIndex = 2;
            } else {
                mPartySelectIndex = 0;
            }
            break;
        case 2:
            mPartySelectIndex = 0;
            break;
        }
    } else {
        mPartySelectIndex = 2;
    }
    refreshCursor();
    playUISound(1);
}

// Selection page-up / right input: clamp the current member index against
// the party size, then refresh and cue the cursor.
void CPartyState::pageUp() {
    u8 memberCount = getPartyCount();
    u8 cur = mPartySelectIndex;
    s8 s = (s8)cur;
    u8 next = (u8)(memberCount - 1);
    if ((u32)(s - 3) > 3u) {
        switch (s) {
        case 0:
            mPartySelectIndex = (next >= 2u) ? 2 : next;
            break;
        case 1:
            mPartySelectIndex = 0;
            break;
        case 2:
            mPartySelectIndex = (next >= 3u) ? 3 : 1;
            break;
        }
    } else {
        mPartySelectIndex = 1;
    }
    refreshCursor();
    playUISound(1);
}

// Cancel button: asks to close the page. With a picked member it swaps it as confirm does, or lets go of it when the
// cursor is still on it.
void CPartyState::cancelSelect() {
    u8 highlight = mHighlightIndex;
    if ((s8)highlight < 0) {
        mCloseRequested = 1;
        mHighlightIndex = -1;
        refreshCursor();
        playUISound(3);
        return;
    }
    u8 cur = mPartySelectIndex;
    if ((s8)highlight != (s8)cur) {
        if ((s8)cur == 0) {
            cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(highlight));
            if (data->mParam.mNamed == 1) {
                playUISound(5);
                return;
            }
        } else if ((s8)highlight == 0) {
            cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(cur));
            if (data->mParam.mNamed == 1) {
                playUISound(5);
                return;
            }
        }
        swapMembers();
        refreshCursor();
        playUISound(0x11);
        return;
    }
    mHighlightIndex = -1;
    refreshCursor();
    playUISound(6);
}

int CPartyState::isPartyHighlightSet() {
    s8 val = mHighlightIndex;
    // 1 when the value is not negative
    return ((u32)(val >> 31) & 1) ^ 1;
}

void CPartyState::clearHighlight() {
    mHighlightIndex = -1;
    refreshCursor();
    playUISound(6);
}

u8 CPartyState::getHighlightState() {
    s8 a = mHighlightIndex;
    if (a < 0) return 0;
    s8 b = (s8)mPartySelectIndex;
    if (a != b) return 1;
    return 2;
}

int CPartyState::isPartyCloseRequested() { return mCloseRequested; }

int CPartyState::getPartySelectIndex() { return mPartySelectIndex; }

// Confirm button: picks the selected member up, or swaps it with the one picked up before.
void CPartyState::confirmSelect() {
    u8 highlight = mHighlightIndex;
    if ((s8)highlight < 0) {
        mHighlightIndex = mPartySelectIndex;
        refreshCursor();
        playUISound(2);
        return;
    }
    u8 cur = mPartySelectIndex;
    if ((s8)highlight != (s8)cur) {
        if ((s8)cur == 0) {
            cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(highlight));
            if (data->mParam.mNamed == 1) {
                playUISound(5);
                return;
            }
        } else if ((s8)highlight == 0) {
            cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(cur));
            if (data->mParam.mNamed == 1) {
                playUISound(5);
                return;
            }
        }
        swapMembers();
        refreshCursor();
        playUISound(0x11);
        return;
    }
    mHighlightIndex = -1;
    refreshCursor();
    playUISound(6);
}

// When the page has come in, starts the animation of the members.
void CPartyState::stepOpenAnim() {
    float target = 1.0f;
    if (advanceAnimTransform(mAnimTrans1, target) != 0) {
        mLayout->SetAnimationEnable(mAnimTrans1, false);
        mLayout->SetAnimationEnable(mAnimTrans0, true);
        mPanelState = 2;
    }
}

// When the members have come in, shows the cursor.
void CPartyState::finishIntroAnim() {
    if (advanceAnimTransform(mAnimTrans0, 1.0f) != 0) {
        mPanelState = 3;
        mIsPartyIdle = 1;
        mCur22.SetVisible(1);
        refreshCursor();
    }
}

// When the members have gone out, starts the way out of the page.
void CPartyState::stepCloseAnim() {
    if (AnimRewindFrame(mAnimTrans0, 1.0f) != 0) {
        mLayout->SetAnimationEnable(mAnimTrans0, false);
        mLayout->SetAnimationEnable(mAnimTrans1, true);
        mPanelState = 5;
    }
}

// The page is closed.
void CPartyState::finishClose() {
    if (AnimRewindFrame(mAnimTrans1, 1.0f) != 0) {
        mIsPartyIdle = 1;
        mPanelState = 0;
        mCur22.HighlightPane(0xFF);
    }
}

// Fills the page once the layout is loaded.
void CPartyState::refreshPanel() {
    if (mLayout != 0) {
        updatePartyList(0);
        rebuildSelect();
        mIsPartySettled = 1;
        mPanelActive = 1;
        mPartySelectIndex = 0;
    }
}

// Puts the cursor on the selected member, and its second frame on the one picked up.
void CPartyState::refreshCursor() {
    char buf[0x28];
    sprintf(buf, "nul_pc%02d", field_0x4F[(s8)mPartySelectIndex]);
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::math::VEC3 tmp = AccumPaneWorldPos(pane);
    if ((s8)mPartySelectIndex < 3) {
        mCur22.PlacePaneByIndex(&tmp, 2);
        mCur22.HighlightPane(2);
    } else {
        mCur22.PlacePaneByIndex(&tmp, 3);
        mCur22.HighlightPane(3);
    }
    if ((s8)mHighlightIndex >= 0) {
        sprintf(buf, "nul_pc%02d", field_0x4F[(s8)mHighlightIndex]);
        nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName(buf, true);
        nw4r::math::VEC3 tmp2 = AccumPaneWorldPos(pane2);
        tmp = tmp2;
        if ((s8)mHighlightIndex < 3) {
            mCur22.PlacePaneByIndex(&tmp, 0);
            mCur22.ShowPane(0, 1);
        } else {
            mCur22.PlacePaneByIndex(&tmp, 1);
            mCur22.ShowPane(1, 1);
        }
    }
}

// Shows name, level, experience, HP and face of the three front members and the four in reserve.
void CPartyState::rebuildSelect() {
    char buf78[0x20];
    char buf58[0x20];
    char buf38[0x20];
    char buf18[0x20];
    u8 frontPanes[3] = {1, 2, 3};
    u8 reservePanes[4] = {4, 5, 6, 7};
    memset(field_0x4F, 0, 7);
    mSlotWriteCount = 0;
    u8 emptyPanes[7] = {0};
    u8 emptyCount = 0;

    u8 count = getPartyCount();
    for (u8 i = 0; i < 3; i++) {
        if (i >= count) {
            emptyPanes[emptyCount++] = frontPanes[i];
        } else {
            field_0x4F[mSlotWriteCount++] = frontPanes[i];
        }
    }
    s8 emptyReserve = 4 - (count - 3);
    if (emptyReserve < 0) emptyReserve = 0;
    for (u8 i = 0; i < 4; i++) {
        if (i < emptyReserve) {
            emptyPanes[emptyCount++] = reservePanes[i];
        } else {
            field_0x4F[mSlotWriteCount++] = reservePanes[i];
        }
    }
    for (u8 i = 0; i < emptyCount; i++) {
        field_0x4F[mSlotWriteCount++] = emptyPanes[i];
    }

    for (u8 i = 0; i < 7; i++) {
        sprintf(buf78, "nul_pc%02d", field_0x4F[i]);
        if (i >= count) {
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(buf78, true);
            pane->SetVisible(false);
            continue;
        }
        u32 member = getPartyPcId(i);
        cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(member);
        cf::CActorParam* s = &data->mParam;
        s32 v0 = s->getLevel();
        s32 v1 = (int)s->getHp();
        s32 v2 = (int)s->getMaxHp();
        s32 v3 = s->getExp();
        s32 v4 = s->getLevelExp();
        const char* v5 = s->getObjectName();

        sprintf(buf58, "%02d", v0);
        if (v0 >= 0x63) {
            v3 = 0;
            v4 = 0;
        }
        if (v1 > 0x270f) v1 = 0x270f;
        if (v2 > 0x270f) v2 = 0x270f;
        sprintf(buf78, "txt_pc%02dvalue700", field_0x4F[i]);
        LayoutSetTextBoxText(mLayout, buf78, buf58, 0);
        sprintf(buf78, "txt_pc%02dvalue703", field_0x4F[i]);
        setLayoutTextBoxNumber(mLayout, buf78, v1);
        sprintf(buf78, "txt_pc%02dvalue704", field_0x4F[i]);
        setLayoutTextBoxNumber(mLayout, buf78, v2);
        sprintf(buf78, "txt_pc%02dpara705", field_0x4F[i]);
        LayoutSetTextBoxFmtValue(mLayout, buf78, v5, 0);
        sprintf(buf78, "pic_gage_skl%02d", field_0x4F[i]);
        scaleSlotPane(member, buf78);
        sprintf(buf78, "pic_gage_exp%02d", field_0x4F[i]);
        positionPane((float)v3, (float)v4, member, buf78);

        if (i >= 3) {
            u16 id = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", member);
            char* name = MakeTplNameSysFile(id);
            TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0));
            if (tex != NULL) {
                sprintf(buf78, "pic_face%02d", field_0x4F[i]);
                PaneSetTexPaletteByName(mLayout, buf78, tex);
            }
        } else {
            cf::CtrlObjectParamEntry* data2 = cf::CtrlObjectParamWork::getCharEntry(member);
            sprintf(buf78, "nul_sklcat%02d", i + 1);
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(buf78, true);
            if (data2->mParam.mNamed == 1 || isSkillLocked()) {
                pane->SetVisible(false);
            } else {
                pane->SetVisible(true);
                sprintf(buf78, "mf20_skl01_pc%02dcat%02d.tpl", member, data2->mStatusTable.mActiveSlot + 1);
                TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, buf78, 0));
                if (tex != NULL) {
                    sprintf(buf78, "pic_sklcat%02d", i + 1);
                    PaneSetTexPaletteByName(mLayout, buf78, tex);
                }
            }
        }
    }

    u8 count2 = getPartyNpcCount();
    for (u8 k = 0; k < 3; k++) {
        if (k >= count2) {
            sprintf(buf38, "pic_guest%02d_bs", k + 1);
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(buf38, true);
            pane->SetVisible(false);
            continue;
        }
        u8 m2 = getPartyNpcId(k);
        if (m2 == 0) continue;
        u16 id = BdatGetU16Direct(::cf::CfBdat::spFldNpcListFileData, "rlt_texture", m2);
        char* name = MakeTplNameSysFile(id);
        TPLPalette* tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0));
        if (tex != NULL) {
            sprintf(buf18, "pic_guest%02d_face", k + 1);
            PaneSetTexPaletteByName(mLayout, buf18, tex);
        }
    }
}

// Swaps the selected member with the one picked up.
void CPartyState::swapMembers() {
    cf::CtrlObjectParamSlots* party = cf::CtrlObjectParamWork::getSlots();
    // A cast, not `& 0xFF`: that gives other code.
    u8 slotA = (u8)getPartyPcId((u8)mHighlightIndex);
    party->swapValues(slotA, getPartyPcId(mPartySelectIndex));
    updatePartyList(0);
    cf::CfGameManager::changeLeader(getPartyPcId(0), 0);
    rebuildSelect();
    mHighlightIndex = -1;
    mIsPartyReady = 1;
}

// Shows the play time, up to 999 hours.
void CPartyState::refreshHeader() {
    u32 raw = getFrameTimer();
    u32 t = raw >> 12;
    char buf[8];
    if (t > 0x63) {
        sprintf(buf, "%02d", (t > 0x3e7) ? 0x3e7 : t);
    } else {
        sprintf(buf, "%02d", (t > 0x63) ? 0x63 : t);
    }
    LayoutSetTextBoxText(mLayout, "txt_othval02", buf, 0);
    CfFrameTimer timer;
    timer.raw = raw;
    sprintf(buf, "%02d", (t > 0x3e7) ? 0x3b : timer.sec);
    LayoutSetTextBoxText(mLayout, "txt_othval03", buf, 0);
}

// Moves the bar of a member to the share of its skill points in the cost of the next skill.
void CPartyState::scaleSlotPane(u16 memberIdx, const char* paneName) {
    cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(memberIdx);
    cf::CActorParamStatusTable* table = &data->mStatusTable;
    u32 required = 0;
    u8 slot = table->mActiveSlot;
    s32 cur = table->getSp(slot);
    for (int i = 1; i <= 5; i++) {
        if (table->getEntry(slot, i).word == 0) {
            required = BdatGetU8ByTableKey("BTL_PSVskill", "point_PP",
                                  (u8)(i + slot * 5 + (memberIdx - 1) * 0x19));
            required *= 100;
            break;
        }
    }
    float fCur = (float)cur;
    float fRequired = (float)required;
    bool valid = false;
    if (fCur && fRequired) {
        valid = true;
    }
    float ratio;
    if (valid) {
        ratio = fCur / fRequired;
    } else {
        ratio = 0.0f;
    }
    if (ratio > 1.0f) {
        ratio = 1.0f;
    }
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(paneName, true);
    if (pane != NULL) {
        float width = 82.0f * ratio;
        nw4r::lyt::Size tmp = pane->GetSize();
        tmp.width = width;
        pane->SetSize(tmp);
    }
}

// Position a party panel pane by name: compute a ratio (0 when either input
// is zero), index a 5-float position table by it, and write the pane's X
// translate (Y/Z kept from the pane's size field). arg4 is unused.
void CPartyState::positionPane(float f1, float f2, u32 arg4, const char* name) {
    u32 flag = 0;
    if (f1 && f2) {
        flag = 1;
    }
    float ratio;
    if (flag != 0) {
        ratio = f1 / f2;
    } else {
        ratio = 0.0f;
    }
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
    if (pane != NULL) {
        int idx = (int)((10.0f * ratio) * 0.5f);
        CPartyStateFiveFloats table = sPartyPanePositions;
        float value = 14.0f * ratio + table.f[(u8)idx];
        nw4r::lyt::Size tmp = pane->GetSize();
        tmp.width = value;
        pane->SetSize(tmp);
    }
}

// The archive builds the page.
bool CPartyState::OnFileEvent(CEventFile* pEventFile) {
    char buf68[0x20];
    char buf48[0x20];
    char buf28[0x20];
    if (mFileHandle == pEventFile->mFileHandle) {
        // Create the layout and its two animations.
        mtl::ALLOC_HANDLE mem2 = mtl::MemManager::getHandleMEM2();
            mMemRegion.createRegion(mem2, 0x18000, "CPartyState", 1);
        CLayoutRegionScope memHost(&mMemRegion);

        u8* fileData = (u8*)mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(fileData, "arc");
        buildLayout(&mLayout, mArcResAcc, "mf02_pt00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTrans1, mArcResAcc, "mf02_pt00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimTrans0, mArcResAcc, "mf02_pt00_info_in.brlan");

        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* font = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(rootPane, font->getFont());

        nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
        if (battleFont02 != 0) {
            setLayoutTextBoxFont(mLayout, "txt_othval02", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_othval03", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_othunit02", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_othval01", battleFont02);
            for (u8 i = 1; i <= 7; i++) {
                sprintf(buf68, "txt_pc%02dpara704", i);
                setLayoutTextBoxFont(mLayout, buf68, battleFont02);
                sprintf(buf68, "txt_pc%02dvalue700", i);
                setLayoutTextBoxFont(mLayout, buf68, CUICfManager::getBattleFont03());
                sprintf(buf68, "txt_pc%02dpara700", i);
                setLayoutTextBoxFont(mLayout, buf68, CUICfManager::getBattleFont03());
                sprintf(buf68, "txt_pc%02dvalue703", i);
                setLayoutTextBoxFont(mLayout, buf68, battleFont02);
                sprintf(buf68, "txt_pc%02dvalue704", i);
                setLayoutTextBoxFont(mLayout, buf68, battleFont02);
            }
        }
        mLayout->SetAnimationEnable(mAnimTrans0, false);
        mLayout->SetAnimationEnable(mAnimTrans1, true);
        mLayout->Animate(0);

        char* s2 = BdatTouchStringCell("MNU_party", "name", 2);
        char* s3 = BdatTouchStringCell("MNU_party", "name", 3);
        char* s4 = BdatTouchStringCell("MNU_party", "name", 4);
        BdatTouchStringCell("MNU_party", "name", 5);
        for (u8 i = 1; i <= 7; i++) {
            sprintf(buf48, "txt_pc%02dpara700", i);
            LayoutSetTextBoxFmtValue(mLayout, buf48, s2, 0);
            sprintf(buf48, "txt_pc%02dpara703", i);
            LayoutSetTextBoxFmtValue(mLayout, buf48, s3, 0);
            sprintf(buf48, "txt_pc%02dpara704", i);
            LayoutSetTextBoxFmtValue(mLayout, buf48, s4, 0);
        }
        refreshHeader();
        char* s8 = BdatTouchStringCell("MNU_party", "name", 8);
        sprintf(buf28, "%d%s", CItemBlock::getMoney(), s8);
        LayoutSetTextBoxText(mLayout, "txt_othval01", buf28, 0);
        char* s9 = BdatTouchStringCell("MNU_party", "name", 9);
        LayoutSetTextBoxFmtValue(mLayout, "txt_othunit02", s9, 0);

        mCur22 = CCur22(mArcResAcc);
        mCur22.initLayout();

        refreshPanel();
        mFileHandle = 0;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
