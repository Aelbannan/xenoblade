#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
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
#include "kyoshin/MenuUtil.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/CUICfManager.hpp"

static const char sPartyStateArcPath[] = "menu/jp/PartyState.arc";
static const char* sPartyStateArcPathPtr = sPartyStateArcPath;
// name-guess: length of the experience gauge at the start of each fifth.
static const CPartyStateFiveFloats sExpGaugeSteps = { { 0.0f, 17.0f, 34.0f, 51.0f, 68.0f } };

// The layout is loaded later.
CPartyState::CPartyState()
    : mFileHandle(nullptr), mArcResAcc(nullptr), mLayout(nullptr),
      mAnimIn(nullptr), mAnimInfoIn(nullptr),
      mPanelActive(0), mPanelState(STATE_CLOSED), mIsLoaded(false), mIsPartyIdle(true), mCur22(nullptr) {
    mPartySelectIndex = 0;
    mPickedIndex = -1;
    mEquipRequested = false;
    mIsPartyChanged = false;
}

CPartyState::~CPartyState() {
}

// Start the async read of the party-state layout arc. The alloc region is
// picked by file size: MEM1 when small, the common-archive MEM2 region for
// mid sizes, plain MEM2 otherwise.
void CPartyState::loadLayoutArc() {
    int fileSize = CDeviceFile::getFileSize(sPartyStateArcPathPtr, 1);
    int mem1Max = mtl::MemManager::getMaxAllocSize(mtl::MemManager::getHandleMEM1());
    int mem2Max = mtl::MemManager::getMaxAllocSize(gmScene->getBaseHandle());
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
        refreshPlayTime();
        switch (mPanelState) {
        case STATE_OPENING:
            stepOpenAnim();
            break;
        case STATE_OPENING_MEMBERS:
            finishIntroAnim();
            break;
        case STATE_CLOSING_MEMBERS:
            stepCloseAnim();
            break;
        case STATE_CLOSING:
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
    mPanelActive = 0;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcResAcc);
    mCur22.cleanup();
    mMemRegion.deleteRegion();
}

bool CPartyState::isLoaded() { return mIsLoaded; }

bool CPartyState::isPartyIdle() { return mIsPartyIdle; }

bool CPartyState::isPartyChanged() { return mIsPartyChanged; }

// Opens the page.
void CPartyState::open() {
    if (mPanelState != STATE_CLOSED)
        return;
    mPanelState = STATE_OPENING;
    mIsPartyIdle = false;
    mEquipRequested = false;
    refreshMembers();
}

// Closes the page, with the cancel sound unless the equipment screen follows.
void CPartyState::startClose() {
    if (mPanelState == STATE_OPEN) {
        mPanelState = STATE_CLOSING_MEMBERS;
        mIsPartyIdle = false;
        mCur22.HighlightPane(0xff);
        if (!mEquipRequested) {
            playUISound(6);
        }
    }
}

// The first three members stand side by side, the others below each other. Up and down move among the others.
void CPartyState::moveUp() {
    u8 memberCount = getPartyCount();
    s8 s = mPartySelectIndex;
    u8 next = memberCount - 1;
    if ((s - 4) > 2u) {
        if (s == 3) {
            mPartySelectIndex = next;
        }
    } else {
        mPartySelectIndex = mPartySelectIndex - 1;
    }
    refreshCursor();
    playUISound(1);
}

// After the last member comes the first one of the reserve.
void CPartyState::moveDown() {
    u8 memberCount = getPartyCount();
    s8 s = mPartySelectIndex;
    u8 next = memberCount - 1;
    if ((s - 3) <= 3u) {
        if (s < next) {
            mPartySelectIndex = mPartySelectIndex + 1;
        } else {
            mPartySelectIndex = 3;
        }
    }
    refreshCursor();
    playUISound(1);
}

