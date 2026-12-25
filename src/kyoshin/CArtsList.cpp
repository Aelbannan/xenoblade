// The list of arts in the arts menu. The unit is named after its only class with RTTI,
// CArtsList: its memory region and its archive menu/jp/ArtsList.arc have the same name.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/CLibLayout.hpp"

#include "kyoshin/CArtsList.hpp"
#include <types.h>
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include <stdio.h>
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/code_8028130C.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <nw4r/lyt.h>
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <nw4r/ut/ut_PackedFont.h>

#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/CUICfManager.hpp"

CArtsPcSelect::CArtsPcSelect(nw4r::lyt::Layout* a, nw4r::lyt::ArcResourceAccessor* b) {
    mpLayout = a;
    mArcResAcc = b;
    mCursorLayout = 0;
    mCursorAnimLoop = 0;
    mCursorAnimOn = 0;
    mIndex = 0;
    mCursorVisible = 0;
    mIdle = 1;
    mIsNext = 0;
    mState = ARTS_CURSOR_LOOP;
    mPcCount = 0;
}

CArtsPcSelect::~CArtsPcSelect() {}

void CArtsPcSelect::load() {
    nw4r::lyt::Pane* anchor;
    nw4r::lyt::Pane* rootPane;
    u8 i;

    updatePartyList(1);
    for (i = 0; i < getPartyCount(); i++) {
        u8 v = getPartyPcId(i);
        if (v != 0) {
            cf::CtrlObjectParamWork::getCharEntry(v)->syncParamFromActorEx(1);
        }
    }

    buildPcList();

    buildLayout(&mCursorLayout, mArcResAcc,
                  "mf00_reg00_curs01.brlyt");
    bindLayoutAnimTransform(mCursorLayout, &mCursorAnimLoop,
                  mArcResAcc, "mf00_reg00_curs01_roop.brlan");
    bindLayoutAnimTransform(mCursorLayout, &mCursorAnimOn,
                  mArcResAcc, "mf00_reg00_curs01_on.brlan");
    mCursorLayout->SetAnimationEnable(mCursorAnimOn, 0);
    mCursorLayout->SetAnimationEnable(mCursorAnimLoop, 1);
    mCursorLayout->Animate(0);

    char* name = BdatTouchStringCell("MNU_battle", "name", 0x17);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_rd_ap", name, 0);

    char* label = BdatTouchStringCell("MNU_battle", "name", 0x18);
    char buf[0x18];
    sprintf(buf, "%d%s", 0, label);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ap00", label, 0);

    mCursorLayout->GetRootPane()->FindPaneByName("nul_01", 1)->SetVisible(false);
    mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow00_l01", 1)->SetVisible(false);
    mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow00_r01", 1)->SetVisible(false);

    anchor =
        mpLayout->GetRootPane()->FindPaneByName("nul_pc", 1);
    rootPane =
        mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
    nw4r::math::VEC3 pos = nw4r::math::VEC3(ScalePaneWorldPos(anchor, rootPane, mpLayout->GetRootPane()));
    mCursorLayout->GetRootPane()->SetTranslate(pos);

    // Nobody to switch to: no L and R marks.
    if (getPartyCount() <= 1) {
        mpLayout->GetRootPane()->FindPaneByName("pic_pcbs01", 1)->SetVisible(false);
        mpLayout->GetRootPane()->FindPaneByName("pic_pcbs02", 1)->SetVisible(false);
    }

    refreshDisplay();
}

void CArtsPcSelect::release() {
    if (mCursorLayout) {
        delete mCursorLayout;
        mCursorLayout = 0;
    }
}

void CArtsPcSelect::update() {
    switch (mState) {
        case ARTS_CURSOR_LOOP: stepCursorLoop(); break;
        case ARTS_CURSOR_ON: stepCursorOn(); break;
    }
    mCursorLayout->Animate(0);
}

// AnimTransform frame-check helper (defined in COption.cpp / CArtsInfo.cpp).
// State-progression byte table (sdata, 8 bytes). Fixed-size decl: incomplete
// array types are not sdata-eligible and force lis/addi instead of sda21.
u8 sArtsFirstPalette = 1;

void CArtsPcSelect::selectNext() {
    mIdle = 0;
    mIsNext = 1;
    u8 next = mIndex + 1;
    mIndex = next;
    if ((s8)next >= mPcCount) {
        mIndex = 0;
    }
    return refreshDisplay();
}

void CArtsPcSelect::selectPrev() {
    mIdle = 0;
    mIsNext = 0;
    mIndex--;
    if ((s8)mIndex < 0) {
        mIndex = (u8)(mPcCount - 1);
    }
    return refreshDisplay();
}

int CArtsPcSelect::getAp() {
    cf::CtrlObjectParamEntry* root =
        cf::CtrlObjectParamWork::getCharEntry(getPcId(mIndex));
    cf::CActorParam* obj = &root->mParam;
    return obj->getAp();
}

void CArtsPcSelect::useAp(int arg2) {
    cf::CtrlObjectParamEntry* root =
        cf::CtrlObjectParamWork::getCharEntry(getPcId(mIndex));
    cf::CActorParam* obj = &root->mParam;
    obj->setAp(obj->getAp() - arg2);
    refreshDisplay();
}

void CArtsPcSelect::stepCursorLoop() {
    float duration = 1.0f;
    advanceAnimTransform(mCursorAnimLoop, duration);
    if (mIdle == 0) {
        mCursorLayout->SetAnimationEnable(mCursorAnimLoop, 0);
        mCursorLayout->SetAnimationEnable(mCursorAnimOn, 1);
        mCursorAnimOn->SetFrame(0.0f);
        mState = ARTS_CURSOR_ON;
        if (mIsNext != 0) {
            mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow00_r01", 1)->SetVisible(true);
        } else {
            mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow00_l01", 1)->SetVisible(true);
        }
    }
}

void CArtsPcSelect::stepCursorOn() {
    float duration = 1.0f;
    if (advanceAnimTransform(mCursorAnimOn, duration) != 0) {
        mCursorLayout->SetAnimationEnable(mCursorAnimOn, 0);
        mCursorLayout->SetAnimationEnable(mCursorAnimLoop, 1);
        mCursorAnimLoop->SetFrame(0.0f);
        mState = ARTS_CURSOR_LOOP;
        mIdle = 1;
        mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow00_l01", 1)->SetVisible(false);
        mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow00_r01", 1)->SetVisible(false);
    }
}

// The faces of the chosen character and its two neighbours, and the character's AP.
void CArtsPcSelect::refreshDisplay() {
    // The chosen character.
    {
        u8 id = getPcId(mIndex);
        char* texName =
            MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2",
                                        id) &
                          0xFFFF);
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc
                        ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, 0));
        if (res != 0) {
            PaneSetTexPaletteByName(mpLayout,
                          "pic_face00", res);
        }
    }

    // The one before.
    {
        s8 prev = mIndex - 1;
        if (prev < 0) {
            prev = mPcCount - 1;
        }
        u8 id = getPcId((u8)prev);
        char* texName =
            MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "tag_icon",
                                        id) &
                          0xFFFF);
        TPLPalette* res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, 0));
        if (res != 0) {
            PaneSetTexPaletteByName(mpLayout,
                          "pic_face01", res);
        }
    }

    // The one after.
    {
        s8 next = mIndex + 1;
        if ((s8)next >= mPcCount) {
            next = 0;
        }
        u8 id = getPcId((u8)next);
        char* texName =
            MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "tag_icon",
                                        id) &
                          0xFFFF);
        TPLPalette* res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, 0));
        if (res != 0) {
            PaneSetTexPaletteByName(mpLayout,
                          "pic_face02", res);
        }
    }

    u8 id = getPcId(mIndex);
    cf::CtrlObjectParamEntry* root = cf::CtrlObjectParamWork::getCharEntry(id);
    char* buf = BdatTouchStringCell("MNU_battle", "name",
                              0x18);
    setLayoutTextBoxNumber(
        mpLayout, "txt_ap00",
        root->mParam.getAp());
    LayoutSetTextBoxFmtValue(mpLayout, "txt_pt00",
                  buf, 0);
}

// The party members with an arts menu. Character 4 only counts with its first set of arts.
void CArtsPcSelect::buildPcList() {
    mPcCount = 0;
    u8 count = getPartyCount();
    for (u8 i = 0; i < count; i++) {
        u8 v = getPartyPcId(i);
        if (v > 8) continue;
        if (v == 4 && cf::CtrlObjectParamWork::getCharEntry(v)->getCurrentRowKey() != 0) continue;
        u8 idx = mPcCount;
        mPcIds[idx] = v;
        mPcCount = idx + 1;
    }
}

u8 CArtsPcSelect::getPcId(u32 idx) {
    if (idx >= mPcCount) {
        return 0;
    }
    return mPcIds[idx];
}

CArtsSlots::CArtsSlots(nw4r::lyt::Layout* a, nw4r::lyt::ArcResourceAccessor* b) {
    mpLayout = a;
    mArcResAcc = b;
    mCursorLayout = 0;
    mCursorAnimLoop = 0;
    mCursorAnimOn = 0;
    mPickLayout = 0;
    mPickAnimLoop = 0;
    mPickAnimOn = 0;
    mSlot = 4;
    mPickSlot = 4;
    mActive = 0;
    mIdle = 1;
    mCursorState = ARTS_CURSOR_LOOP;
    mPickState = ARTS_CURSOR_PICK_LOOP;
    mPcId = 0;
    mPicking = 0;
    mDrawCursor = 1;
}

CArtsSlots::~CArtsSlots() {}

