#include <nw4r/lyt/lyt_drawInfo.h>
#include "monolib/scn/CScn.hpp"

#include "kyoshin/MenuUtil.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include "kyoshin/menu/CMenuBattleEnd.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuBattleEnd::CMenuBattleEnd(CScn* scene, u8 mode, u32 number)
    : mScene(scene), mMemRegion(), mBattleAnim(nullptr), mRenkeiAnim(nullptr), mCurAnim(nullptr) {
    mState = STATE_PLAYING;
    mMode = mode;
    mNumber = number;

    for (int i = 0; i < 4; i++) {
        mEntries[i].mode = 0;
        mEntries[i].number = 0;
    }
}

CMenuBattleEnd::~CMenuBattleEnd() {}

void CMenuBattleEnd::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();

    mMemRegion.createRegion((int)handle, 0x4000, "CMenuBattleEnd", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);

    nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
    buildLayout(&mLayout, accessor, "mf70_cf53_sideinfo.brlyt");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mBattleAnim, accessor,
                            "mf70_cf53_sideinfo_battle.brlan");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mRenkeiAnim, accessor,
                            "mf70_cf53_sideinfo_renkei.brlan");

    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    nw4r::ut::PackedFont* font = CUICfManager::getBattleFont01();
    ApplyFontToTxtPanes(rootPane, font);

    mLayout->UnbindAllAnimation();

    switch (mMode) {
    case MODE_BATTLE:
        mCurAnim = mBattleAnim;
        setLayoutTextBoxNumber(mLayout, "txt_num_b00", mNumber);
        setLayoutTextBoxNumber(mLayout, "txt_num_b01", mNumber);
        break;
    case MODE_RENKEI:
        mCurAnim = mRenkeiAnim;
        setLayoutTextBoxNumber(mLayout, "txt_num_r00", mNumber);
        setLayoutTextBoxNumber(mLayout, "txt_num_r01", mNumber);
        break;
    default:
        break;
    }

    if (mCurAnim != nullptr) {
        mLayout->BindAnimation(mCurAnim);
        mLayout->SetAnimationEnable(mCurAnim, true);
        mLayout->Animate(0);
        playUISound(0x2c);
    }

    mIsBlocking = false;
    mScene->addRenderCB(this, 0xa, 0);

    mMemRegion.validateHeap();
}

void CMenuBattleEnd::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->removeRenderCB(this);
    if (mLayout) {
        delete mLayout;
        mLayout = nullptr;
    }
    CMenuBattleEnd::sInstance = nullptr;
    mMemRegion.deleteRegion();
}

void CMenuBattleEnd::Move() {
    if (CTaskGame::getInstance()->isExiting() ||
        (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;
    if (mState == STATE_PLAYING) {
        advanceQueue();
    }
    mLayout->Animate(0);
}

void CMenuBattleEnd::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() ||
        (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

// Opens the screen, or queues the request when it is already open.
CMenuBattleEnd* CMenuBattleEnd::create(CProcess* parent, CScn* scene, u8 mode,
                                         u32 number) {
    if (sInstance != nullptr) {
        sInstance->queueEntry(mode, number);
        return nullptr;
    }
    CMenuBattleEnd* obj =
        new (CWorkThreadSystem::getWorkMem())
            CMenuBattleEnd(scene, mode, number);
    CMenuBattleEnd::sInstance = obj;
    obj->Regist(parent, false);
    return CMenuBattleEnd::sInstance;
}

// Shows the next queued request once the animation has ended.
void CMenuBattleEnd::advanceQueue() {
    if (advanceAnimTransform(mCurAnim, 1.0f) == 0) return;

    mLayout->Animate(0);
    mLayout->UnbindAnimation(mCurAnim);
    mCurAnim->SetFrame(0.0f);
    mCurAnim = nullptr;
    mState = STATE_PLAYING;

    for (u8 i = 0; i < 4; i++) {
        BattleEndEntry* e = &mEntries[i];
        if (e->mode == MODE_NONE) continue;

        switch (e->mode) {
        case MODE_BATTLE:
            mCurAnim = mBattleAnim;
            setLayoutTextBoxNumber(mLayout, "txt_num_b00", e->number);
            setLayoutTextBoxNumber(mLayout, "txt_num_b01", e->number);
            break;
        case MODE_RENKEI:
            mCurAnim = mRenkeiAnim;
            setLayoutTextBoxNumber(mLayout, "txt_num_r00", e->number);
            setLayoutTextBoxNumber(mLayout, "txt_num_r01", e->number);
            break;
        default:
            break;
        }

        if (mCurAnim != nullptr) {
            mLayout->BindAnimation(mCurAnim);
            mLayout->SetAnimationEnable(mCurAnim, true);
            mLayout->Animate(0);
            e->mode = MODE_NONE;
            e->number = 0;
            playUISound(0x2c);
            return;
        }
    }

    mRemoveRequest = true;
    mState = STATE_DONE;
}

// Queues a request; there is room for four.
void CMenuBattleEnd::queueEntry(u8 mode, u32 number) {
    // Closes the gaps first.
    BattleEndEntry packed[4];
    u8 count = 0;

    for (int i = 0; i < 4; i++) {
        if (mEntries[i].mode != 0) {
            packed[count].mode = mEntries[i].mode;
            packed[count].number = mEntries[i].number;
            count++;
        }
    }

    u32 used = count;
    if (used < 4) {
        for (s16 i = 0; i < 4; i++) {
            if (i >= used) {
                mEntries[i].mode = 0;
                mEntries[i].number = 0;
            } else {
                mEntries[i].mode = packed[i].mode;
                mEntries[i].number = packed[i].number;
            }
        }
        BattleEndEntry& entry = mEntries[count];
        entry.mode = mode;
        entry.number = number;
    }
}

// name-guess
CMenuBattleEnd* CMenuBattleEnd::sInstance;
