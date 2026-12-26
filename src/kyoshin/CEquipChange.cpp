#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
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
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/CUICfManager.hpp"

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
      mAnimBoxIn(nullptr), mLoaded(0), mState(EQUIP_CHANGE_STATE_IDLE), mReady(0), mIdle(1), mCursor(CURSOR_WEAPON), mPartyIndex(0),
      mItemBoxInfo(0, 0) {
    mItemBoxInfo = CItemBoxInfo(4, 0);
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
    mEquipItemBox.loadEIBFiles();
}

// Steps the state of the page, its cursors and its windows.
void CEquipChange::AdvanceScreen() {
    if (mLoaded == 0)
        return;
    switch (mState) {
    case EQUIP_CHANGE_STATE_INIT: TickOpenAnim(); break;
    case EQUIP_CHANGE_STATE_OPEN_ANIM: TickInfoOpenAnim(); break;
    case EQUIP_CHANGE_STATE_CLOSE_ANIM_A: TickInfoCloseAnim(); break;
    case EQUIP_CHANGE_STATE_CLOSE_ANIM_B: TickCloseAnim(); break;
    case EQUIP_CHANGE_STATE_CONFIRM_ANIM: TickBoxOpenAnim(); break;
    case EQUIP_CHANGE_STATE_ITEM_BOX: OnSubPageClose(); break;
    case EQUIP_CHANGE_STATE_ITEM_BOX_CLOSING: OnApplyToStA(); break;
    case EQUIP_CHANGE_STATE_APPLY_ANIM: TickBoxCloseAnim(); break;
    default:
        break;
    }
    mpLayout->Animate(0);
    mCur14.Update();
    mCur15.Update();
    mSubCur.Update();
    mItemBoxInfo.UpdateAnims();
    mEquipItemBox.updateEIBBox();
}

// Draws the page, its cursors while the member cursor is hidden, and the windows.
void CEquipChange::DrawLayouts(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLoaded == 0)
        return;
    drawLayout(mpLayout, drawInfo, 0, 1);
    if (mSubCur.BothSubPanesOn() == 0) {
        mCur14.DrawLayout(drawInfo);
        mCur15.DrawLayout(drawInfo);
        mEquipItemBox.mDrawCursor = 1;
    } else {
        mEquipItemBox.mDrawCursor = 0;
    }
    mItemBoxInfo.DrawLayout(drawInfo);
    mSubCur.DrawLayout(drawInfo);
    mEquipItemBox.drawEIBBox(drawInfo);
}

// Unloads everything.
void CEquipChange::CleanupFiles() {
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
    mEquipItemBox.closeEIBBox();
}

// Read selection at 0xA4 unless the item box confirm op is busy.
int CEquipChange::IsReady() {
    if (mItemBoxInfo.GetState() == 0)
        return 0;
    if (mEquipItemBox.eibWindowsReady() != 0)
        return mReady;
    return 0;
}

u32 CEquipChange::IsIdle() { return mIdle; }

int CEquipChange::CheckBoxOpen() { return mEquipItemBox.getEIBOpenFlag(); }

// Is either the sort menu or the sub-page current.
int CEquipChange::IsSortOrSubPage() {
    return (mEquipItemBox.eibMenuBusy() != 0) || (mEquipItemBox.isEIBInSlotSelect() != 0);
}

// Item box ready and current selection is index 3.
int CEquipChange::IsWeaponRow() {
    if (mEquipItemBox.getEIBOpenFlag() != 0 && (u8)MapCursorToCat() == 3)
        return 1;
    return 0;
}

int CEquipChange::IsMenuBusy() { return mEquipItemBox.eibMenuBusy(); }

// Subcur visible, else rely on the item box.
int CEquipChange::IsSubcurBusy() {
    if (mSubCur.BothSubPanesOn() != 0)
        return 1;
    return mEquipItemBox.eibSysWinBusy();
}

// Opens the page.
void CEquipChange::InitScreen() {
    if (mState == EQUIP_CHANGE_STATE_IDLE) {
        mState = EQUIP_CHANGE_STATE_INIT;
        mIdle = 0;
        mItemBoxInfo.Open();
        mItemBoxInfo.HidePanes((u8)MapCursorToCat());
        u8 partyIndex = mPartyIndex;
        u32 cursorCat = (u32)MapCursorToCat();
        u32 cursorSlot = (u32)MapCursorToSlot();
        CItemData* item = ResolveEquipItem();
        u16 packed = (u16)(((cursorCat & 0xF) << 4) | (cursorSlot & 0xF));
        packed = (u16)(packed | ((u32)partyIndex << 8));
        mItemBoxInfo.SetItem(packed, item, 1);
        playUISound(0x6d);
    }
}

