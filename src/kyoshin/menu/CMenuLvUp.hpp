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
    // mValue (name-guess): after the panes a mark shows (pic_kiz, pic_at, pic_ps)
    enum Mark {
        MARK_NONE = 0,
        MARK_LEVEL_UP = 1,
        MARK_LINK_POINT = 2,
        MARK_ARTS = 3,
        MARK_SKILL = 4
    };

    CMenuLvUpState() : mValue(MARK_NONE) {}

    u8 mValue; // 0x0 a Mark
};

// The marks over one actor.
struct CMenuLvUpEntry {
    // mState (name-guess)
    enum State {
        STATE_FREE = 0,
        STATE_LEVEL_UP = 1,
        STATE_MARK = 2,
        STATE_NEXT_MARK = 3
    };

    CMenuLvUpEntry()
        : mLevelUpLayout(nullptr), mLevelUpAnim(nullptr), mMarkLayout(nullptr),
          mMarkAnim(nullptr), mActorId(0), mState(STATE_FREE),
          mLastMark(CMenuLvUpState::MARK_NONE) {}

    nw4r::lyt::Layout* mLevelUpLayout;    // +0x00 mf71_battle18_lv.brlyt
    nw4r::lyt::AnimTransform* mLevelUpAnim; // +0x04
    nw4r::lyt::Layout* mMarkLayout;       // +0x08 mf71_battle19_mstr.brlyt: a link point, an art or a skill
    nw4r::lyt::AnimTransform* mMarkAnim;    // +0x0C
    u32 mActorId;                        // +0x10 actor id (findObjectById)
    u8 mState;                           // +0x14 a State
    u8 mLastMark;         // +0x15 the Mark shown last
    CMenuLvUpState mQueuedStates[0x20];              // +0x16..0x35 queued-state list (0 = empty)
    u8 pad_36;                            // +0x36
    u8 pad_37;                            // +0x37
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
    void queueMark(u32 actorId, int state);
    void showNextMark(CMenuLvUpEntry* entry);
    void placeEntry(CMenuLvUpEntry* entry);
    void freeLostEntry(CMenuLvUpEntry* entry);

    static CMenuLvUp* sInstance;

    /* 0x60 */ CLayoutRegion mMemRegion;
    /* 0x70 */ CScn* mScene;
    /* 0x74 */ CMenuLvUpEntry mEntries[3];
    /* 0x11C */ u8 mMenuActive; // menu-active flag
}; // size: 0x120

