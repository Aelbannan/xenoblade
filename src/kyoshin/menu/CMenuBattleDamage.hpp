#pragma once

#include "kyoshin/IUICf.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "kyoshin/menu/CMenuBattleDamageSymbols.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

namespace nw4r {
namespace lyt {
class Layout;
class AnimTransform;
class ArcResourceAccessor;
class DrawInfo;
class Pane;
}
namespace math {
struct VEC3;
}
} // namespace nw4r

class CScn;

// 0x38-byte battle-damage entry (stride of the 32-element array at +0x74).
// Each entry owns a big damage layout (+0x00) with three anim transforms and
// a small label layout (+0x14) with one anim transform, plus position/state
// fields used by Move. Layout from the ctor zero-fill and Init.
struct CMenuBattleDamageEntry {
    CMenuBattleDamageEntry()
        : mLayout0(NULL), mSelectedAnim(NULL), mAnim0(NULL), mAnim1(NULL),
          mAnim2(NULL), mLayout1(NULL), mAnim3(NULL), mActive(0), mDamageValue(0),
          mActorId(0), mScreenX(0.0f), mScreenY(0.0f), mDirection(0),
          mZOrder(0), mUseBigLayout(0), mLifetime(0.0f) {}

    nw4r::lyt::Layout* mLayout0;      // 0x00 damage layout
    nw4r::lyt::AnimTransform* mSelectedAnim; // 0x04 selected anim (from mAnim0/1/2)
    nw4r::lyt::AnimTransform* mAnim0; // 0x08
    nw4r::lyt::AnimTransform* mAnim1; // 0x0C
    nw4r::lyt::AnimTransform* mAnim2; // 0x10
    nw4r::lyt::Layout* mLayout1;      // 0x14 label layout
    nw4r::lyt::AnimTransform* mAnim3; // 0x18
    u8 mActive;                       // 0x1C nonzero = slot in use
    u32 mDamageValue;                 // 0x20 damage value (BtlDmg_SpawnPopup arg)
    u32 mActorId;                     // 0x24 actor/target id
    f32 mScreenX;                     // 0x28 x position
    f32 mScreenY;                     // 0x2C y position
    s8 mDirection;                    // 0x30 direction (signed in retail comparisons)
    u8 mZOrder;                       // 0x31 z-order (cbRenderBefore sort key)
    u8 mUseBigLayout;                 // 0x32 which layout to draw (1 = mLayout0)
    f32 mLifetime;                    // 0x34 popup lifetime countdown (anim frames)
};

// Battle damage-popup singleton. Retail vtable lbl_eu_8052C230:
// CTTask<IUIBattle> primary, IWorkEvent@0x58, IScnRender@0x5C. Size 0x77C.
class CMenuBattleDamage : public IUIBattle, public IWorkEvent, public IScnRender {
public:
    CMenuBattleDamage(CScn* scene);
    virtual ~CMenuBattleDamage();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    CScn* mScn;                   // 0x60 owning scene
    UnkClass_8045F564 mMemRegion; // 0x64 layout memory region
    CMenuBattleDamageEntry mEntries[0x20]; // 0x74..0x773 damage entries
    u8 mDamageType;               // 0x774 (BtlDmg_SetDamageType setter)
    u8 mDamageDir;                // 0x775 (BtlDmg_SetDamageDir setter)
    u8 mActiveCount;              // 0x776 live popup count
    u8 mByte777;                  // 0x777 (BtlDmg_SetByte777 setter)
    u8 mByte778;                  // 0x778 (BtlDmg_SetByte778 setter)
    u8 mSelectAnim2Flag;              // 0x779 (BtlDmg_SetField779 setter) // name-guess: selects mAnim2 in BtlDmg_SpawnPopup

    enum DamageType {
        BATTLE_DAMAGE_TYPE_HIT = 0,
        BATTLE_DAMAGE_TYPE_DOT = 1,
        BATTLE_DAMAGE_TYPE_SPIKE = 2,
        BATTLE_DAMAGE_TYPE_RECOVERY = 3,
        BATTLE_DAMAGE_TYPE_4 = 4,
        BATTLE_DAMAGE_TYPE_5 = 5,
        BATTLE_DAMAGE_TYPE_6 = 6,
        BATTLE_DAMAGE_TYPE_7 = 7,
        BATTLE_DAMAGE_TYPE_8 = 8,
        BATTLE_DAMAGE_TYPE_9 = 9,
        BATTLE_DAMAGE_TYPE_ADD = 10
    };

