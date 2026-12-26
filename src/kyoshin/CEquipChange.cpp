#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CEquipChange.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include <nw4r/ut/ut_PackedFont.h>
// Out-of-line CCur copy (weak CBaseCur-family operator=, deduped into CMenuShopSell).
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/util/MemManager.hpp"
#include <stdio.h>
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/CUICfManager.hpp"

// The slots of the equipment: SLOT_HEAD to SLOT_WEAPON.
typedef cf::CtrlObjectParamEquipStats EquipSlots;

// TEV colours of txt_numNN: its own, a gem slot, a slot with a fixed gem. name-guess
CColorS10 sEquipNumberBlack(0);
CColorS10 sEquipNumberWhite(0);
CColorS10 sEquipGemSlotMarkBlack(0x12, 0xa3, 0xe7, 0);
CColorS10 sEquipGemSlotMarkWhite(0xff, 0xff, 0xff, 0);
CColorS10 sEquipFixedGemMarkBlack(0xb3, 0x9, 0xc0, 0);
CColorS10 sEquipFixedGemMarkWhite(0xff, 0xff, 0xff, 0);
nw4r::lyt::ArcResourceAccessor* sEquipChangeAccessor;

CEquipChange::CEquipChange()
    : mArcFile(nullptr), mIconFile(nullptr), mArcResAcc(nullptr), mIconArcResAcc(nullptr), mpLayout(nullptr), mAnimIn(nullptr), mAnimInfoIn(nullptr),
      mAnimBoxIn(nullptr), mLoaded(0), mState(EQUIP_CHANGE_STATE_CLOSED), mReady(false), mIdle(true), mCursor(CURSOR_WEAPON), mPartyIndex(0),
      mItemBoxInfo(0, 0) {
    mItemBoxInfo = CItemBoxInfo(CItemBoxInfo::KIND_EQUIP, 0);
    mEquipItemBox = CEquipItemBox();
}

CEquipChange::~CEquipChange() {}

// Loads the two archives and the files of the two item windows.
void CEquipChange::LoadFiles() {
    mArcFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                                "menu/jp/EquipChange.arc", this, 0, 0);
    CDeviceFile::setHandleTailAlloc(mArcFile);
    mIconFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                                "menu/jp/tpl/CrystalIcon.arc", this, 0, 0);
    CDeviceFile::setHandleTailAlloc(mIconFile);
    mItemBoxInfo.LoadFiles();
    mEquipItemBox.load();
}

// Steps the state of the page, its cursors and its windows.
void CEquipChange::Update() {
    if (mLoaded == 0)
        return;
    switch (mState) {
    case EQUIP_CHANGE_STATE_IN: StepIn(); break;
    case EQUIP_CHANGE_STATE_INFO_IN: StepInfoIn(); break;
    case EQUIP_CHANGE_STATE_INFO_OUT: StepInfoOut(); break;
    case EQUIP_CHANGE_STATE_OUT: StepOut(); break;
    case EQUIP_CHANGE_STATE_BOX_IN: StepBoxIn(); break;
    case EQUIP_CHANGE_STATE_BOX_OPENING: StepBoxOpening(); break;
    case EQUIP_CHANGE_STATE_BOX_CLOSING: StepBoxClosing(); break;
    case EQUIP_CHANGE_STATE_BOX_OUT: StepBoxOut(); break;
    default:
        break;
    }
    mpLayout->Animate(0);
    mCur14.Update();
    mCur15.Update();
    mSubCur.Update();
    mItemBoxInfo.UpdateAnims();
    mEquipItemBox.update();
}

// Draws the page, its cursors while the member cursor is hidden, and the windows.
void CEquipChange::Draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLoaded == 0)
        return;
    drawLayout(mpLayout, drawInfo, 0, 1);
    if (!mSubCur.BothSubPanesOn()) {
        mCur14.DrawLayout(drawInfo);
        mCur15.DrawLayout(drawInfo);
        mEquipItemBox.mDrawCursor = 1;
    } else {
        mEquipItemBox.mDrawCursor = 0;
    }
    mItemBoxInfo.DrawLayout(drawInfo);
    mSubCur.DrawLayout(drawInfo);
    mEquipItemBox.draw(drawInfo);
}

// Unloads everything.
void CEquipChange::UnloadFiles() {
    closeFileHandle(&mArcFile);
    closeFileHandle(&mIconFile);
    mLoaded = 0;
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
    sEquipChangeAccessor = nullptr;
    releaseArcResourceAccessor(mArcResAcc);
    releaseArcResourceAccessor(mIconArcResAcc);
    mMemRegion.deleteRegion();
    mCur14.cleanup();
    mCur15.cleanup();
    mSubCur.cleanup();
    mItemBoxInfo.UnloadFiles();
    mEquipItemBox.unload();
}

// Whether everything is loaded.
bool CEquipChange::IsReady() {
    if (mItemBoxInfo.IsReady() == 0)
        return false;
    if (mEquipItemBox.isReady())
        return mReady;
    return false;
}

bool CEquipChange::IsIdle() { return mIdle; }

bool CEquipChange::IsItemBoxOpen() { return mEquipItemBox.isOpen(); }

// Whether the sort menu, a question or the gem slots have the input.
bool CEquipChange::IsMenuOrSlotSelectOpen() {
    return mEquipItemBox.isMenuOpen() || mEquipItemBox.isInSlotSelect();
}

// Whether the item box is open for a gem slot.
bool CEquipChange::IsGemBoxOpen() {
    if (mEquipItemBox.isOpen() && (u8)GetCursorKind() == ITEM_KIND_GEM)
        return true;
    return false;
}

bool CEquipChange::IsMenuBusy() { return mEquipItemBox.isMenuOpen(); }

// Whether the member cursor or a message window is up.
bool CEquipChange::IsBusy() {
    if (mSubCur.BothSubPanesOn())
        return true;
    return mEquipItemBox.isSysWinOpen();
}

// Opens the page.
void CEquipChange::Open() {
    if (mState == EQUIP_CHANGE_STATE_CLOSED) {
        mState = EQUIP_CHANGE_STATE_IN;
        mIdle = false;
        mItemBoxInfo.Open();
        mItemBoxInfo.ShowPanes((u8)GetCursorKind());
        u8 partyIndex = mPartyIndex;
        u32 cursorKind = (u32)GetCursorKind();
        u32 cursorSlot = (u32)GetCursorGemSlot();
        CItemData* item = GetCursorItem();
        u16 packed = (u16)(((cursorKind & 0xF) << 4) | (cursorSlot & 0xF));
        packed = (u16)(packed | ((u32)partyIndex << 8));
        mItemBoxInfo.SetItem(packed, item, 1);
        playUISound(0x6d);
    }
}

// Closes the page.
void CEquipChange::Close() {
    if ((s32)mState == EQUIP_CHANGE_STATE_OPEN) {
        mState = EQUIP_CHANGE_STATE_INFO_OUT;
        mIdle = false;
        mCur14.SetVisible(0);
        mCur15.SetVisible(0);
        mSubCur.SetVisible(0);
        mItemBoxInfo.Close();
        mpLayout->SetAnimationEnable(mAnimInfoIn, 0);
        mpLayout->SetAnimationEnable(mAnimBoxIn, 0);
        mpLayout->SetAnimationEnable(mAnimIn, 1);
        playUISound(6);
    }
}

