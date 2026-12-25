#pragma once

#include <types.h>

#include "kyoshin/IUICf.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/lib/CLayoutRegion.hpp"

namespace nw4r { namespace lyt { class Layout; class AnimTransform; } }
class CProcess;
class CScn;

// One queued mark.
struct CMenuLvUpState {
    CMenuLvUpState() : mValue(0) {}

    u8 mValue; // 0x0 - entry state (0 = empty)
};

// The marks over one actor.
struct CMenuLvUpEntry {
    CMenuLvUpEntry()
        : mGrowLayout(nullptr), mGrowAnim(nullptr), mShrinkLayout(nullptr),
          mShrinkAnim(nullptr), mActorId(0), mState(0),
          mLastProcessedQueueState(0) {}

    nw4r::lyt::Layout* mGrowLayout;      // +0x00 first layout ("grow", mf71_battle18_lv.brlyt)
    nw4r::lyt::AnimTransform* mGrowAnim; // +0x04 first anim (mf71_battle18_lv_in.brlan)
    nw4r::lyt::Layout* mShrinkLayout;    // +0x08 second layout ("shrink", mf71_battle19_mstr.brlyt)
    nw4r::lyt::AnimTransform* mShrinkAnim; // +0x0C second anim (mf71_battle19_mstr_in.brlan)
    u32 mActorId;                        // +0x10 actor id (findObjectById)
    u8 mState;                           // +0x14 state (0/1/2/3: 1 = grow, 2 = shrink, 3 = drive queue)
    u8 mLastProcessedQueueState;         // +0x15 last-processed queue state
    CMenuLvUpState mQueuedStates[0x20];              // +0x16..0x35 queued-state list (0 = empty)
    u8 field_0x36;                        // +0x36
    u8 field_0x37;                        // +0x37
};

// Level-up menu task.
class CMenuLvUp : public IUICf, public IWorkEvent, public IScnRender {
public:
    CMenuLvUp(CScn* scene);
    virtual ~CMenuLvUp();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuLvUp* create(CProcess* parent, CScn* scene);
    // name-guess: marks over an actor, named after the panes they show (pic_kiz, pic_at, pic_ps).
    static void showLevelUp(u32 actorId, u32 artsLearned);
    static void showLinkPoint(u32 actorId);
    static void showSkillLearned(u32 actorId);
    void registerAction(u32 actorId, int state);
    void driveEntryState(CMenuLvUpEntry* entry);
    void placeEntry(CMenuLvUpEntry* entry);
    void teardownEntry(CMenuLvUpEntry* entry);

    static CMenuLvUp* sInstance;

    /* 0x60 */ CLayoutRegion mMemRegion;
    /* 0x70 */ CScn* mScene;
    /* 0x74 */ CMenuLvUpEntry mEntries[3];
    /* 0x11C */ u8 mMenuActive; // menu-active flag
}; // size: 0x120

void fireLvUpMode2(u32 actorId);