void CArtsSlots::load() {
    buildLayout(&mCursorLayout, mArcResAcc,
                  "mf15_arts22_cursor.brlyt");
    bindLayoutAnimTransform(mCursorLayout, &mCursorAnimLoop,
                  mArcResAcc, "mf15_arts22_cursor_roop.brlan");
    bindLayoutAnimTransform(mCursorLayout, &mCursorAnimOn,
                  mArcResAcc, "mf15_arts22_cursor_on.brlan");
    mCursorLayout->SetAnimationEnable(mCursorAnimOn, 0);
    mCursorLayout->SetAnimationEnable(mCursorAnimLoop, 1);
    mCursorLayout->Animate(0);
    mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow_o00", 1)->SetVisible(false);
    mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow_u00", 1)->SetVisible(false);
    buildLayout(&mPickLayout, mArcResAcc,
                  "mf00_reg00_curs02.brlyt");
    bindLayoutAnimTransform(mPickLayout, &mPickAnimLoop,
                  mArcResAcc, "mf00_reg00_curs02_roop.brlan");
    bindLayoutAnimTransform(mPickLayout, &mPickAnimOn,
                  mArcResAcc, "mf00_reg00_curs02_on.brlan");
    mPickLayout->SetAnimationEnable(mPickAnimOn, 0);
    mPickLayout->SetAnimationEnable(mPickAnimLoop, 1);
    mPickLayout->Animate(0);
    mPickLayout->GetRootPane()->SetVisible(false);
    refreshCursor();
}

void CArtsSlots::release() {
    if (mCursorLayout != 0) {
        delete mCursorLayout;
        mCursorLayout = 0;
    }
    if (mPickLayout != 0) {
        delete mPickLayout;
        mPickLayout = 0;
    }
}

void CArtsSlots::update() {
    if (mActive != 0) {
        switch (mCursorState) {
            case ARTS_CURSOR_LOOP: stepCursorLoop(); break;
            case ARTS_CURSOR_ON: stepCursorOn(); break;
        }
        switch (mPickState) {
            case ARTS_CURSOR_PICK_LOOP: stepPickLoop(); break;
            case ARTS_CURSOR_PICK_ON: stepPickOn(); break;
        }
        mCursorLayout->Animate(0);
        mPickLayout->Animate(0);
    }
}

void CArtsSlots::draw(nw4r::lyt::DrawInfo* info) {
    if (mActive != 0 && mDrawCursor != 0) {
        drawLayout(mCursorLayout, info, 0, 1);
        drawLayout(mPickLayout, info, 0, 1);
    }
}

void CArtsSlots::setCursorVisible(bool val) {
    if (mPicking != 0) {
        mCursorLayout->GetRootPane()->SetVisible(val);
    } else {
        mActive = val;
        return refreshCursor();
    }
}

void CArtsSlots::cursorDown(int a) {
    mSlot = (s8)(mSlot + 1);
    if ((s8)mSlot >= 9) {
        mSlot = 0;
    }
    if (a != 0 && mSlot == 4) {
        mSlot = 5;
    }
    return refreshCursor();
}

void CArtsSlots::cursorUp(int a) {
    mSlot = (s8)(mSlot - 1);
    if ((s8)mSlot < 0) {
        mSlot = 8;
    }
    if (a != 0 && mSlot == 4) {
        mSlot = 3;
    }
    return refreshCursor();
}

// Shows the arts set in the eight slots of a character: icon and art texture per
// slot, then the character's talent art in the middle.
void CArtsSlots::syncSlots(u8 charId) {
    mPcId = charId;
    const char* panes[8] = {
        "pic_arts01", "pic_arts02", "pic_arts03", "pic_arts04",
        "pic_arts05", "pic_arts06", "pic_arts07", "pic_arts08",
    };
    const char* names[8] = {
        "pic_icon01", "pic_icon02", "pic_icon03", "pic_icon04",
        "pic_icon05", "pic_icon06", "pic_icon07", "pic_icon08",
    };

    cf::CArtsSet* set = cf::CtrlObjectParamWork::getCharEntry(charId)->mParam.getArtsSet();
    for (u8 i = 0; i < 8; i++) {
        u8 palette = isFirstPalette() ? 1 : 0;
        palette = palette ? 0 : 1;
        u16 icon = BdatGetU16ByTableKey("pc_arts", "icon", set->getArtsSlotRC(palette, i));
        if (icon != 0) {
            TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(icon), 0));
            if (res != NULL) {
                PaneSetTexPaletteByName(mpLayout, names[i], res);
                mpLayout->GetRootPane()->FindPaneByName(panes[i], 1)->SetVisible(true);
            } else {
                mpLayout->GetRootPane()->FindPaneByName(panes[i], 1)->SetVisible(false);
                continue;
            }
        } else {
            mpLayout->GetRootPane()->FindPaneByName(panes[i], 1)->SetVisible(false);
            continue;
        }
        u16 base = BdatGetU16ByTableKey("pc_arts", "icon_base", set->getArtsSlotRC(palette, i));
        if (base != 0) {
            TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(base), 0));
            if (res != NULL) {
                PaneSetTexPaletteByName(mpLayout, panes[i], res);
            }
        }
    }

    // Row of the character's talent art.
    u8 talent = 0;
    switch (charId) {
    case 0:
        break;
    case 1:
        if (cf::CtrlObjectParamWork::getCharEntry(1)->getCurrentRowKey() == 0) {
            talent = 1;
        } else {
            talent = 2;
        }
        break;
    case 2: talent = 0x13; break;
    case 3: talent = 0x24; break;
    case 4: talent = 0x29; break;
    case 5: talent = 0x3D; break;
    case 6: talent = 0x4F; break;
    case 7: talent = 0x60; break;
    case 8: {
        // It depends on the type of the weapon in slot 4.
        cf::CtrlObjectParamEntry* entry = cf::CtrlObjectParamWork::getCharEntry(8);
        if (entry->equip.items[4] == -1) {
            talent = 0x77;
            break;
        }
        CItemData* item = CItemBlock::getKindItem(8, entry->equip.items[4]);
        if (item == NULL || item->mBits == 0) {
            talent = 0x77;
            break;
        }
        switch (BdatGetU8Direct(cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(item->getId()))) {
        case 4: talent = 119; break;
        case 5: talent = 0x78; break;
        case 6: talent = 0x79; break;
        case 7: talent = 0x7A; break;
        case 8: talent = 0x7B; break;
        case 9: talent = 0x7C; break;
        case 10: talent = 0x7D; break;
        case 11: talent = 0x7E; break;
        case 12: talent = 0x7F; break;
        default: talent = 0x77; break;
        }
        break;
    }
    }

    if (talent != 0) {
        u16 base = BdatGetU16ByTableKey("pc_arts", "icon_base", talent);
        if (base != 0) {
            TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(base), 0));
            if (res != NULL) {
                PaneSetTexPaletteByName(mpLayout, "pic_arts00", res);
            }
        }
        u16 icon = BdatGetU16ByTableKey("pc_arts", "icon", talent);
        if (icon != 0) {
            TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(icon), 0));
            if (res != NULL) {
                PaneSetTexPaletteByName(mpLayout, "pic_icon00", res);
            }
        }
    }
}

void CArtsSlots::showPrimary() {
    if (mIdle != 0) {
        mCursorState = ARTS_CURSOR_LOOP;
        mCursorLayout->GetRootPane()->SetVisible(true);
        mPickLayout->GetRootPane()->SetVisible(false);
    }
}

// Sets the art in the slot under the cursor (under the pick cursor while picking). -1 swaps
// the arts of the two cursors instead; an art that is set already leaves its old slot
// to the one it replaces.
void CArtsSlots::setArts(s32 val) {
    if (val == -1) {
        u8 busyArt;
        cf::CtrlObjectParamArtsTable* rows;
        cf::CtrlObjectParamEntry* entry;
        u8 key;
        u8 busySlot;
        u8 palette;
        u8 slot;
        entry = cf::CtrlObjectParamWork::getCharEntry(mPcId);
        rows = &entry->artsTable;
        key = entry->getCurrentRowKey();
        palette = isFirstPalette() ? 1 : 0;
        palette = palette ? 0 : 1;
        slot = mSlot;
        if (slot >= 4) slot--;
        busySlot = mPickSlot;
        if (busySlot >= 4) busySlot--;
        busyArt = rows->rows[key].palette[palette][busySlot];
        rows->setPaletteArt(rows->rows[key].palette[palette][slot], key, palette, busySlot);
        rows->setPaletteArt(busyArt, key, palette, slot);
        entry->syncParamFromActorEx(1);
        entry->rebuildArtsSet();
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        if (player != NULL) {
            cf::CfObjectPc* pc = getCfObjectPc(player);
            if (pc != NULL && mPcId == pc->mDataIndex) {
                pc->loadArtsSet();
            }
        }
        syncSlots(mPcId);
    } else {
        cf::CtrlObjectParamArtsTable* rows;
        cf::CtrlObjectParamEntry* entry;
        u8 palette;
        u8 key;
        u8 slot;
        u8 oldArt;
        entry = cf::CtrlObjectParamWork::getCharEntry(mPcId);
        rows = &entry->artsTable;
        key = entry->getCurrentRowKey();
        slot = mPicking == 0 ? mSlot : mPickSlot;
        if (slot >= 4) slot--;
        palette = isFirstPalette() ? 1 : 0;
        palette = palette ? 0 : 1;
        oldArt = rows->rows[key].palette[palette][slot];
        if (val > 0) {
            for (u8 i = 0; i < 8; i++) {
                if (val == rows->rows[key].palette[palette][i]) {
                    rows->setPaletteArt(oldArt, key, palette, i);
                    break;
                }
            }
        }
        rows->setPaletteArt(val, key, palette, slot);
        entry->syncParamFromActorEx(1);
        entry->rebuildArtsSet();
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        if (player != NULL) {
            cf::CfObjectPc* pc = getCfObjectPc(player);
            if (pc != NULL && mPcId == pc->mDataIndex) {
                pc->loadArtsSet();
            }
        }
        syncSlots(mPcId);
    }
}

void cf::CtrlObjectParamArtsTable::setPaletteArt(s32 art, u32 row, u32 palette, u32 slot) {
    CtrlObjectParamArtsRow& r = rows[row];
    r.palette[palette][slot] = art;
    r.dirty = 1;
}