// Moves the cursor back, past gem slots the equipment does not have, or moves the cursor of the item box.
void CEquipChange::CursorUp() {
    if (mEquipItemBox.isOpen()) {
        if (mEquipItemBox.isIdle())
            mEquipItemBox.cursorUp();
        return;
    }
    u8 v = (u8)(mCursor - 1);
    mCursor = (s8)v;
    if ((s8)v < 0)
        mCursor = CURSOR_LEGG_GEM;
    u8 idx = (u8)GetCursorGemSlot();
    if (idx != 0 && mSlotMarks[-1 + idx] == GEM_MARK_NONE) {
        mCursor = (s8)(mCursor - 1);
        while (true) {
            if (mCursor < 0)
                mCursor = CURSOR_LEGG_GEM;
            idx = (u8)GetCursorGemSlot();
            if (idx == 0)
                break;
            if (mSlotMarks[-1 + idx] != GEM_MARK_NONE)
                break;
            mCursor = (s8)(mCursor - 1);
        }
    }
    RefreshCursorPos();
    u8 partyIndex = mPartyIndex;
    u32 cursorKind = (u32)GetCursorKind();
    u32 cursorSlot = (u32)GetCursorGemSlot();
    CItemData* item = GetCursorItem();
    u16 packed = (u16)(((cursorKind & 0xF) << 4) | (cursorSlot & 0xF));
    packed = (u16)(packed | ((u32)partyIndex << 8));
    mItemBoxInfo.SetItem(packed, item, 1);
    int kind = GetCursorKind();
    mItemBoxInfo.ShowPanes((u8)kind);
    playUISound(1);
}

// Moves the cursor on, past gem slots the equipment does not have, or moves the cursor of the item box.
void CEquipChange::CursorDown() {
    if (mEquipItemBox.isOpen()) {
        if (mEquipItemBox.isIdle())
            mEquipItemBox.cursorDown();
        return;
    }
    u8 v = (u8)(mCursor + 1);
    mCursor = (s8)v;
    if ((s8)v > CURSOR_LEGG_GEM)
        mCursor = CURSOR_WEAPON;
    u8 idx = (u8)GetCursorGemSlot();
    if (idx != 0 && mSlotMarks[-1 + idx] == GEM_MARK_NONE) {
        mCursor = (s8)(mCursor + 1);
        while (true) {
            if (mCursor > CURSOR_LEGG_GEM)
                mCursor = CURSOR_WEAPON;
            idx = (u8)GetCursorGemSlot();
            if (idx == 0)
                break;
            if (mSlotMarks[-1 + idx] != GEM_MARK_NONE)
                break;
            mCursor = (s8)(mCursor + 1);
        }
    }
    RefreshCursorPos();
    u8 partyIndex = mPartyIndex;
    u32 cursorKind = (u32)GetCursorKind();
    u32 cursorSlot = (u32)GetCursorGemSlot();
    CItemData* item = GetCursorItem();
    u16 packed = (u16)(((cursorKind & 0xF) << 4) | (cursorSlot & 0xF));
    packed = (u16)(packed | ((u32)partyIndex << 8));
    mItemBoxInfo.SetItem(packed, item, 1);
    int kind = GetCursorKind();
    mItemBoxInfo.ShowPanes((u8)kind);
    playUISound(1);
}

// Moves the cursor to the piece of equipment before, or that of the item box to the left.
void CEquipChange::CursorLeft() {
    if (mEquipItemBox.isOpen()) {
        if (mEquipItemBox.isIdle())
            mEquipItemBox.cursorLeft();
        return;
    }
    getPartyCount();
    switch (mCursor) {
    case CURSOR_WEAPON: mCursor = CURSOR_LEGG; break;
    case CURSOR_WEAPON_GEM_1: mCursor = CURSOR_WEAPON; break;
    case CURSOR_WEAPON_GEM_2: mCursor = CURSOR_WEAPON; break;
    case CURSOR_WEAPON_GEM_3: mCursor = CURSOR_WEAPON; break;
    case CURSOR_HEAD: mCursor = CURSOR_WEAPON; break;
    case CURSOR_HEAD_GEM: mCursor = CURSOR_HEAD; break;
    case CURSOR_BODY: mCursor = CURSOR_HEAD; break;
    case CURSOR_BODY_GEM: mCursor = CURSOR_BODY; break;
    case CURSOR_ARM: mCursor = CURSOR_BODY; break;
    case CURSOR_ARM_GEM: mCursor = CURSOR_ARM; break;
    case CURSOR_WAIST: mCursor = CURSOR_ARM; break;
    case CURSOR_WAIST_GEM: mCursor = CURSOR_WAIST; break;
    case CURSOR_LEGG: mCursor = CURSOR_WAIST; break;
    case CURSOR_LEGG_GEM: mCursor = CURSOR_LEGG; break;
    }
    RefreshCursorPos();
    u8 partyIndex = mPartyIndex;
    u32 cursorKind = (u32)GetCursorKind();
    u32 cursorSlot = (u32)GetCursorGemSlot();
    CItemData* item = GetCursorItem();
    u16 packed = (u16)(((cursorKind & 0xF) << 4) | (cursorSlot & 0xF));
    packed = (u16)(packed | ((u32)partyIndex << 8));
    mItemBoxInfo.SetItem(packed, item, 1);
    int kind = GetCursorKind();
    mItemBoxInfo.ShowPanes((u8)kind);
    playUISound(1);
}

void CEquipChange::CursorRight() {
    if (mEquipItemBox.isOpen()) {
        if (mEquipItemBox.isIdle())
            mEquipItemBox.cursorRight();
        return;
    }
    getPartyCount();
    switch (mCursor) {
    case CURSOR_WEAPON: mCursor = CURSOR_HEAD; break;
    case CURSOR_WEAPON_GEM_1: mCursor = CURSOR_HEAD; break;
    case CURSOR_WEAPON_GEM_2: mCursor = CURSOR_HEAD; break;
    case CURSOR_WEAPON_GEM_3: mCursor = CURSOR_HEAD; break;
    case CURSOR_HEAD: mCursor = CURSOR_BODY; break;
    case CURSOR_HEAD_GEM: mCursor = CURSOR_BODY; break;
    case CURSOR_BODY: mCursor = CURSOR_ARM; break;
    case CURSOR_BODY_GEM: mCursor = CURSOR_ARM; break;
    case CURSOR_ARM: mCursor = CURSOR_WAIST; break;
    case CURSOR_ARM_GEM: mCursor = CURSOR_WAIST; break;
    case CURSOR_WAIST: mCursor = CURSOR_LEGG; break;
    case CURSOR_WAIST_GEM: mCursor = CURSOR_LEGG; break;
    case CURSOR_LEGG: mCursor = CURSOR_WEAPON; break;
    case CURSOR_LEGG_GEM: mCursor = CURSOR_WEAPON; break;
    }
    RefreshCursorPos();
    u8 partyIndex = mPartyIndex;
    u32 cursorKind = (u32)GetCursorKind();
    u32 cursorSlot = (u32)GetCursorGemSlot();
    CItemData* item = GetCursorItem();
    u16 packed = (u16)(((cursorKind & 0xF) << 4) | (cursorSlot & 0xF));
    packed = (u16)(packed | ((u32)partyIndex << 8));
    mItemBoxInfo.SetItem(packed, item, 1);
    int kind = GetCursorKind();
    mItemBoxInfo.ShowPanes((u8)kind);
    playUISound(1);
}

void CEquipChange::ToggleSortMenu() {
    if (mEquipItemBox.isOpen() && mEquipItemBox.isIdle())
        mEquipItemBox.toggleSortMenu();
}