// Left: 0, 1, reserve, 2 and back to 0, as far as there are members.
void CPartyState::moveLeft() {
    u8 memberCount = getPartyCount();
    s8 s = mPartySelectIndex;
    u8 next = memberCount - 1;
    if ((s - 3) > 3u) {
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

// Right: the way of moveLeft back.
void CPartyState::moveRight() {
    u8 memberCount = getPartyCount();
    s8 s = mPartySelectIndex;
    u8 next = memberCount - 1;
    if ((s - 3) > 3u) {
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

// Button A: asks for the equipment screen. With a picked member it swaps the two as pickMember does, or lets go of it
// when the cursor is still on it.
void CPartyState::decideMember() {
    if ((s8)mPickedIndex < 0) {
        mEquipRequested = true;
        mPickedIndex = -1;
        refreshCursor();
        playUISound(3);
        return;
    }
    if ((s8)mPickedIndex != (s8)mPartySelectIndex) {
        if ((s8)mPartySelectIndex == 0) {
            cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPickedIndex));
            if (data->mParam.mNamed == 1) {
                playUISound(5);
                return;
            }
        } else if ((s8)mPickedIndex == 0) {
            cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartySelectIndex));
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
    mPickedIndex = -1;
    refreshCursor();
    playUISound(6);
}

bool CPartyState::isMemberPicked() {
    return mPickedIndex >= 0;
}

void CPartyState::dropMember() {
    mPickedIndex = -1;
    refreshCursor();
    playUISound(6);
}

u8 CPartyState::getPickState() {
    if (mPickedIndex < 0) return 0;
    s8 b = mPartySelectIndex;
    if (mPickedIndex != b) return 1;
    return 2;
}

bool CPartyState::isEquipRequested() { return mEquipRequested; }

int CPartyState::getPartySelectIndex() { return mPartySelectIndex; }

// Button Y: picks the selected member up, or swaps it with the one picked up before.
void CPartyState::pickMember() {
    if ((s8)mPickedIndex < 0) {
        mPickedIndex = mPartySelectIndex;
        refreshCursor();
        playUISound(2);
        return;
    }
    if ((s8)mPickedIndex != (s8)mPartySelectIndex) {
        if ((s8)mPartySelectIndex == 0) {
            cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPickedIndex));
            if (data->mParam.mNamed == 1) {
                playUISound(5);
                return;
            }
        } else if ((s8)mPickedIndex == 0) {
            cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartySelectIndex));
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
    mPickedIndex = -1;
    refreshCursor();
    playUISound(6);
}

// When the page has come in, starts the animation of the members.
void CPartyState::stepOpenAnim() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mLayout->SetAnimationEnable(mAnimIn, false);
        mLayout->SetAnimationEnable(mAnimInfoIn, true);
        mPanelState = STATE_OPENING_MEMBERS;
    }
}

// When the members have come in, shows the cursor.
void CPartyState::finishIntroAnim() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mPanelState = STATE_OPEN;
        mIsPartyIdle = true;
        mCur22.SetVisible(1);
        refreshCursor();
    }
}

// When the members have gone out, starts the way out of the page.
void CPartyState::stepCloseAnim() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mLayout->SetAnimationEnable(mAnimInfoIn, false);
        mLayout->SetAnimationEnable(mAnimIn, true);
        mPanelState = STATE_CLOSING;
    }
}

// The page is closed.
void CPartyState::finishClose() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIsPartyIdle = true;
        mPanelState = STATE_CLOSED;
        mCur22.HighlightPane(0xFF);
    }
}

// Fills the page once the layout is loaded.
void CPartyState::refreshPanel() {
    if (mLayout != nullptr) {
        updatePartyList(0);
        refreshMembers();
        mIsLoaded = true;
        mPanelActive = 1;
        mPartySelectIndex = 0;
    }
}