// The art under the cursor. The talent art in the middle depends on the character: on the
// set of arts for character 1, on the type of the weapon for character 8.
u8 CArtsSlots::getSelectedArts() {
    cf::CtrlObjectParamEntry* root = cf::CtrlObjectParamWork::getCharEntry(mPcId);
    root->mParam.getArtsSet();
    cf::CtrlObjectParamArtsTable* elems = root->getArtsTable();
    u8 arts = (u8)root->getCurrentRowKey();
    u8 result = 0;
    u8 mode = mSlot;
    if ((s32)mode == 4) {
        switch (mPcId) {
        case 1:
            if (cf::CtrlObjectParamWork::getCharEntry(1)->getCurrentRowKey() == 0) {
                result = 1;
            } else {
                result = 2;
            }
            break;
        case 2: result = 0x13; break;
        case 3: result = 0x24; break;
        case 4: result = 0x29; break;
        case 5: result = 0x3d; break;
        case 6: result = 0x4f; break;
        case 7: result = 0x60; break;
        case 8: {
            cf::CtrlObjectParamEntry* rec = cf::CtrlObjectParamWork::getCharEntry(8);
            if (rec->equip.items[4] == -1) {
                result = 0x77;
                break;
            }
            CItemData* entry = CItemBlock::getKindItem(8, rec->equip.items[4]);
            if (entry == 0 || entry->mBits == 0) {
                result = 0x77;
                break;
            }
            BdatHeader* tbl = ::cf::CfBdat::spItmEquipListFileData;
            u16 cat = (u16)BdatGetItemId(entry->mBits >> 20);
            u8 row = BdatGetU8Direct(tbl, "arm_type", cat);
            switch (row) {
            case 4: result = 119; break;
            case 5: result = 0x78; break;
            case 6: result = 0x79; break;
            case 7: result = 0x7a; break;
            case 8: result = 0x7b; break;
            case 9: result = 0x7c; break;
            case 10: result = 0x7d; break;
            case 11: result = 0x7e; break;
            case 12: result = 0x7f; break;
            default: result = 0x77; break;
            }
            break;
        }
        default:
            break;
        }
    } else {
        u8 slot = mode;
        if (slot >= 4) slot--;
        u8 palette = isFirstPalette() ? 1 : 0;
        palette = palette ? 0 : 1;
        return elems->rows[arts].palette[palette][slot];
    }
    return result;
}

u8 CArtsSlots::getSelectedLevel() {
    cf::CtrlObjectParamEntry* entry;
    cf::CtrlObjectParamArtsTable* rows;
    u8 key;
    u8 level;
    u8 id;
    entry = cf::CtrlObjectParamWork::getCharEntry(mPcId);
    entry->mParam.getArtsSet();
    rows = entry->getArtsTable();
    key = entry->getCurrentRowKey();
    level = 0;
    if (mSlot != 4) {
        u8 slot = mSlot;
        if (slot >= 4) slot--;
        u8 palette = isFirstPalette() ? 1 : 0;
        palette = !palette;
        u8 art = rows->rows[key].palette[palette][slot];
        id = BdatGetU8ByTableKey("pc_arts", "idx", art);
        if (rows->isLearned(key, id)) {
            cf::CtrlObjectParamArtsState state = rows->rows[key].arts[id];
            level = state.mLevel;
        }
    }
    return level;
}

// No art is set in the palette shown.
u32 CArtsSlots::isEmpty() {
    cf::CtrlObjectParamEntry* root = cf::CtrlObjectParamWork::getCharEntry(mPcId);
    root->mParam.getArtsSet();
    cf::CtrlObjectParamArtsTable* base = root->getArtsTable();
    u8 arts = (u8)root->getCurrentRowKey();
    u8 b = 0;
    if (sArtsFirstPalette != 0 || mPcId != 1) {
        b = 1;
    }
    b = (b == 0);
    cf::CtrlObjectParamArtsRow* e = &base->rows[arts];
    for (u8 i = 0; i < 8; i++) {
        if (e->palette[b][i] != 0) return 0;
    }
    return 1;
}

void CArtsSlots::togglePick() {
    if (mPicking != 0) {
        mPicking = 0;
        mCursorLayout->GetRootPane()->SetVisible(true);
        mPickLayout->GetRootPane()->SetVisible(false);
    } else {
        mPicking = 1;
        mPickSlot = mSlot;
        refreshPickCursor();
        mPickLayout->GetRootPane()->SetVisible(true);
    }
}

// The talent art cannot be replaced: the cursor moves off it.
void CArtsSlots::leaveTalentSlot() {
    if (mSlot != 4) {
        return;
    }
    mSlot = 3;
    return refreshCursor();
}

void CArtsSlots::stepCursorLoop() {
    float duration = 1.0f;
    advanceAnimTransform(mCursorAnimLoop, duration);
    if (mIdle == 0) {
        mCursorLayout->SetAnimationEnable(mCursorAnimLoop, 0);
        mCursorLayout->SetAnimationEnable(mCursorAnimOn, 1);
        mCursorAnimOn->SetFrame(0.0f);
        mCursorState = ARTS_CURSOR_ON;
    }
}

void CArtsSlots::stepCursorOn() {
    float duration = 1.0f;
    if (advanceAnimTransform(mCursorAnimOn, duration) != 0) {
        mCursorLayout->SetAnimationEnable(mCursorAnimOn, 0);
        mCursorLayout->SetAnimationEnable(mCursorAnimLoop, 1);
        mCursorAnimLoop->SetFrame(0.0f);
        mCursorLayout->GetRootPane()->SetVisible(false);
        mPickLayout->GetRootPane()->SetVisible(true);
        mCursorState = ARTS_CURSOR_PICK_LOOP;
        mIdle = 1;
    }
}

void CArtsSlots::stepPickLoop() {
    float duration = 1.0f;
    advanceAnimTransform(mPickAnimLoop, duration);
    if (mIdle == 0) {
        mPickLayout->SetAnimationEnable(mPickAnimLoop, 0);
        mPickLayout->SetAnimationEnable(mPickAnimOn, 1);
        mPickAnimOn->SetFrame(0.0f);
        mCursorState = ARTS_CURSOR_PICK_ON;
    }
}

void CArtsSlots::stepPickOn() {
    float duration = 1.0f;
    if (advanceAnimTransform(mPickAnimOn, duration) != 0) {
        mPickLayout->SetAnimationEnable(mPickAnimOn, 0);
        mPickLayout->SetAnimationEnable(mPickAnimLoop, 1);
        mPickAnimLoop->SetFrame(0.0f);
        mCursorLayout->GetRootPane()->SetVisible(true);
        mPickLayout->GetRootPane()->SetVisible(false);
        mCursorState = ARTS_CURSOR_LOOP;
        mIdle = 1;
    }
}

void CArtsSlots::refreshCursor() {
    const char* names[9] = {
        "pic_arts01", "pic_arts02", "pic_arts03", "pic_arts04", "pic_arts00",
        "pic_arts05", "pic_arts06", "pic_arts07", "pic_arts08",
    };
    nw4r::math::VEC2 vecs[9] = {
        nw4r::math::VEC2(0.7f, 0.7f), nw4r::math::VEC2(0.7f, 0.7f),
        nw4r::math::VEC2(0.7f, 0.7f), nw4r::math::VEC2(0.7f, 0.7f),
        nw4r::math::VEC2(0.8f, 0.8f),
        nw4r::math::VEC2(0.7f, 0.7f), nw4r::math::VEC2(0.7f, 0.7f),
        nw4r::math::VEC2(0.7f, 0.7f), nw4r::math::VEC2(0.7f, 0.7f),
    };
    nw4r::lyt::Pane* pane =
        mpLayout->GetRootPane()->FindPaneByName(names[mSlot], 1);
    nw4r::math::VEC3 pos = AccumPaneWorldPos(pane);
    pane = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
    pos.x *= pane->GetScale().x;
    mCursorLayout->GetRootPane()->SetTranslate(pos);
    mCursorLayout->GetRootPane()->SetScale(vecs[mSlot]);
}

void CArtsSlots::refreshPickCursor() {
    const char* names[9] = {
        "pic_arts01", "pic_arts02", "pic_arts03", "pic_arts04", "pic_arts00",
        "pic_arts05", "pic_arts06", "pic_arts07", "pic_arts08",
    };
    nw4r::math::VEC2 vecs[9] = {
        nw4r::math::VEC2(0.7f, 0.7f), nw4r::math::VEC2(0.7f, 0.7f),
        nw4r::math::VEC2(0.7f, 0.7f), nw4r::math::VEC2(0.7f, 0.7f),
        nw4r::math::VEC2(0.8f, 0.8f),
        nw4r::math::VEC2(0.7f, 0.7f), nw4r::math::VEC2(0.7f, 0.7f),
        nw4r::math::VEC2(0.7f, 0.7f), nw4r::math::VEC2(0.7f, 0.7f),
    };
    nw4r::lyt::Pane* pane =
        mpLayout->GetRootPane()->FindPaneByName(names[mPickSlot], 1);
    nw4r::math::VEC3 pos = AccumPaneWorldPos(pane);
    pane = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
    pos.x *= pane->GetScale().x;
    mPickLayout->GetRootPane()->SetTranslate(pos);
    mPickLayout->GetRootPane()->SetScale(vecs[mPickSlot]);
}

CArtsTable::CArtsTable(nw4r::lyt::Layout* a, nw4r::lyt::ArcResourceAccessor* b, CScrollBar* c) {
    mpLayout = a;
    mArcResAcc = b;
    mCursorLayout = 0;
    mCursorAnimLoop = 0;
    mCursorAnimOn = 0;
    mPickLayout = 0;
    mPickAnimLoop = 0;
    mPickAnimOn = 0;
    mRow = 0;
    mTopRow = 0;
    mActive = 0;
    mIdle = 1;
    mCursorState = ARTS_CURSOR_LOOP;
    mPickState = ARTS_CURSOR_PICK_LOOP;
    mPcId = 0;
    mpScrollBar = c;
    mRowCount = 0;
    mPicking = 0;
    mDrawCursor = 1;
}

CArtsTable::~CArtsTable() {}

