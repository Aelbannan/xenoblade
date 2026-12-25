#pragma once

#include <types.h>

namespace nw4r {
namespace lyt {
class Layout;
class AnimTransform;
class ArcResourceAccessor;
class Pane;
}
}
class CScn;
class CProcess;
class CEventFile;

#include "monolib/work/CProcess.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

// One entry of the internal message/queue array (stride 8).
struct BattleEndEntry {
    BattleEndEntry() : flag(0), number(0) {}

    u8 flag;   // +0x00
    u8 _pad[3];
    u32 number; // +0x04
};

// The screen after a battle.
class CMenuBattleEnd : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CMenuBattleEnd(CScn* scene, u8 mode, u32 number);
    virtual ~CMenuBattleEnd();

    static CMenuBattleEnd* create(CProcess* parent, CScn* scene, u8 mode, u32 number);
    static CMenuBattleEnd* sInstance;

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    void advanceQueue();
    void queueEntry(u8 mode, u32 number);

    CScn* mScene;                          // 0x74 owning scene
    CLayoutRegion mMemRegion;          // 0x78
    nw4r::lyt::AnimTransform* mBattleAnim; // 0x88
    nw4r::lyt::AnimTransform* mRenkeiAnim; // 0x8C
    nw4r::lyt::AnimTransform* mCurAnim;    // 0x90 currently playing
    BattleEndEntry mEntries[4];            // 0x94 (0x20 bytes)
    // mState (name-guess)
    enum State {
        STATE_DONE = 0,
        STATE_PLAYING = 1
    };

    s8  mState;                            // 0xB4
    // mMode and the flag of a queued request, after the animation it plays (name-guess)
    enum Mode {
        MODE_NONE = 0,
        MODE_BATTLE = 1,
        MODE_RENKEI = 2
    };

    u8  mMode;                             // 0xB5
    u8  _padB6[2];
    u32 mNumber;                            // 0xB8
};


#include "kyoshin/cf/CfGameManagerData.hpp"