// Closes the page.
void CEquipChange::CloseScreen() {
    if ((s32)mState == EQUIP_CHANGE_STATE_ACTIVE) {
        mState = EQUIP_CHANGE_STATE_CLOSE_ANIM_A;
        mIdle = 0;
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

// Moves the cursor back, past crystal slots the equipment does not have, or moves the cursor of the item box.
void CEquipChange::CursorPrev() {
    if (mEquipItemBox.getEIBOpenFlag() != 0) {
        if (mEquipItemBox.isEIBIdle() != 0)
            mEquipItemBox.eibNavLeft();
        return;
    }
    u8 v = (u8)(mCursor - 1);
    mCursor = (s8)v;
    if ((s8)v < 0)
        mCursor = CURSOR_LEGG_GEM;
    u8 idx = (u8)MapCursorToSlot();
    if (idx != 0 && mSlotMarks[-1 + idx] == 0) {
        mCursor = (s8)(mCursor - 1);
        while (true) {
            if (mCursor < 0)
                mCursor = CURSOR_LEGG_GEM;
            idx = (u8)MapCursorToSlot();
            if (idx == 0)
                break;
            if (mSlotMarks[-1 + idx] != 0)
                break;
            mCursor = (s8)(mCursor - 1);
        }
    }
    RefreshCursorPos();
    u8 partyIndex = mPartyIndex;
    u32 cursorCat = (u32)MapCursorToCat();
    u32 cursorSlot = (u32)MapCursorToSlot();
    CItemData* item = ResolveEquipItem();
    u16 packed = (u16)(((cursorCat & 0xF) << 4) | (cursorSlot & 0xF));
    packed = (u16)(packed | ((u32)partyIndex << 8));
    mItemBoxInfo.SetItem(packed, item, 1);
    int category = MapCursorToCat();
    mItemBoxInfo.HidePanes((u8)category);
    playUISound(1);
}

// Moves the cursor on, past crystal slots the equipment does not have, or moves the cursor of the item box.
void CEquipChange::CursorNext() {
    if (mEquipItemBox.getEIBOpenFlag() != 0) {
        if (mEquipItemBox.isEIBIdle() != 0)
            mEquipItemBox.eibNavDown();
        return;
    }
    u8 v = (u8)(mCursor + 1);
    mCursor = (s8)v;
    if ((s8)v > CURSOR_LEGG_GEM)
        mCursor = CURSOR_WEAPON;
    u8 idx = (u8)MapCursorToSlot();
    if (idx != 0 && mSlotMarks[-1 + idx] == 0) {
        mCursor = (s8)(mCursor + 1);
        while (true) {
            if (mCursor > CURSOR_LEGG_GEM)
                mCursor = CURSOR_WEAPON;
            idx = (u8)MapCursorToSlot();
            if (idx == 0)
                break;
            if (mSlotMarks[-1 + idx] != 0)
                break;
            mCursor = (s8)(mCursor + 1);
        }
    }
    RefreshCursorPos();
    u8 partyIndex = mPartyIndex;
    u32 cursorCat = (u32)MapCursorToCat();
    u32 cursorSlot = (u32)MapCursorToSlot();
    CItemData* item = ResolveEquipItem();
    u16 packed = (u16)(((cursorCat & 0xF) << 4) | (cursorSlot & 0xF));
    packed = (u16)(packed | ((u32)partyIndex << 8));
    mItemBoxInfo.SetItem(packed, item, 1);
    int category = MapCursorToCat();
    mItemBoxInfo.HidePanes((u8)category);
    playUISound(1);
}

// Moves the cursor between the rows, or that of the item box.
void CEquipChange::CursorUp() {
    if (mEquipItemBox.getEIBOpenFlag() != 0) {
        if (mEquipItemBox.isEIBIdle() != 0)
            mEquipItemBox.eibNavUp();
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
    u32 cursorCat = (u32)MapCursorToCat();
    u32 cursorSlot = (u32)MapCursorToSlot();
    CItemData* item = ResolveEquipItem();
    u16 packed = (u16)(((cursorCat & 0xF) << 4) | (cursorSlot & 0xF));
    packed = (u16)(packed | ((u32)partyIndex << 8));
    mItemBoxInfo.SetItem(packed, item, 1);
    int category = MapCursorToCat();
    mItemBoxInfo.HidePanes((u8)category);
    playUISound(1);
}

void CEquipChange::CursorRight() {
    if (mEquipItemBox.getEIBOpenFlag() != 0) {
        if (mEquipItemBox.isEIBIdle() != 0)
            mEquipItemBox.eibNavRight();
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
    u32 cursorCat = (u32)MapCursorToCat();
    u32 cursorSlot = (u32)MapCursorToSlot();
    CItemData* item = ResolveEquipItem();
    u16 packed = (u16)(((cursorCat & 0xF) << 4) | (cursorSlot & 0xF));
    packed = (u16)(packed | ((u32)partyIndex << 8));
    mItemBoxInfo.SetItem(packed, item, 1);
    int category = MapCursorToCat();
    mItemBoxInfo.HidePanes((u8)category);
    playUISound(1);
}

void CEquipChange::ConfirmSort() {
    if (mEquipItemBox.getEIBOpenFlag() != 0 && mEquipItemBox.isEIBIdle() != 0)
        mEquipItemBox.eibConfirmSort();
}

// Back button in the item box: closes what is open on top of it, or the box itself.
void CEquipChange::OpenSubPage() {
    if (mEquipItemBox.getEIBOpenFlag() == 0)
        return;
    if (mEquipItemBox.isEIBIdle() == 0)
        return;
    if (mEquipItemBox.eibInputBlocked() != 0) {
        mEquipItemBox.eibHandleSubPage(0);
    } else {
        mEquipItemBox.finishEIBEntry();
        mState = EQUIP_CHANGE_STATE_ITEM_BOX_CLOSING;
        mIdle = 0;
    }
}

// Confirm button: puts on the item chosen in the item box, or opens the item box for the place under the cursor. A
// crystal slot must exist and be free to use.
void CEquipChange::ConfirmSelect() {
    if (mEquipItemBox.getEIBOpenFlag() != 0) {
        if (mEquipItemBox.isEIBIdle() == 0)
            return;
        if (mEquipItemBox.isEIBInSlotSelect() != 0) {
            mEquipItemBox.stepEIBSysWin2();
            return;
        }
        if (!mEquipItemBox.canConfirmEIB()) {
            playUISound(5);
            return;
        }
        mEquipItemBox.handleEIBConfirm();
        RebuildCursorList();
        u8 cat = mPartyIndex;
        int cursorCat = MapCursorToCat();
        int cursorSlot = MapCursorToSlot();
        CItemData* item = ResolveEquipItem();
        u16 packed = (u16)(((cursorCat & 0xF) << 4) | (cursorSlot & 0xF));
        packed = (u16)(packed | ((u32)cat << 8));
        mEquipItemBox.eibApplySelect(packed, item);
        RefreshCategory(mPartyIndex);
        return;
    }
    cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
    if (data->mParam.mNamed == 1) {
        if ((u8)MapCursorToCat() == 3)
            return;
        playUISound(5);
        return;
    }
    if ((u8)MapCursorToCat() == 3) {
        if (mSlotMarks[-1 + (u8)MapCursorToSlot()] == 0)
            return;
        if ((u8)mSlotMarks[-1 + (u8)MapCursorToSlot()] == 2)
            return;
    }
    mpLayout->SetAnimationEnable(mAnimInfoIn, 0);
    mpLayout->SetAnimationEnable(mAnimIn, 0);
    mpLayout->SetAnimationEnable(mAnimBoxIn, 1);
    mState = EQUIP_CHANGE_STATE_CONFIRM_ANIM;
    mIdle = 0;
    mCur14.SetVisible(0);
    mCur15.SetVisible(0);
    playUISound(3);
}

// Shows another party member. When the crystal slot under the cursor does not exist for it, the cursor moves on.
void CEquipChange::RefreshCategory(u8 cat) {
    s16 ids[5];
    int idx;
    mPartyIndex = cat;
    nw4r::math::VEC3 buf = mItemBoxInfo.GetSlotPos(cat);
    mSubCur.setRootPaneTranslate(&buf);
    mSubCur.SetActive();
    RebuildCursorList();
    mItemBoxInfo.HidePanes((u8)MapCursorToCat());
    u8 partyIndex = mPartyIndex;
    int cursorCat = MapCursorToCat();
    int cursorSlot = MapCursorToSlot();
    if ((u8)cursorCat == 3) {
        int flag = 0;
        cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
        CItemData* item;
        if ((u8)cursorSlot <= 3) {
            s16 id = obj->equip.items[5];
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
            ids[0] = obj->equip.items[0];
            ids[1] = obj->equip.items[1];
            ids[2] = obj->equip.items[2];
            ids[3] = obj->equip.items[3];
            ids[4] = obj->equip.items[4];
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
            RebuildCursorList();
            mItemBoxInfo.HidePanes((u8)MapCursorToCat());
            RefreshCursorPos();
            partyIndex = mPartyIndex;
            cursorCat = MapCursorToCat();
            cursorSlot = MapCursorToSlot();
        }
    }
    u16 packed = (u16)(((cursorCat & 0xF) << 4) | (cursorSlot & 0xF));
    packed = (u16)(packed | ((u32)partyIndex << 8));
    mItemBoxInfo.SetItem(packed, ResolveEquipItem(), 1);
    if (mEquipItemBox.getEIBOpenFlag() != 0)
        mEquipItemBox.eibOpenPages(packed, nullptr, 1);
}

// The ItemKind of the place under the cursor; every gem slot is ITEM_KIND_GEM.
int CEquipChange::MapCursorToCat() {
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
int CEquipChange::MapCursorToSlot() {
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

// Takes off what the cursor is on. 0 when that is not possible.
int CEquipChange::RunMainFlow() {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
    if (obj->mParam.mNamed == 1) {
        if (mCursor == CURSOR_WEAPON || mCursor == CURSOR_HEAD || mCursor == CURSOR_BODY ||
            mCursor == CURSOR_ARM || mCursor == CURSOR_WAIST || mCursor == CURSOR_LEGG)
            return 0;
    }
    if (mEquipItemBox.getEIBOpenFlag() == 0 && mCursor == CURSOR_WEAPON)
        return 0;
    int cat = MapCursorToCat();
    if (mEquipItemBox.getEIBOpenFlag() != 0) {
        if (mEquipItemBox.eibRowMatches() == 0)
            return 0;
        cat = mEquipItemBox.getEIBSelCat();
    }
    if ((u8)cat != ITEM_KIND_GEM) {
    switch ((u8)cat) {
    case ITEM_KIND_WEAPON: {
        s16 id = obj->equip.items[5];
        if (id == -1)
            return 0;
        CItemData* item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, id);
        if (item != nullptr && item->mBits != 0) {
            bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                          item->mWord.mId) == 1;
            if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                return 0;
        }
        obj->setEquipSlot5(-1);
        break;
    }
    case ITEM_KIND_HEAD: {
        s16 id = obj->equip.items[0];
        if (id == -1)
            return 0;
        CItemData* item = CItemBlock::getKindItem(ITEM_KIND_HEAD, id);
        if (item != nullptr && item->mBits != 0) {
            bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                          item->mWord.mId) == 1;
            if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                return 0;
        }
        obj->setEquipSlot0(-1);
        break;
    }
    case ITEM_KIND_BODY: {
        s16 id = obj->equip.items[1];
        if (id == -1)
            return 0;
        CItemData* item = CItemBlock::getKindItem(ITEM_KIND_BODY, id);
        if (item != nullptr && item->mBits != 0) {
            bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                          item->mWord.mId) == 1;
            if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                return 0;
        }
        obj->setEquipSlot1(-1);
        break;
    }
    case ITEM_KIND_ARM: {
        s16 id = obj->equip.items[2];
        if (id == -1)
            return 0;
        CItemData* item = CItemBlock::getKindItem(ITEM_KIND_ARM, id);
        if (item != nullptr && item->mBits != 0) {
            bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                          item->mWord.mId) == 1;
            if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                return 0;
        }
        obj->setEquipSlot2(-1);
        break;
    }
    case ITEM_KIND_WAIST: {
        s16 id = obj->equip.items[3];
        if (id == -1)
            return 0;
        CItemData* item = CItemBlock::getKindItem(ITEM_KIND_WAIST, id);
        if (item != nullptr && item->mBits != 0) {
            bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                          item->mWord.mId) == 1;
            if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                return 0;
        }
        obj->setEquipSlot3(-1);
        break;
    }
    case ITEM_KIND_LEGG: {
        s16 id = obj->equip.items[4];
        if (id == -1)
            return 0;
        CItemData* item = CItemBlock::getKindItem(ITEM_KIND_LEGG, id);
        if (item != nullptr && item->mBits != 0) {
            bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                          item->mWord.mId) == 1;
            if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                return 0;
        }
        obj->setEquipSlot4(-1);
        break;
    }
    default:
        break;
    }
    // shared refresh: wake the bdat row, filter the scene's enemy list and
    // play the 0x76 sound.
    obj->syncParamFromActor();
    if (mPartyIndex < 3) {
        // Enum type of each party member's object.
        const u32 names[3] = { 0x10, 0x100000, 0x200000 };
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
    // A crystal slot.
    int v = MapCursorToSlot();
    if (mEquipItemBox.getEIBOpenFlag() != 0)
        v = mEquipItemBox.findEIBEquipSlot();
    u8 cursor = (u8)v;
    u8 slot = mSlotMarks[cursor - 1];
    if (slot == 0)
        return 0;
    if (slot == 1)
        return 0;
    if (slot == 2) {
        playUISound(5);
        return 2;
    }
    switch (cursor) {
    case GEM_SLOT_WEAPON_1: case GEM_SLOT_WEAPON_2: case GEM_SLOT_WEAPON_3:
        cat = ITEM_KIND_WEAPON; break;
    case GEM_SLOT_HEAD: cat = ITEM_KIND_HEAD; break;
    case GEM_SLOT_BODY: cat = ITEM_KIND_BODY; break;
    case GEM_SLOT_ARM: cat = ITEM_KIND_ARM; break;
    case GEM_SLOT_WAIST: cat = ITEM_KIND_WAIST; break;
    case GEM_SLOT_LEGG: cat = ITEM_KIND_LEGG; break;
    }
    int gem;
    if ((u8)v == GEM_SLOT_WEAPON_2)
        gem = 1;
    else
        gem = (u8)v == GEM_SLOT_WEAPON_3 ? 2 : 0;
    s16 id = -1;
    switch ((u8)cat) {
    case ITEM_KIND_WEAPON: id = obj->equip.items[5]; break;
    case ITEM_KIND_HEAD: id = obj->equip.items[0]; break;
    case ITEM_KIND_BODY: id = obj->equip.items[1]; break;
    case ITEM_KIND_ARM: id = obj->equip.items[2]; break;
    case ITEM_KIND_WAIST: id = obj->equip.items[3]; break;
    case ITEM_KIND_LEGG: id = obj->equip.items[4]; break;
    default: break;
    }
    CItemData* item = CItemBlock::getKindItem((u8)cat, id);
    if (item != nullptr && item->mBits != 0) {
        CItemImpl* inst = item->getImpl();
        inst->setSlotGemId(item, (u8)gem, -1);
    }
    RebuildCursorList();
    mItemBoxInfo.HidePanes((u8)MapCursorToCat());
    u8 partyIndex = mPartyIndex;
    int cursorCat = MapCursorToCat();
    int cursorSlot = MapCursorToSlot();
    u16 packed = (u16)(((cursorCat & 0xF) << 4) | (cursorSlot & 0xF));
    packed = (u16)(packed | ((u32)partyIndex << 8));
    mItemBoxInfo.SetItem(packed, ResolveEquipItem(), 1);
    if (mEquipItemBox.getEIBOpenFlag() != 0)
        mEquipItemBox.eibOpenPages(packed, nullptr, 1);
    playUISound(0x77);
    return 3;
    }
    return 1;
}