void CArtsTable::load() {
    buildLayout(&mCursorLayout, mArcResAcc,
                  "mf15_arts22_cursor.brlyt");
    bindLayoutAnimTransform(mCursorLayout, &mCursorAnimLoop,
                  mArcResAcc, "mf15_arts22_cursor_roop.brlan");
    bindLayoutAnimTransform(mCursorLayout, &mCursorAnimOn,
                  mArcResAcc, "mf15_arts22_cursor_on.brlan");
    mCursorLayout->SetAnimationEnable(mCursorAnimOn, 0);
    mCursorLayout->SetAnimationEnable(mCursorAnimLoop, 1);
    mCursorLayout->Animate(0);
    mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow_l00", 1)->SetVisible(false);
    mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow_r00", 1)->SetVisible(false);
    nw4r::math::VEC2 v1(0.6f, 0.6f);
    mCursorLayout->GetRootPane()->SetScale(v1);
    buildLayout(&mPickLayout, mArcResAcc,
                  "mf00_reg00_curs02.brlyt");
    bindLayoutAnimTransform(mPickLayout, &mPickAnimLoop,
                  mArcResAcc, "mf00_reg00_curs02_roop.brlan");
    bindLayoutAnimTransform(mPickLayout, &mPickAnimOn,
                  mArcResAcc, "mf00_reg00_curs02_on.brlan");
    mPickLayout->SetAnimationEnable(mPickAnimOn, 0);
    mPickLayout->SetAnimationEnable(mPickAnimLoop, 1);
    mPickLayout->Animate(0);
    mPickLayout->GetRootPane()->SetVisible(false);
    nw4r::math::VEC2 v2(0.6f, 0.6f);
    mPickLayout->GetRootPane()->SetScale(v2);
    refreshCursor();
}

void CArtsTable::release() {
    if (mCursorLayout != 0) {
        delete mCursorLayout;
        mCursorLayout = 0;
    }
    if (mPickLayout != 0) {
        delete mPickLayout;
        mPickLayout = 0;
    }
}

void CArtsTable::update() {
    if (mActive != 0) {
        switch (mCursorState) {
            case ARTS_CURSOR_LOOP: stepCursorLoop(); break;
            case ARTS_CURSOR_ON: stepCursorOn(); break;
        }
        switch (mPickState) {
            case ARTS_CURSOR_PICK_LOOP: stepPickLoop(); break;
            case ARTS_CURSOR_PICK_ON: stepPickOn(); break;
        }
        mCursorLayout->Animate(0);
        mPickLayout->Animate(0);
    }
}

void CArtsTable::draw(nw4r::lyt::DrawInfo* info) {
    if (mActive != 0 && mDrawCursor != 0) {
        drawLayout(mCursorLayout, info, 0, 1);
        drawLayout(mPickLayout, info, 0, 1);
    }
}

void CArtsTable::scrollUp() {
    // Assignment-in-condition: MWCC keeps the stored value in-register and
    // re-truncates it to u8 for the sign test (clrlwi/extsb idiom).
    if ((s8)(u8)(mRow = mRow - 1) < 0) {
        mRow = 0;
        if ((s8)(u8)(mTopRow = mTopRow - 1) < 0) {
            u8 c = mRowCount;
            if (c > 5) {
                mRow = 4;
                mTopRow = c - 5;
            } else {
                mTopRow = 0;
                // Saturating decrement; size-opt lowers to addic/subfe/andc.
                mTopRow = 0;
                // Saturating decrement; size-opt lowers to the addic/subfe mask.
                mRow = c == 0 ? 0 : c - 1;
            }
        }
    }
    // Args evaluated right-to-left: cursor byte first, scrollbar second.
    mpScrollBar->PlaceThumb(mTopRow);
    refreshCursor();
    renderRows();
}

void CArtsTable::scrollDown() {
    u8 count = mRowCount;
    if (count >= 5) {
        // Row cursor forward; on overflow park at row 4 and step the page
        // offset, resetting both when the page runs past count-5.
        u8 a = mRow + 1;
        mRow = a;
        if ((s8)a >= 5) {
            mRow = 4;
            u8 b = mTopRow;
            mTopRow = b + 1;
            if ((s8)(u8)(b + 1) > (s32)(count - 5)) {
                mRow = 0;
                mTopRow = 0;
            }
        }
    } else {
        u8 a = mRow + 1;
        mRow = a;
        if ((s8)a >= (s32)count) {
            mRow = 0;
            mTopRow = 0;
        }
    }
    u16 c = mTopRow;
    CScrollBar* sb = mpScrollBar;
    sb->PlaceThumb(c);
    refreshCursor();
    renderRows();
}

void CArtsTable::pageUp() {
    if (mRowCount >= 5) {
        u8 a = mTopRow - 5;
        mTopRow = a;
        if ((s8)a < 0) {
            u8 t = a + 4;
            mRow = t;
            mTopRow = 0;
            if ((s8)mRow < 0) {
                mRow = 0;
            }
        }
    } else {
        mRow = 0;
        mTopRow = 0;
    }
    u16 c = mTopRow;
    CScrollBar* sb = mpScrollBar;
    sb->PlaceThumb(c);
    refreshCursor();
    renderRows();
}

void CArtsTable::pageDown() {
    u8 c = mRowCount;
    if (c >= 5) {
        u8 a = mTopRow + 5;
        mTopRow = a;
        if ((s8)a > (s32)(c - 5)) {
            u8 t = (u8)(a - (c - 5));
            mRow = t;
            mTopRow = (u8)(c - 5);
            if ((s8)t >= 5) mRow = 4;
        }
    } else {
        mRow = c - 1;
        mTopRow = 0;
        if ((s8)(u8)(c - 1) < 0) mRow = 0;
    }
    s8 page = mTopRow;
    CScrollBar* sb = mpScrollBar;
    sb->PlaceThumb((u16)page);
    refreshCursor();
    renderRows();
}

// The learned arts of a character.
void CArtsTable::fill(u8 arg) {
    mRow = 0;
    mTopRow = 0;
    mPcId = arg;
    mRowCount = 0;
    cf::CtrlObjectParamEntry* root = cf::CtrlObjectParamWork::getCharEntry(arg);
    cf::CtrlObjectParamArtsTable* elems = root->getArtsTable();
    // First art and number of arts of each character.
    CArtsRange ranges[9] = {
        {0x00, 0}, {0x0b, 8}, {0x14, 16}, {0x25, 4}, {0x2d, 16}, {0x3f, 16}, {0x50, 16}, {0x67, 16}, {0x80, 16},
    };
    u32 charIdx = root->getCurrentRowKey();
    CArtsRange* p = &ranges[arg];
    // Demo/default override: first character gets a fixed starting art.
    if (sArtsFirstPalette == 0 && arg == 1) {
        p->id = 3;
    }
    for (u8 i = 0; i < p->count; i++) {
        u8 artId = BdatGetU8ByTableKey("pc_arts", "idx",
                                  p->id + i);
        if (elems->isLearned(charIdx, artId) == 0) {
            continue;
        }
        cf::CtrlObjectParamArtsState st = elems->rows[charIdx].arts[(u8)artId];
        if (st.mLevel == 0) {
            continue;
        }
        u8 n = mRowCount++;
        CArtsTableRow* row = &mRows[n];
        row->mArtsId = p->id + i;
        row->mIdx = artId;
        row->mLevel = st.mLevel;
        row->mIcon = BdatGetU16ByTableKey("pc_arts", "icon",
                                       p->id + i);
        row->mIconBase = BdatGetU16ByTableKey("pc_arts", "icon_base",
                                       p->id + i);
        row->mName =
            BdatTouchStringCell("pc_arts", "name",
                               p->id + i);
        const u32 lo = st.mFlags;
        row->mUnlocked7 = ((lo & 0x80) >> 7) != 0;
        row->mUnlocked10 = ((lo & 0x40) >> 6) != 0;
    }
    mpScrollBar->UpdateThumb(5, mRowCount);
    mpScrollBar->PlaceThumb((u16)mTopRow);
    renderRows();
    refreshCursor();
}

u8 CArtsTable::getSelectedArts() {
    if (mRowCount != 0) {
        return mRows[mTopRow + mRow].mArtsId;
    }
    return 0;
}

u8 CArtsTable::getLevel(int key) {
    u8 count = mRowCount;
    if (count == 0) return 0;
    if (key == -1) {
        return mRows[(int)mTopRow + (int)mRow].mLevel;
    }
    for (u8 i = 0; i < count; i++) {
        if ((int)mRows[i].mArtsId == key) {
            return mRows[i].mLevel;
        }
    }
    return 0;
}

// AP for the next level of an art; -1 is the art under the cursor.
u16 CArtsTable::getNeedAp(int key) {
    u8 count = mRowCount;
    u16 result = 0;
    if (count != 0) {
        if (key == -1) {
            char buf[0x20];
            CArtsTableRow* row = &mRows[(int)mTopRow + (int)mRow];
            u16 v = BdatGetU16ByTableKey("grow_arts_base", "value", row->mLevel + 1);
            sprintf(buf, "idx_%02d", row->mIdx);
            u8 raw = BdatGetU8ByTableKey("grow_arts_rate", buf, mPcId);
            s32 prod = v * raw;
            if (prod > 0) prod /= 100;
            result = (u16)prod;
        } else {
            char buf[0x20];
            for (u8 i = 0; i < count; i++) {
                CArtsTableRow* row = &mRows[i];
                if (key == (int)row->mArtsId) {
                    u16 v = BdatGetU16ByTableKey("grow_arts_base", "value", row->mLevel + 1);
                    sprintf(buf, "idx_%02d", row->mIdx);
                    u8 raw = BdatGetU8ByTableKey("grow_arts_rate", buf, mPcId);
                    s32 prod = v * raw;
                    if (prod > 0) prod /= 100;
                    result = (u16)prod;
                    break;
                }
            }
        }
    }
    return result;
}

