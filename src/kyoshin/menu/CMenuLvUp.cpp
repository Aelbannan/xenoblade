// The level up display.

#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/code_800B06A4Api.hpp"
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

struct MenuLvUpObjPos;

// The two virtual functions of an actor that this file calls.
class MenuLvUpActor {
public:
    virtual void vfn00() = 0;
    virtual void vfn01() = 0;
    virtual void vfn02() = 0;
    virtual void vfn03() = 0;
    virtual void vfn04() = 0;
    virtual void vfn05() = 0;
    virtual void vfn06() = 0;
    virtual void vfn07() = 0;
    virtual void vfn08() = 0;
    virtual void vfn09() = 0;
    virtual void vfn0A() = 0;
    virtual void vfn0B() = 0;
    virtual void vfn0C() = 0;
    virtual void vfn0D() = 0;
    virtual void vfn0E() = 0;
    virtual void vfn0F() = 0;
    virtual void vfn10() = 0;
    virtual void vfn11() = 0;
    virtual void vfn12() = 0;
    virtual void vfn13() = 0;
    virtual void vfn14() = 0;
    virtual void vfn15() = 0;
    virtual void vfn16() = 0;
    virtual void vfn17() = 0;
    virtual void vfn18() = 0;
    virtual void vfn19() = 0;
    virtual void vfn1A() = 0;
    virtual void vfn1B() = 0;
    virtual void vfn1C() = 0;
    virtual void vfn1D() = 0;
    virtual void vfn1E() = 0;
    virtual void vfn1F() = 0;
    virtual void vfn20() = 0;
    virtual void vfn21() = 0;
    virtual void vfn22() = 0;
    virtual void vfn23() = 0;
    virtual void vfn24() = 0;
    virtual void vfn25() = 0;
    virtual void vfn26() = 0;
    virtual void vfn27() = 0;
    virtual void vfn28() = 0;
    virtual nw4r::math::VEC3* vfnAC() = 0;
    virtual void vfn44() = 0;
    virtual void vfn45() = 0;
    virtual void vfn46() = 0;
    virtual void vfn47() = 0;
    virtual void vfn48() = 0;
    virtual void vfn49() = 0;
    virtual void vfn4A() = 0;
    virtual void vfn4B() = 0;
    virtual void vfn4C() = 0;
    virtual void vfn4D() = 0;
    virtual void vfn4E() = 0;
    virtual void vfn4F() = 0;
    virtual void vfn50() = 0;
    virtual void vfn51() = 0;
    virtual void vfn52() = 0;
    virtual void vfn53() = 0;
    virtual void vfn54() = 0;
    virtual void vfn55() = 0;
    virtual void vfn56() = 0;
    virtual void vfn57() = 0;
    virtual void vfn58() = 0;
    virtual void vfn59() = 0;
    virtual void vfn5A() = 0;
    virtual void vfn5B() = 0;
    virtual void vfn5C() = 0;
    virtual void vfn5D() = 0;
    virtual void vfn5E() = 0;
    virtual void vfn5F() = 0;
    virtual void vfn60() = 0;
    virtual void vfn61() = 0;
    virtual void vfn62() = 0;
    virtual MenuLvUpObjPos* vfn12C(int index) = 0;
    u8 _04[0x64 - 0x04];                            // +0x04..0x63
    u32 field_0x64;                                 // +0x64
};

// The three position components of a matrix.
struct MenuLvUpObjPos {
    u8 _00[0x0c];
    f32 field_0x0c; // +0x0c
    u8 _10[0x1c - 0x10];
    f32 field_0x1c; // +0x1c
    u8 _20[0x2c - 0x20];
    f32 field_0x2c; // +0x2c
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
        if (mEntries[i].mGrowLayout != 0) {
            delete mEntries[i].mGrowLayout;
            mEntries[i].mGrowLayout = 0;
        }
        if (mEntries[i].mShrinkLayout != 0) {
            delete mEntries[i].mShrinkLayout;
            mEntries[i].mShrinkLayout = 0;
        }
    }
    mMemRegion.deleteRegion();
    CMenuLvUp::sInstance = 0;
}