// Raw box count, cleared when the current selection is 3.
int CEquipChange::GetBoxCount() {
    int result = mEquipItemBox.takeEIBAction();
    if ((u8)MapCursorToCat() == 3)
        result = 0;
    return result;
}

void CEquipChange::ShowSubPanes(bool visible) { mSubCur.ShowTwoSubPanes(visible); }

void CEquipChange::HandleEIBName() { mEquipItemBox.handleEIBNamePane(); }

void CEquipChange::TryCloseEIBRow() { mEquipItemBox.eibTryCloseRow(); }

// 2 when the crystal in the slot under the cursor cannot be taken out.
int CEquipChange::GetLockedState() {
    if ((u8)MapCursorToCat() == 3) {
        u8 idx = (u8)MapCursorToSlot();
        if (mSlotMarks[-1 + idx] == 2)
            return 2;
    }
    return 0;
}

// Number of the button help.
int CEquipChange::GetMenuId() {
    if (mSubCur.BothSubPanesOn() != 0)
        return 0x2E;
    u8 b = getPartyCount();
    int flag = b > 1;
    if (mEquipItemBox.getEIBOpenFlag() != 0)
        return mEquipItemBox.eibHudPrompt();
    if ((u8)MapCursorToCat() == 2) {
        if (flag != 0)
            return 0x15;
        return 0x17;
    }
    if (flag != 0)
        return 0x14;
    return 0x16;
}