// Puts the cursor on the selected member, and its second frame on the one picked up.
void CPartyState::refreshCursor() {
    char buf[0x28];
    sprintf(buf, "nul_pc%02d", mSlotPanes[(s8)mPartySelectIndex]);
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::math::VEC3 cursorPos = AccumPaneWorldPos(pane);
    if ((s8)mPartySelectIndex < 3) {
        mCur22.PlacePaneByIndex(&cursorPos, 2);
        mCur22.HighlightPane(2);
    } else {
        mCur22.PlacePaneByIndex(&cursorPos, 3);
        mCur22.HighlightPane(3);
    }
    if (mPickedIndex >= 0) {
        sprintf(buf, "nul_pc%02d", mSlotPanes[mPickedIndex]);
        nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName(buf, true);
        nw4r::math::VEC3 slotPos = AccumPaneWorldPos(pane2);
        cursorPos = slotPos;
        if (mPickedIndex < 3) {
            mCur22.PlacePaneByIndex(&cursorPos, 0);
            mCur22.ShowPane(0, 1);
        } else {
            mCur22.PlacePaneByIndex(&cursorPos, 1);
            mCur22.ShowPane(1, 1);
        }
    }
}

// Shows name, level, experience, HP and face of the three front members and the four in reserve.
void CPartyState::refreshMembers() {
    u8 frontPanes[3] = {1, 2, 3};
    u8 reservePanes[4] = {4, 5, 6, 7};
    memset(mSlotPanes, 0, 7);
    mSlotWriteCount = 0;
    u8 emptyPanes[7] = {0};
    u8 emptyCount = 0;

    u8 count = getPartyCount();
    for (u8 i = 0; i < 3; i++) {
        if (i >= count) {
            emptyPanes[emptyCount++] = frontPanes[i];
        } else {
            mSlotPanes[mSlotWriteCount++] = frontPanes[i];
        }
    }
    s8 emptyReserve = 4 - (count - 3);
    if (emptyReserve < 0) emptyReserve = 0;
    for (u8 i = 0; i < 4; i++) {
        if (i < emptyReserve) {
            emptyPanes[emptyCount++] = reservePanes[i];
        } else {
            mSlotPanes[mSlotWriteCount++] = reservePanes[i];
        }
    }
    for (u8 i = 0; i < emptyCount; i++) {
        mSlotPanes[mSlotWriteCount++] = emptyPanes[i];
    }

    for (u8 i = 0; i < 7; i++) {
        char pcPaneName[0x20];
        sprintf(pcPaneName, "nul_pc%02d", mSlotPanes[i]);
        if (i >= count) {
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(pcPaneName, true);
            pane->SetVisible(false);
            continue;
        }
        u32 member = getPartyPcId(i);
        cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(member);
        cf::CActorParam* s = &data->mParam;
        s32 level = s->getLevel();
        s32 hp = s->getHp();
        s32 maxHp = s->getMaxHp();
        s32 exp = s->getExp();
        s32 levelExp = s->getLevelExp();
        const char* objectName = s->getObjectName();

        char levelText[0x20];
        sprintf(levelText, "%02d", level);
        if (level >= 0x63) {
            exp = 0;
            levelExp = 0;
        }
        if (hp > 0x270f) hp = 0x270f;
        if (maxHp > 0x270f) maxHp = 0x270f;
        sprintf(pcPaneName, "txt_pc%02dvalue700", mSlotPanes[i]);
        LayoutSetTextBoxText(mLayout, pcPaneName, levelText, nullptr);
        sprintf(pcPaneName, "txt_pc%02dvalue703", mSlotPanes[i]);
        setLayoutTextBoxNumber(mLayout, pcPaneName, hp);
        sprintf(pcPaneName, "txt_pc%02dvalue704", mSlotPanes[i]);
        setLayoutTextBoxNumber(mLayout, pcPaneName, maxHp);
        sprintf(pcPaneName, "txt_pc%02dpara705", mSlotPanes[i]);
        LayoutSetTextBoxFmtValue(mLayout, pcPaneName, objectName, nullptr);
        sprintf(pcPaneName, "pic_gage_skl%02d", mSlotPanes[i]);
        setSkillGauge(member, pcPaneName);
        sprintf(pcPaneName, "pic_gage_exp%02d", mSlotPanes[i]);
        setExpGauge((float)exp, (float)levelExp, member, pcPaneName);

        if (i >= 3) {
            u16 id = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", member);
            char* name = MakeTplNameSysFile(id);
            TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
            if (tex != nullptr) {
                sprintf(pcPaneName, "pic_face%02d", mSlotPanes[i]);
                PaneSetTexPaletteByName(mLayout, pcPaneName, tex);
            }
        } else {
            cf::CtrlObjectParamEntry* entry = cf::CtrlObjectParamWork::getCharEntry(member);
            sprintf(pcPaneName, "nul_sklcat%02d", i + 1);
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(pcPaneName, true);
            if (entry->mParam.mNamed == 1 || isSkillLocked()) {
                pane->SetVisible(false);
            } else {
                pane->SetVisible(true);
                sprintf(pcPaneName, "mf20_skl01_pc%02dcat%02d.tpl", member, entry->mStatusTable.mActiveSlot + 1);
                TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, pcPaneName, nullptr));
                if (tex != nullptr) {
                    sprintf(pcPaneName, "pic_sklcat%02d", i + 1);
                    PaneSetTexPaletteByName(mLayout, pcPaneName, tex);
                }
            }
        }
    }

    u8 count2 = getPartyNpcCount();
    for (u8 k = 0; k < 3; k++) {
        if (k >= count2) {
            char guestPaneName[0x20];
            sprintf(guestPaneName, "pic_guest%02d_bs", k + 1);
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(guestPaneName, true);
            pane->SetVisible(false);
            continue;
        }
        u8 npcId = getPartyNpcId(k);
        if (npcId == 0) continue;
        u16 id = BdatGetU16Direct(::cf::CfBdat::spFldNpcListFileData, "rlt_texture", npcId);
        char* name = MakeTplNameSysFile(id);
        TPLPalette* tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
        if (tex != nullptr) {
            char facePaneName[0x20];
            sprintf(facePaneName, "pic_guest%02d_face", k + 1);
            PaneSetTexPaletteByName(mLayout, facePaneName, tex);
        }
    }
}