// Back button in the item box: closes what is open on top of it, or the box itself.
void CEquipChange::Cancel() {
    if (!mEquipItemBox.isOpen())
        return;
    if (!mEquipItemBox.isIdle())
        return;
    if (mEquipItemBox.isCovered()) {
        mEquipItemBox.cancel(0);
    } else {
        mEquipItemBox.close();
        mState = EQUIP_CHANGE_STATE_BOX_CLOSING;
        mIdle = false;
    }
}

// Confirm button: puts on the item chosen in the item box, or opens the item box for the place under the cursor. A
// gem slot must exist and be free to use.
void CEquipChange::ConfirmSelect() {
    if (mEquipItemBox.isOpen()) {
        if (!mEquipItemBox.isIdle())
            return;
        if (mEquipItemBox.isInSlotSelect()) {
            mEquipItemBox.closeMessage();
            return;
        }
        if (!mEquipItemBox.canConfirm()) {
            playUISound(5);
            return;
        }
        mEquipItemBox.confirm();
        RefreshEquipment();
        u8 partyIndex = mPartyIndex;
        int cursorKind = GetCursorKind();
        int cursorSlot = GetCursorGemSlot();
        CItemData* item = GetCursorItem();
        u16 packed = (u16)(((cursorKind & 0xF) << 4) | (cursorSlot & 0xF));
        packed = (u16)(packed | ((u32)partyIndex << 8));
        mEquipItemBox.refreshGrid(packed, item);
        ShowMember(mPartyIndex);
        return;
    }
    cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
    if (data->mParam.mNamed == 1) {
        if ((u8)GetCursorKind() == ITEM_KIND_GEM)
            return;
        playUISound(5);
        return;
    }
    if ((u8)GetCursorKind() == ITEM_KIND_GEM) {
        if (mSlotMarks[-1 + (u8)GetCursorGemSlot()] == GEM_MARK_NONE)
            return;
        if ((u8)mSlotMarks[-1 + (u8)GetCursorGemSlot()] == GEM_MARK_FIXED)
            return;
    }
    mpLayout->SetAnimationEnable(mAnimInfoIn, 0);
    mpLayout->SetAnimationEnable(mAnimIn, 0);
    mpLayout->SetAnimationEnable(mAnimBoxIn, 1);
    mState = EQUIP_CHANGE_STATE_BOX_IN;
    mIdle = false;
    mCur14.SetVisible(0);
    mCur15.SetVisible(0);
    playUISound(3);
}

// Shows another party member. When the gem slot under the cursor does not exist for it, the cursor moves on.
void CEquipChange::ShowMember(u8 member) {
    s16 ids[5];
    int idx;
    mPartyIndex = member;
    nw4r::math::VEC3 buf = mItemBoxInfo.GetMemberPos(member);
    mSubCur.setRootPaneTranslate(&buf);
    mSubCur.SetActive();
    RefreshEquipment();
    mItemBoxInfo.ShowPanes((u8)GetCursorKind());
    u8 partyIndex = mPartyIndex;
    int cursorKind = GetCursorKind();
    int cursorSlot = GetCursorGemSlot();
    if ((u8)cursorKind == ITEM_KIND_GEM) {
        int flag = 0;
        cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
        CItemData* item;
        if ((u8)cursorSlot <= 3) {
            s16 id = obj->equip.items[EquipSlots::SLOT_WEAPON];
            if (id != -1) {
                item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, id);
                if (item != nullptr && item->mBits != 0) {
                    u8 slotNum = (u8)item->getImpl()->getSlotNum(item);
                    if (slotNum >= (u8)cursorSlot)
                        flag = 1;
                    else
                        mCursor = slotNum;
                } else {
                    mCursor = CURSOR_WEAPON;
                }
            } else {
                mCursor = CURSOR_WEAPON;
            }
        } else {
            idx = (u8)cursorSlot - 4;
            ids[0] = obj->equip.items[EquipSlots::SLOT_HEAD];
            ids[1] = obj->equip.items[EquipSlots::SLOT_BODY];
            ids[2] = obj->equip.items[EquipSlots::SLOT_ARM];
            ids[3] = obj->equip.items[EquipSlots::SLOT_WAIST];
            ids[4] = obj->equip.items[EquipSlots::SLOT_LEGG];
            u8 kinds[5] = { ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG };
            s16 id = ids[idx];
            if (id != -1) {
                CItemData* item = CItemBlock::getKindItem(kinds[idx], id);
                if (item != nullptr && item->mBits != 0) {
                    if ((u8)item->getImpl()->getSlotNum(item) != 0)
                        flag = 1;
                }
            }
            if (flag == 0)
                mCursor = (s8)(idx * 2 + CURSOR_HEAD);
        }
        if (flag == 0) {
            RefreshEquipment();
            mItemBoxInfo.ShowPanes((u8)GetCursorKind());
            RefreshCursorPos();
            partyIndex = mPartyIndex;
            cursorKind = GetCursorKind();
            cursorSlot = GetCursorGemSlot();
        }
    }
    u16 packed = (u16)(((cursorKind & 0xF) << 4) | (cursorSlot & 0xF));
    packed = (u16)(packed | ((u32)partyIndex << 8));
    mItemBoxInfo.SetItem(packed, GetCursorItem(), 1);
    if (mEquipItemBox.isOpen())
        mEquipItemBox.setTarget(packed, nullptr, 1);
}

// The ItemKind of the place under the cursor; every gem slot is ITEM_KIND_GEM.
int CEquipChange::GetCursorKind() {
    if (mCursor == CURSOR_WEAPON)
        return ITEM_KIND_WEAPON;
    if (mCursor == CURSOR_HEAD)
        return ITEM_KIND_HEAD;
    if (mCursor == CURSOR_BODY)
        return ITEM_KIND_BODY;
    if (mCursor == CURSOR_ARM)
        return ITEM_KIND_ARM;
    if (mCursor == CURSOR_WAIST)
        return ITEM_KIND_WAIST;
    if (mCursor == CURSOR_LEGG)
        return ITEM_KIND_LEGG;
    return ITEM_KIND_GEM;
}

// The GemSlot under the cursor, GEM_SLOT_NONE on a piece of equipment.
int CEquipChange::GetCursorGemSlot() {
    switch (mCursor) {
    case CURSOR_WEAPON_GEM_1: return GEM_SLOT_WEAPON_1;
    case CURSOR_WEAPON_GEM_2: return GEM_SLOT_WEAPON_2;
    case CURSOR_WEAPON_GEM_3: return GEM_SLOT_WEAPON_3;
    case CURSOR_HEAD_GEM: return GEM_SLOT_HEAD;
    case CURSOR_BODY_GEM: return GEM_SLOT_BODY;
    case CURSOR_ARM_GEM: return GEM_SLOT_ARM;
    case CURSOR_WAIST_GEM: return GEM_SLOT_WAIST;
    case CURSOR_LEGG_GEM: return GEM_SLOT_LEGG;
    default: return GEM_SLOT_NONE;
    }
}