// Item number of the equipment under the cursor, in the page or in the item box.
int CEquipChange::GetEquippedResId(u32 ignoreCategory) {
    if (mEquipItemBox.getEIBOpenFlag() != 0) {
        if (ignoreCategory == 0 && mEquipItemBox.isEIBCatMatch() == 0)
            return 0;
        cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
        int selCat = (u8)mEquipItemBox.getEIBSelCat();
        CItemData* item;
        switch (selCat) {
        case ITEM_KIND_WEAPON: item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, obj->equip.items[5]); break;
        case ITEM_KIND_HEAD: item = CItemBlock::getKindItem(ITEM_KIND_HEAD, obj->equip.items[0]); break;
        case ITEM_KIND_BODY: item = CItemBlock::getKindItem(ITEM_KIND_BODY, obj->equip.items[1]); break;
        case ITEM_KIND_ARM: item = CItemBlock::getKindItem(ITEM_KIND_ARM, obj->equip.items[2]); break;
        case ITEM_KIND_WAIST: item = CItemBlock::getKindItem(ITEM_KIND_WAIST, obj->equip.items[3]); break;
        case ITEM_KIND_LEGG: item = CItemBlock::getKindItem(ITEM_KIND_LEGG, obj->equip.items[4]); break;
        default: return 0;
        }
        if (item != nullptr && item->mBits != 0)
            return item->mBits >> 20;
    } else {
        // box gate closed - key off the cursor-run flag mCursor
        cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
        CItemData* item;
        switch (mCursor) {
        case CURSOR_WEAPON: item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, obj->equip.items[5]); break;
        case CURSOR_HEAD: item = CItemBlock::getKindItem(ITEM_KIND_HEAD, obj->equip.items[0]); break;
        case CURSOR_BODY: item = CItemBlock::getKindItem(ITEM_KIND_BODY, obj->equip.items[1]); break;
        case CURSOR_ARM: item = CItemBlock::getKindItem(ITEM_KIND_ARM, obj->equip.items[2]); break;
        case CURSOR_WAIST: item = CItemBlock::getKindItem(ITEM_KIND_WAIST, obj->equip.items[3]); break;
        case CURSOR_WAIST_GEM: // not CURSOR_LEGG, the place of the legs
            item = CItemBlock::getKindItem(ITEM_KIND_LEGG, obj->equip.items[4]);
            break;
        default: return 0;
        }
        if (item != nullptr && item->mBits != 0)
            return item->mBits >> 20;
    }
    return 0;
}

