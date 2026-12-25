// Real item-impl owner: its decls are canonical for the item tables,
// CItemData::getImpl, CItemBlock::getKindItem and CItemBlock::getSlotCount.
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
#include "monolib/device/CDeviceFont.hpp"  // IDeviceFontInfo::getFont (+0x24)
#include "kyoshin/cf/object/CActorParam.hpp"  // getCurrentStats (+0x224)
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

// .sbss 0x30: the six cursor colour quads owned by this TU, in retail order.
CColorS10 sEquipCursorSrcColorA(0);
CColorS10 sEquipCursorSrcColorB(0);
CColorS10 sEquipCursorColorA0(0x12, 0xa3, 0xe7, 0);
CColorS10 sEquipCursorColorB0(0xff, 0xff, 0xff, 0);
CColorS10 sEquipCursorColorA1(0xb3, 0x9, 0xc0, 0);
CColorS10 sEquipCursorColorB1(0xff, 0xff, 0xff, 0);
nw4r::lyt::ArcResourceAccessor* sEquipChangeAccessor;

CEquipChange::CEquipChange()
    : mArcFile(0), mIconFile(0), mArcResAcc(0), mIconArcResAcc(0), mpLayout(0), mAnimIn(0), mAnimInfoIn(0),
      mAnimBoxIn(0), mLoaded(0), mState(EQUIP_CHANGE_STATE_IDLE), mReady(0), mIdle(1), mCursor(0), mPartyIndex(0),
      mItemBoxInfo(0, 0) {
    mItemBoxInfo = CItemBoxInfo(4, 0);
    mEquipItemBox = CEquipItemBox();
}

CEquipChange::~CEquipChange() {}

// Load both bind files (two string records at "menu/jp/EquipChange.arc") into file handles
// 0x24/0x28, then init the item-box info layout (0xA4) and the equip item box (0x2B0).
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