// Runs the marks of the three entries.
void CMenuLvUp::Move() {
    if (CTaskGame::getInstance()->isFlag01Set() ||
        (gmPauseFlags & 0x200000))
        return;
    if (!isMenuEnabled()) return;
    if (gmGameFlags & 0xbfe40000) return;
    if (cf::CfGameManager::isSceneLoading()) return;

    if (mMenuActive != 0) {
        f32 resetFrame = 0.0f;
        for (u8 i = 0; i < 3; i++) {
            CMenuLvUpEntry* entry = &mEntries[i];
            teardownEntry(entry);
            placeEntry(entry);

            switch (entry->mState) {
            case 1:
                if (advanceAnimTransform(entry->mGrowAnim, 1.0f) != 0) {
                    entry->mState = 3;
                    entry->mGrowAnim->SetFrame(resetFrame);
                }
                break;
            case 2:
                if (advanceAnimTransform(entry->mShrinkAnim, 1.0f) != 0) {
                    entry->mState = 3;
                    entry->mShrinkAnim->SetFrame(resetFrame);
                }
                break;
            case 3:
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
    if (CTaskGame::getInstance()->isFlag01Set() ||
        (gmPauseFlags & 0x200000))
        return;
    if (!isMenuEnabled()) return;
    if (gmGameFlags & 0xbfe40000) return;
    if (cf::CfGameManager::isSceneLoading()) return;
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

void fireLvUpCombo(u32 actorId, u32 flag) {
    if (CMenuLvUp::sInstance != 0) {
        CMenuLvUp::sInstance->registerAction(actorId, 1);
        CMenuLvUp::sInstance->registerAction(actorId, 2);
        if (flag != 0) {
            CMenuLvUp::sInstance->registerAction(actorId, 3);
        }
    }
}

void fireLvUpMode2(u32 actorId) {
    if (CMenuLvUp::sInstance != 0) {
        CMenuLvUp::sInstance->registerAction(actorId, 2);
    }
}

void fireLvUpMode4(u32 actorId) {
    if (CMenuLvUp::sInstance != 0) {
        CMenuLvUp::sInstance->registerAction(actorId, 4);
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
                if (queued.mValue != 0) {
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
            mEntries[i].mState = 3;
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
        u8 v = slot->mValue;
        switch (v) {
        case 0:
            continue;
        case 1:
            entry->mState = 1;
            playUISound(0x4a);
            cf::CCharVoiceMan::playLevelUpVoice((int)entry->mActorId);
            break;
        case 2:
            entry->mState = 2;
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
        case 3:
            entry->mState = 2;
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
        case 4:
            entry->mState = 2;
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
        slot->mValue = 0;
        return;
    }
    entry->mActorId = 0;
    entry->mState = 0;
}

// Puts the marks over the actor's head, and hides them when it is behind the camera.
void CMenuLvUp::placeEntry(CMenuLvUpEntry* entry) {
    if (entry->mActorId == 0) return;

    ml::CVec3 screen;
    nw4r::math::VEC3 world;
    ml::CVec3 a;
    ml::CVec3 b;
    ml::CVec3 c;
    nw4r::math::VEC3 anchorPos;

    nw4r::lyt::Layout* l1 = entry->mGrowLayout;
    f32 v = 0.0f;
    l1->GetRootPane()->SetVisible(true);
    entry->mShrinkLayout->GetRootPane()->SetVisible(true);

    screen.x = v;
    screen.y = v;
    screen.z = v;

    MenuLvUpActor* actor = (MenuLvUpActor*)findObjectById((int)entry->mActorId);
    if (actor != 0) {
        const nw4r::math::VEC3* src;
        MenuLvUpObjPos* anchor = actor->vfn12C(0x64);
        if (anchor != 0) {
            f32 az = anchor->field_0x2c;
            f32 ay = anchor->field_0x1c;
            f32 ax = anchor->field_0x0c;
            anchorPos.x = ax;
            anchorPos.y = ay;
            anchorPos.z = az;
            src = &anchorPos;
        } else {
            src = actor->vfnAC();
        }
        world.x = src->x;
        world.y = src->y;
        world.z = src->z;

        CScnItemCamera* pose = mScene->findCamera(-1);
        CamMan_ProjectToScreen(&screen, pose, &world);
        screen.x -= 320.0f;
        screen.y -= 224.0f;
        screen.y *= -1.0f;
        screen.z = 0.0f;

        a.x = pose->mTransform.mPrevPos.x;
        a.y = pose->mTransform.mPrevPos.y;
        a.z = pose->mTransform.mPrevPos.z;
        b.x = pose->mTarget.x;
        b.y = pose->mTarget.y;
        b.z = pose->mTarget.z;
        const nw4r::math::VEC3* pos = actor->vfnAC();
        c.x = pos->x;
        c.y = pos->y;
        c.z = pos->z;
        if (CheckViewAngle60(a, b, c) == 0) {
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
        MenuLvUpActor* src = (MenuLvUpActor*)findObjectById((int)entry->mActorId);
        if (src != 0 && (src->field_0x64 & 2)) {
            return;
        }

        entry->mActorId = 0;
        entry->mGrowLayout->GetRootPane()->SetVisible(false);
        entry->mShrinkLayout->GetRootPane()->SetVisible(false);
        {
            entry->mLastProcessedQueueState = 0;
            entry->mQueuedStates[0].mValue = 0;
            for (int j = 1; j < 0x20; j++) {
                entry->mQueuedStates[j].mValue = 0;
            }
        }
        entry->mState = 0;
    }
}