// Raises an art by one level; -1 is the art under the cursor.
void CArtsTable::levelUp(int key) {
    if (key == -1) {
        cf::CtrlObjectParamArtsTable* base;
        cf::CtrlObjectParamEntry* root = cf::CtrlObjectParamWork::getCharEntry(mPcId);
        root->mParam.getArtsSet();
        base = root->getArtsTable();
        u8 arts = (u8)root->getCurrentRowKey();
        CArtsTableRow* row = &mRows[(int)mTopRow + (int)mRow];
        // Usage counters live as byte pairs inside the arts element block,
        // indexed by arts*0x49 + row-slot*2; low byte mirrors into the row.
        cf::CtrlObjectParamArtsState* state = &base->rows[arts].arts[(u8)row->mIdx];
        state->mLevel += 1;
        row->mLevel = state->mLevel;
        base->checkLevelAwards();
        root->syncParamFromActor();
        renderRows();
        refreshCursor();
    } else {
        cf::CtrlObjectParamEntry* root;
        cf::CtrlObjectParamArtsTable* base;
        root = cf::CtrlObjectParamWork::getCharEntry(mPcId);
        root->mParam.getArtsSet();
        base = root->getArtsTable();
        int raw = root->getCurrentRowKey();
        u8 count = mRowCount;
        u8 arts = (u8)raw;
        CArtsTableRow* row = 0;
        for (u8 i = 0; i < count; i++) {
            CArtsTableRow* r = &mRows[i];
            if (key == (int)r->mArtsId) {
                row = r;
                break;
            }
        }
        cf::CtrlObjectParamArtsState* state = &base->rows[arts].arts[(u8)row->mIdx];
        state->mLevel += 1;
        row->mLevel = state->mLevel;
        base->checkLevelAwards();
        root->syncParamFromActor();
        renderRows();
        refreshCursor();
    }
}

// The art is at level 4 or 7 and the levels above are not open yet.
int CArtsTable::isLevelCapped(int key) {
    if (key == -1) {
        CArtsTableRow* row = &mRows[(int)mTopRow + (int)mRow];
        if (row->mLevel == 4) {
            if (row->mUnlocked7 == 0) return 1;
        } else if (row->mLevel == 7) {
            if (row->mUnlocked10 == 0) return 1;
        }
    } else {
        u8 count = mRowCount;
        for (u8 i = 0; i < count; i++) {
            CArtsTableRow* row = &mRows[i];
            if (key == (int)row->mArtsId) {
                if (row->mLevel == 4) {
                    if (row->mUnlocked7 == 0) return 1;
                } else if (row->mLevel == 7) {
                    if (row->mUnlocked10 == 0) return 1;
                }
                break;
            }
        }
    }
    return 0;
}

int CArtsTable::isAtTop() {
    int r = 0;
    if (mRow == 0 && mTopRow == 0) {
        r = 1;
    }
    return r;
}

int CArtsTable::isAtBottom() {
    u8 count = mRowCount;
    if (count > 5) {
        s32 r = 0;
        if (mRow == 4 && (s8)mTopRow == (s32)count - 5) {
            r = 1;
        }
        return r;
    }
    // Saturating decrement of the page cursor (count-1 clamped at 0).
    s32 r = 0;
    u8 last = count == 0 ? 0 : count - 1;
    if ((s8)mRow == last && !(s8)mTopRow) {
        r = 1;
    }
    return r;
}

void CArtsTable::resetCursor() {
    mRow = 0;
    mTopRow = 0;
    mpScrollBar->PlaceThumb(0);
    refreshCursor();
    renderRows();
}

// Puts the cursor on the last row.
void CArtsTable::clampCursor() {
    u8 count = mRowCount;
    if (count > 5) {
        mRow = 4;
        mTopRow = count - 5;
    } else {
        mRow = count == 0 ? 0 : count - 1;
        mTopRow = 0;
    }
    s8 row = mTopRow;
    mpScrollBar->PlaceThumb(row);
    refreshCursor();
    renderRows();
}

void CArtsTable::togglePick() {
    if (mPicking != 0) {
        mPicking = 0;
        mCursorLayout->GetRootPane()->SetVisible(true);
        mPickLayout->GetRootPane()->SetVisible(false);
    } else {
        mPicking = 1;
        mCursorLayout->GetRootPane()->SetVisible(false);
        mPickLayout->GetRootPane()->SetVisible(true);
    }
}

void CArtsTable::stepCursorLoop() {
    float duration = 1.0f;
    advanceAnimTransform(mCursorAnimLoop, duration);
    if (mIdle == 0) {
        mCursorLayout->SetAnimationEnable(mCursorAnimLoop, 0);
        mCursorLayout->SetAnimationEnable(mCursorAnimOn, 1);
        mCursorAnimOn->SetFrame(0.0f);
        mCursorState = ARTS_CURSOR_ON;
    }
}

void CArtsTable::stepCursorOn() {
    float duration = 1.0f;
    if (advanceAnimTransform(mCursorAnimOn, duration) != 0) {
        mCursorLayout->SetAnimationEnable(mCursorAnimOn, 0);
        mCursorLayout->SetAnimationEnable(mCursorAnimLoop, 1);
        mCursorAnimLoop->SetFrame(0.0f);
        mCursorLayout->GetRootPane()->SetVisible(false);
        mPickLayout->GetRootPane()->SetVisible(true);
        mCursorState = ARTS_CURSOR_PICK_LOOP;
        mIdle = 1;
    }
}

void CArtsTable::stepPickLoop() {
    float duration = 1.0f;
    advanceAnimTransform(mPickAnimLoop, duration);
    if (mIdle == 0) {
        mPickLayout->SetAnimationEnable(mPickAnimLoop, 0);
        mPickLayout->SetAnimationEnable(mPickAnimOn, 1);
        mPickAnimOn->SetFrame(0.0f);
        mCursorState = ARTS_CURSOR_PICK_ON;
    }
}

void CArtsTable::stepPickOn() {
    float duration = 1.0f;
    if (advanceAnimTransform(mPickAnimOn, duration) != 0) {
        mPickLayout->SetAnimationEnable(mPickAnimOn, 0);
        mPickLayout->SetAnimationEnable(mPickAnimLoop, 1);
        mPickAnimLoop->SetFrame(0.0f);
        mCursorLayout->GetRootPane()->SetVisible(true);
        mPickLayout->GetRootPane()->SetVisible(false);
        mCursorState = ARTS_CURSOR_LOOP;
        mIdle = 1;
    }
}

void CArtsTable::refreshCursor() {
    const char* names[5] = {
        "pic_arts09", "pic_arts10", "pic_arts11", "pic_arts12", "pic_arts13",
    };
    nw4r::lyt::Pane* pane =
        mpLayout->GetRootPane()->FindPaneByName(names[mRow], 1);
    nw4r::math::VEC3 pos = AccumPaneWorldPos(pane);
    pane = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
    pos.x *= pane->GetScale().x;
    mCursorLayout->GetRootPane()->SetTranslate(pos);
    mPickLayout->GetRootPane()->SetTranslate(pos);
}

// Refreshes the five visible rows of the arts table. A row's panes are numbered
// from 9: the name and icon textures, the description, the mark of an art that is
// set in a slot, the cost of the next level and the two level gauges.
void CArtsTable::renderRows() {
    int no;
    u8 i;
    for (i = 0; i < 5; i++) {
        char name[0x20];
        no = i + 9;
        sprintf(name, "nul_inf%02d", no);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(name, 1);
        if (mTopRow + i >= mRowCount) {
            // Past the end of the table: hide the row.
            pane->SetVisible(false);
            continue;
        }
        pane->SetVisible(true);
        CArtsTableRow* row = &mRows[mTopRow + i];

        TPLPalette* icon = static_cast<TPLPalette*>(
            mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(row->mIcon), 0));
        if (icon != NULL) {
            sprintf(name, "pic_icon%02d", no);
            PaneSetTexPaletteByName(mpLayout, name, icon);
        }
        TPLPalette* art = static_cast<TPLPalette*>(
            mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(row->mIconBase), 0));
        if (art != NULL) {
            sprintf(name, "pic_arts%02d", no);
            PaneSetTexPaletteByName(mpLayout, name, art);
        }

        sprintf(name, "txt_name%02d", no);
        LayoutSetTextBoxFmtValue(mpLayout, name, row->mName, 0);

        sprintf(name, "pic_set%02d", no);
        nw4r::lyt::Pane* setMark = mpLayout->GetRootPane()->FindPaneByName(name, 1);
        if (setMark != NULL) {
            setMark->SetVisible(false);
        }
        cf::CArtsSet* set = cf::CtrlObjectParamWork::getCharEntry(mPcId)->mParam.getArtsSet();
        for (u8 j = 0; j < 8; j++) {
            if (row->mArtsId == set->getArtsSlotRC(getPalette(), j)) {
                if (setMark != NULL) {
                    setMark->SetVisible(true);
                }
                break;
            }
        }

        if (row->mLevel < 10) {
            u16 base = BdatGetU16ByTableKey("grow_arts_base", "value", row->mLevel + 1);
            sprintf(name, "idx_%02d", row->mIdx);
            u8 rate = BdatGetU8ByTableKey("grow_arts_rate", name, mPcId);
            int cost = base * rate;
            if (cost > 0) cost /= 100;
            sprintf(name, "txt_ap%02d", no);
            setLayoutTextBoxNumber(mpLayout, name, cost);
            char* unit = BdatTouchStringCell("MNU_battle", "name", 0x18);
            sprintf(name, "txt_pt%02d", no);
            LayoutSetTextBoxFmtValue(mpLayout, name, unit, 0);
        } else {
            sprintf(name, "txt_ap%02d", no);
            char* text = BdatTouchStringCell("MNU_battle", "name", 0x1E);
            LayoutSetTextBoxFmtValue(mpLayout, name, text, 0);
            text = BdatTouchStringCell("MNU_battle", "name", 0x18);
            sprintf(name, "txt_pt%02d", no);
            LayoutSetTextBoxFmtValue(mpLayout, name, text, 0);
        }

        // Level reached, then the level the row's flags allow.
        sprintf(name, "pic_on%02d", no);
        nw4r::lyt::Size size = mpLayout->GetRootPane()->FindPaneByName(name, 1)->GetSize();
        size.width = 18.0f * (row->mLevel - 1) + 18.0f;
        mpLayout->GetRootPane()->FindPaneByName(name, 1)->SetSize(size);
        sprintf(name, "pic_unlock%02d", no);
        size = mpLayout->GetRootPane()->FindPaneByName(name, 1)->GetSize();
        size.width = 72.0f;
        if (row->mUnlocked7 != 0) {
            size.width = 126.0f;
        }
        if (row->mUnlocked10 != 0) {
            size.width = 180.0f;
        }
        mpLayout->GetRootPane()->FindPaneByName(name, 1)->SetSize(size);
    }
}

