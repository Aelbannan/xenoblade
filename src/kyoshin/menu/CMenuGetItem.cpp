// The screen for items that were just received.

#include "kyoshin/menu/CMenuGetItem.hpp"
#include "kyoshin/menu/CMenuLandTelop.hpp"

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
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
#include <types.h>
#include "kyoshin/CUICfManager.hpp"

// name-guess: the open item window.
CMenuGetItem* CMenuGetItem::sInstance;

CMenuGetItem::CMenuGetItem(CScn* parent, u32 itemId)
    : mScn(parent), mLayout(nullptr), mAnimIn(nullptr), mState(GET_ITEM_WAIT),
      mTimer(0.0f), mWaitSideInfo(false), mItemId(itemId), mText(nullptr), mRowId(0),
      mItemCount(0), mType(kGetItemItem), mExp(0) {}

CMenuGetItem::CMenuGetItem(CScn* parent, const char* text)
    : mScn(parent), mLayout(nullptr), mAnimIn(nullptr), mState(GET_ITEM_WAIT),
      mTimer(0.0f), mWaitSideInfo(false), mItemId(0), mText(text), mRowId(0),
      mItemCount(0), mType(kGetItemItem), mExp(0) {}

CMenuGetItem::CMenuGetItem(CScn* parent, u32 rowId, u32 isAward)
    : mScn(parent), mLayout(nullptr), mAnimIn(nullptr), mState(GET_ITEM_WAIT),
      mTimer(0.0f), mWaitSideInfo(false), mItemId(0), mText(nullptr), mRowId(rowId),
      mIsAward(isAward), mItemCount(0), mType(kGetItemNone), mExp(0) {}

CMenuGetItem::~CMenuGetItem() {}

void CMenuGetItem::Init() {
    mMemRegion.createRegion(
        (int)mtl::MemManager::getHandleMEM2(), 0x1000, "CMenuGetItem", 0);
    CLayoutRegionScope memHost(&mMemRegion);

    mWaitSideInfo = CMenuLandTelop::isSideInfo();

    {
        buildLayout(&mLayout, CUICfManager::getArcResourceAccessor(), "mf70_cf50_sideinfo.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimIn, CUICfManager::getArcResourceAccessor(), "mf70_cf50_sideinfo_in.brlan");

        ApplyFontToTxtPanes(mLayout->GetRootPane(), CDeviceFont::getFontInfo(1)->getFont());

        mLayout->SetAnimationEnable(mAnimIn, true);
        mAnimIn->SetFrame(0.0f);
        mLayout->Animate(0);

        mTitlePanes[0] = mLayout->GetRootPane()->FindPaneByName("pic_title", true);
        mTitlePanes[1] = mLayout->GetRootPane()->FindPaneByName("pic_title01", true);
        mTitlePanes[2] = mLayout->GetRootPane()->FindPaneByName("pic_title02", true);
    }

    if (mType == kGetItemNone) {
        u8 fix = kGetItemBattle;
        if (mIsAward != 0) {
            fix = kGetItemAward;
        }
        mType = fix;
    }

    const char* title = nullptr;
    switch (mType) {
    case kGetItemItem:
        title = mText;
        if (title == nullptr) {
            title = BuildItemNameStr((u16)mItemId);
        }
        break;
    case kGetItemBattle:
        title = BdatTouchStringCell("MNU_battle", "name", mRowId + 0x53);
        break;
    case kGetItemAward:
        title = BdatTouchStringCell("JNL_playaward", "title", mRowId);
        mExp = BdatGetU16ByTableKey("JNL_playaward", "exp", mRowId);
        break;
    }

    // Show only the title pane of the active variant.
    u8 kind = mType - 1;
    for (int i = 0; i < 3; i++) {
        if (mTitlePanes[i] != nullptr) {
            mTitlePanes[i]->SetVisible(i == kind);
        }
    }

    LayoutSetTextBoxFmtValue(mLayout, "txt_item", title, nullptr);

    mScn->addRenderCB(this, 7, 0);

    mMemRegion.validateHeap();
}

void CMenuGetItem::Term() {
    CDeviceVI::waitForDrawDone();

    mScn->removeRenderCB(this);

    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }

    mMemRegion.deleteRegion();

    if (CMenuGetItem::sInstance == this) {
        CMenuGetItem::sInstance = nullptr;
    }
}