    void BtlDmg_SpawnPopup(int actorId, int value, u32 flags);
};

// CPcSelectCursor01 (embedded at CMenuBattlePlayerState+0x7CC) and its
// helpers live in the CMenuBattlePlayerState TU (CMenuBattlePlayerState.hpp).

// Opaque view of the findObjectById(id) actor object (the real class lives in
// the retail module that owns it). The two dispatched virtuals sit at +0xac
// (slot 43) and +0x12c (slot 75): declaring them as real virtuals makes MWCC
// emit the retail dispatch shape (`lwz r12,0(r3); lwz r12,slot(r12)`); a
// cast-and-call helper allocates a temp register instead. mActionSourceFlag bit 1 is
// the actor's "action source" flag read by Move/BtlDmg_SpawnPopup. Never
// instantiated - only called through.
struct CMenuBattleDamageObjPos;
class CMenuBattleDamageActor {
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
    virtual nw4r::math::VEC3* vfnAC() = 0;          // slot 43 (+0xac)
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
    virtual CMenuBattleDamageObjPos* vfn12C(int index) = 0; // slot 75 (+0x12c)
    u8 _04[0x64 - 0x04];                            // +0x04..0x63
    u32 mActionSourceFlag;                            // +0x64 (bit 1 = "action source")
};

// Position components read from the actor->vfn12C(0xfa) result (0x10-byte
// stride: +0x0c / +0x1c / +0x2c).
struct CMenuBattleDamageObjPos {
    u8 _00[0x0c];
    f32 mPosX; // +0x0c
    u8 _10[0x1c - 0x10];
    f32 mPosY; // +0x1c
    u8 _20[0x2c - 0x20];
    f32 mPosZ; // +0x2c
};

// Opaque view of the CScn::findCamera(scene, -1) camera/pose block (only passed
// through to CamMan_ProjectToScreen in this unit).
struct CMenuBattleDamagePose;

// Cast-only mirror of the font object returned by
// CDeviceFont::getFontInfo. With RTTI on, MWCC
// places two hidden slots before the first declared virtual, so the 8th
// declared virtual sits at vtable offset 0x24 and yields the u32 bound into
// the layout's font pane. Never instantiated (no ctor -> no vtable emitted).
struct CMenuBattleDamageFontView {
    virtual void sf0() = 0; // 0x08
    virtual void sf1() = 0; // 0x0C
    virtual void sf2() = 0; // 0x10
    virtual void sf3() = 0; // 0x14
    virtual void sf4() = 0; // 0x18
    virtual void sf5() = 0; // 0x1C
    virtual void sf6() = 0; // 0x20
    virtual u32 sf7() = 0;  // 0x24 font handle getter
};

// Battle-damage singleton instance (retail SDA symbol).
extern CMenuBattleDamage* spBattleDamageMenu;


// CProcess::Regist is declared in <monolib/work/CProcess.hpp>; this unit
// calls the real member on CProcess directly.
//
//

// C-linkage imports kept here:

// Owner: CBattleState.cpp (bdat "name" column of the buff list).
const char* getTelopString(int index);

extern "C" {
//
//
//
//
//
//
//
//
void CamMan_ProjectToScreen(nw4r::math::VEC3* out, CMenuBattleDamagePose* pose,
                   const nw4r::math::VEC3* in);



}
const char* getErrMesText12();
const char* getErrMesText13();
const char* getErrMesText14();

// C++-linkage imports (retail symbols are the Itanium-mangled forms).
void* findObjectById(int id);  // findObjectById__Fi

// Shared data symbols (global-scope plain externs keep the unmangled names).
extern char lbl_eu_804FD524[];
extern u32 lbl_eu_80535AD0[3]; // retail name of the null PMF triple
extern u32 gmPauseFlags;
extern const f32 lbl_eu_80666F68; // 0.0f (zero-fill constant)
