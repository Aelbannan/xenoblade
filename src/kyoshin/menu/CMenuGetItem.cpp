#define IWORK_EVENT_INLINE_DTOR
// kyoshin/menu/CMenuGetItem - get-item screen controller.

#include "kyoshin/menu/CMenuGetItem.hpp"
#include "kyoshin/menu/CMenuLandTelop.hpp"

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/code_80135FDC.hpp"

#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_pane.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include <revolution/GX.h>

#include <stdio.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

// name-guess: the open item window.
CMenuGetItem* CMenuGetItem::sInstance;

// ---------------------------------------------------------------------------
// Constructors: retail keeps each as a separate out-of-line function (the
// factories below call them). The IUICf base (CTTask, null PMF slots, fields
// 0x54/0x55), the vtables and the scratch region are set up by the compiler;
// the members initialise in declaration order.
// ---------------------------------------------------------------------------
CMenuGetItem::CMenuGetItem(CScn* parent, u32 arg)
    : mScn(parent), mLayout(nullptr), mField_78(nullptr), mField_88(0),
      mField_8C(0.0f), mField_90(0), mField_94(arg), mText(nullptr), mField_9C(0),
      mField_2AE(0), mField_2AF(kGetItemItem), mField_2B0(0) {}

CMenuGetItem::CMenuGetItem(CScn* parent, const char* text)
    : mScn(parent), mLayout(nullptr), mField_78(nullptr), mField_88(0),
      mField_8C(0.0f), mField_90(0), mField_94(0), mText(text), mField_9C(0),
      mField_2AE(0), mField_2AF(kGetItemItem), mField_2B0(0) {}

CMenuGetItem::CMenuGetItem(CScn* parent, u32 arg0, u32 arg1)
    : mScn(parent), mLayout(nullptr), mField_78(nullptr), mField_88(0),
      mField_8C(0.0f), mField_90(0), mField_94(0), mText(nullptr), mField_9C(arg0),
      mField_9D(arg1), mField_2AE(0), mField_2AF(kGetItemNone), mField_2B0(0) {}

// ---------------------------------------------------------------------------
// Dtor: the scratch region and the IUICf/IWorkEvent/IScnRender bases are
// destroyed by the compiler.
// ---------------------------------------------------------------------------
CMenuGetItem::~CMenuGetItem() {}

void CMenuGetItem::Init() {
    // Scratch MEM2 region for the layout file data (guarded by the RAII
    // CLayoutRegionScope host so the region is released on every exit path).
    // The region address is recomputed at each use (this+0x64) - a held
    // pointer local would claim an extra callee-saved register.
    mMemRegion.createRegion(
        (int)mtl::MemManager::getHandleMEM2(), 0x1000, "CMenuGetItem", 0);
    CLayoutRegionScope memHost(&mMemRegion);

    mField_90 = CMenuLandTelop::isSideInfo();

    {
        // Build the layout and its first anim transform from the arc resource.
        buildLayout(&mLayout, CUICfManager_getArcResourceAccessor(), "mf70_cf50_sideinfo.brlyt");
        bindLayoutAnimTransform(mLayout, &mField_78, CUICfManager_getArcResourceAccessor(), "mf70_cf50_sideinfo_in.brlan");

        // Bind the font: push the font object's pane back onto the root pane.
        ApplyFontToTxtPanes(mLayout->GetRootPane(), CDeviceFont::getFontInfo(1)->getFont());

        mLayout->SetAnimationEnable(mField_78, true);
        mField_78->SetFrame(0.0f);
        mLayout->Animate(0);

        // Resolve the three variant panes by name.
        mTitlePanes[0] = mLayout->GetRootPane()->FindPaneByName("pic_title", true);
        mTitlePanes[1] = mLayout->GetRootPane()->FindPaneByName("pic_title01", true);
        mTitlePanes[2] = mLayout->GetRootPane()->FindPaneByName("pic_title02", true);
    }

    if (mField_2AF == kGetItemNone) {
        u8 fix = kGetItemBattle;
        if (mField_9D != 0) {
            fix = kGetItemAward;
        }
        mField_2AF = fix;
    }

    // Resolve the title string for the active variant.
    const char* title = NULL;
    switch (mField_2AF) {
    case kGetItemItem:
        title = mText;
        if (title == NULL) {
            title = BuildItemNameStr((u16)mField_94);
        }
        break;
    case kGetItemBattle:
        title = BdatTouchStringCell("MNU_battle", "name", mField_9C + 0x53);
        break;
    case kGetItemAward:
        title = BdatTouchStringCell("JNL_playaward", "title", mField_9C);
        mField_2B0 = BdatGetU16ByTableKey("JNL_playaward", "exp", mField_9C);
        break;
    }

    // Show only the title pane of the active variant.
    u8 kind = mField_2AF - 1;
    for (int i = 0; i < 3; i++) {
        if (mTitlePanes[i] != NULL) {
            mTitlePanes[i]->SetVisible(i == kind);
        }
    }

    LayoutSetTextBoxFmtValue(mLayout, "txt_item", title, 0);

    // MI adjust: IScnRender subobject at +0x5c (null-this safe).
    mScn->addRenderCB(this, 7, 0);

    mMemRegion.validateHeap();
}