void CMenuGetItem::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (gmGameFlags & (GAME_MASK_BUSY | GAME_FLAG_EVENT | GAME_FLAG_VOICE_EVENT)) {
        return;
    }
    if (cf::CfGameManager::isSceneStopped()) {
        return;
    }

    switch (mState) {
    case GET_ITEM_WAIT:
        // Wait for the land telop to clear, then play the cue for the
        // entry kind and start the open animation.
        if (mWaitSideInfo) {
            mWaitSideInfo = CMenuLandTelop::isSideInfo();
            if (mWaitSideInfo) {
                break;
            }
        }
        switch (mType) {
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
        mState = GET_ITEM_IN;
        break;
    case GET_ITEM_IN:
        if (advanceAnimTransform(mAnimIn, 1.0f)) {
            mState = GET_ITEM_SHOW;
        }
        break;
    case GET_ITEM_SHOW:
        // Hold the entry on screen for 90 frames.
        mTimer += 1.0f;
        if (mTimer >= 90.0f) {
            mState = GET_ITEM_OUT;
        }
        break;
    case GET_ITEM_OUT:
        TickDisplay();
        break;
    }
    mLayout->Animate();
}

void CMenuGetItem::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (gmGameFlags & (GAME_MASK_BUSY | GAME_FLAG_EVENT | GAME_FLAG_VOICE_EVENT)) {
        return;
    }
    if (cf::CfGameManager::isSceneStopped()) {
        return;
    }

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

// Tells of a received item, in the open message if there is one.
CMenuGetItem* CMenuGetItem::createSingle(CProcess* registParent, CScn* parent, u32 itemId) {
    if (sInstance != nullptr && !sInstance->isRemove()) {
        if (sInstance->mRemoveRequest) {
            sInstance->mRemoveRequest = false;
        }
        CMenuGetItem::sInstance->RefreshSingle(itemId);
        return nullptr;
    }

    CMenuGetItem* obj = new (CWorkThreadSystem::getWorkMem()) CMenuGetItem(parent, itemId);
    CMenuGetItem::sInstance = obj;
    obj->Regist(registParent, 0);
    return CMenuGetItem::sInstance;
}

// The same with a text.
CMenuGetItem* CMenuGetItem::createText(CProcess* registParent, CScn* parent, const char* text) {
    if (sInstance != nullptr && !sInstance->isRemove()) {
        if (sInstance->mRemoveRequest) {
            sInstance->mRemoveRequest = false;
        }
        CMenuGetItem::sInstance->RefreshVariant(text);
        return nullptr;
    }

    CMenuGetItem* obj = new (CWorkThreadSystem::getWorkMem()) CMenuGetItem(parent, text);
    CMenuGetItem::sInstance = obj;
    obj->Regist(registParent, 0);
    return CMenuGetItem::sInstance;
}

// The same with an amount.
CMenuGetItem* CMenuGetItem::createMulti(CProcess* registParent, CScn* parent, u32 rowId,
                            u32 isAward) {
    if (sInstance != nullptr && !sInstance->isRemove()) {
        if (sInstance->mRemoveRequest) {
            sInstance->mRemoveRequest = false;
        }
        CMenuGetItem::sInstance->AppendEntry(rowId, isAward);
        return nullptr;
    }

    CMenuGetItem* obj = new (CWorkThreadSystem::getWorkMem()) CMenuGetItem(parent, rowId, isAward);
    CMenuGetItem::sInstance = obj;
    obj->Regist(registParent, 0);
    return CMenuGetItem::sInstance;
}

bool CMenuGetItem::isCreated() { return sInstance != nullptr; }

