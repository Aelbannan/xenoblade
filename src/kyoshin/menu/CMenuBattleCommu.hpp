#pragma once


#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp" // MapFx_ResolveOwner owner declaration

#include "kyoshin/CUIBattleManager.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/device/CDeviceFont.hpp"

class CScn;
class CProcess;

namespace nw4r {
namespace lyt {
class AnimTransform;
class Layout;
class ArcResourceAccessor;
}
}

/*
 * Battle commu menu screen process (singleton, built by
 * CMenuBattleCommu::create). Retail vtable lbl_eu_80533638: CTTask<IUIBattle>
 * primary, IWorkEvent@0x58, IScnRender@0x5C. Size 0x94.
 */
class CMenuBattleCommu : public IUIBattle, public IWorkEvent, public IScnRender {
public:
    CMenuBattleCommu(CScn* scene);
    virtual ~CMenuBattleCommu();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuBattleCommu* create(CProcess* parent, CScn* scene);
    static bool isActive();
    static CMenuBattleCommu* sInstance;
    void show();
    void stepRippleLoop();

    CScn* mScene; // 0x60
    CLayoutRegion mMemRegion; // 0x64
    nw4r::lyt::Layout* mLayout; // 0x74
    nw4r::lyt::AnimTransform* mAnimIn; // 0x78 "_in"
    nw4r::lyt::AnimTransform* mAnimRippleIn; // 0x7C
    nw4r::lyt::AnimTransform* mAnimRippleLoop; // 0x80
    nw4r::lyt::AnimTransform* mAnimRippleOut; // 0x84
    nw4r::lyt::AnimTransform* mAnimOut; // 0x88 "_out"
    nw4r::lyt::AnimTransform* mAnimBrightOut; // 0x8C
    s32 mState; // 0x90 a State
    // Named after the animation that runs (name-guess).
    enum State {
        BATTLE_COMMU_HIDDEN = 0,
        BATTLE_COMMU_IN = 1,
        BATTLE_COMMU_RIPPLE_IN = 2,
        BATTLE_COMMU_RIPPLE_LOOP = 3,
        BATTLE_COMMU_RIPPLE_OUT = 4,
        BATTLE_COMMU_OUT = 5,
        BATTLE_COMMU_BRIGHT_OUT = 6
    };
};

// Global data imports (MWCC does not mangle global-scope data names).
extern u32 __ptmf_null[3];                  // null pointer-to-member-function

// UI sound effect cue (mangles to playUISound__FUl).

class CProcess;
class CScn;

// C++-linkage helpers owned by kyoshin/menu/CMenuBattleCommu.
void battleCommuBrightOut();