// Per-frame equip-change update. While visible (0x44), dispatch on state 0x48 (jump table 0..10) to
// the layout-anim waiters, then drive the layout vtable[0x38] hook and update the cursors / item
// info window / equip item box.
void CEquipChange::AdvanceScreen() {
    if (mLoaded == 0)
        return;
    // Retail jumptable_eu_805355B0 routing: states 0/3/8 (and >10) are
    // idle; the eight anim-waiter handlers sit on 1,2,4,5,6,7,9,10. The
    // interleaved no-op rows keep the dense table bound at 10.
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

// Draw the equip-change screen. Draws the main layout (mpLayout) when visible (0x44), then the two
// cursors (0x50/0x68) only when the sub-cursor (0x80) is idle, flags the item box (0x62B), and
// finally the item info window + sub-cursor + item box.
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

// Teardown of the equip-change screen. Release the two file handles, clear the visible flag, delete
// the layout object at 0x34 (guarded double-check), clear the global page flag, release both arc
// accessors and the 0x04 memory region, reset the three cursors, and close the item info window +
// box.
void CEquipChange::CleanupFiles() {
    closeFileHandle(&mArcFile);
    closeFileHandle(&mIconFile);
    // Retail hoists the mpLayout load above the mLoaded store and reuses the
    // loaded pointer across the guarded destroy call - keeping it in a local
    // pins it to a volatile reg instead of forcing a second callee-saved.
    nw4r::lyt::Layout* layout = mpLayout;
    mLoaded = 0;
    if (layout != 0) {
        // Layout deleting destructor (vtable +0x08, delete flag in r4)
        // via plain delete (same shape as CItemBoxInfo::closeItemBox1).
        delete layout;
        mpLayout = 0;
    }
    sEquipChangeAccessor = 0;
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

// Initialise the equip-change screen. When idle (0x48), set state 1, init the item-info window,
// repack the selection word and play the 0x6D sound.
void CEquipChange::InitScreen() {
    if (mState == EQUIP_CHANGE_STATE_IDLE) {
        mState = EQUIP_CHANGE_STATE_INIT;
        mIdle = 0;
        mItemBoxInfo.Open();
        mItemBoxInfo.HidePanes((u8)MapCursorToCat());
        u8 f99 = mPartyIndex;
        u32 cur38 = (u32)MapCursorToCat();
        u32 cur3a = (u32)MapCursorToSlot();
        CItemData* item = ResolveEquipItem();
        u16 packed = (u16)(((cur38 & 0xF) << 4) | (cur3a & 0xF));
        packed = (u16)(packed | ((u32)f99 << 8));
        mItemBoxInfo.SetItem(packed, item, 1);
        playUISound(0x6d);
    }
}

// Close the equip-change screen. From state 3, enter state 4, close the three cursors, advance the
// item-info window, reset the three layout slot animations and play the 0x6 sound.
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

// Advance the equip selection. When the box gates are closed, roll the cursor-run flag 0x98
// backwards past non-equipped slots, then refresh the equip info window; otherwise (both gates
// open) hand the input to the item box.
void CEquipChange::CursorPrev() {
    if (mEquipItemBox.getEIBOpenFlag() != 0) {
        if (mEquipItemBox.isEIBIdle() != 0)
            mEquipItemBox.eibNavLeft();
        return;
    }
    // Mirrors the fully-matched forward sibling EquipChange_CursorNext: temp-based
    // pre-wrap, one probe outside the rotated loop guarding entry, and a
    // plain decrement at the loop tail.
    u8 v = (u8)(mCursor - 1);
    mCursor = (s8)v;
    if ((s8)v < 0)
        mCursor = 13;
    u8 idx = (u8)MapCursorToSlot();
    if (idx != 0 && mSlotMarks[-1 + idx] == 0) {
        mCursor = (s8)(mCursor - 1);
        while (true) {
            if (mCursor < 0)
                mCursor = 13;
            idx = (u8)MapCursorToSlot();
            if (idx == 0)
                break;
            if (mSlotMarks[-1 + idx] != 0)
                break;
            mCursor = (s8)(mCursor - 1);
        }
    }
    RefreshCursorPos();
    u8 f99 = mPartyIndex;
    u32 cur38 = (u32)MapCursorToCat();
    u32 cur3a = (u32)MapCursorToSlot();
    CItemData* a8 = ResolveEquipItem();
    // Two-step pack (same shape as matched EquipChange_CursorNext): the shifted term
    // first makes MWCC fold the unshifted cur3a into the clrlwi base.
    u16 packed = (u16)(((cur38 & 0xF) << 4) | (cur3a & 0xF));
    packed = (u16)(packed | ((u32)f99 << 8));
    mItemBoxInfo.SetItem(packed, a8, 1);
    int v38 = MapCursorToCat();
    mItemBoxInfo.HidePanes((u8)v38);
    playUISound(1);
}

// When both item-box gates are closed, roll the cursor flag 0x98 forward past non-equipped slots,
// then refresh the equip info window; otherwise (both gates open) hand the input to the item box.
void CEquipChange::CursorNext() {
    if (mEquipItemBox.getEIBOpenFlag() != 0) {
        if (mEquipItemBox.isEIBIdle() != 0)
            mEquipItemBox.eibNavDown();
        return;
    }
    u8 v = (u8)(mCursor + 1);
    mCursor = (s8)v;
    if ((s8)v > 0xd)
        mCursor = 0;
    u8 idx = (u8)MapCursorToSlot();
    if (idx != 0 && mSlotMarks[-1 + idx] == 0) {
        mCursor = (s8)(mCursor + 1);
        while (true) {
            if (mCursor > 0xd)
                mCursor = 0;
            idx = (u8)MapCursorToSlot();
            if (idx == 0)
                break;
            if (mSlotMarks[-1 + idx] != 0)
                break;
            mCursor = (s8)(mCursor + 1);
        }
    }
    RefreshCursorPos();
    u8 f99 = mPartyIndex;
    u32 cur38 = (u32)MapCursorToCat();
    u32 cur3a = (u32)MapCursorToSlot();
    CItemData* a8 = ResolveEquipItem();
    // Two-step pack (same shape as matched EquipChange_OnAnim40ToSt7): the shifted term
    // first makes MWCC fold the unshifted cur3a into the clrlwi base.
    u16 packed = (u16)(((cur38 & 0xF) << 4) | (cur3a & 0xF));
    packed = (u16)(packed | ((u32)f99 << 8));
    mItemBoxInfo.SetItem(packed, a8, 1);
    int v38 = MapCursorToCat();
    mItemBoxInfo.HidePanes((u8)v38);
    playUISound(1);
}

// When both item-box gates are closed, remap the cursor-run flag 0x98 (see
// MapCursorToCat's 0/2/4/6/8/10/12->... mapping) and refresh the equip info window with
// the compressed selection word.
void CEquipChange::CursorUp() {
    if (mEquipItemBox.getEIBOpenFlag() != 0) {
        if (mEquipItemBox.isEIBIdle() != 0)
            mEquipItemBox.eibNavUp();
        return;
    }
    getPartyCount();
    switch (mCursor) {
    case 0: mCursor = 12; break;
    case 1: mCursor = 0; break;
    case 2: mCursor = 0; break;
    case 3: mCursor = 0; break;
    case 4: mCursor = 0; break;
    case 5: mCursor = 4; break;
    case 6: mCursor = 4; break;
    case 7: mCursor = 6; break;
    case 8: mCursor = 6; break;
    case 9: mCursor = 8; break;
    case 10: mCursor = 8; break;
    case 11: mCursor = 10; break;
    case 12: mCursor = 10; break;
    case 13: mCursor = 12; break;
    }
    RefreshCursorPos();
    u8 f99 = mPartyIndex;
    u32 cur38 = (u32)MapCursorToCat();
    u32 cur3a = (u32)MapCursorToSlot();
    CItemData* a8 = ResolveEquipItem();
    // Two-step pack (same shape as matched EquipChange_OnAnim40ToSt7): the shifted term
    // first makes MWCC fold the unshifted cur3a into the clrlwi base.
    u16 packed = (u16)(((cur38 & 0xF) << 4) | (cur3a & 0xF));
    packed = (u16)(packed | ((u32)f99 << 8));
    mItemBoxInfo.SetItem(packed, a8, 1);
    int v38 = MapCursorToCat();
    mItemBoxInfo.HidePanes((u8)v38);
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
    case 0: mCursor = 4; break;
    case 1: mCursor = 4; break;
    case 2: mCursor = 4; break;
    case 3: mCursor = 4; break;
    case 4: mCursor = 6; break;
    case 5: mCursor = 6; break;
    case 6: mCursor = 8; break;
    case 7: mCursor = 8; break;
    case 8: mCursor = 10; break;
    case 9: mCursor = 10; break;
    case 10: mCursor = 12; break;
    case 11: mCursor = 12; break;
    case 12: mCursor = 0; break;
    case 13: mCursor = 0; break;
    }
    RefreshCursorPos();
    u8 f99 = mPartyIndex;
    u32 cur38 = (u32)MapCursorToCat();
    u32 cur3a = (u32)MapCursorToSlot();
    CItemData* a8 = ResolveEquipItem();
    // Two-step pack (same shape as matched EquipChange_OnAnim40ToSt7).
    u16 packed = (u16)(((cur38 & 0xF) << 4) | (cur3a & 0xF));
    packed = (u16)(packed | ((u32)f99 << 8));
    mItemBoxInfo.SetItem(packed, a8, 1);
    int v38 = MapCursorToCat();
    mItemBoxInfo.HidePanes((u8)v38);
    playUISound(1);
}

void CEquipChange::ConfirmSort() {
    if (mEquipItemBox.getEIBOpenFlag() != 0 && mEquipItemBox.isEIBIdle() != 0)
        mEquipItemBox.eibConfirmSort();
}

// When both item-box gates are open, either reset the box cursor (eibHandleSubPage) or open the
// sub-page (finishEIBEntry) depending on eibInputBlocked, entering state 9.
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

// Item-box confirm / apply flow. When the box gates are open and not sub-paging, finalize the
// selection (eibApplySelect pack) and hand off to EquipChange_RefreshCategory. The gate-closed
// branch refuses when the character is busy or the selection points at an empty / locked slot.
void CEquipChange::ConfirmSelect() {
    if (mEquipItemBox.getEIBOpenFlag() != 0) {
        if (mEquipItemBox.isEIBIdle() == 0)
            return;
        if (mEquipItemBox.isEIBInSlotSelect() != 0) {
            mEquipItemBox.stepEIBSysWin2();
            return;
        }
        // .L_80204A14
        if (mEquipItemBox.isEIBSelectBlocked() == 0) {
            playUISound(5);
            return;
        }
        // .L_80204A30
        mEquipItemBox.handleEIBConfirm();
        RebuildCursorList();
        u8 cat = mPartyIndex;
        int cur38 = MapCursorToCat();
        int cur3a = MapCursorToSlot();
        CItemData* a8 = ResolveEquipItem();
        // Two-step pack (same shape as matched EquipChange_OnAnim40ToSt7).
        u16 packed = (u16)(((cur38 & 0xF) << 4) | (cur3a & 0xF));
        packed = (u16)(packed | ((u32)cat << 8));
        mEquipItemBox.eibApplySelect(packed, a8);
        RefreshCategory(mPartyIndex);
        return;
    }
    // gate closed branch (.L_80204A8C)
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
    // .L_80204B14: reset the three layout slot animations and close the cursors.
    mpLayout->SetAnimationEnable(mAnimInfoIn, 0);
    mpLayout->SetAnimationEnable(mAnimIn, 0);
    mpLayout->SetAnimationEnable(mAnimBoxIn, 1);
    mState = EQUIP_CHANGE_STATE_CONFIRM_ANIM;
    mIdle = 0;
    mCur14.SetVisible(0);
    mCur15.SetVisible(0);
    playUISound(3);
}

// Apply the equip change for the given category. Packs the item-box info (calcItemBoxPaneVec),
// drives the sub-cursor vtable[0x10] hook with the packed buffer and activates the sub-cursor,
// refreshes the item info window, then resolves the item under the cursor: category 3 re-equips the
// weapon row (obj+0x26) unless the equipped count is below the selection, otherwise it re-equips
// the sub-cursor row via the 0x806682A0 category table and the obj u16 id fields. When the cursor
// cannot be placed (flag 0) the refresh block re-runs.
void CEquipChange::RefreshCategory(u8 cat) {
    s16 ids[5];
    int idx;
    CItemData* item;
    mPartyIndex = cat;
    nw4r::math::VEC3 buf = mItemBoxInfo.GetSlotPos(cat);
    mSubCur.setRootPaneTranslate(&buf);
    mSubCur.SetActive();
    RebuildCursorList();
    mItemBoxInfo.HidePanes((u8)MapCursorToCat());
    u8 f99 = mPartyIndex;
    int cur38 = MapCursorToCat();
    int cur3a = MapCursorToSlot();
    if ((u8)cur38 == 3) {
        int flag = 0;
        cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
        if ((u8)cur3a <= 3) {
            s16 id = obj->equip.items[5];
            if (id != -1) {
                item = CItemBlock::getKindItem(2, id);
                if (item != NULL && item->mBits != 0) {
                    u8 slotNum = (u8)item->getImpl()->getSlotNum(item);
                    if (slotNum >= (u8)cur3a)
                        flag = 1;
                    else
                        mCursor = slotNum;
                } else {
                    mCursor = 0;
                }
            } else {
                mCursor = 0;
            }
        } else {
            idx = (u8)cur3a - 4;
            ids[0] = obj->equip.items[0];
            ids[1] = obj->equip.items[1];
            ids[2] = obj->equip.items[2];
            ids[3] = obj->equip.items[3];
            ids[4] = obj->equip.items[4];
            u8 kinds[5] = { 4, 5, 6, 7, 8 };
            s16 id = ids[idx];
            if (id != -1) {
                CItemData* item = CItemBlock::getKindItem(kinds[idx], id);
                if (item != NULL && item->mBits != 0) {
                    if ((u8)item->getImpl()->getSlotNum(item) != 0)
                        flag = 1;
                }
            }
            if (flag == 0)
                mCursor = (s8)(idx * 2 + 4);
        }
        if (flag == 0) {
            RebuildCursorList();
            mItemBoxInfo.HidePanes((u8)MapCursorToCat());
            RefreshCursorPos();
            f99 = mPartyIndex;
            cur38 = MapCursorToCat();
            cur3a = MapCursorToSlot();
        }
    }
    u16 packed = (u16)(((cur38 & 0xF) << 4) | (cur3a & 0xF));
    packed = (u16)(packed | ((u32)f99 << 8));
    mItemBoxInfo.SetItem(packed, ResolveEquipItem(), 1);
    if (mEquipItemBox.getEIBOpenFlag() != 0)
        mEquipItemBox.eibOpenPages(packed, 0, 1);
}

// mCursor (s8) maps 0/4/6/8/10/12 -> 2/4/5/6/7/8, anything else -> 3.
int CEquipChange::MapCursorToCat() {
    signed char value = mCursor;
    if (value == 0)
        return 2;
    if (value == 4)
        return 4;
    if (value == 6)
        return 5;
    if (value == 8)
        return 6;
    if (value == 10)
        return 7;
    if (value == 12)
        return 8;
    return 3;
}

// mCursor (s8) maps 1/2/3 to the weapon gem slots 1..3 and 5/7/9/11/13 to slots 4..8, one per
// armor piece. The equipment rows themselves (0/4/6/8/10/12, see MapCursorToCat) have no slot and
// return 0.
int CEquipChange::MapCursorToSlot() {
    switch (mCursor) {
    case 1: return 1;
    case 2: return 2;
    case 3: return 3;
    case 5: return 4;
    case 7: return 5;
    case 9: return 6;
    case 11: return 7;
    case 13: return 8;
    default: return 0;
    }
}


// Main equip-change flow. Returns 0 when the character is busy and the cursor sits on a non-
// equippable slot, when the item-box gates reject, when the selected slot is empty/locked, or when
// a category-restricted item cannot be equipped; 1 after the generic refresh; 2/3 from the weapon-
// row paths.
int CEquipChange::RunMainFlow() {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
    if (obj->mParam.mNamed == 1) {
        s8 cur = mCursor;
        if (cur == 0 || cur == 4 || cur == 6 || cur == 8 || cur == 10 || cur == 12)
            return 0;
    }
    if (mEquipItemBox.getEIBOpenFlag() == 0 && mCursor == 0)
        return 0;
    int cat = MapCursorToCat();
    if (mEquipItemBox.getEIBOpenFlag() != 0) {
        if (mEquipItemBox.eibRowMatches() == 0)
            return 0;
        cat = mEquipItemBox.getEIBSelCat();
    }
    if ((u8)cat != 3) {
    switch ((u8)cat) {
    case 2: {
        s16 id = obj->equip.items[5];
        if (id == -1)
            return 0;
        CItemData* item = CItemBlock::getKindItem(2, id);
        if (item != NULL && item->mBits != 0) {
            bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                          item->mWord.mId) == 1;
            if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                return 0;
        }
        obj->setEquipSlot5(-1);
        break;
    }
    case 4: {
        s16 id = obj->equip.items[0];
        if (id == -1)
            return 0;
        CItemData* item = CItemBlock::getKindItem(4, id);
        if (item != NULL && item->mBits != 0) {
            bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                          item->mWord.mId) == 1;
            if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                return 0;
        }
        obj->setEquipSlot0(-1);
        break;
    }
    case 5: {
        s16 id = obj->equip.items[1];
        if (id == -1)
            return 0;
        CItemData* item = CItemBlock::getKindItem(5, id);
        if (item != NULL && item->mBits != 0) {
            bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                          item->mWord.mId) == 1;
            if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                return 0;
        }
        obj->setEquipSlot1(-1);
        break;
    }
    case 6: {
        s16 id = obj->equip.items[2];
        if (id == -1)
            return 0;
        CItemData* item = CItemBlock::getKindItem(6, id);
        if (item != NULL && item->mBits != 0) {
            bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                          item->mWord.mId) == 1;
            if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                return 0;
        }
        obj->setEquipSlot2(-1);
        break;
    }
    case 7: {
        s16 id = obj->equip.items[3];
        if (id == -1)
            return 0;
        CItemData* item = CItemBlock::getKindItem(7, id);
        if (item != NULL && item->mBits != 0) {
            bool isKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                          item->mWord.mId) == 1;
            if (isKeep && getGameFlag(FLAG_GAME_CLEAR) == 0)
                return 0;
        }
        obj->setEquipSlot3(-1);
        break;
    }
    case 8: {
        s16 id = obj->equip.items[4];
        if (id == -1)
            return 0;
        CItemData* item = CItemBlock::getKindItem(8, id);
        if (item != NULL && item->mBits != 0) {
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
            if (slot->object != 0) {
                getCfObjectPc(slot->object)->setupFrame(0);
            }
        }
    }
    playUISound(0x76);
    } else {
    // (u8)cat == 3 - weapon-row path: resolve the sub-cursor, reject
    // empty/locked slots, then equip the row item through the item-impl
    // vtable[0x44] hook.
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
    case 1: case 2: case 3: cat = 2; break;
    case 4: cat = 4; break;
    case 5: cat = 5; break;
    case 6: cat = 6; break;
    case 7: cat = 7; break;
    case 8: cat = 8; break;
    }
    int gem;
    if ((u8)v == 2)
        gem = 1;
    else
        gem = (u8)v == 3 ? 2 : 0;
    s16 id = -1;
    switch ((u8)cat) {
    case 2: id = obj->equip.items[5]; break;
    case 4: id = obj->equip.items[0]; break;
    case 5: id = obj->equip.items[1]; break;
    case 6: id = obj->equip.items[2]; break;
    case 7: id = obj->equip.items[3]; break;
    case 8: id = obj->equip.items[4]; break;
    default: break;
    }
    CItemData* item = CItemBlock::getKindItem((u8)cat, id);
    if (item != 0 && item->mBits != 0) {
        CItemImpl* inst = item->getImpl();
        inst->setSlotGemId(item, (u8)gem, -1);
    }
    RebuildCursorList();
    mItemBoxInfo.HidePanes((u8)MapCursorToCat());
    // Lifetimes mirror retail: f99 (r28) and cur38 (r29) feed rlwimi inserts
    // into the packed word based on the fresh EquipChange_MapCursorToSlot low nibble.
    u8 f99 = mPartyIndex;
    int cur38 = MapCursorToCat();
    int cur3a = MapCursorToSlot();
    u16 packed = (u16)(((cur38 & 0xF) << 4) | (cur3a & 0xF));
    packed = (u16)(packed | ((u32)f99 << 8));
    mItemBoxInfo.SetItem(packed, ResolveEquipItem(), 1);
    if (mEquipItemBox.getEIBOpenFlag() != 0)
        mEquipItemBox.eibOpenPages(packed, 0, 1);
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