// Swaps the selected member with the one picked up.
void CPartyState::swapMembers() {
    cf::CtrlObjectParamSlots* party = cf::CtrlObjectParamWork::getSlots();
    u8 slotA = (u8)getPartyPcId(mPickedIndex);
    party->swapMembers(slotA, getPartyPcId(mPartySelectIndex));
    updatePartyList(0);
    cf::CfGameManager::changeLeader(getPartyPcId(0), 0);
    refreshMembers();
    mPickedIndex = -1;
    mIsPartyChanged = true;
}

// Shows the play time, up to 999 hours.
void CPartyState::refreshPlayTime() {
    u32 raw = getPlayTime();
    u32 hours = raw >> 12;
    char buf[8];
    if (hours > 99) {
        sprintf(buf, "%02d", (hours > 999) ? 999 : hours);
    } else {
        sprintf(buf, "%02d", (hours > 99) ? 99 : hours);
    }
    LayoutSetTextBoxText(mLayout, "txt_othval02", buf, nullptr);
    CfPlayTime time;
    time.raw = raw;
    sprintf(buf, "%02d", (hours > 999) ? 59 : time.minutes);
    LayoutSetTextBoxText(mLayout, "txt_othval03", buf, nullptr);
}

// Length of the skill gauge of a member: its skill points as a share of the cost of the next skill.
void CPartyState::setSkillGauge(u16 memberIdx, const char* paneName) {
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
    float ratio = valid ? fCur / fRequired : 0.0f;
    if (ratio > 1.0f) {
        ratio = 1.0f;
    }
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(paneName, true);
    if (pane != nullptr) {
        float width = 82.0f * ratio;
        nw4r::lyt::Size paneSize = pane->GetSize();
        paneSize.width = width;
        pane->SetSize(paneSize);
    }
}

