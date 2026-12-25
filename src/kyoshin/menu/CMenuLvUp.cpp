// The level up display.

#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/code_80135FDC.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include "kyoshin/menu/CMenuLvUp.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <types.h>
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

class CMenuLvUpEntryObj {
public:
    virtual ~CMenuLvUpEntryObj();
};

CMenuLvUp::~CMenuLvUp() {}

void CMenuLvUp::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion((int)handle, 0x3e00, "CMenuLvUp", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);

    f32 resetFrame = 0.0f;
    for (u8 i = 0; i < 3; i++) {
        CMenuLvUpEntry* entry = &mEntries[i];

        nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
        buildLayout(&entry->mGrowLayout, accessor, "mf71_battle18_lv.brlyt");
        accessor = CUICfManager::getArcResourceAccessor();
        bindLayoutAnimTransform(entry->mGrowLayout, &entry->mGrowAnim, accessor,
                      "mf71_battle18_lv_in.brlan");
        entry->mGrowLayout->SetAnimationEnable(entry->mGrowAnim, true);
        entry->mGrowAnim->SetFrame(resetFrame);
        entry->mGrowLayout->Animate(0);

        accessor = CUICfManager::getArcResourceAccessor();
        buildLayout(&entry->mShrinkLayout, accessor, "mf71_battle19_mstr.brlyt");
        accessor = CUICfManager::getArcResourceAccessor();
        bindLayoutAnimTransform(entry->mShrinkLayout, &entry->mShrinkAnim, accessor,
                      "mf71_battle19_mstr_in.brlan");
        entry->mShrinkLayout->SetAnimationEnable(entry->mShrinkAnim, true);
        entry->mShrinkAnim->SetFrame(resetFrame);
        entry->mShrinkLayout->Animate(0);
    }

    mScene->addRenderCB(this, 7, 0);

    mMemRegion.validateHeap();
}

void CMenuLvUp::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->removeRenderCB(this);
    for (u8 i = 0; i < 3; i++) {
        if (mEntries[i].mGrowLayout != nullptr) {
            delete mEntries[i].mGrowLayout;
            mEntries[i].mGrowLayout = nullptr;
        }
        if (mEntries[i].mShrinkLayout != nullptr) {
            delete mEntries[i].mShrinkLayout;
            mEntries[i].mShrinkLayout = nullptr;
        }
    }
    mMemRegion.deleteRegion();
    CMenuLvUp::sInstance = nullptr;
}