// Cursor 3 is selected AND the per-slot byte at self[idx+0x99] (index from
// EquipChange_MapCursorToSlot) equals 2.
int CEquipChange::GetLockedState() {
    if ((u8)MapCursorToCat() == 3) {
        u8 idx = (u8)MapCursorToSlot();
        if (mSlotMarks[-1 + idx] == 2)
            return 2;
    }
    return 0;
}

// Sub-cursor busy returns 0x2E; otherwise key the state byte (>=2 => sub-page open flag) and the
// item-box gate: gate open routes to eibHudPrompt, gate closed picks a menu id from the cursor
// state.
int CEquipChange::GetMenuId() {
    if (mSubCur.BothSubPanesOn() != 0)
        return 0x2E;
    u8 b = getPartyCount();
    int flag = (int)((u32)(1 - b) >> 31);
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

// Resolve the currently-equipped item's resource id from the active category (box gate open:
// getEIBSelCat category; gate closed: mCursor) and the per-category item id read from the bdat row
// (obj+off).
int CEquipChange::GetEquippedResId(u32 param) {
    if (mEquipItemBox.getEIBOpenFlag() != 0) {
        if (param == 0 && mEquipItemBox.isEIBCatMatch() == 0)
            return 0;
        cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
        // signed compare (retail cmpi chain) - category value 2/4/5/6/7/8
        int selCat = (u8)mEquipItemBox.getEIBSelCat();
        CItemData* item;
        switch (selCat) {
        case 2: item = CItemBlock::getKindItem(2, obj->equip.items[5]); break;
        case 4: item = CItemBlock::getKindItem(4, obj->equip.items[0]); break;
        case 5: item = CItemBlock::getKindItem(5, obj->equip.items[1]); break;
        case 6: item = CItemBlock::getKindItem(6, obj->equip.items[2]); break;
        case 7: item = CItemBlock::getKindItem(7, obj->equip.items[3]); break;
        case 8: item = CItemBlock::getKindItem(8, obj->equip.items[4]); break;
        default: return 0;
        }
        // tail duplicated per branch in retail (.L_80205894 / .L_80205960)
        if (item != NULL && item->mBits != 0)
            return item->mBits >> 20;
    } else {
        // box gate closed - key off the cursor-run flag mCursor
        cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
        s8 cursorRun = mCursor;
        CItemData* item;
        // retail chain tests 0/4/6/8/10/11 (extsb. + cmpwi, all tests first)
        switch (cursorRun) {
        case 0: item = CItemBlock::getKindItem(2, obj->equip.items[5]); break;
        case 4: item = CItemBlock::getKindItem(4, obj->equip.items[0]); break;
        case 6: item = CItemBlock::getKindItem(5, obj->equip.items[1]); break;
        case 8: item = CItemBlock::getKindItem(6, obj->equip.items[2]); break;
        case 10: item = CItemBlock::getKindItem(7, obj->equip.items[3]); break;
        case 11: item = CItemBlock::getKindItem(8, obj->equip.items[4]); break;
        default: return 0;
        }
        if (item != NULL && item->mBits != 0)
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

// When the 0x38 anim finishes, reset the three layout slot animations via the 0x34 object's
// vtable[0x2C] hook and enter state 2.
void CEquipChange::TickOpenAnim() {
    if (advanceAnimTransform(mAnimIn, 1.0f) == 0)
        return;
    mpLayout->SetAnimationEnable(mAnimBoxIn, 0);
    mpLayout->SetAnimationEnable(mAnimIn, 0);
    mpLayout->SetAnimationEnable(mAnimInfoIn, 1);
    mState = EQUIP_CHANGE_STATE_OPEN_ANIM;
}

// When the 0x3C anim finishes, refresh the item info window (calcItemBoxPaneVec pack), drive the
// sub-cursor vtable[0x10] hook with the packed buffer, close the sub-cursor, and reset state via
// EquipChange_RefreshCursorPos.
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

// When the 0x3C anim finishes, reset the three layout slot animations via the 0x34 object's
// vtable[0x2C] hook and enter state 5. Sibling of EquipChange_OnAnim38ToSt2 (guard on mAnimIn,
// state 2).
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

// When the 0x40 anim finishes, repack the equip info (setEIBBoxInfo/80287DB4 with the packed
// (mPartyIndex<<8 | cur38<<4 | cur3a) word) and re-init the box, entering state 7.
void CEquipChange::TickBoxOpenAnim() {
    if (advanceAnimTransform(mAnimBoxIn, 1.0f) == 0)
        return;
    u8 f99 = mPartyIndex;
    int cur38 = MapCursorToCat();
    int cur3a = MapCursorToSlot();
    mEquipItemBox.setEIBBoxInfo(&mItemBoxInfo);
    CItemData* a8 = ResolveEquipItem();
    u16 packed = (u16)(((cur38 & 0xF) << 4) | (cur3a & 0xF));
    packed = (u16)(packed | ((u32)f99 << 8));
    mEquipItemBox.eibOpenPages(packed, a8, 0);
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

// When the box sub-page gate is open, refresh the equip info window with the packed selection word
// and enter state 0xA.
void CEquipChange::OnApplyToStA() {
    if (mEquipItemBox.isEIBIdle() == 0)
        return;
    mState = EQUIP_CHANGE_STATE_APPLY_ANIM;
    u8 f99 = mPartyIndex;
    int lo = MapCursorToCat();
    int hi = MapCursorToSlot();
    int packed = ((lo & 0xF) << 4) | (hi & 0xF);
    CItemData* m = ResolveEquipItem();
    mItemBoxInfo.SetItem((u16)(packed | ((u32)f99 << 8)), m, 1);}

// When the 0x40 anim finishes, enter state 3 and refresh.
void CEquipChange::TickBoxCloseAnim() {
    if (AnimRewindFrame(mAnimBoxIn, 1.0f) != 0) {
        mState = EQUIP_CHANGE_STATE_ACTIVE;
        mIdle = 1;
        RefreshCursorPos();
    }
}

// When both file handles (0x34, 0x30) are set, load the retail bind data and clear the cursor-run
// flag 0x98.
void CEquipChange::MaybeRebuild() {
    if (mpLayout == 0 || mIconArcResAcc == 0) {
        return;
    }
    RebuildCursorList();
    mReady = 1;
    mLoaded = 1;
    mCursor = 0;
}

// Refresh the equip-cursor positions: the pane of the current position, scaled by "nul_btn" and
// "nul_proportion", places the equipment cursor (0x50) or the gem-slot cursor (0x68).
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

    if (mCursor == 0 || mCursor == 4 || mCursor == 6 ||
        mCursor == 8 || mCursor == 10 || mCursor == 12) {
        mCur14.setRootPaneTranslate(&pos);
        mCur14.SetVisible(1);
        mCur15.SetVisible(0);
    } else {
        mCur15.setRootPaneTranslate(&pos);
        mCur15.SetVisible(1);
        mCur14.SetVisible(0);
    }
}


// Full refresh of the equip-change screen. Reads the current character's equipped rows out of the
// bdat character data, resolves each category row to an item through CItemBlock::getKindItem, then walks the
// layout panes: the three weapon-slot panes (loop 1) show either the directly equipped item (impl
// slot lookup), a bdat-rebuilt entry (impl v9 packed record), or an empty label; the five
// armour-category panes (loop 2) mirror the same three-way split using the category items cached up
// front. Every processed entry is appended to the cursor record array handed to CEqChCursorRec::set
// so the cursors land on real entries only.
void CEquipChange::RebuildCursorList() {
    s16 headId;
    s16 bodyId;
    s16 armId;
    s16 waistId;
    s16 legId;
    CItemData* weapon;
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
    waistId = obj->equip.items[3];
    legId = obj->equip.items[4];
    weapon = CItemBlock::getKindItem(2, obj->equip.items[5]);
    CItemData* armor[5];
    armor[0] = CItemBlock::getKindItem(4, headId);
    armor[1] = CItemBlock::getKindItem(5, bodyId);
    armor[2] = CItemBlock::getKindItem(6, armId);
    armor[3] = CItemBlock::getKindItem(7, waistId);
    armor[4] = CItemBlock::getKindItem(8, legId);

    LayoutSetTextBoxFmtValue(mpLayout, "txt_num00", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_num01", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_num02", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_num03", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_num04", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_num05", "", 0);

    if (weapon != NULL) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_wpname00",
                                 weapon->getImpl()->getName(weapon), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_wpname00_1",
                                 weapon->getImpl()->getName(weapon), 0);
        u8 slotNum = weapon->getImpl()->getSlotNum(weapon);
        if (slotNum != 0) {
            LayoutSetTextBoxFmtValue(mpLayout, "txt_num00", getErrMesText16(), 0);
            PaneMatSetTevColorsByName(mpLayout, "txt_num00", &sEquipCursorColorA0, &sEquipCursorColorB0);
        }

        for (u8 i = 0; i < 3; i++) {
            BdatHeader* list = NULL;
            u16 skillId = 0;
            char gemPane[0x20];
            char gemPane1[0x20];
            char iconPane[0x20];
            char slotPane[0x20];
            char text[0x20];
            sprintf(gemPane, "txt_crysname%02d", i);
            sprintf(gemPane1, "txt_crysname%02d_1", i);
            sprintf(iconPane, "pic_crys%02d", i);
            sprintf(slotPane, "pic_slot%02d", i);
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(slotPane, true);
            pane->SetVisible(true);
            TPLPalette* tex =
                static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", NULL));
            if (i < slotNum) {
                s16 gemId = weapon->getImpl()->getSlotGemId(weapon, i);
                if (gemId != -1) {
                    CItemData* gem = CItemBlock::getKindItem(3, gemId);
                    if (gem != NULL) {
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
                        case 0: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys00.tpl", NULL)); break;
                        case 4: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys01.tpl", NULL)); break;
                        case 5: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys02.tpl", NULL)); break;
                        case 6: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys03.tpl", NULL)); break;
                        case 7: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys04.tpl", NULL)); break;
                        case 8: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys05.tpl", NULL)); break;
                        case 9: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys06.tpl", NULL)); break;
                        }
                    }
                } else {
                    CItemRec* rec = weapon->getImpl()->getSlotGem(weapon, i);
                    if (rec != NULL && rec->mSlot.mEnabled != 0) {
                        list = cf::CfBdat::spBtlSkillListFileData;
                        skillId = rec->mSlot.mId;
                        s16 value = rec->mWord.mValue;
                        mSlotMarks[slotCount++] = 2;
                        recs[recCount++].set(CEqChCursorRec(skillId, value));
                        char* rankName = BdatTouchStringCell("MNU_item", "name", 30 - (rec->mWord.mRank - 1));
                        sprintf(text, "%s%s", BdatGetPtrDirect(list, "name", skillId), rankName);
                        u8 atr = BdatGetU8Direct(list, "atr_type", skillId);
                        switch (atr) {
                        case 0: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys00.tpl", NULL)); break;
                        case 4: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys01.tpl", NULL)); break;
                        case 5: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys02.tpl", NULL)); break;
                        case 6: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys03.tpl", NULL)); break;
                        case 7: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys04.tpl", NULL)); break;
                        case 8: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys05.tpl", NULL)); break;
                        case 9: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys06.tpl", NULL)); break;
                        }
                        LayoutSetTextBoxFmtValue(mpLayout, "txt_num00", getErrMesText15(), 0);
                        PaneMatSetTevColorsByName(mpLayout, "txt_num00", &sEquipCursorColorA1, &sEquipCursorColorB1);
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
            LayoutSetTextBoxText(mpLayout, gemPane, text, 0);
            LayoutSetTextBoxText(mpLayout, gemPane1, text, 0);
            if (tex != NULL)
                PaneSetTexPaletteByName(mpLayout, iconPane, tex);
        }
    }

    for (u8 i = 0; i < 5; i++) {
        BdatHeader* list = NULL;
        u16 skillId = 0;
        char namePane[0x20];
        char namePane1[0x20];
        char gemPane[0x20];
        char gemPane1[0x20];
        char iconPane[0x20];
        char slotPane[0x20];
        char text[0x20];
        sprintf(namePane, "txt_wpname%02d", i + 1);
        sprintf(namePane1, "txt_wpname%02d_1", i + 1);
        sprintf(gemPane, "txt_crysname%02d", i + 3);
        sprintf(gemPane1, "txt_crysname%02d_1", i + 3);
        sprintf(iconPane, "pic_crys%02d", i + 3);
        sprintf(slotPane, "pic_slot%02d", i + 3);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(slotPane, true);
        pane->SetVisible(true);
        TPLPalette* tex =
            static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", NULL));
        CItemData* item = armor[i];
        if (item != NULL) {
            LayoutSetTextBoxFmtValue(mpLayout, namePane,
                                     item->getImpl()->getName(item), 0);
            LayoutSetTextBoxFmtValue(mpLayout, namePane1,
                                     item->getImpl()->getName(item), 0);
            u8 slotNum = item->getImpl()->getSlotNum(item);
            if (slotNum != 0) {
                char numPane[0x20];
                sprintf(numPane, "txt_num%02d", i + 1);
                LayoutSetTextBoxFmtValue(mpLayout, numPane, getErrMesText16(), 0);
                PaneMatSetTevColorsByName(mpLayout, numPane, &sEquipCursorColorA0, &sEquipCursorColorB0);
                s16 gemId = item->getImpl()->getSlotGemId(item, 0);
                if (gemId != -1) {
                    CItemData* gem = CItemBlock::getKindItem(3, gemId);
                    if (gem != NULL) {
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
                        case 0: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys00.tpl", NULL)); break;
                        case 4: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys01.tpl", NULL)); break;
                        case 5: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys02.tpl", NULL)); break;
                        case 6: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys03.tpl", NULL)); break;
                        case 7: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys04.tpl", NULL)); break;
                        case 8: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys05.tpl", NULL)); break;
                        case 9: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys06.tpl", NULL)); break;
                        }
                    }
                } else {
                    CItemRec* rec = item->getImpl()->getSlotGem(item, 0);
                    if (rec != NULL && rec->mSlot.mEnabled != 0) {
                        list = cf::CfBdat::spBtlSkillListFileData;
                        skillId = rec->mSlot.mId;
                        s16 value = rec->mWord.mValue;
                        mSlotMarks[slotCount++] = 2;
                        recs[recCount++].set(CEqChCursorRec(skillId, value));
                        char* rankName = BdatTouchStringCell("MNU_item", "name", 30 - (rec->mWord.mRank - 1));
                        sprintf(text, "%s%s", BdatGetPtrDirect(list, "name", skillId), rankName);
                        u8 atr = BdatGetU8Direct(list, "atr_type", skillId);
                        switch (atr) {
                        case 0: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys00.tpl", NULL)); break;
                        case 4: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys01.tpl", NULL)); break;
                        case 5: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys02.tpl", NULL)); break;
                        case 6: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys03.tpl", NULL)); break;
                        case 7: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys04.tpl", NULL)); break;
                        case 8: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys05.tpl", NULL)); break;
                        case 9: tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys06.tpl", NULL)); break;
                        }
                        LayoutSetTextBoxFmtValue(mpLayout, numPane, getErrMesText15(), 0);
                        PaneMatSetTevColorsByName(mpLayout, numPane, &sEquipCursorColorA1, &sEquipCursorColorB1);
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
            LayoutSetTextBoxFmtValue(mpLayout, namePane, none, 0);
            LayoutSetTextBoxFmtValue(mpLayout, namePane1, none, 0);
            mSlotMarks[slotCount++] = 0;
            sprintf(text, "%s", none);
            pane->SetVisible(false);
        }
        LayoutSetTextBoxText(mpLayout, gemPane, text, 0);
        LayoutSetTextBoxText(mpLayout, gemPane1, text, 0);
        if (tex != NULL)
            PaneSetTexPaletteByName(mpLayout, iconPane, tex);
    }
}

void CEqChCursorRec::set(const CEqChCursorRec& other) {
    mSkillId = other.mSkillId;
    mValue = other.mValue;
}

// Resolve the item record under the current equip-change selection. Non-weapon categories look the
// per-category equipped id up in the bdat row and return CItemBlock::getKindItem(cat, id).
CItemData* CEquipChange::ResolveEquipItem() {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex));
    int gem;
    int cat = MapCursorToCat();
    if ((u8)cat != 3) {
        s16 id = -1;
        switch ((u8)cat) {
        case 2: id = obj->equip.items[5]; break;
        case 4: id = obj->equip.items[0]; break;
        case 5: id = obj->equip.items[1]; break;
        case 6: id = obj->equip.items[2]; break;
        case 7: id = obj->equip.items[3]; break;
        case 8: id = obj->equip.items[4]; break;
        }
        return CItemBlock::getKindItem((u8)cat, id);
    }

    int slot = MapCursorToSlot();
    u8 cursor = (u8)slot;
    u8 mark = mSlotMarks[cursor - 1];
    if (mark == 0)
        return NULL;
    if (mark == 1)
        return NULL;
    switch (cursor) {
    case 1: case 2: case 3: cat = 2; break;
    case 4: cat = 4; break;
    case 5: cat = 5; break;
    case 6: cat = 6; break;
    case 7: cat = 7; break;
    case 8: cat = 8; break;
    }
    if ((u8)slot == 2)
        gem = 1;
    else
        gem = (u8)slot == 3 ? 2 : 0;
    s16 id = -1;
    switch ((u8)cat) {
    case 2: id = obj->equip.items[5]; break;
    case 4: id = obj->equip.items[0]; break;
    case 5: id = obj->equip.items[1]; break;
    case 6: id = obj->equip.items[2]; break;
    case 7: id = obj->equip.items[3]; break;
    case 8: id = obj->equip.items[4]; break;
    }
    CItemData* item = CItemBlock::getKindItem((u8)cat, id);
    if (item != NULL && item->mBits != 0) {
        CItemRec* rec = item->getImpl()->getSlotGem(item, (u8)gem);
        if (rec != NULL && rec->mSlot.mEnabled == 0) {
            // Socketed gem from the inventory.
            u32 gemId = item->getImpl()->getSlotGemId(item, (u8)gem);
            return CItemBlock::getKindItem(3, (s16)gemId);
        }
        if (rec != NULL) {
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
    return NULL;
}

// File-load event handler for the two bind files loaded by LoadFiles. Handle-2
// branch only attaches the second accessor and caches it in the global page flag.
bool CEquipChange::OnFileEvent(CEventFile* file) {
    // Declared up-front; `scratch` holds the colour-source pane in branch 1
    // and the second file's data pointer in branch 2 (retail shares one
    // callee-saved register between both).
    void* scratch;
    void* data;
    if (mArcFile == file->mFileHandle) {
        int memHandle = (int)mtl::MemManager::getHandleMEM2();
        mMemRegion.createRegion(memHandle,
                                                 0xE000, "CEquipChange", 1);
        CLayoutRegionScope host(&mMemRegion);
        CFileHandle* handle = mArcFile;
        data = handle->getData();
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
        if (battleFont02 != NULL) {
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

        // Cursor colour palette: read both highlight pairs off the pane and
        // copy them into the sdata2 colour tables, propagating the alpha
        // halves to the paired entries.
        // Retail materializes the full symbol address here (fresh lis/addi),
        // not the cached base pointer.
        scratch = mpLayout->GetRootPane()->FindPaneByName("txt_num01", true);
        sEquipCursorSrcColorA = PaneMatGetS16Quad((nw4r::lyt::Pane*)scratch, 0);
        sEquipCursorSrcColorB = PaneMatGetS16Quad((nw4r::lyt::Pane*)scratch, 1);
        // The tint colours keep the layout's alpha.
        sEquipCursorColorA0.a = sEquipCursorSrcColorA.a;
        sEquipCursorColorB0.a = sEquipCursorSrcColorB.a;
        sEquipCursorColorA1.a = sEquipCursorSrcColorA.a;
        sEquipCursorColorB1.a = sEquipCursorSrcColorB.a;

        // Build each cursor from a stack temporary, copy it into place, run
        // its reset hook, then advance to the next one. Retail reloads the
        // accessor from mArcResAcc at every use (never cached in a register).
        mCur14 = CCur14(mArcResAcc);
        mCur14.initLayout();

        mCur15 = CCur15(mArcResAcc);
        mCur15.initLayout();

        mSubCur = CSubCur(mArcResAcc);
        mSubCur.initLayout();

        mSubCur.ShowTwoSubPanes(0);
        MaybeRebuild();
        mArcFile = 0;
        mMemRegion.validateHeap();
        return true;
    }
    if (mIconFile == file->mFileHandle) {
        int memHandle = (int)mtl::MemManager::getHandleMEM2();
        mIconMemRegion.createRegion(memHandle,
                                                 0x100, "CEquipChangeTex", 1);
        CLayoutRegionScope host(&mIconMemRegion);
        CFileHandle* handle = mIconFile;
        scratch = handle->getData();
        mtl::MemManager::setMemInitFlag(false);
        nw4r::lyt::ArcResourceAccessor* acc = CLibLayout::createArcResourceAccessor();
        mIconArcResAcc = acc;
        acc->Attach(scratch, "arc");
        // Cache the second accessor in the global equip-page flag slot.
        sEquipChangeAccessor = mIconArcResAcc;
        MaybeRebuild();
        mIconFile = 0;
        mIconMemRegion.validateHeap();
        return true;
    }
    return false;
}