CArtsList::CArtsList()
    : mArcFile(0), mArcResAcc(0), mpLayout(0), mAnimIn(0), mAnimInfoIn(0),
      mLoaded(0), mState(ARTS_LIST_STATE_CLOSED), mReady(0), mIdle(1), mScrollBar(0),
      mArtsInfo(), mSysWin(0), mPcSelect(0, 0), mSlots(0, 0), mTable(0, 0, 0),
      field_0x2A4(0), field_0x2A5(0), mNoArtsMessage(0) {
    mScrollBar = CScrollBar(4);
    mArtsInfo = CArtsInfo();
    mSysWin = CSysWin(0);

    sArtsFirstPalette = 1;
}

CArtsList::~CArtsList() {}

void CArtsList::startLoad() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mArcFile = CDeviceFile::readFile(
        (u32)handle, "menu/jp/ArtsList.arc", this, 0, 0);
    mScrollBar.loadLayoutArc();
    mArtsInfo.LoadFiles();
    mSysWin.loadSystemArc();
}

void CArtsList::update() {
    if (mLoaded != 0 && mState != ARTS_LIST_STATE_CLOSED) {
        switch (mState) {
            case ARTS_LIST_STATE_IN: stepIn(); break;
            case ARTS_LIST_STATE_INFO_IN: stepInfoIn(); break;
            case ARTS_LIST_STATE_INFO_OUT: stepInfoOut(); break;
            case ARTS_LIST_STATE_OUT: stepOut(); break;
            case ARTS_LIST_STATE_LEVEL_UP: stepLevelUp(); break;
        }
        mpLayout->Animate(0);
        mScrollBar.UpdateDispatch();
        mArtsInfo.UpdateAnims();
        mSysWin.dispatchPhase();
        mPcSelect.update();
        mSlots.update();
        mTable.update();
    }
}

// The cursors are hidden behind the message window and the level-up window.
void CArtsList::draw(nw4r::lyt::DrawInfo* info) {
    if (mLoaded == 0) return;
    if (mState == ARTS_LIST_STATE_CLOSED) return;
    drawLayout(mpLayout, info, 0, 1);
    mScrollBar.draw(info);
    u8 v = 0;
    if (mSysWin.isOpened() == 0) {
        if (mPcSelect.mCursorVisible == 0) {
            if (mArtsInfo.IsLevelUpOpen() == 0) {
                v = 1;
            }
        }
    }
    mSlots.mDrawCursor = v;
    mTable.mDrawCursor = v;
    if (mPcSelect.mCursorVisible != 0) {
        drawLayout(mPcSelect.mCursorLayout, info, 0, 1);
    }
    mSlots.draw(info);
    mTable.draw(info);
    mArtsInfo.Draw(info);
    mSysWin.drawLayout(info);
}

void CArtsList::teardown() {
    closeFileHandle(&mArcFile);
    mLoaded = 0;
    mPcSelect.release();
    mSlots.release();
    mTable.release();
    if (mpLayout != 0) {
        delete mpLayout;
        mpLayout = 0;
    }
    releaseArcResourceAccessor(mArcResAcc);
    mArcResAcc = 0;
    mMemRegion.deleteRegion();
    mScrollBar.Teardown();
    mArtsInfo.Cleanup();
    mSysWin.termLayout();
}

int CArtsList::isReady() {
    if (mScrollBar.isVisible() == 0) return 0;
    if (mArtsInfo.IsReady() == 0) return 0;
    if (mSysWin.isReady() != 0) {
        return mReady;
    }
    return 0;
}

int CArtsList::isIdle() { return mIdle; }

int CArtsList::isBusy() {
    if (mTable.mPicking != 0) return 1;
    if (mSlots.mPicking != 0) return 1;
    if (mArtsInfo.IsLevelUpOpen() != 0) return 1;
    if (mSysWin.isOpened() != 0) return 1;
    return mNoArtsMessage;
}

int CArtsList::isWindowOpen() {
    if (mArtsInfo.IsLevelUpOpen() != 0) return 1;
    if (mSysWin.isOpened() != 0) return 1;
    return mNoArtsMessage;
}

u32 CArtsList::isLevelUpOpen() { return mArtsInfo.IsLevelUpOpen(); }

void CArtsList::beginOpen() {
    if (mState != ARTS_LIST_STATE_CLOSED) return;
    if (mSysWin.isOpened() != 0) return;
    mState = ARTS_LIST_STATE_IN;
    mIdle = 0;
    mArtsInfo.Open();
    refreshArtsInfo();
}

void CArtsList::beginClose() {
    if (mState != ARTS_LIST_STATE_OPEN) return;
    if (mSysWin.isOpened() != 0) return;
    mState = ARTS_LIST_STATE_INFO_OUT;
    mIdle = 0;
    mSlots.setCursorVisible(0);
    mTable.mActive = 0;
    mTable.refreshCursor();
    mArtsInfo.Close();
    playUISound(6);
}

void CArtsList::cursorUp() {
    if (mSysWin.isOpened() != 0) return;
    if (mTable.mPicking != 0) return;
    if (mArtsInfo.IsLevelUpOpen() != 0) {
        if (mArtsInfo.IsIdle() != 0) {
            mArtsInfo.CursorPrev();
            playUISound(1);
        }
        return;
    }
    if (mArtsInfo.IsLevelUpOpen() != 0) return;
    if (mSlots.mPicking != 0) {
        if (mSlots.mCursorLayout->GetRootPane()->IsVisible() != 0) {
            mSlots.setCursorVisible(0);
            mTable.clampCursor();
            mTable.mActive = 1;
            mTable.refreshCursor();
            refreshArtsInfo();
        } else if (mTable.isAtTop() != 0) {
            mTable.mActive = 0;
            mTable.refreshCursor();
            mSlots.setCursorVisible(1);
            refreshArtsInfo();
        } else {
            mTable.scrollUp();
            refreshArtsInfo();
        }
        playUISound(1);
        return;
    }
    if (mSlots.mActive != 0) {
        mSlots.setCursorVisible(0);
        mTable.clampCursor();
        mTable.mActive = 1;
        mTable.refreshCursor();
        refreshArtsInfo();
    } else if (mTable.isAtTop() != 0) {
        mTable.mActive = 0;
        mTable.refreshCursor();
        mSlots.setCursorVisible(1);
        refreshArtsInfo();
    } else {
        mTable.scrollUp();
        refreshArtsInfo();
    }
    playUISound(1);
}

void CArtsList::cursorDown() {
    if (mSysWin.isOpened() != 0) return;
    if (mTable.mPicking != 0) return;
    if (mArtsInfo.IsLevelUpOpen() != 0) {
        if (mArtsInfo.IsIdle() != 0) {
            mArtsInfo.CursorNext();
            playUISound(1);
        }
        return;
    }
    if (mArtsInfo.IsLevelUpOpen() != 0) return;
    if (mSlots.mPicking != 0) {
        if (mSlots.mCursorLayout->GetRootPane()->IsVisible() != 0) {
            mSlots.setCursorVisible(0);
            mTable.resetCursor();
            mTable.mActive = 1;
            mTable.refreshCursor();
            refreshArtsInfo();
        } else if (mTable.isAtBottom() != 0) {
            mTable.mActive = 0;
            mTable.refreshCursor();
            mSlots.setCursorVisible(1);
            refreshArtsInfo();
        } else {
            mTable.scrollDown();
            refreshArtsInfo();
        }
        playUISound(1);
        return;
    }
    if (mSlots.mActive != 0) {
        mSlots.setCursorVisible(0);
        mTable.resetCursor();
        mTable.mActive = 1;
        mTable.refreshCursor();
        refreshArtsInfo();
    } else if (mTable.isAtBottom() != 0) {
        mTable.mActive = 0;
        mTable.refreshCursor();
        mSlots.setCursorVisible(1);
        refreshArtsInfo();
    } else {
        mTable.scrollDown();
        refreshArtsInfo();
    }
    playUISound(1);
}

void CArtsList::cursorLeft() {
    if (mArtsInfo.IsLevelUpOpen() != 0) return;
    if (mSlots.mIdle == 0) return;
    if (mSysWin.isOpened() != 0) return;
    if (mSlots.mPicking != 0) {
        if (mSlots.mCursorLayout->GetRootPane()->IsVisible() != 0) {
            mSlots.cursorUp(mSlots.mPicking);
            refreshArtsInfo();
        } else {
            mTable.pageUp();
            refreshArtsInfo();
        }
    } else if (mSlots.mActive != 0) {
        mSlots.cursorUp(mTable.mPicking);
        refreshArtsInfo();
    } else {
        mTable.pageUp();
        refreshArtsInfo();
    }
    playUISound(1);
}

void CArtsList::cursorRight() {
    if (mArtsInfo.IsLevelUpOpen() != 0) return;
    if (mSlots.mIdle == 0) return;
    if (mSysWin.isOpened() != 0) return;
    if (mSlots.mPicking != 0) {
        if (mSlots.mCursorLayout->GetRootPane()->IsVisible() != 0) {
            mSlots.cursorDown(mSlots.mPicking);
            refreshArtsInfo();
        } else {
            mTable.pageDown();
            refreshArtsInfo();
        }
    } else if (mSlots.mActive != 0) {
        mSlots.cursorDown(mTable.mPicking);
        refreshArtsInfo();
    } else {
        mTable.pageDown();
        refreshArtsInfo();
    }
    playUISound(1);
}