// Takes off what the cursor is on. Returns a TakeOffResult.
int CEquipChange::TakeOff() {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
    if (obj->mParam.mNamed == 1) {
        if (mCursor == CURSOR_WEAPON || mCursor == CURSOR_HEAD || mCursor == CURSOR_BODY ||
            mCursor == CURSOR_ARM || mCursor == CURSOR_WAIST || mCursor == CURSOR_LEGG)
            return TAKE_OFF_NONE;
    }
    if (!mEquipItemBox.isOpen() && mCursor == CURSOR_WEAPON)
        return TAKE_OFF_NONE;
    int kind = GetCursorKind();
    if (mEquipItemBox.isOpen()) {
        if (mEquipItemBox.canTakeOff() == 0)
            return TAKE_OFF_NONE;
        kind = mEquipItemBox.getTabCategory();
    }
    if ((u8)kind != ITEM_KIND_GEM) {
        switch ((u8)kind) {
        case ITEM_KIND_WEAPON: {
            s16 id = obj->equip.items[EquipSlots::SLOT_WEAPON];
            if (id == -1)
                return TAKE_OFF_NONE;
            CItemData* item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, id);
            if (item != nullptr && item->mBits != 0) {
                bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                              item->mWord.mId) == 1;
                if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                    return TAKE_OFF_NONE;
            }
            obj->setEquipSlot5(-1);
            break;
        }
        case ITEM_KIND_HEAD: {
            s16 id = obj->equip.items[EquipSlots::SLOT_HEAD];
            if (id == -1)
                return TAKE_OFF_NONE;
            CItemData* item = CItemBlock::getKindItem(ITEM_KIND_HEAD, id);
            if (item != nullptr && item->mBits != 0) {
                bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                              item->mWord.mId) == 1;
                if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                    return TAKE_OFF_NONE;
            }
            obj->setEquipSlot0(-1);
            break;
        }
        case ITEM_KIND_BODY: {
            s16 id = obj->equip.items[EquipSlots::SLOT_BODY];
            if (id == -1)
                return TAKE_OFF_NONE;
            CItemData* item = CItemBlock::getKindItem(ITEM_KIND_BODY, id);
            if (item != nullptr && item->mBits != 0) {
                bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                              item->mWord.mId) == 1;
                if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                    return TAKE_OFF_NONE;
            }
            obj->setEquipSlot1(-1);
            break;
        }
        case ITEM_KIND_ARM: {
            s16 id = obj->equip.items[EquipSlots::SLOT_ARM];
            if (id == -1)
                return TAKE_OFF_NONE;
            CItemData* item = CItemBlock::getKindItem(ITEM_KIND_ARM, id);
            if (item != nullptr && item->mBits != 0) {
                bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                              item->mWord.mId) == 1;
                if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                    return TAKE_OFF_NONE;
            }
            obj->setEquipSlot2(-1);
            break;
        }
        case ITEM_KIND_WAIST: {
            s16 id = obj->equip.items[EquipSlots::SLOT_WAIST];
            if (id == -1)
                return TAKE_OFF_NONE;
            CItemData* item = CItemBlock::getKindItem(ITEM_KIND_WAIST, id);
            if (item != nullptr && item->mBits != 0) {
                bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                              item->mWord.mId) == 1;
                if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                    return TAKE_OFF_NONE;
            }
            obj->setEquipSlot3(-1);
            break;
        }
        case ITEM_KIND_LEGG: {
            s16 id = obj->equip.items[EquipSlots::SLOT_LEGG];
            if (id == -1)
                return TAKE_OFF_NONE;
            CItemData* item = CItemBlock::getKindItem(ITEM_KIND_LEGG, id);
            if (item != nullptr && item->mBits != 0) {
                bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                              item->mWord.mId) == 1;
                if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                    return TAKE_OFF_NONE;
            }
            obj->setEquipSlot4(-1);
            break;
        }
        default:
            break;
        }
        obj->copyParamToActor();
        if (mPartyIndex < 3) {
            const u32 names[3] = {cf::CfObjEnumList::ENUM_LEADER, cf::CfObjEnumList::ENUM_MEMBER_2,
                                  cf::CfObjEnumList::ENUM_MEMBER_3};
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(names[mPartyIndex], 0);
            if (holder.get()->mObjList.mCount >= 1) {
                cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(0);
                if (slot->object != nullptr) {
                    getCfObjectPc(slot->object)->setupFrame(0);
                }
            }
        }
        playUISound(0x76);
    } else {
        // A gem slot.
        int gemSlot = GetCursorGemSlot();
        if (mEquipItemBox.isOpen())
            gemSlot = mEquipItemBox.findGemSlot();
        u8 slotNumber = (u8)gemSlot;
        u8 mark = mSlotMarks[slotNumber - 1];
        if (mark == GEM_MARK_NONE)
            return TAKE_OFF_NONE;
        if (mark == GEM_MARK_EMPTY)
            return TAKE_OFF_NONE;
        if (mark == GEM_MARK_FIXED) {
            playUISound(5);
            return TAKE_OFF_FIXED_GEM;
        }
        switch (slotNumber) {
        case GEM_SLOT_WEAPON_1: case GEM_SLOT_WEAPON_2: case GEM_SLOT_WEAPON_3:
            kind = ITEM_KIND_WEAPON; break;
        case GEM_SLOT_HEAD: kind = ITEM_KIND_HEAD; break;
        case GEM_SLOT_BODY: kind = ITEM_KIND_BODY; break;
        case GEM_SLOT_ARM: kind = ITEM_KIND_ARM; break;
        case GEM_SLOT_WAIST: kind = ITEM_KIND_WAIST; break;
        case GEM_SLOT_LEGG: kind = ITEM_KIND_LEGG; break;
        }
        int gemIndex;
        if ((u8)gemSlot == GEM_SLOT_WEAPON_2)
            gemIndex = 1;
        else
            gemIndex = (u8)gemSlot == GEM_SLOT_WEAPON_3 ? 2 : 0;
        s16 id = -1;
        switch ((u8)kind) {
        case ITEM_KIND_WEAPON: id = obj->equip.items[EquipSlots::SLOT_WEAPON]; break;
        case ITEM_KIND_HEAD: id = obj->equip.items[EquipSlots::SLOT_HEAD]; break;
        case ITEM_KIND_BODY: id = obj->equip.items[EquipSlots::SLOT_BODY]; break;
        case ITEM_KIND_ARM: id = obj->equip.items[EquipSlots::SLOT_ARM]; break;
        case ITEM_KIND_WAIST: id = obj->equip.items[EquipSlots::SLOT_WAIST]; break;
        case ITEM_KIND_LEGG: id = obj->equip.items[EquipSlots::SLOT_LEGG]; break;
        default: break;
        }
        CItemData* item = CItemBlock::getKindItem((u8)kind, id);
        if (item != nullptr && item->mBits != 0) {
            CItemImpl* inst = item->getImpl();
            inst->setSlotGemId(item, (u8)gemIndex, -1);
        }
        RefreshEquipment();
        mItemBoxInfo.ShowPanes((u8)GetCursorKind());
        u8 partyIndex = mPartyIndex;
        int cursorKind = GetCursorKind();
        int cursorSlot = GetCursorGemSlot();
        u16 packed = (u16)(((cursorKind & 0xF) << 4) | (cursorSlot & 0xF));
        packed = (u16)(packed | ((u32)partyIndex << 8));
        mItemBoxInfo.SetItem(packed, GetCursorItem(), 1);
        if (mEquipItemBox.isOpen())
            mEquipItemBox.setTarget(packed, nullptr, 1);
        playUISound(0x77);
        return TAKE_OFF_GEM;
    }
    return TAKE_OFF_EQUIPMENT;
}

// Whether a piece of equipment was put on since the last call; gems do not count.
int CEquipChange::TakeEquipChanged() {
    int result = mEquipItemBox.takeEquipChanged();
    if ((u8)GetCursorKind() == ITEM_KIND_GEM)
        result = 0;
    return result;
}

void CEquipChange::ShowMemberCursor(bool visible) { mSubCur.ShowTwoSubPanes(visible); }