bool CMenuGetItem::isWaiting() {
    if (CMenuGetItem::sInstance != nullptr) {
        return CMenuGetItem::sInstance->mWaitSideInfo;
    }
    return false;
}

void CMenuGetItem::requestRemove() {
    if (CMenuGetItem::sInstance != nullptr) {
        CMenuGetItem::sInstance->mRemoveRequest = true;
    }
}

void CMenuGetItem::RefreshSingle(u32 itemId) {
    // Compact the pending entries, then append an item entry (kind 1) named
    // after item row `arg`. Dropped when the queue is full.
    u8 count = 0;
    GetItemEntry buf[8];
    for (u8 i = 0; i < mItemCount; i++) {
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
        mItemCount = count;
        for (u8 i = 0; i < count; i++) {
            GetItemEntry* item = &mItems[i];
            item->type = buf[i].type;
            sprintf(item->name, "%s", buf[i].name);
            item->bdatId = buf[i].bdatId;
        }

        GetItemEntry* item = &mItems[mItemCount++];
        item->type = kGetItemItem;
        sprintf(item->name, "%s", BuildItemNameStr(itemId));
        item->bdatId = 0;
    }
}

void CMenuGetItem::RefreshVariant(const char* text) {
    // Same as RefreshSingle, but with the entry text itself.
    u8 count = 0;
    GetItemEntry buf[8];
    for (u8 i = 0; i < mItemCount; i++) {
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
        mItemCount = count;
        for (u8 i = 0; i < count; i++) {
            GetItemEntry* item = &mItems[i];
            item->type = buf[i].type;
            sprintf(item->name, "%s", buf[i].name);
            item->bdatId = buf[i].bdatId;
        }

        GetItemEntry* item = &mItems[mItemCount++];
        item->type = kGetItemItem;
        sprintf(item->name, "%s", text);
        item->bdatId = 0;
    }
}

void CMenuGetItem::AppendEntry(int rowId, int isAward) {
    // Closes the gaps, then adds the new item. With 8 items it is dropped.
    u8 count = 0;
    GetItemEntry buf[8];
    for (u8 i = 0; i < mItemCount; i++) {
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
        mItemCount = count;
        for (u8 i = 0; i < count; i++) {
            GetItemEntry* item = &mItems[i];
            item->type = buf[i].type;
            sprintf(item->name, "%s", buf[i].name);
            item->bdatId = buf[i].bdatId;
        }

        // Append the new entry: a play award when isAward is set, else a battle message.
        GetItemEntry* item = &mItems[mItemCount++];
        item->bdatId = rowId;
        item->type = isAward != 0 ? kGetItemAward : kGetItemBattle;
        const char* name;
        if (isAward != 0) {
            name = BdatTouchStringCell("JNL_playaward", "title", rowId);
        } else {
            name = BdatTouchStringCell("MNU_battle", "name", rowId + 0x53);
        }
        sprintf(item->name, "%s", name);
    }
}

void CMenuGetItem::TickDisplay() {
    // Once the close animation has rewound, show the next pending entry:
    // pick its title pane, set its text and restart the open sequence. With
    // nothing pending, flag the screen for removal.
    if (AnimRewindFrame(mAnimIn, 1.0f) == 0) {
        return;
    }
    for (u8 i = 0; i < mItemCount; i++) {
        GetItemEntry* item = &mItems[i];
        if (item->type != kGetItemNone) {
            u8 kind = item->type - 1;
            for (int j = 0; j < 3; j++) {
                if (mTitlePanes[j] != nullptr) {
                    mTitlePanes[j]->SetVisible(j == kind);
                }
            }
            LayoutSetTextBoxText(mLayout, "txt_item", item->name, nullptr);
            mState = GET_ITEM_WAIT;
            mExp = 0;
            if (item->type == kGetItemAward) {
                mExp = BdatGetU16ByTableKey("JNL_playaward", "exp",
                                                        item->bdatId);
            }
            mType = item->type;
            item->type = kGetItemNone;
            mTimer = 0.0f;
            return;
        }
    }
    mRemoveRequest = true;
}