// Closes the topmost thing that is open: message, level-up window, picked art.
void CArtsList::cancel() {
    if (mSysWin.isOpened() != 0) {
        if (mSysWin.isIdle() != 0) {
            mSysWin.advancePhase3();
            mNoArtsMessage = 0;
        }
        return;
    }
    if (mArtsInfo.IsLevelUpOpen() != 0) {
        if (mArtsInfo.IsIdle() != 0) {
            mArtsInfo.CancelLevelUp();
            mNoArtsMessage = 0;
        }
        return;
    }
    if (mTable.mPicking != 0) {
        mTable.togglePick();
        if (mTable.mActive != 0) {
            mTable.mActive = 0;
            mTable.refreshCursor();
        }
        playUISound(6);
        return;
    }
    if (mSlots.mPicking != 0) {
        mSlots.togglePick();
        if (mTable.mActive != 0) {
            mSlots.setCursorVisible(0);
        }
        playUISound(6);
        return;
    }
    if (mNoArtsMessage != 0) {
        if (mSlots.mIdle == 0) {
            return;
        }
        mSlots.showPrimary();
        mTable.mActive = 1;
        mTable.refreshCursor();
        mNoArtsMessage = 0;
        refreshArtsInfo();
    }
    playUISound(6);
}

// MNU_battle rows shown when an art cannot be raised (name-guess).
enum ArtsMessage {
    ARTS_MESSAGE_CAPPED_4 = 54, // the art is at level 4
    ARTS_MESSAGE_CAPPED_7 = 55, // the art is at level 7
    ARTS_MESSAGE_SECOND_PALETTE = 56, // an art of the second palette
};

// Name text of a battle menu row. Retail narrows the row to 16 bits at the call.
static inline char* getBattleText(u16 row) {
    return BdatTouchStringCell("MNU_battle", "name", row);
}

// Sets the picked art, or raises the level of the art under the cursor.
void CArtsList::confirm() {
    u32 cur;
    u32 pct;
    if (mState != ARTS_LIST_STATE_OPEN) return;
    if (mSysWin.isOpened() != 0) {
        if (mSysWin.isIdle() != 0) {
            mSysWin.advancePhase3();
            mNoArtsMessage = 0;
            playUISound(3);
        }
        return;
    }
    if (mArtsInfo.IsLevelUpOpen() != 0) {
        if (mArtsInfo.IsIdle() != 0) {
            if (mArtsInfo.IsCursorZero() != 0) {
                if (mSlots.mActive != 0) {
                    mPcSelect.useAp(mTable.getNeedAp(mSlots.getSelectedArts()));
                    mTable.levelUp(mSlots.getSelectedArts());
                } else {
                    mPcSelect.useAp(mTable.getNeedAp(-1));
                    mTable.levelUp(-1);
                }
                playUISound(0x96);
                mArtsInfo.ApplyLevelUp();
            } else {
                playUISound(6);
                mArtsInfo.CancelLevelUp();
            }
            mNoArtsMessage = 0;
            mIdle = 0;
            mState = ARTS_LIST_STATE_LEVEL_UP;
        }
        return;
    }
    if (mTable.mPicking != 0) {
        if (mSlots.mSlot == 4) return;
        mTable.togglePick();
        mTable.mActive = 0;
        mTable.refreshCursor();
        cur = mTable.getSelectedArts();
        u8 set = mSlots.getSelectedArts();
        if (set == cur) {
            playUISound(6);
            return;
        }
        mSlots.setArts(mTable.getSelectedArts());
        refreshArtsInfo();
        playUISound(0x15);
        return;
    }
    if (mSlots.mPicking != 0) {
        if (mSlots.mSlot == 4) return;
        int matched = 0;
        cur = mTable.getSelectedArts();
        u8 set = mSlots.getSelectedArts();
        if (set == cur &&
            mSlots.mPickLayout->GetRootPane()->IsVisible() == 0) {
            matched = 1;
        }
        if (matched == 0) {
            if (mTable.mActive != 0) {
                mSlots.setArts(mTable.getSelectedArts());
            } else {
                mSlots.setArts(-1);
            }
        }
        mSlots.togglePick();
        mTable.mActive = 0;
        mTable.refreshCursor();
        if (matched == 0) {
            refreshArtsInfo();
            playUISound(0x15);
            return;
        }
        playUISound(6);
        return;
    }
    if (mNoArtsMessage != 0) {
        if (mSlots.mIdle == 0) return;
        mSlots.mIdle = 0;
        mTable.mActive = 1;
        mTable.refreshCursor();
        mNoArtsMessage = 0;
        mSlots.setArts(mTable.getSelectedArts());
        refreshArtsInfo();
        playUISound(0x15);
        return;
    }
    if (mSlots.mActive != 0) {
        if (mSlots.mSlot == 4) {
            switchPalette();
            return;
        }
        u8 key = mSlots.getSelectedArts();
        if (key == 0) return;
        if (mTable.getLevel(key) >= 10) {
            char* name = getBattleText(0x35);
            mSysWin.setKindContent(name, 0);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
        } else if (mTable.isLevelCapped(key) != 0) {
            ArtsMessage id;
            if (sArtsFirstPalette == 0 &&
                mPcSelect.getPcId(mPcSelect.mIndex) == 1) {
                id = ARTS_MESSAGE_SECOND_PALETTE;
            } else {
                id = (u8)mTable.getLevel(key) == 7 ? ARTS_MESSAGE_CAPPED_7 : ARTS_MESSAGE_CAPPED_4;
            }
            char* name = getBattleText(id);
            mSysWin.setKindContent(name, 0);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
        } else {
            pct = mTable.getNeedAp(key);
            if (mPcSelect.getAp() < pct) {
                char* name = getBattleText(0x34);
                mSysWin.setKindContent(name, 0);
                mSysWin.applyKind(1);
                mSysWin.openPhase1();
            } else {
                mArtsInfo.OpenLevelUp();
            }
        }
        playUISound(3);
        return;
    }
    // The same for the art under the cursor of the table.
    if (mTable.getLevel(-1) >= 10) {
        char* name = getBattleText(0x35);
        mSysWin.setKindContent(name, 0);
        mSysWin.applyKind(1);
        mSysWin.openPhase1();
    } else if (mTable.isLevelCapped(-1) != 0) {
        ArtsMessage id;
        if (sArtsFirstPalette == 0 &&
            mPcSelect.getPcId(mPcSelect.mIndex) == 1) {
            id = ARTS_MESSAGE_SECOND_PALETTE;
        } else {
            id = (u8)mTable.getLevel(-1) == 7 ? ARTS_MESSAGE_CAPPED_7 : ARTS_MESSAGE_CAPPED_4;
        }
        char* name = getBattleText(id);
        mSysWin.setKindContent(name, 0);
        mSysWin.applyKind(1);
        mSysWin.openPhase1();
    } else {
        pct = mTable.getNeedAp(-1);
        if (mPcSelect.getAp() < pct) {
            char* name = getBattleText(0x34);
            mSysWin.setKindContent(name, 0);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
        } else {
            mArtsInfo.OpenLevelUp();
        }
    }
    playUISound(3);
}

void CArtsList::selectNextPc() {
    if (mNoArtsMessage != 0) return;
    if (mArtsInfo.IsLevelUpOpen() != 0) return;
    if (mState != ARTS_LIST_STATE_OPEN) return;
    if (mPcSelect.mIdle == 0) return;
    if (mTable.mPicking != 0) return;
    if (mSlots.mPicking != 0) return;
    mPcSelect.selectNext();
    u8 v = mPcSelect.getPcId(mPcSelect.mIndex);
    mSlots.syncSlots(v);
    v = mPcSelect.getPcId(mPcSelect.mIndex);
    mTable.fill(v);
    refreshArtsInfo();
    playUISound(10);
}

void CArtsList::selectPrevPc() {
    if (mNoArtsMessage != 0) return;
    if (mArtsInfo.IsLevelUpOpen() != 0) return;
    if (mState != ARTS_LIST_STATE_OPEN) return;
    if (mPcSelect.mIdle == 0) return;
    if (mTable.mPicking != 0) return;
    if (mSlots.mPicking != 0) return;
    mPcSelect.selectPrev();
    u8 v = mPcSelect.getPcId(mPcSelect.mIndex);
    mSlots.syncSlots(v);
    v = mPcSelect.getPcId(mPcSelect.mIndex);
    mTable.fill(v);
    refreshArtsInfo();
    playUISound(10);
}

// Character 1: shows the arts of its other palette.
void CArtsList::switchPalette() {
    if (mNoArtsMessage != 0) return;
    if (mArtsInfo.IsLevelUpOpen() != 0) return;
    if (mTable.mPicking != 0) return;
    if (mSlots.mPicking != 0) return;
    u8 v = mPcSelect.getPcId(mPcSelect.mIndex);
    if (v != 1) return;
    if (cf::CtrlObjectParamWork::getCharEntry(1)->getCurrentRowKey() != 0) return;
    if (mSlots.isEmpty() != 0) {
        openNoArtsMessage();
        return;
    }
    sArtsFirstPalette = (sArtsFirstPalette ^ 1) != 0;
    mSlots.syncSlots(v);
    mTable.fill(v);
    refreshArtsInfo();
    playUISound(0xA);
}

// Empties the slot under the cursor.
void CArtsList::clearSlot() {
    if (mNoArtsMessage != 0) return;
    if (mArtsInfo.IsLevelUpOpen() != 0) return;
    if (mSlots.mActive == 0) return;
    if (mSlots.mSlot == 4) return;
    if (mTable.mPicking != 0) return;
    if (mSlots.mPicking != 0) return;
    u8 v = mPcSelect.getPcId(mPcSelect.mIndex);
    if (v == 1 && sArtsFirstPalette == 0) return;
    if (mSlots.getSelectedArts() != 0) {
        playUISound(0x77);
    } else {
        playUISound(5);
    }
    mSlots.setArts(0);
    refreshArtsInfo();
}

void CArtsList::setPcCursorVisible(u8 val) { mPcSelect.mCursorVisible = val; }

u32 CArtsList::isSlotsEmpty() { return mSlots.isEmpty(); }