// Runs the marks of the three entries.
void CMenuLvUp::Move() {
    if (CTaskGame::getInstance()->isExiting() ||
        (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;
    if (gmGameFlags & (GAME_MASK_BUSY | GAME_FLAG_EVENT | GAME_FLAG_VOICE_EVENT)) return;
    if (cf::CfGameManager::isSceneStopped()) return;

    if (mMenuActive != 0) {
        f32 resetFrame = 0.0f;
        for (u8 i = 0; i < 3; i++) {
            CMenuLvUpEntry* entry = &mEntries[i];
            teardownEntry(entry);
            placeEntry(entry);

            switch (entry->mState) {
            case CMenuLvUpEntry::STATE_GROW:
                if (advanceAnimTransform(entry->mGrowAnim, 1.0f) != 0) {
                    entry->mState = CMenuLvUpEntry::STATE_NEXT_MARK;
                    entry->mGrowAnim->SetFrame(resetFrame);
                }
                break;
            case CMenuLvUpEntry::STATE_SHRINK:
                if (advanceAnimTransform(entry->mShrinkAnim, 1.0f) != 0) {
                    entry->mState = CMenuLvUpEntry::STATE_NEXT_MARK;
                    entry->mShrinkAnim->SetFrame(resetFrame);
                }
                break;
            case CMenuLvUpEntry::STATE_NEXT_MARK:
                driveEntryState(entry);
                break;
            default:
                break;
            }

            entry->mGrowLayout->Animate(0);
            entry->mShrinkLayout->Animate(0);
        }
        mMenuActive = (mEntries[0].mState + mEntries[1].mState +
                     mEntries[2].mState) != 0;
    }

    if (mCloseRequest != 0) {
        mRemoveRequest = 1;
    }
}

void CMenuLvUp::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() ||
        (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;
    if (gmGameFlags & (GAME_MASK_BUSY | GAME_FLAG_EVENT | GAME_FLAG_VOICE_EVENT)) return;
    if (cf::CfGameManager::isSceneStopped()) return;
    if (mMenuActive == 0) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    for (u8 i = 0; i < 3; i++) {
        drawLayout(mEntries[i].mGrowLayout, &drawInfo, 0, 1);
        drawLayout(mEntries[i].mShrinkLayout, &drawInfo, 0, 1);
    }
}

inline CMenuLvUp::CMenuLvUp(CScn* scene) : mScene(scene), mMenuActive(0) {}

CMenuLvUp* CMenuLvUp::sInstance;

// Only one level-up menu exists at a time. A request made while an instance
// exists is dropped (returns nullptr).
CMenuLvUp* CMenuLvUp::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuLvUp* menu = new (CWorkThreadSystem::getWorkMem()) CMenuLvUp(scene);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

// Level up: also a link point, and an art when one was learned.
void CMenuLvUp::showLevelUp(u32 actorId, u32 artsLearned) {
    if (sInstance != nullptr) {
        sInstance->registerAction(actorId, CMenuLvUpState::MARK_LEVEL_UP);
        sInstance->registerAction(actorId, CMenuLvUpState::MARK_LINK_POINT);
        if (artsLearned != 0) {
            sInstance->registerAction(actorId, CMenuLvUpState::MARK_ARTS);
        }
    }
}

void CMenuLvUp::showLinkPoint(u32 actorId) {
    if (sInstance != nullptr) {
        sInstance->registerAction(actorId, CMenuLvUpState::MARK_LINK_POINT);
    }
}

void CMenuLvUp::showSkillLearned(u32 actorId) {
    if (sInstance != nullptr) {
        sInstance->registerAction(actorId, CMenuLvUpState::MARK_SKILL);
    }
}

// Queues a mark for an actor, in its entry or in the first free one.
void CMenuLvUp::registerAction(u32 actorId, int state) {
    for (u8 i = 0; i < 3; i++) {
        CMenuLvUpEntry* entry = &mEntries[i];
        if (entry->mActorId == actorId) {
            CMenuLvUpState list[0x20];
            u8 count = 0;
            for (u8 j = 0; j < 0x20; j++) {
                CMenuLvUpState& queued = entry->mQueuedStates[j];
                if (queued.mValue != CMenuLvUpState::MARK_NONE) {
                    list[count++] = queued;
                }
            }
            if (count < 0x20) {
                for (u8 i = 0; i < 0x20; i++) {
                    entry->mQueuedStates[i] = list[i];
                }
                entry->mQueuedStates[count].mValue = state;
            }
            return;
        }
    }
    for (u8 i = 0; i < 3; i++) {
        if (mEntries[i].mActorId == 0) {
            mEntries[i].mActorId = actorId;
            mEntries[i].mState = CMenuLvUpEntry::STATE_NEXT_MARK;
            mEntries[i].mQueuedStates[0].mValue = state;
            mMenuActive = 1;
            return;
        }
    }
}

// Shows the next queued mark of an entry; the entry is free when there is none.
void CMenuLvUp::driveEntryState(CMenuLvUpEntry* entry) {
    for (u8 i = 0; i < 0x20; i++) {
        CMenuLvUpState* slot = &entry->mQueuedStates[i];
        switch (slot->mValue) {
        case CMenuLvUpState::MARK_NONE:
            continue;
        case CMenuLvUpState::MARK_LEVEL_UP:
            entry->mState = CMenuLvUpEntry::STATE_GROW;
            playUISound(0x4a);
            cf::CCharVoiceMan::playLevelUpVoice((int)entry->mActorId);
            break;
        case CMenuLvUpState::MARK_LINK_POINT:
            entry->mState = CMenuLvUpEntry::STATE_SHRINK;
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_kiz00", true)
                ->SetVisible(true);
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_kiz01", true)
                ->SetVisible(true);
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_ps00", true)
                ->SetVisible(false);
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_ps01", true)
                ->SetVisible(false);
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_at00", true)
                ->SetVisible(false);
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_at01", true)
                ->SetVisible(false);
            playUISound(0x93);
            break;
        case CMenuLvUpState::MARK_ARTS:
            entry->mState = CMenuLvUpEntry::STATE_SHRINK;
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_kiz00", true)
                ->SetVisible(false);
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_kiz01", true)
                ->SetVisible(false);
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_ps00", true)
                ->SetVisible(false);
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_ps01", true)
                ->SetVisible(false);
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_at00", true)
                ->SetVisible(true);
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_at01", true)
                ->SetVisible(true);
            playUISound(0x78);
            break;
        case CMenuLvUpState::MARK_SKILL:
            entry->mState = CMenuLvUpEntry::STATE_SHRINK;
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_kiz00", true)
                ->SetVisible(false);
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_kiz01", true)
                ->SetVisible(false);
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_ps00", true)
                ->SetVisible(true);
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_ps01", true)
                ->SetVisible(true);
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_at00", true)
                ->SetVisible(false);
            entry->mShrinkLayout->GetRootPane()
                ->FindPaneByName("pic_at01", true)
                ->SetVisible(false);
            playUISound(0x92);
            break;
        }
        entry->mLastProcessedQueueState = slot->mValue;
        slot->mValue = CMenuLvUpState::MARK_NONE;
        return;
    }
    entry->mActorId = 0;
    entry->mState = CMenuLvUpEntry::STATE_FREE;
}

// Puts the marks over the actor's head, and hides them when it is behind the camera.
void CMenuLvUp::placeEntry(CMenuLvUpEntry* entry) {
    if (entry->mActorId == 0) return;

    ml::CVec3 screen;

    f32 v = 0.0f;
    entry->mGrowLayout->GetRootPane()->SetVisible(true);
    entry->mShrinkLayout->GetRootPane()->SetVisible(true);

    screen.x = v;
    screen.y = v;
    screen.z = v;

    cf::CfObject* actor = findObjectById((int)entry->mActorId);
    if (actor != nullptr) {
        ml::CMat34* anchor = actor->getEffectPointMatrix(100);
        ml::CVec3 world = anchor != nullptr ? anchor->getTranslation() : *actor->getPosVector();
        CScnItemCamera* camera = mScene->findCamera(-1);
        CamMan_ProjectToScreen(&screen, camera, world);
        screen.x -= 320.0f;
        screen.y -= 224.0f;
        screen.y *= -1.0f;
        screen.z = 0.0f;

        ml::CVec3 eye = camera->mTransform.mPrevPos;
        ml::CVec3 target = camera->mTarget;
        ml::CVec3 pos = *actor->getPosVector();
        if (CheckViewAngle60(eye, target, pos) == 0) {
            entry->mGrowLayout->GetRootPane()->SetVisible(false);
            entry->mShrinkLayout->GetRootPane()->SetVisible(false);
        }
    }

    entry->mGrowLayout->GetRootPane()->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));
    entry->mShrinkLayout->GetRootPane()->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));
}

// Frees the entry when its actor is gone.
void CMenuLvUp::teardownEntry(CMenuLvUpEntry* entry) {
    if (entry->mActorId != 0) {
        cf::CfObject* src = findObjectById((int)entry->mActorId);
        if (src != nullptr && (src->mKindFlags & cf::CfObject::KIND_PC)) {
            return;
        }

        entry->mActorId = 0;
        entry->mGrowLayout->GetRootPane()->SetVisible(false);
        entry->mShrinkLayout->GetRootPane()->SetVisible(false);
        {
            entry->mLastProcessedQueueState = CMenuLvUpState::MARK_NONE;
            entry->mQueuedStates[0].mValue = CMenuLvUpState::MARK_NONE;
            for (int j = 1; j < 0x20; j++) {
                entry->mQueuedStates[j].mValue = CMenuLvUpState::MARK_NONE;
            }
        }
        entry->mState = CMenuLvUpEntry::STATE_FREE;
    }
}