// Lift the last box byte if the box gate is open.
u32 CEquipChange::IsEquipKept() {
    if (mEquipItemBox.getEIBOpenFlag() != 0)
        return mEquipItemBox.mIsEquipKept;
    return 0;
}

// The page has come in: now the item window opens.
void CEquipChange::TickOpenAnim() {
    if (advanceAnimTransform(mAnimIn, 1.0f) == 0)
        return;
    mpLayout->SetAnimationEnable(mAnimBoxIn, 0);
    mpLayout->SetAnimationEnable(mAnimIn, 0);
    mpLayout->SetAnimationEnable(mAnimInfoIn, 1);
    mState = EQUIP_CHANGE_STATE_OPEN_ANIM;
}

// The item window has come in: input starts.
void CEquipChange::TickInfoOpenAnim() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) == 0)
        return;
    mState = EQUIP_CHANGE_STATE_ACTIVE;
    mIdle = 1;
    nw4r::math::VEC3 buf = mItemBoxInfo.GetSlotPos(mPartyIndex);
    mSubCur.setRootPaneTranslate(&buf);
    mSubCur.SetVisible(1);
    RefreshCursorPos();
}

// The item window has gone: now the page goes.
void CEquipChange::TickInfoCloseAnim() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) == 0)
        return;
    mpLayout->SetAnimationEnable(mAnimInfoIn, 0);
    mpLayout->SetAnimationEnable(mAnimBoxIn, 0);
    mpLayout->SetAnimationEnable(mAnimIn, 1);
    mState = EQUIP_CHANGE_STATE_CLOSE_ANIM_B;
}