void CMenuGetItem::Term() {
    CDeviceVI::waitForDrawDone();

    // MI adjust: IScnRender subobject at +0x5c (null-this safe).
    mScn->removeRenderCB(this);

    if (mLayout != NULL) {
        delete mLayout;
        mLayout = NULL;
    }

    mMemRegion.deleteRegion();

    if (CMenuGetItem::sInstance == this) {
        CMenuGetItem::sInstance = NULL;
    }
}

void CMenuGetItem::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & (1u << 21))) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (gmGameFlags & 0xbfe40000u) {
        return;
    }
    if (cf::CfGameManager::isSceneLoading()) {
        return;
    }

    switch (mField_88) {
    case 0:
        // Wait for the land telop to clear, then play the cue for the
        // entry kind and start the open animation.
        if (mField_90 != 0) {
            mField_90 = CMenuLandTelop::isSideInfo();
            if (mField_90 != 0) {
                break;
            }
        }
        switch (mField_2AF) {
        case kGetItemItem:
            playUISound(0x2c);
            break;
        case kGetItemBattle:
            playUISound(0x2c);
            break;
        case kGetItemAward:
            playUISound(0x98);
            break;
        }
        mField_88 = 1;
        break;
    case 1:
        if (advanceAnimTransform(mField_78, 1.0f)) {
            mField_88 = 2;
        }
        break;
    case 2:
        // Hold the entry on screen for 90 frames.
        mField_8C += 1.0f;
        if (mField_8C >= 90.0f) {
            mField_88 = 3;
        }
        break;
    case 3:
        TickDisplay();
        break;
    }
    mLayout->Animate();
}

void CMenuGetItem::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    // Combined short-circuit produces retail's double branch for the bit-21
    // gate (bne return; beq continue; b return) - same shape as CMenuGCItem::Move.
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & (1u << 21))) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (gmGameFlags & 0xbfe40000u) {
        return;
    }
    if (cf::CfGameManager::isSceneLoading()) {
        return;
    }

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

/*
 * Single get-item factory (CMenuGetItem::createSingle). If an instance already exists and
 * is not marked for removal, clear its +0x54 flag, forward the arg to
 * RefreshSingle and return 0; otherwise allocate a 0x2B4 block from work
 * memory, construct it, store it in the singleton and register it under
 * `registParent`, returning the stored instance.
 */
CMenuGetItem* CMenuGetItem::createSingle(CProcess* registParent, CScn* parent, u32 arg) {
    CMenuGetItem* inst = sInstance;
    if (inst != 0 && !inst->isRemove()) {
        if (inst->mRemoveRequest != 0) {
            inst->mRemoveRequest = 0;
        }
        CMenuGetItem::sInstance->RefreshSingle(arg);
        return 0;
    }

    CMenuGetItem* obj = new (CWorkThreadSystem::getWorkMem()) CMenuGetItem(parent, arg);
    CMenuGetItem::sInstance = obj;
    obj->Regist(registParent, 0);
    return CMenuGetItem::sInstance;
}

/*
 * Second get-item variant factory (CMenuGetItem::createText) - same shape as
 * CMenuGetItem::createSingle but constructs the variant and forwards to
 * RefreshVariant.
 */
CMenuGetItem* CMenuGetItem::createText(CProcess* registParent, CScn* parent, const char* text) {
    CMenuGetItem* inst = sInstance;
    if (inst != 0 && !inst->isRemove()) {
        if (inst->mRemoveRequest != 0) {
            inst->mRemoveRequest = 0;
        }
        CMenuGetItem::sInstance->RefreshVariant(text);
        return 0;
    }

    CMenuGetItem* obj = new (CWorkThreadSystem::getWorkMem()) CMenuGetItem(parent, text);
    CMenuGetItem::sInstance = obj;
    obj->Regist(registParent, 0);
    return CMenuGetItem::sInstance;
}

/*
 * Multi get-item variant factory (CMenuGetItem::createMulti) - same shape with one extra
 * arg; constructs the multi variant and forwards both args to AppendEntry.
 */
CMenuGetItem* CMenuGetItem::createMulti(CProcess* registParent, CScn* parent, u32 arg0,
                            u32 arg1) {
    CMenuGetItem* inst = sInstance;
    if (inst != 0 && !inst->isRemove()) {
        if (inst->mRemoveRequest != 0) {
            inst->mRemoveRequest = 0;
        }
        CMenuGetItem::sInstance->AppendEntry(arg0, arg1);
        return 0;
    }

    CMenuGetItem* obj = new (CWorkThreadSystem::getWorkMem()) CMenuGetItem(parent, arg0, arg1);
    CMenuGetItem::sInstance = obj;
    obj->Regist(registParent, 0);
    return CMenuGetItem::sInstance;
}

u32 CMenuGetItem::isCreated() { return sInstance != nullptr; }