void CArtsList::openNoArtsMessage() {
    if (mSysWin.isOpened() != 0) return;
    if (mArtsInfo.IsLevelUpOpen() != 0) return;
    char* name = BdatTouchStringCell("MNU_battle", "name", 0x3c);
    mSysWin.setKindContent(name, 0);
    mSysWin.applyKind(1);
    mSysWin.openPhase1();
    mNoArtsMessage = 1;
}

void CArtsList::pick() {
    u32 cur;
    int matched;
    if (mSysWin.isOpened() != 0) return;
    if (mArtsInfo.IsLevelUpOpen() != 0) return;
    if (mSlots.mActive != 0 && mTable.mPicking == 0) {
        if (mSlots.mSlot == 4) return;
        if (mSlots.mPicking != 0) {
            matched = 0;
            cur = mTable.getSelectedArts();
            u8 r = mSlots.getSelectedArts();
            if (r == cur) {
                if (mSlots.mPickLayout->GetRootPane()->IsVisible() == 0) {
                    matched = 1;
                }
            }
            if (matched == 0) {
                if (mTable.mActive != 0) {
                    mSlots.setArts(mTable.getSelectedArts());
                } else {
                    mSlots.setArts(0xFFFFFFFF);
                }
            }
            mSlots.togglePick();
            mTable.mActive = 0;
            mTable.refreshCursor();
            if (matched == 0) {
                refreshArtsInfo();
                playUISound(0x15);
            } else {
                playUISound(6);
            }
            return;
        }
        mSlots.togglePick();
        playUISound(2);
        return;
    }
    if (mTable.mPicking != 0) {
        if (mSlots.mSlot == 4) return;
        mTable.togglePick();
        mTable.mActive = 0;
        mTable.refreshCursor();
        cur = mTable.getSelectedArts();
        u8 r = mSlots.getSelectedArts();
        if (r == cur) {
            playUISound(6);
            return;
        }
        mSlots.setArts(mTable.getSelectedArts());
        refreshArtsInfo();
        playUISound(0x15);
        return;
    }
    mTable.togglePick();
    mSlots.setCursorVisible(1);
    mSlots.leaveTalentSlot();
    refreshArtsInfo();
    playUISound(2);
}

int CArtsList::isPicking() {
    if (mSlots.mPicking != 0) {
        return 1;
    }
    return mTable.mPicking;
}

int CArtsList::canSwitchPalette() {
    if (mSlots.mActive == 0) return 0;
    if ((int)(u8)mSlots.mSlot != 4) return 0;
    u8 v = mPcSelect.getPcId(mPcSelect.mIndex);
    if (v != 1) return 0;
    return cf::CtrlObjectParamWork::getCharEntry(v)->getCurrentRowKey() == 0;
}

int CArtsList::isSecondPalette() {
    int ret = 0;
    u8 r = mPcSelect.getPcId(mPcSelect.mIndex);
    if (r == 1 && sArtsFirstPalette == 0) {
        ret = 1;
    }
    return ret;
}

// Row of the key help that fits the cursor; the first of two rows is for a party of several.
u32 CArtsList::getKeyHelpId() {
    if (mSysWin.isOpened() != 0) return 0;
    if (mArtsInfo.IsLevelUpOpen() != 0) return 0;
    if (mPcSelect.mCursorVisible != 0) return 0x42;
    if (isPicking() != 0) return 0x40;
    int more = getPartyCount() > 1;
    if (mSlots.mActive != 0) {
        if (mSlots.getSelectedArts() == 0) {
            u8 r = 0x49;
            if (more) r = 0x48;
            return r;
        }
        if ((int)(u8)mSlots.mSlot != 4) {
            if (isSecondPalette() != 0) {
                u8 r = 0x47;
                if (more) r = 0x46;
                return r;
            }
            u8 r = 0x41;
            if (more) r = 0x3F;
            return r;
        }
        if (canSwitchPalette() != 0) {
            u8 r = 0x44;
            if (more) r = 0x43;
            return r;
        }
        u8 r = 0x00;
        if (more) r = 0x45;
        return r;
    }
    u8 r = 0x47;
    if (more) r = 0x46;
    return r;
}

void CArtsList::stepIn() {
    if (advanceAnimTransform(mAnimIn, 1.0f) == 0) return;
    mpLayout->SetAnimationEnable(mAnimIn, 0);
    mpLayout->SetAnimationEnable(mAnimInfoIn, 1);
    mState = ARTS_LIST_STATE_INFO_IN;
    u8 v = mPcSelect.getPcId(mPcSelect.mIndex);
    mTable.fill(v);
    nw4r::math::VEC3 vec;
    vec.x = 276.0f;
    vec.y = 25.0f;
    vec.z = 0.0f;
    mScrollBar.InitRootPane(&vec);
    mScrollBar.requestScrollIn();
}

void CArtsList::stepInfoIn() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mState = ARTS_LIST_STATE_OPEN;
        mIdle = 1;
        mSlots.setCursorVisible(1);
        refreshArtsInfo();
    }
}

void CArtsList::stepInfoOut() {
    float duration = 1.0f;
    if (AnimRewindFrame(mAnimInfoIn, duration) != 0) {
        mpLayout->SetAnimationEnable(mAnimInfoIn, 0);
        mpLayout->SetAnimationEnable(mAnimIn, 1);
        mState = ARTS_LIST_STATE_OUT;
        mSlots.setCursorVisible(0);
        mScrollBar.requestScrollOut();
    }
}

void CArtsList::stepOut() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIdle = 1;
        mState = ARTS_LIST_STATE_CLOSED;
    }
}

void CArtsList::stepLevelUp() {
    if (mArtsInfo.IsIdle() != 0) {
        mIdle = 1;
        mState = ARTS_LIST_STATE_OPEN;
        refreshArtsInfo();
    }
}

void CArtsList::setReady() {
    if (mpLayout != 0) {
        mReady = 1;
        mLoaded = 1;
    }
}

// Shows the art under the cursor in the description window.
void CArtsList::refreshArtsInfo() {
    u8 id = 0;
    u8 key = 0;
    u16 pct = 0;
    u8 sel = mPcSelect.getPcId(mPcSelect.mIndex);
    if (mSlots.mActive != 0) {
        if (mSlots.mPicking != 0) {
            if (mTable.mActive != 0) {
                id = mTable.getSelectedArts();
                key = mTable.getLevel(-1);
                pct = mTable.getNeedAp(-1);
            } else {
                id = mSlots.getSelectedArts();
                key = mSlots.getSelectedLevel();
            }
        } else if (mNoArtsMessage != 0) {
            id = mTable.getSelectedArts();
            key = mTable.getLevel(-1);
            pct = mTable.getNeedAp(-1);
        } else {
            id = mSlots.getSelectedArts();
            key = mTable.getLevel(id);
            pct = mTable.getNeedAp(id);
        }
    } else {
        id = mTable.getSelectedArts();
        key = mTable.getLevel(-1);
        pct = mTable.getNeedAp(-1);
    }
    mArtsInfo.SetCharId(sel);
    mArtsInfo.SetArtsId(id);
    mArtsInfo.SetLevel(key);
    mArtsInfo.SetNeedAp(pct);
    mArtsInfo.RefreshIfReady();
    mTable.renderRows();
}

bool CArtsList::OnFileEvent(CEventFile* pEventFile) {
    if (mArcFile == pEventFile->mFileHandle) {
    mMemRegion.createRegion((int)mtl::MemManager::getHandleMEM2(), 0x16000,
                            "CArtsList", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);
    u8* fileData = mArcFile->mData;
    mArcFile->mData = 0;
    mtl::MemManager::setMemInitFlag(false);
    mArcResAcc = CLibLayout::createArcResourceAccessor();
    mArcResAcc->Attach(fileData,
                       "arc");
    buildLayout(&mpLayout, mArcResAcc,
                  "mf15_arts30_set_box.brlyt");
    bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc,
                  "mf15_arts30_set_box_in.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimInfoIn, mArcResAcc,
                  "mf15_arts30_set_box_info_in.brlan");
    nw4r::lyt::Pane* pane = mpLayout->GetRootPane();
    nw4r::ut::Font* font =
        CDeviceFont::getFontInfo(1)->getFont();
    ApplyFontToTxtPanes(pane, font);
    nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
    if (battleFont02 != 0) {
        setLayoutTextBoxFont(mpLayout,
                                                "txt_ap00", battleFont02);
        setLayoutTextBoxFont(mpLayout,
                                                "txt_ap09", battleFont02);
        setLayoutTextBoxFont(mpLayout,
                                                "txt_ap10", battleFont02);
        setLayoutTextBoxFont(mpLayout,
                                                "txt_ap11", battleFont02);
        setLayoutTextBoxFont(mpLayout,
                                                "txt_ap12", battleFont02);
        setLayoutTextBoxFont(mpLayout,
                                                "txt_ap13", battleFont02);
        setLayoutTextBoxFont(mpLayout,
                                                "txt_pt00", battleFont02);
        setLayoutTextBoxFont(mpLayout,
                                                "txt_pt09", battleFont02);
        setLayoutTextBoxFont(mpLayout,
                                                "txt_pt10", battleFont02);
        setLayoutTextBoxFont(mpLayout,
                                                "txt_pt11", battleFont02);
        setLayoutTextBoxFont(mpLayout,
                                                "txt_pt12", battleFont02);
        setLayoutTextBoxFont(mpLayout,
                                                "txt_pt13", battleFont02);
    }
    mpLayout->SetAnimationEnable(mAnimInfoIn, 0);
    mpLayout->SetAnimationEnable(mAnimIn, 1);
    mpLayout->Animate(0);
    mPcSelect = CArtsPcSelect(mpLayout, mArcResAcc);
    mPcSelect.load();
    mSlots = CArtsSlots(mpLayout, mArcResAcc);
    mSlots.load();
    mSlots.syncSlots(mPcSelect.getPcId(mPcSelect.mIndex));
    mTable = CArtsTable(mpLayout, mArcResAcc, &mScrollBar);
    mTable.load();
    setReady();
    mArcFile = 0;
    mMemRegion.validateHeap();
    return 1;
    }
    return 0;
}