// Length of the experience gauge, which has five parts with gaps: `value` of `max`.
void CPartyState::setExpGauge(float value, float max, u32 member, const char* name) {
    bool valid = false;
    if (value && max) {
        valid = true;
    }
    float ratio = valid ? value / max : 0.0f;
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
    if (pane != nullptr) {
        u8 idx = 10.0f * ratio * 0.5f;
        CPartyStateFiveFloats table = sExpGaugeSteps;
        float width = 14.0f * ratio + table.f[idx];
        nw4r::lyt::Size paneSize = pane->GetSize();
        paneSize.width = width;
        pane->SetSize(paneSize);
    }
}

// The archive builds the page.
bool CPartyState::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mtl::ALLOC_HANDLE mem2 = mtl::MemManager::getHandleMEM2();
            mMemRegion.createRegion(mem2, 0x18000, "CPartyState", 1);
        CLayoutRegionScope memHost(&mMemRegion);

        u8* fileData = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(fileData, "arc");
        buildLayout(&mLayout, mArcResAcc, "mf02_pt00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimIn, mArcResAcc, "mf02_pt00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimInfoIn, mArcResAcc, "mf02_pt00_info_in.brlan");

        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* font = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(rootPane, font->getFont());

        nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
        if (battleFont02 != nullptr) {
            setLayoutTextBoxFont(mLayout, "txt_othval02", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_othval03", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_othunit02", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_othval01", battleFont02);
            for (u8 i = 1; i <= 7; i++) {
                char paneName[0x20];
                sprintf(paneName, "txt_pc%02dpara704", i);
                setLayoutTextBoxFont(mLayout, paneName, battleFont02);
                sprintf(paneName, "txt_pc%02dvalue700", i);
                setLayoutTextBoxFont(mLayout, paneName, CUICfManager::getBattleFont03());
                sprintf(paneName, "txt_pc%02dpara700", i);
                setLayoutTextBoxFont(mLayout, paneName, CUICfManager::getBattleFont03());
                sprintf(paneName, "txt_pc%02dvalue703", i);
                setLayoutTextBoxFont(mLayout, paneName, battleFont02);
                sprintf(paneName, "txt_pc%02dvalue704", i);
                setLayoutTextBoxFont(mLayout, paneName, battleFont02);
            }
        }
        mLayout->SetAnimationEnable(mAnimInfoIn, false);
        mLayout->SetAnimationEnable(mAnimIn, true);
        mLayout->Animate(0);

        char* firstLabel = BdatGetStrByTableKey("MNU_party", "name", 2);
        char* secondLabel = BdatGetStrByTableKey("MNU_party", "name", 3);
        char* thirdLabel = BdatGetStrByTableKey("MNU_party", "name", 4);
        BdatGetStrByTableKey("MNU_party", "name", 5);
        for (u8 i = 1; i <= 7; i++) {
            char paneName[0x20];
            sprintf(paneName, "txt_pc%02dpara700", i);
            LayoutSetTextBoxFmtValue(mLayout, paneName, firstLabel, nullptr);
            sprintf(paneName, "txt_pc%02dpara703", i);
            LayoutSetTextBoxFmtValue(mLayout, paneName, secondLabel, nullptr);
            sprintf(paneName, "txt_pc%02dpara704", i);
            LayoutSetTextBoxFmtValue(mLayout, paneName, thirdLabel, nullptr);
        }
        refreshPlayTime();
        char* moneyUnit = BdatGetStrByTableKey("MNU_party", "name", 8);
        char moneyText[0x20];
        sprintf(moneyText, "%d%s", CItemBlock::getMoney(), moneyUnit);
        LayoutSetTextBoxText(mLayout, "txt_othval01", moneyText, nullptr);
        char* otherUnit = BdatGetStrByTableKey("MNU_party", "name", 9);
        LayoutSetTextBoxFmtValue(mLayout, "txt_othunit02", otherUnit, nullptr);

        mCur22 = CCur22(mArcResAcc);
        mCur22.initLayout();

        refreshPanel();
        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
