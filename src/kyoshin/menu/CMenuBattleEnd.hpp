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
    BattleEndEntry() : flag(0), param(0) {}

    u8 flag;   // +0x00
    u8 _pad[3];
    u32 param; // +0x04
};

// The screen after a battle.
class CMenuBattleEnd : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CMenuBattleEnd(CScn* scene, u8 mode, u32 param);
    virtual ~CMenuBattleEnd();

    static CMenuBattleEnd* create(CProcess* parent, CScn* scene, u8 mode, u32 param);
    static CMenuBattleEnd* sInstance;

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    void advanceQueue();
    void queueEntry(u8 flag, u32 param);

    CScn* mScene;                          // 0x74 owning scene
    CLayoutRegion mMemRegion;          // 0x78
    nw4r::lyt::AnimTransform* mAnim88;     // 0x88
    nw4r::lyt::AnimTransform* mAnim8C;     // 0x8C
    nw4r::lyt::AnimTransform* mAnim90;     // 0x90 currently playing
    BattleEndEntry mEntries[4];            // 0x94 (0x20 bytes)
    s8  mState;                            // 0xB4
    u8  mMode;                             // 0xB5
    u8  _padB6[2];
    u32 mParam;                            // 0xB8
};


#include "kyoshin/cf/CfGameManagerData.hpp"