void CEquipChange::ShowDescription() { mEquipItemBox.showDescription(); }

void CEquipChange::CursorToTabs() { mEquipItemBox.cursorToTabs(); }

// GEM_MARK_FIXED when the gem in the slot under the cursor cannot be taken out, else 0.
int CEquipChange::GetCursorGemMark() {
    if ((u8)GetCursorKind() == ITEM_KIND_GEM) {
        u8 idx = (u8)GetCursorGemSlot();
        if (mSlotMarks[-1 + idx] == GEM_MARK_FIXED)
            return GEM_MARK_FIXED;
    }
    return 0;
}

// Number of the button help.
int CEquipChange::GetHelpRow() {
    if (mSubCur.BothSubPanesOn())
        return 0x2E;
    u8 partyCount = getPartyCount();
    int canChange = partyCount > 1;
    if (mEquipItemBox.isOpen())
        return mEquipItemBox.getHelpRow();
    if ((u8)GetCursorKind() == ITEM_KIND_WEAPON) {
        if (canChange != 0)
            return 0x15;
        return 0x17;
    }
    if (canChange != 0)
        return 0x14;
    return 0x16;
}

// Item number of what the member wears at the cursor or, with the item box open, in the place of its tab; 0 there when
// the selected item is not his, unless isAnyOwner is set.
int CEquipChange::GetEquippedItemNo(u32 isAnyOwner) {
    if (mEquipItemBox.isOpen()) {
        if (isAnyOwner == 0 && !mEquipItemBox.isOwnItem())
            return 0;
        cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
        int tabKind = (u8)mEquipItemBox.getTabCategory();
        CItemData* item;
        switch (tabKind) {
        case ITEM_KIND_WEAPON: item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, obj->equip.items[EquipSlots::SLOT_WEAPON]); break;
        case ITEM_KIND_HEAD: item = CItemBlock::getKindItem(ITEM_KIND_HEAD, obj->equip.items[EquipSlots::SLOT_HEAD]); break;
        case ITEM_KIND_BODY: item = CItemBlock::getKindItem(ITEM_KIND_BODY, obj->equip.items[EquipSlots::SLOT_BODY]); break;
        case ITEM_KIND_ARM: item = CItemBlock::getKindItem(ITEM_KIND_ARM, obj->equip.items[EquipSlots::SLOT_ARM]); break;
        case ITEM_KIND_WAIST: item = CItemBlock::getKindItem(ITEM_KIND_WAIST, obj->equip.items[EquipSlots::SLOT_WAIST]); break;
        case ITEM_KIND_LEGG: item = CItemBlock::getKindItem(ITEM_KIND_LEGG, obj->equip.items[EquipSlots::SLOT_LEGG]); break;
        default: return 0;
        }
        if (item != nullptr && item->mBits != 0)
            return item->mWord.mId;
    } else {
        // The item box is closed: the item under the cursor.
        cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
        CItemData* item;
        switch (mCursor) {
        case CURSOR_WEAPON: item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, obj->equip.items[EquipSlots::SLOT_WEAPON]); break;
        case CURSOR_HEAD: item = CItemBlock::getKindItem(ITEM_KIND_HEAD, obj->equip.items[EquipSlots::SLOT_HEAD]); break;
        case CURSOR_BODY: item = CItemBlock::getKindItem(ITEM_KIND_BODY, obj->equip.items[EquipSlots::SLOT_BODY]); break;
        case CURSOR_ARM: item = CItemBlock::getKindItem(ITEM_KIND_ARM, obj->equip.items[EquipSlots::SLOT_ARM]); break;
        case CURSOR_WAIST: item = CItemBlock::getKindItem(ITEM_KIND_WAIST, obj->equip.items[EquipSlots::SLOT_WAIST]); break;
        case CURSOR_WAIST_GEM: // not CURSOR_LEGG, the place of the legs
            item = CItemBlock::getKindItem(ITEM_KIND_LEGG, obj->equip.items[EquipSlots::SLOT_LEGG]);
            break;
        default: return 0;
        }
        if (item != nullptr && item->mBits != 0)
            return item->mWord.mId;
    }
    return 0;
}

// Whether the worn item cannot be taken off.
bool CEquipChange::IsEquipKept() {
    if (mEquipItemBox.isOpen())
        return mEquipItemBox.mIsEquipKept;
    return false;
}

// The page has come in: now the item window opens.
void CEquipChange::StepIn() {
    if (advanceAnimTransform(mAnimIn, 1.0f) == 0)
        return;
    mpLayout->SetAnimationEnable(mAnimBoxIn, 0);
    mpLayout->SetAnimationEnable(mAnimIn, 0);
    mpLayout->SetAnimationEnable(mAnimInfoIn, 1);
    mState = EQUIP_CHANGE_STATE_INFO_IN;
}

// The item window has come in: input starts.
void CEquipChange::StepInfoIn() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) == 0)
        return;
    mState = EQUIP_CHANGE_STATE_OPEN;
    mIdle = true;
    nw4r::math::VEC3 buf = mItemBoxInfo.GetMemberPos(mPartyIndex);
    mSubCur.setRootPaneTranslate(&buf);
    mSubCur.SetVisible(1);
    RefreshCursorPos();
}

// The item window has gone: now the page goes.
void CEquipChange::StepInfoOut() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) == 0)
        return;
    mpLayout->SetAnimationEnable(mAnimInfoIn, 0);
    mpLayout->SetAnimationEnable(mAnimBoxIn, 0);
    mpLayout->SetAnimationEnable(mAnimIn, 1);
    mState = EQUIP_CHANGE_STATE_OUT;
}

void CEquipChange::StepOut() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIdle = true;
        mState = EQUIP_CHANGE_STATE_CLOSED;
    }
}

// The item box has come in: it opens for the place under the cursor.
void CEquipChange::StepBoxIn() {
    if (advanceAnimTransform(mAnimBoxIn, 1.0f) == 0)
        return;
    u8 partyIndex = mPartyIndex;
    int cursorKind = GetCursorKind();
    int cursorSlot = GetCursorGemSlot();
    mEquipItemBox.setItemBoxInfo(&mItemBoxInfo);
    CItemData* item = GetCursorItem();
    u16 packed = (u16)(((cursorKind & 0xF) << 4) | (cursorSlot & 0xF));
    packed = (u16)(packed | ((u32)partyIndex << 8));
    mEquipItemBox.setTarget(packed, item, 0);
    mEquipItemBox.open();
    mState = EQUIP_CHANGE_STATE_BOX_OPENING;
}

// The item box has opened: its input starts.
void CEquipChange::StepBoxOpening() {
    if (mEquipItemBox.isIdle()) {
        mState = EQUIP_CHANGE_STATE_BOX_OPEN;
        mIdle = true;
    }
}

// The item box is closing: the item window shows the worn item again.
void CEquipChange::StepBoxClosing() {
    if (!mEquipItemBox.isIdle())
        return;
    mState = EQUIP_CHANGE_STATE_BOX_OUT;
    u8 partyIndex = mPartyIndex;
    int cursorKind = GetCursorKind();
    int cursorSlot = GetCursorGemSlot();
    int packed = ((cursorKind & 0xF) << 4) | (cursorSlot & 0xF);
    CItemData* item = GetCursorItem();
    mItemBoxInfo.SetItem((u16)(packed | ((u32)partyIndex << 8)), item, 1);
}