// When the 0x38 anim finishes, clear state 0x48 and flag 0x4D.
void CEquipChange::TickCloseAnim() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIdle = 1;
        mState = EQUIP_CHANGE_STATE_IDLE;
    }
}

// The item box has come in: it opens for the place under the cursor.
void CEquipChange::TickBoxOpenAnim() {
    if (advanceAnimTransform(mAnimBoxIn, 1.0f) == 0)
        return;
    u8 partyIndex = mPartyIndex;
    int cursorCat = MapCursorToCat();
    int cursorSlot = MapCursorToSlot();
    mEquipItemBox.setEIBBoxInfo(&mItemBoxInfo);
    CItemData* item = ResolveEquipItem();
    u16 packed = (u16)(((cursorCat & 0xF) << 4) | (cursorSlot & 0xF));
    packed = (u16)(packed | ((u32)partyIndex << 8));
    mEquipItemBox.eibOpenPages(packed, item, 0);
    mEquipItemBox.openEIBBox();
    mState = EQUIP_CHANGE_STATE_ITEM_BOX;
}

// When the box sub-page closes, enter state 8.
void CEquipChange::OnSubPageClose() {
    if (mEquipItemBox.isEIBIdle() != 0) {
        mState = EQUIP_CHANGE_STATE_ITEM_BOX_ACTIVE;
        mIdle = 1;
    }
}

