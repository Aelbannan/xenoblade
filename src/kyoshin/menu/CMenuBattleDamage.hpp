#pragma once

#include "kyoshin/IUICf.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/CErrMes.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "kyoshin/menu/CMenuBattleDamageSymbols.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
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
    u8 mDirection;                    // 0x30 0 = centred, 1 = left, 2 = right
    u8 mZOrder;                       // 0x31 z-order (cbRenderBefore sort key)
    u8 mUseBigLayout;                 // 0x32 which layout to draw (1 = mLayout0)
    f32 mLifetime;                    // 0x34 popup lifetime countdown (anim frames)
};

// Battle damage-popup singleton. Bases:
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

// Owner: CBattleState.cpp (bdat "name" column of the buff list).
const char* getTelopString(int index);


// Shared data symbols (global-scope plain externs keep the unmangled names).
#include "kyoshin/cf/CfGameManagerData.hpp"
