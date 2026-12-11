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

class CScn;
class CProcess;

namespace nw4r {
namespace lyt {
class AnimTransform;
class ArcResourceAccessor;
}
}

// Minimal view of the object stored at +0x74 (a nw4r::lyt::Layout instance).
// Retail dispatches vtable +0x08 with flag 1 (the deleting-dtor slot),
// +0x2C (SetAnimationEnable) and +0x38 (Animate). The filler virtuals pad
// the intervening layout vtable slots so the real slots land at the retail
// offsets. A plain virtual call emits no null check (retail Term has none);
// `delete` would add one.
class CMenuBattleCommuLayout {
public:
    virtual void release(u32 flag);   // +0x08
    virtual void vf0C();              // +0x0C
    virtual void vf10();              // +0x10
    virtual void vf14();              // +0x14
    virtual void vf18();              // +0x18
    virtual void vf1C();              // +0x1C
    virtual void vf20();              // +0x20
    virtual void vf24();              // +0x24
    virtual void vf28();              // +0x28
    virtual void SetAnimationEnable(nw4r::lyt::AnimTransform* anim,
                                    bool enable);   // +0x2C
    virtual void vf30();              // +0x30
    virtual void vf34();              // +0x34
    virtual void Animate(u32 option = 0);           // +0x38
};

// Font-handle object returned by CDeviceFont::getFontInfo: vtable +0x24
// yields the font handle passed to setLayoutTextBoxFont.
class CBattleCommuFontObj {
public:
    virtual void vf08();              // +0x08
    virtual void vf0C();              // +0x0C
    virtual void vf10();              // +0x10
    virtual void vf14();              // +0x14
    virtual void vf18();              // +0x18
    virtual void vf1C();              // +0x1C
    virtual void vf20();              // +0x20
    virtual u32 getFontHandle();      // +0x24
};

// Sub-object at actor2+0x04 (CObjectParam family): vtable +0x30 yields a
// pointer to the actor-id word fed to testActorStatus.
class CBattleCommuActor2Sub {
public:
    virtual void vf08();              // +0x08
    virtual void vf0C();              // +0x0C
    virtual void vf10();              // +0x10
    virtual void vf14();              // +0x14
    virtual void vf18();              // +0x18
    virtual void vf1C();              // +0x1C
    virtual void vf20();              // +0x20
    virtual void vf24();              // +0x24
    virtual void vf28();              // +0x28
    virtual void vf2C();              // +0x2C
    virtual u32* getActorId();        // +0x30
};

// Actor/voice-action handle returned by MapFx_ResolveOwner.
struct CBattleCommuActor2 {
    u8 _00[0x04];
    CBattleCommuActor2Sub* mSub04;    // +0x04
};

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

// Minimal view of cf::CfObjectMove for this TU: only the battle sub-object
// pointer at +0x38 is read.
namespace cf { class CfObjectImpl; }

struct CBattleCommuPlayer {
    u8 _00[0x38];
    cf::CfObjectImpl* mSub38;         // +0x38 (CfObject::mSubObj38)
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

    CScn* mScene;                   // 0x60: owning scene
    UnkClass_8045F564 mMemRegion;   // 0x64: MEM2 layout region
    CMenuBattleCommuLayout* mField74; // 0x74: layout object (deleted in Term)
    nw4r::lyt::AnimTransform* mField78;  // 0x78: animation layer
    nw4r::lyt::AnimTransform* mField7C;  // 0x7C: animation layer
    nw4r::lyt::AnimTransform* mField80;  // 0x80: animation layer
    nw4r::lyt::AnimTransform* mField84;  // 0x84: animation layer
    nw4r::lyt::AnimTransform* mField88;  // 0x88: animation layer
    nw4r::lyt::AnimTransform* mField8C;  // 0x8C: animation layer
    s32 mField90;                   // 0x90: state word
};

// C-ABI imports (retail pre-mangled symbols keep C linkage). CProcess is
// abstract (pure virtuals) so its ctor cannot be placement-new'd; the raw
// C-ABI calls reproduce the retail call shapes (CMenuGetItem idiom).
// CScn.hpp's broken work.hpp umbrella is bypassed the same way as
// CMenuBattleEnd.hpp.
extern "C" {
void __ct__8CProcessFv(CProcess* self);
void __dt__8CProcessFv(CProcess* self, int flags);
void __ct__17UnkClass_8045F564Fv(u8* self);
void __dt__17UnkClass_8045F564Fv(u8* self, int flags);
void removeRenderCB__4CScnFP10IScnRender(CScn* self, IScnRender* cb);
void addRenderCB__4CScnFP10IScnRenderUlUl(void* self, void* cb,
                                          u32 prio, u32 flag);
// Battle actor helpers (unmangled retail symbols).
void* __dynamic_cast(void* src, long offset, const void* src_type,
                     const void* dst_type, void* src2dst);
// Shared ARC resource accessor / message manager.
// CDeviceFont font handle (retail called with a single argument; the second
// layout parameter is left unset at this call site).
CBattleCommuFontObj* getFontInfo__11CDeviceFontFUlPQ34nw4r3lyt6Layout(u32 arg);
// Battle/party presence check (retail passes -1).
}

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
void showBattleCommu(CMenuBattleCommu* self);
void battleCommuAdvanceAnim80(CMenuBattleCommu* self);