// The item box has closed: back to the places of the equipment.
void CEquipChange::StepBoxOut() {
    if (AnimRewindFrame(mAnimBoxIn, 1.0f) != 0) {
        mState = EQUIP_CHANGE_STATE_OPEN;
        mIdle = true;
        RefreshCursorPos();
    }
}

// Fills the page once both archives are loaded.
void CEquipChange::OnFileLoaded() {
    if (mpLayout == nullptr || mIconArcResAcc == nullptr) {
        return;
    }
    RefreshEquipment();
    mReady = true;
    mLoaded = 1;
    mCursor = CURSOR_WEAPON;
}

// Puts the cursor on the pane of the current place.
void CEquipChange::RefreshCursorPos() {
    // Pane of each cursor position (mCursor).
    const char* paneNames[14] = {
        "pic_btn00", "pic_slot00", "pic_slot01", "pic_slot02", "pic_btn01", "pic_slot03",
        "pic_btn02", "pic_slot04", "pic_btn03", "pic_slot05", "pic_btn04", "pic_slot06",
        "pic_btn05", "pic_slot07",
    };
    nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(paneNames[mCursor], true);
    nw4r::math::VEC3 pos = AccumPaneWorldPos(pane);

    pane = mpLayout->GetRootPane()->FindPaneByName("nul_btn", true);
    nw4r::math::VEC2 scale = pane->GetScale();
    pos.x *= scale.x;
    pos.y *= scale.y;

    pane = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    scale = pane->GetScale();
    pos.x *= scale.x;

    if (mCursor == CURSOR_WEAPON || mCursor == CURSOR_HEAD || mCursor == CURSOR_BODY ||
        mCursor == CURSOR_ARM || mCursor == CURSOR_WAIST || mCursor == CURSOR_LEGG) {
        mCur14.setRootPaneTranslate(&pos);
        mCur14.SetVisible(1);
        mCur15.SetVisible(0);
    } else {
        mCur15.setRootPaneTranslate(&pos);
        mCur15.SetVisible(1);
        mCur14.SetVisible(0);
    }
}