int CMenuGetItem_GetField90() {
    if (CMenuGetItem::sInstance != NULL) {
        return CMenuGetItem::sInstance->mField_90;
    }
    return 0;
}

void CMenuGetItem_SetField54() {
    if (CMenuGetItem::sInstance != NULL) {
        CMenuGetItem::sInstance->mRemoveRequest = 1;
    }
}

void CMenuGetItem::RefreshSingle(u32 arg) {
    // Compact the pending entries, then append an item entry (kind 1) named
    // after item row `arg`. Dropped when the queue is full.
    GetItemEntry buf[8];
    u8 count = 0;
    for (u8 i = 0; i < mField_2AE; i++) {
        GetItemEntry* item = &mItems[i];
        if (item->type != kGetItemNone) {
            GetItemEntry* dst = &buf[count];
            dst->type = item->type;
            count++;
            sprintf(dst->name, "%s", item->name);
            dst->bdatId = item->bdatId;
        }
    }

    if (count < 8) {
        mField_2AE = count;
        for (u8 i = 0; i < count; i++) {
            GetItemEntry* item = &mItems[i];
            item->type = buf[i].type;
            sprintf(item->name, "%s", buf[i].name);
            item->bdatId = buf[i].bdatId;
        }

        GetItemEntry* item = &mItems[mField_2AE++];
        item->type = kGetItemItem;
        sprintf(item->name, "%s", BuildItemNameStr(arg));
        item->bdatId = 0;
    }
}

void CMenuGetItem::RefreshVariant(const char* text) {
    // Same as RefreshSingle, but with the entry text itself.
    GetItemEntry buf[8];
    u8 count = 0;
    for (u8 i = 0; i < mField_2AE; i++) {
        GetItemEntry* item = &mItems[i];
        if (item->type != kGetItemNone) {
            GetItemEntry* dst = &buf[count];
            dst->type = item->type;
            count++;
            sprintf(dst->name, "%s", item->name);
            dst->bdatId = item->bdatId;
        }
    }

    if (count < 8) {
        mField_2AE = count;
        for (u8 i = 0; i < count; i++) {
            GetItemEntry* item = &mItems[i];
            item->type = buf[i].type;
            sprintf(item->name, "%s", buf[i].name);
            item->bdatId = buf[i].bdatId;
        }

        GetItemEntry* item = &mItems[mField_2AE++];
        item->type = kGetItemItem;
        sprintf(item->name, "%s", text);
        item->bdatId = 0;
    }
}

void CMenuGetItem::AppendEntry(int arg0, int arg1) {
    // Stage the non-empty entries into a local buffer, then write them back
    // and append the new entry. The buffer caps at 8 entries (the mItems
    // array is 8 * 0x42 bytes); when full the append is dropped entirely.
    GetItemEntry buf[8];
    u8 count = 0;
    for (u8 i = 0; i < mField_2AE; i++) {
        GetItemEntry* item = &mItems[i];
        if (item->type != kGetItemNone) {
            GetItemEntry* dst = &buf[count];
            dst->type = item->type;
            count++;
            sprintf(dst->name, "%s", item->name);
            dst->bdatId = item->bdatId;
        }
    }

    if (count < 8) {
        mField_2AE = count;
        for (u8 i = 0; i < count; i++) {
            GetItemEntry* item = &mItems[i];
            item->type = buf[i].type;
            sprintf(item->name, "%s", buf[i].name);
            item->bdatId = buf[i].bdatId;
        }

        // Append the new entry: a play award when arg1 is set, else a battle message.
        GetItemEntry* item = &mItems[mField_2AE++];
        item->bdatId = arg0;
        item->type = arg1 != 0 ? kGetItemAward : kGetItemBattle;
        const char* name;
        if (arg1 != 0) {
            name = BdatTouchStringCell("JNL_playaward", "title", arg0);
        } else {
            name = BdatTouchStringCell("MNU_battle", "name", arg0 + 0x53);
        }
        sprintf(item->name, "%s", name);
    }
}

void CMenuGetItem::TickDisplay() {
    // Once the close animation has rewound, show the next pending entry:
    // pick its title pane, set its text and restart the open sequence. With
    // nothing pending, flag the screen for removal.
    if (AnimRewindFrame(mField_78, 1.0f) == 0) {
        return;
    }
    for (u8 i = 0; i < mField_2AE; i++) {
        GetItemEntry* item = &mItems[i];
        if (item->type != kGetItemNone) {
            u8 kind = item->type - 1;
            for (int j = 0; j < 3; j++) {
                if (mTitlePanes[j] != NULL) {
                    mTitlePanes[j]->SetVisible(j == kind);
                }
            }
            LayoutSetTextBoxText(mLayout, "txt_item", item->name, 0);
            mField_88 = 0;
            mField_2B0 = 0;
            if (item->type == kGetItemAward) {
                mField_2B0 = BdatGetU16ByTableKey("JNL_playaward", "exp",
                                                        item->bdatId);
            }
            mField_2AF = item->type;
            item->type = kGetItemNone;
            mField_8C = 0.0f;
            return;
        }
    }
    mRemoveRequest = 1;
}



