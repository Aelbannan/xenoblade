#pragma once


#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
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

// Battle sub-object of the player actor (CfObjectActor family): battle-state
// machine id/count plus the target/tech sub-object.
struct CBattleCommuBattleObj {
    u8 _00[0x36C];
    s32 mState36C;                    // +0x36C battle state id (1,2,3,4,7,8 special)
    s32 mCount370;                    // +0x370 party count (clamped to 1)
    struct CBattleCommuSub374* mSub374; // +0x374
};

// Target/tech sub-object reached through BattleObj+0x374.
struct CBattleCommuSub374 {
    u8 _00[0x3F28];
    u16 mId3F28;                      // +0x3F28 item/tech id
};

/*
 * Battle commu menu screen process (singleton, built by
 * battleCommuCreateRegister). Retail vtable lbl_eu_80533638: CTTask<IUIBattle>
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
    void show();
    void advanceAnim80();

    CScn* mScene;                   // 0x60: owning scene
    UnkClass_8045F564 mMemRegion;   // 0x64: MEM2 layout region
    nw4r::lyt::Layout* mLayout;     // 0x74: layout (deleted in Term)
    nw4r::lyt::AnimTransform* mField78;  // 0x78: animation layer
    nw4r::lyt::AnimTransform* mField7C;  // 0x7C: animation layer
    nw4r::lyt::AnimTransform* mField80;  // 0x80: animation layer
    nw4r::lyt::AnimTransform* mField84;  // 0x84: animation layer
    nw4r::lyt::AnimTransform* mField88;  // 0x88: animation layer
    nw4r::lyt::AnimTransform* mField8C;  // 0x8C: animation layer
    s32 mField90;                   // 0x90: state word
};

// CDeviceFont font handle (retail called with a single argument; the second
// layout parameter is left unset at this call site).
extern "C" IDeviceFontInfo* getFontInfo__11CDeviceFontFUlPQ34nw4r3lyt6Layout(u32 arg);

// Global data imports (MWCC does not mangle global-scope data names).
extern CMenuBattleCommu* spMenuBattleCommuInstance;   // singleton instance pointer (.sbss)
extern u32 __ptmf_null[3];                  // null pointer-to-member-function
extern u32 gmPauseFlags;                 // global state flags (bit 21 = event busy)

// UI sound effect cue (mangles to playUISound__FUl).

class CProcess;
class CScn;

// C++-linkage helpers owned by kyoshin/menu/CMenuBattleCommu.
CMenuBattleCommu* battleCommuCreateRegister(CProcess* parent, CScn* scene);
void battleCommuDisableAnims();
bool battleCommuIsActive();