// Shows the equipment of the member: icon and name of the weapon and the five pieces of armour, and their gems.
// Remembers which gem slots exist, for the cursor.
void CEquipChange::RefreshEquipment() {
    s16 headId;
    s16 bodyId;
    s16 armId;
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
    obj->updateParam(1);
    obj->mParam.getCurrentStats();
    obj->equip.getStats(EquipSlots::SLOT_WEAPON);

    u8 slotCount = 0;
    u8 recCount = 0;
    CEqChCursorRec recs[8];

    headId = obj->equip.items[EquipSlots::SLOT_HEAD];
    bodyId = obj->equip.items[EquipSlots::SLOT_BODY];
    armId = obj->equip.items[EquipSlots::SLOT_ARM];
    s16 waistId = obj->equip.items[EquipSlots::SLOT_WAIST];
    s16 legId = obj->equip.items[EquipSlots::SLOT_LEGG];
    CItemData* weapon = CItemBlock::getKindItem(ITEM_KIND_WEAPON, obj->equip.items[EquipSlots::SLOT_WEAPON]);
    CItemData* armor[5];
    armor[0] = CItemBlock::getKindItem(ITEM_KIND_HEAD, headId);
    armor[1] = CItemBlock::getKindItem(ITEM_KIND_BODY, bodyId);
    armor[2] = CItemBlock::getKindItem(ITEM_KIND_ARM, armId);
    armor[3] = CItemBlock::getKindItem(ITEM_KIND_WAIST, waistId);
    armor[4] = CItemBlock::getKindItem(ITEM_KIND_LEGG, legId);

    LayoutSetTextBoxFmtValue(mpLayout, "txt_num00", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_num01", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_num02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_num03", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_num04", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_num05", "", nullptr);

    if (weapon != nullptr) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_wpname00",
                                 weapon->getImpl()->getName(weapon), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_wpname00_1",
                                 weapon->getImpl()->getName(weapon), nullptr);
        u8 slotNum = weapon->getImpl()->getSlotNum(weapon);
        if (slotNum != 0) {
            LayoutSetTextBoxFmtValue(mpLayout, "txt_num00", getGemSlotMarkText(), nullptr);
            PaneSetTevColorsByName(mpLayout, "txt_num00", &sEquipGemSlotMarkBlack, &sEquipGemSlotMarkWhite);
        }

        for (u8 i = 0; i < 3; i++) {
            BdatHeader* list = nullptr;
            u16 skillId = 0;
            char gemPane[0x20];
            char gemPane1[0x20];
            sprintf(gemPane, "txt_crysname%02d", i);
            sprintf(gemPane1, "txt_crysname%02d_1", i);
            char iconPane[0x20];
            sprintf(iconPane, "pic_crys%02d", i);
            char slotPane[0x20];
            sprintf(slotPane, "pic_slot%02d", i);
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(slotPane, true);
            pane->SetVisible(true);
            TPLPalette* tex =
                static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            char text[0x20];
            if (i < slotNum) {
                s16 gemId = weapon->getImpl()->getSlotGemId(weapon, i);
                if (gemId != -1) {
                    CItemData* gem = CItemBlock::getKindItem(ITEM_KIND_GEM, gemId);
                    if (gem != nullptr) {
                        mSlotMarks[slotCount++] = GEM_MARK_SET;
                        recs[recCount++].set(CEqChCursorRec(BdatGetItemId(gem->mWord.mId),
                                                            gem->getImpl()->getSkillValue(gem)));
                        int rank = gem->getImpl()->getRank(gem);
                        char* rankName = BdatGetStrByTableKey("MNU_item", "name", 30 - ((u8)rank - 1));
                        sprintf(text, "%s%s", gem->getImpl()->getName(gem), rankName);
                        skillId = gem->getImpl()->getSkillId(gem);
                        list = cf::CfBdat::spBtlSkillListFileData;
                        u8 atr = BdatGetU8Direct(list, "atr_type", BdatGetItemId(skillId));
                        switch (atr) {
                        case cf::ELEMENT_NONE: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys00.tpl", nullptr)); break;
                        case cf::ELEMENT_FIRE: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys01.tpl", nullptr)); break;
                        case cf::ELEMENT_WATER: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys02.tpl", nullptr)); break;
                        case cf::ELEMENT_ELECTRIC: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys03.tpl", nullptr)); break;
                        case cf::ELEMENT_ICE: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys04.tpl", nullptr)); break;
                        case cf::ELEMENT_WIND: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys05.tpl", nullptr)); break;
                        case cf::ELEMENT_EARTH: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys06.tpl", nullptr)); break;
                        }
                    }
                } else {
                    CItemRec* rec = weapon->getImpl()->getSlotGem(weapon, i);
                    if (rec != nullptr && rec->mSlot.mEnabled != 0) {
                        list = cf::CfBdat::spBtlSkillListFileData;
                        skillId = rec->mSlot.mId;
                        s16 value = rec->mWord.mValue;
                        mSlotMarks[slotCount++] = GEM_MARK_FIXED;
                        recs[recCount++].set(CEqChCursorRec(skillId, value));
                        char* rankName = BdatGetStrByTableKey("MNU_item", "name", 30 - (rec->mWord.mRank - 1));
                        sprintf(text, "%s%s", BdatGetStrDirect(list, "name", skillId), rankName);
                        u8 atr = BdatGetU8Direct(list, "atr_type", skillId);
                        switch (atr) {
                        case cf::ELEMENT_NONE: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys00.tpl", nullptr)); break;
                        case cf::ELEMENT_FIRE: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys01.tpl", nullptr)); break;
                        case cf::ELEMENT_WATER: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys02.tpl", nullptr)); break;
                        case cf::ELEMENT_ELECTRIC: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys03.tpl", nullptr)); break;
                        case cf::ELEMENT_ICE: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys04.tpl", nullptr)); break;
                        case cf::ELEMENT_WIND: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys05.tpl", nullptr)); break;
                        case cf::ELEMENT_EARTH: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys06.tpl", nullptr)); break;
                        }
                        LayoutSetTextBoxFmtValue(mpLayout, "txt_num00", getFixedGemMarkText(), nullptr);
                        PaneSetTevColorsByName(mpLayout, "txt_num00", &sEquipFixedGemMarkBlack, &sEquipFixedGemMarkWhite);
                    } else {
                        mSlotMarks[slotCount++] = GEM_MARK_EMPTY;
                        sprintf(text, "%s", BdatGetStrByTableKey("MNU_item", "name", 42));
                    }
                }
            } else {
                mSlotMarks[slotCount++] = GEM_MARK_NONE;
                sprintf(text, "%s", BdatGetStrByTableKey("MNU_item", "name", 109));
                pane->SetVisible(false);
            }
            LayoutSetTextBoxText(mpLayout, gemPane, text, nullptr);
            LayoutSetTextBoxText(mpLayout, gemPane1, text, nullptr);
            if (tex != nullptr)
                PaneSetTexPaletteByName(mpLayout, iconPane, tex);
        }
    }

    for (u8 i = 0; i < 5; i++) {
        BdatHeader* list = nullptr;
        u16 skillId = 0;
        char namePane[0x20];
        char namePane1[0x20];
        char gemPane[0x20];
        char gemPane1[0x20];
        char iconPane[0x20];
        sprintf(namePane, "txt_wpname%02d", i + 1);
        sprintf(namePane1, "txt_wpname%02d_1", i + 1);
        sprintf(gemPane, "txt_crysname%02d", i + 3);
        sprintf(gemPane1, "txt_crysname%02d_1", i + 3);
        sprintf(iconPane, "pic_crys%02d", i + 3);
        char slotPane[0x20];
        sprintf(slotPane, "pic_slot%02d", i + 3);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(slotPane, true);
        pane->SetVisible(true);
        TPLPalette* tex =
            static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        CItemData* item = armor[i];
        char text[0x20];
        if (item != nullptr) {
            LayoutSetTextBoxFmtValue(mpLayout, namePane,
                                     item->getImpl()->getName(item), nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, namePane1,
                                     item->getImpl()->getName(item), nullptr);
            u8 slotNum = item->getImpl()->getSlotNum(item);
            if (slotNum != 0) {
                char numPane[0x20];
                sprintf(numPane, "txt_num%02d", i + 1);
                LayoutSetTextBoxFmtValue(mpLayout, numPane, getGemSlotMarkText(), nullptr);
                PaneSetTevColorsByName(mpLayout, numPane, &sEquipGemSlotMarkBlack, &sEquipGemSlotMarkWhite);
                s16 gemId = item->getImpl()->getSlotGemId(item, 0);
                if (gemId != -1) {
                    CItemData* gem = CItemBlock::getKindItem(ITEM_KIND_GEM, gemId);
                    if (gem != nullptr) {
                        mSlotMarks[slotCount++] = GEM_MARK_SET;
                        recs[recCount++].set(CEqChCursorRec(BdatGetItemId(gem->mWord.mId),
                                                            gem->getImpl()->getSkillValue(gem)));
                        int rank = gem->getImpl()->getRank(gem);
                        char* rankName = BdatGetStrByTableKey("MNU_item", "name", 30 - ((u8)rank - 1));
                        sprintf(text, "%s%s", gem->getImpl()->getName(gem), rankName);
                        skillId = gem->getImpl()->getSkillId(gem);
                        list = cf::CfBdat::spBtlSkillListFileData;
                        u8 atr = BdatGetU8Direct(list, "atr_type", BdatGetItemId(skillId));
                        switch (atr) {
                        case cf::ELEMENT_NONE: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys00.tpl", nullptr)); break;
                        case cf::ELEMENT_FIRE: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys01.tpl", nullptr)); break;
                        case cf::ELEMENT_WATER: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys02.tpl", nullptr)); break;
                        case cf::ELEMENT_ELECTRIC: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys03.tpl", nullptr)); break;
                        case cf::ELEMENT_ICE: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys04.tpl", nullptr)); break;
                        case cf::ELEMENT_WIND: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys05.tpl", nullptr)); break;
                        case cf::ELEMENT_EARTH: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys06.tpl", nullptr)); break;
                        }
                    }
                } else {
                    CItemRec* rec = item->getImpl()->getSlotGem(item, 0);
                    if (rec != nullptr && rec->mSlot.mEnabled != 0) {
                        list = cf::CfBdat::spBtlSkillListFileData;
                        skillId = rec->mSlot.mId;
                        s16 value = rec->mWord.mValue;
                        mSlotMarks[slotCount++] = GEM_MARK_FIXED;
                        recs[recCount++].set(CEqChCursorRec(skillId, value));
                        char* rankName = BdatGetStrByTableKey("MNU_item", "name", 30 - (rec->mWord.mRank - 1));
                        sprintf(text, "%s%s", BdatGetStrDirect(list, "name", skillId), rankName);
                        u8 atr = BdatGetU8Direct(list, "atr_type", skillId);
                        switch (atr) {
                        case cf::ELEMENT_NONE: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys00.tpl", nullptr)); break;
                        case cf::ELEMENT_FIRE: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys01.tpl", nullptr)); break;
                        case cf::ELEMENT_WATER: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys02.tpl", nullptr)); break;
                        case cf::ELEMENT_ELECTRIC: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys03.tpl", nullptr)); break;
                        case cf::ELEMENT_ICE: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys04.tpl", nullptr)); break;
                        case cf::ELEMENT_WIND: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys05.tpl", nullptr)); break;
                        case cf::ELEMENT_EARTH: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys06.tpl", nullptr)); break;
                        }
                        LayoutSetTextBoxFmtValue(mpLayout, numPane, getFixedGemMarkText(), nullptr);
                        PaneSetTevColorsByName(mpLayout, numPane, &sEquipFixedGemMarkBlack, &sEquipFixedGemMarkWhite);
                    } else {
                        mSlotMarks[slotCount++] = GEM_MARK_EMPTY;
                        sprintf(text, "%s", BdatGetStrByTableKey("MNU_item", "name", 42));
                    }
                }
            } else {
                mSlotMarks[slotCount++] = GEM_MARK_NONE;
                sprintf(text, "%s", BdatGetStrByTableKey("MNU_item", "name", 109));
                pane->SetVisible(false);
            }
        } else {
            char* none = BdatGetStrByTableKey("MNU_item", "name", 109);
            LayoutSetTextBoxFmtValue(mpLayout, namePane, none, nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, namePane1, none, nullptr);
            mSlotMarks[slotCount++] = GEM_MARK_NONE;
            sprintf(text, "%s", none);
            pane->SetVisible(false);
        }
        LayoutSetTextBoxText(mpLayout, gemPane, text, nullptr);
        LayoutSetTextBoxText(mpLayout, gemPane1, text, nullptr);
        if (tex != nullptr)
            PaneSetTexPaletteByName(mpLayout, iconPane, tex);
    }
}

void CEqChCursorRec::set(const CEqChCursorRec& other) {
    mSkillId = other.mSkillId;
    mValue = other.mValue;
}