// The item box is closing: the item window shows the worn item again.
void CEquipChange::OnApplyToStA() {
    if (mEquipItemBox.isEIBIdle() == 0)
        return;
    mState = EQUIP_CHANGE_STATE_APPLY_ANIM;
    u8 partyIndex = mPartyIndex;
    int lo = MapCursorToCat();
    int hi = MapCursorToSlot();
    int packed = ((lo & 0xF) << 4) | (hi & 0xF);
    CItemData* m = ResolveEquipItem();
    mItemBoxInfo.SetItem((u16)(packed | ((u32)partyIndex << 8)), m, 1);}

// When the 0x40 anim finishes, enter state 3 and refresh.
void CEquipChange::TickBoxCloseAnim() {
    if (AnimRewindFrame(mAnimBoxIn, 1.0f) != 0) {
        mState = EQUIP_CHANGE_STATE_ACTIVE;
        mIdle = 1;
        RefreshCursorPos();
    }
}

// Fills the page once both archives are loaded.
void CEquipChange::MaybeRebuild() {
    if (mpLayout == nullptr || mIconArcResAcc == nullptr) {
        return;
    }
    RebuildCursorList();
    mReady = 1;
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

// Shows the equipment of the member: icon and name of the weapon and the five pieces of armour, and their crystals.
// Remembers which crystal slots exist, for the cursor.
void CEquipChange::RebuildCursorList() {
    s16 headId;
    s16 bodyId;
    s16 armId;
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
    obj->syncParamFromActorEx(1);
    obj->mParam.getCurrentStats();
    obj->equip.getStats(5);

    u8 slotCount = 0;
    u8 recCount = 0;
    CEqChCursorRec recs[8];

    headId = obj->equip.items[0];
    bodyId = obj->equip.items[1];
    armId = obj->equip.items[2];
    s16 waistId = obj->equip.items[3];
    s16 legId = obj->equip.items[4];
    CItemData* weapon = CItemBlock::getKindItem(ITEM_KIND_WEAPON, obj->equip.items[5]);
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
            PaneMatSetTevColorsByName(mpLayout, "txt_num00", &sEquipGemSlotMarkBlack, &sEquipGemSlotMarkWhite);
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
                        mSlotMarks[slotCount++] = 3;
                        recs[recCount++].set(CEqChCursorRec(BdatGetItemId(gem->mWord.mId),
                                                            gem->getImpl()->getSkillValue(gem)));
                        int rank = gem->getImpl()->getRank(gem);
                        char* rankName = BdatTouchStringCell("MNU_item", "name", 30 - ((u8)rank - 1));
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
                        mSlotMarks[slotCount++] = 2;
                        recs[recCount++].set(CEqChCursorRec(skillId, value));
                        char* rankName = BdatTouchStringCell("MNU_item", "name", 30 - (rec->mWord.mRank - 1));
                        sprintf(text, "%s%s", BdatGetPtrDirect(list, "name", skillId), rankName);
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
                        PaneMatSetTevColorsByName(mpLayout, "txt_num00", &sEquipFixedGemMarkBlack, &sEquipFixedGemMarkWhite);
                    } else {
                        mSlotMarks[slotCount++] = 1;
                        sprintf(text, "%s", BdatTouchStringCell("MNU_item", "name", 42));
                    }
                }
            } else {
                mSlotMarks[slotCount++] = 0;
                sprintf(text, "%s", BdatTouchStringCell("MNU_item", "name", 109));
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
                PaneMatSetTevColorsByName(mpLayout, numPane, &sEquipGemSlotMarkBlack, &sEquipGemSlotMarkWhite);
                s16 gemId = item->getImpl()->getSlotGemId(item, 0);
                if (gemId != -1) {
                    CItemData* gem = CItemBlock::getKindItem(ITEM_KIND_GEM, gemId);
                    if (gem != nullptr) {
                        mSlotMarks[slotCount++] = 3;
                        recs[recCount++].set(CEqChCursorRec(BdatGetItemId(gem->mWord.mId),
                                                            gem->getImpl()->getSkillValue(gem)));
                        int rank = gem->getImpl()->getRank(gem);
                        char* rankName = BdatTouchStringCell("MNU_item", "name", 30 - ((u8)rank - 1));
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
                        mSlotMarks[slotCount++] = 2;
                        recs[recCount++].set(CEqChCursorRec(skillId, value));
                        char* rankName = BdatTouchStringCell("MNU_item", "name", 30 - (rec->mWord.mRank - 1));
                        sprintf(text, "%s%s", BdatGetPtrDirect(list, "name", skillId), rankName);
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
                        PaneMatSetTevColorsByName(mpLayout, numPane, &sEquipFixedGemMarkBlack, &sEquipFixedGemMarkWhite);
                    } else {
                        mSlotMarks[slotCount++] = 1;
                        sprintf(text, "%s", BdatTouchStringCell("MNU_item", "name", 42));
                    }
                }
            } else {
                mSlotMarks[slotCount++] = 0;
                sprintf(text, "%s", BdatTouchStringCell("MNU_item", "name", 109));
                pane->SetVisible(false);
            }
        } else {
            char* none = BdatTouchStringCell("MNU_item", "name", 109);
            LayoutSetTextBoxFmtValue(mpLayout, namePane, none, nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, namePane1, none, nullptr);
            mSlotMarks[slotCount++] = 0;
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
CItemData* CEquipChange::ResolveEquipItem() {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
    int gem;
    int cat = MapCursorToCat();
    if ((u8)cat != ITEM_KIND_GEM) {
        s16 id = -1;
        switch ((u8)cat) {
        case ITEM_KIND_WEAPON: id = obj->equip.items[5]; break;
        case ITEM_KIND_HEAD: id = obj->equip.items[0]; break;
        case ITEM_KIND_BODY: id = obj->equip.items[1]; break;
        case ITEM_KIND_ARM: id = obj->equip.items[2]; break;
        case ITEM_KIND_WAIST: id = obj->equip.items[3]; break;
        case ITEM_KIND_LEGG: id = obj->equip.items[4]; break;
        }
        return CItemBlock::getKindItem((u8)cat, id);
    }

    int slot = MapCursorToSlot();
    u8 cursor = (u8)slot;
    u8 mark = mSlotMarks[cursor - 1];
    if (mark == 0)
        return nullptr;
    if (mark == 1)
        return nullptr;
    switch (cursor) {
    case GEM_SLOT_WEAPON_1: case GEM_SLOT_WEAPON_2: case GEM_SLOT_WEAPON_3:
        cat = ITEM_KIND_WEAPON; break;
    case GEM_SLOT_HEAD: cat = ITEM_KIND_HEAD; break;
    case GEM_SLOT_BODY: cat = ITEM_KIND_BODY; break;
    case GEM_SLOT_ARM: cat = ITEM_KIND_ARM; break;
    case GEM_SLOT_WAIST: cat = ITEM_KIND_WAIST; break;
    case GEM_SLOT_LEGG: cat = ITEM_KIND_LEGG; break;
    }
    if ((u8)slot == GEM_SLOT_WEAPON_2)
        gem = 1;
    else
        gem = (u8)slot == GEM_SLOT_WEAPON_3 ? 2 : 0;
    s16 id = -1;
    switch ((u8)cat) {
    case ITEM_KIND_WEAPON: id = obj->equip.items[5]; break;
    case ITEM_KIND_HEAD: id = obj->equip.items[0]; break;
    case ITEM_KIND_BODY: id = obj->equip.items[1]; break;
    case ITEM_KIND_ARM: id = obj->equip.items[2]; break;
    case ITEM_KIND_WAIST: id = obj->equip.items[3]; break;
    case ITEM_KIND_LEGG: id = obj->equip.items[4]; break;
    }
    CItemData* item = CItemBlock::getKindItem((u8)cat, id);
    if (item != nullptr && item->mBits != 0) {
        CItemRec* rec = item->getImpl()->getSlotGem(item, (u8)gem);
        if (rec != nullptr && rec->mSlot.mEnabled == 0) {
            // Socketed gem from the inventory.
            u32 gemId = item->getImpl()->getSlotGemId(item, (u8)gem);
            return CItemBlock::getKindItem(ITEM_KIND_GEM, (s16)gemId);
        }
        if (rec != nullptr) {
            // Fixed gem: rebuild it from its record on the first kessyou (kind 3) family.
            static CItemData sGem;
            BdatHeader* list = ::cf::CfBdat::spItmItemListFileData;
            u16 family;
            for (family = CBdat::getMaxRow(list) - 1; family != 0; family--) {
                if (getBdatStringColumnValue(list, "itemType", family).h == 3)
                    break;
            }
            sGem.initSlot(family, rec->mSlot.mId, rec->mWord.mRank);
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

        // Seed the label textboxes with the shared text object.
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
        sEquipNumberBlack = PaneMatGetS16Quad(number, 0);
        sEquipNumberWhite = PaneMatGetS16Quad(number, 1);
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
        MaybeRebuild();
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
        MaybeRebuild();
        mIconFile = nullptr;
        mIconMemRegion.validateHeap();
        return true;
    }
    return false;
}