// The item under the cursor.
CItemData* CEquipChange::GetCursorItem() {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
    int gemIndex;
    int kind = GetCursorKind();
    if ((u8)kind != ITEM_KIND_GEM) {
        s16 id = -1;
        switch ((u8)kind) {
        case ITEM_KIND_WEAPON: id = obj->equip.items[EquipSlots::SLOT_WEAPON]; break;
        case ITEM_KIND_HEAD: id = obj->equip.items[EquipSlots::SLOT_HEAD]; break;
        case ITEM_KIND_BODY: id = obj->equip.items[EquipSlots::SLOT_BODY]; break;
        case ITEM_KIND_ARM: id = obj->equip.items[EquipSlots::SLOT_ARM]; break;
        case ITEM_KIND_WAIST: id = obj->equip.items[EquipSlots::SLOT_WAIST]; break;
        case ITEM_KIND_LEGG: id = obj->equip.items[EquipSlots::SLOT_LEGG]; break;
        }
        return CItemBlock::getKindItem((u8)kind, id);
    }

    int slot = GetCursorGemSlot();
    u8 slotNumber = (u8)slot;
    u8 mark = mSlotMarks[slotNumber - 1];
    if (mark == GEM_MARK_NONE)
        return nullptr;
    if (mark == GEM_MARK_EMPTY)
        return nullptr;
    switch (slotNumber) {
    case GEM_SLOT_WEAPON_1: case GEM_SLOT_WEAPON_2: case GEM_SLOT_WEAPON_3:
        kind = ITEM_KIND_WEAPON; break;
    case GEM_SLOT_HEAD: kind = ITEM_KIND_HEAD; break;
    case GEM_SLOT_BODY: kind = ITEM_KIND_BODY; break;
    case GEM_SLOT_ARM: kind = ITEM_KIND_ARM; break;
    case GEM_SLOT_WAIST: kind = ITEM_KIND_WAIST; break;
    case GEM_SLOT_LEGG: kind = ITEM_KIND_LEGG; break;
    }
    if ((u8)slot == GEM_SLOT_WEAPON_2)
        gemIndex = 1;
    else
        gemIndex = (u8)slot == GEM_SLOT_WEAPON_3 ? 2 : 0;
    s16 id = -1;
    switch ((u8)kind) {
    case ITEM_KIND_WEAPON: id = obj->equip.items[EquipSlots::SLOT_WEAPON]; break;
    case ITEM_KIND_HEAD: id = obj->equip.items[EquipSlots::SLOT_HEAD]; break;
    case ITEM_KIND_BODY: id = obj->equip.items[EquipSlots::SLOT_BODY]; break;
    case ITEM_KIND_ARM: id = obj->equip.items[EquipSlots::SLOT_ARM]; break;
    case ITEM_KIND_WAIST: id = obj->equip.items[EquipSlots::SLOT_WAIST]; break;
    case ITEM_KIND_LEGG: id = obj->equip.items[EquipSlots::SLOT_LEGG]; break;
    }
    CItemData* item = CItemBlock::getKindItem((u8)kind, id);
    if (item != nullptr && item->mBits != 0) {
        CItemRec* rec = item->getImpl()->getSlotGem(item, (u8)gemIndex);
        if (rec != nullptr && rec->mSlot.mEnabled == 0) {
            // A gem of the inventory.
            u32 gemId = item->getImpl()->getSlotGemId(item, (u8)gemIndex);
            return CItemBlock::getKindItem(ITEM_KIND_GEM, (s16)gemId);
        }
        if (rec != nullptr) {
            // A fixed gem: made from its record, with the number of the last gem in the item list.
            static CItemData sGem;
            BdatHeader* list = ::cf::CfBdat::spItmItemListFileData;
            u16 itemNo;
            for (itemNo = CBdat::getMaxRow(list) - 1; itemNo != 0; itemNo--) {
                if (getBdatStringColumnValue(list, "itemType", itemNo).h == ITEM_KIND_GEM)
                    break;
            }
            sGem.initGem(itemNo, rec->mSlot.mId, rec->mWord.mRank);
            sGem.getImpl()->setSkillValue(&sGem, (s16)rec->mWord.mValue);
            return &sGem;
        }
    }
    return nullptr;
}

// The first archive builds the page, the second holds the icons.
bool CEquipChange::OnFileEvent(CEventFile* file) {
    if (mArcFile == file->mFileHandle) {
        int memHandle = (int)mtl::MemManager::getHandleMEM2();
        mMemRegion.createRegion(memHandle,
                                                 0xE000, "CEquipChange", 1);
        CLayoutRegionScope host(&mMemRegion);
        u8* data = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(data, "arc");
        buildLayout(&mpLayout, mArcResAcc, "mf02_eq00.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc, "mf02_eq00_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimInfoIn, mArcResAcc, "mf02_eq00_info_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimBoxIn, mArcResAcc, "mf02_eq00_box_in.brlan");
        nw4r::lyt::Pane* root = mpLayout->GetRootPane();
        IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(root, fontObj->getFont());

        nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
        if (battleFont02 != nullptr) {
            setLayoutTextBoxFont(mpLayout, "txt_num00", battleFont02);
            setLayoutTextBoxFont(mpLayout, "txt_num01", battleFont02);
            setLayoutTextBoxFont(mpLayout, "txt_num02", battleFont02);
            setLayoutTextBoxFont(mpLayout, "txt_num03", battleFont02);
            setLayoutTextBoxFont(mpLayout, "txt_num04", battleFont02);
            setLayoutTextBoxFont(mpLayout, "txt_num05", battleFont02);
        }

        mpLayout->SetAnimationEnable(mAnimInfoIn, 0);
        mpLayout->SetAnimationEnable(mAnimBoxIn, 0);
        mpLayout->SetAnimationEnable(mAnimIn, 1);
        mpLayout->Animate(0);

        // Colours of the highlight, taken from the layout.
        nw4r::lyt::Pane* number = mpLayout->GetRootPane()->FindPaneByName("txt_num01", true);
        sEquipNumberBlack = PaneGetTevColor(number, 0);
        sEquipNumberWhite = PaneGetTevColor(number, 1);
        // The tint colours keep the layout's alpha.
        sEquipGemSlotMarkBlack.a = sEquipNumberBlack.a;
        sEquipGemSlotMarkWhite.a = sEquipNumberWhite.a;
        sEquipFixedGemMarkBlack.a = sEquipNumberBlack.a;
        sEquipFixedGemMarkWhite.a = sEquipNumberWhite.a;

        // Creates the cursors.
        mCur14 = CCur14(mArcResAcc);
        mCur14.initLayout();

        mCur15 = CCur15(mArcResAcc);
        mCur15.initLayout();

        mSubCur = CSubCur(mArcResAcc);
        mSubCur.initLayout();

        mSubCur.ShowTwoSubPanes(0);
        OnFileLoaded();
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    if (mIconFile == file->mFileHandle) {
        int memHandle = (int)mtl::MemManager::getHandleMEM2();
        mIconMemRegion.createRegion(memHandle,
                                                 0x100, "CEquipChangeTex", 1);
        CLayoutRegionScope host(&mIconMemRegion);
        u8* data = mIconFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        nw4r::lyt::ArcResourceAccessor* acc = CLibLayout::createArcResourceAccessor();
        mIconArcResAcc = acc;
        acc->Attach(data, "arc");
        sEquipChangeAccessor = mIconArcResAcc;
        OnFileLoaded();
        mIconFile = nullptr;
        mIconMemRegion.validateHeap();
        return true;
    }
    return false;
}
