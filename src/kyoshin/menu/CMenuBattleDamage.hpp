#pragma once

#include "kyoshin/IUICf.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/CErrMes.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <types.h>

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
        : mDamageLayout(NULL), mSelectedAnim(NULL), mAnimDot(NULL), mAnimDef(NULL),
          mAnimCritical(NULL), mBuffLayout(NULL), mBuffAnimIn(NULL), mActive(0), mDamageValue(0),
          mActorId(0), mScreenX(0.0f), mScreenY(0.0f), mDirection(0),
          mZOrder(0), mUseBigLayout(0), mLifetime(0.0f) {}

    nw4r::lyt::Layout* mDamageLayout; // 0x00 the damage number
    nw4r::lyt::AnimTransform* mSelectedAnim; // 0x04 mAnimDot, mAnimDef or mAnimCritical
    nw4r::lyt::AnimTransform* mAnimDot; // 0x08
    nw4r::lyt::AnimTransform* mAnimDef; // 0x0C
    nw4r::lyt::AnimTransform* mAnimCritical; // 0x10
    nw4r::lyt::Layout* mBuffLayout; // 0x14 the name of a buff
    nw4r::lyt::AnimTransform* mBuffAnimIn; // 0x18 "_in"
    u8 mActive; // 0x1C
    u32 mDamageValue;                 // 0x20 damage value (BtlDmg_SpawnPopup arg)
    u32 mActorId;                     // 0x24 actor/target id
    f32 mScreenX;                     // 0x28 x position
    f32 mScreenY;                     // 0x2C y position
    u8 mDirection;                    // 0x30 0 = centred, 1 = left, 2 = right
    u8 mZOrder;                       // 0x31 z-order (cbRenderBefore sort key)
    u8 mUseBigLayout;                 // 0x32 which layout to draw (1 = mDamageLayout)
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

    static CMenuBattleDamage* create(CProcess* parent, CScn* scene);

    CScn* mScn;                   // 0x60 owning scene
    CLayoutRegion mMemRegion; // 0x64 layout memory region
    CMenuBattleDamageEntry mEntries[0x20]; // 0x74..0x773 damage entries
    u8 mDamageType;               // 0x774 cf::DamageType (CMenuBattleDamage::setDamageType setter)
    u8 mDamageDir;                // 0x775 (CMenuBattleDamage::setDamageDir setter)
    u8 mActiveCount;              // 0x776 live popup count
    u8 mByte777;                  // 0x777 (CMenuBattleDamage::setByte777 setter)
    u8 mByte778;                  // 0x778 (CMenuBattleDamage::setByte778 setter)
    // 0x779 (CMenuBattleDamage::setSelectAnim2Flag setter) // name-guess: selects mAnimCritical in
    // BtlDmg_SpawnPopup
    u8 mSelectAnim2Flag;

    void BtlDmg_SpawnPopup(int actorId, int value, u32 flags);

    static void notifyDamage(int actorId, int value);
    static void setDamageType(u8 val);
    static void setDamageDir(u8 val);
    static void filterNotifyDamage(int actorId, int value, u32 flags);
    static void setByte777(u8 val);
    static void setByte778(u8 val);
    static void setSelectAnim2Flag(u8 val);
};

// CPcSelectCursor01 (embedded at CMenuBattlePlayerState+0x7CC) and its
// helpers live in the CMenuBattlePlayerState TU (CMenuBattlePlayerState.hpp).

// Battle-damage singleton instance (retail SDA symbol).
extern CMenuBattleDamage* spBattleDamageMenu;


// CProcess::Regist is declared in <monolib/work/CProcess.hpp>; this unit
// calls the real member on CProcess directly.

// Owner: CBattleState.cpp (bdat "name" column of the buff list).
const char* getTelopString(int index);


// Shared data symbols (global-scope plain externs keep the unmangled names).
#include "kyoshin/cf/CfGameManagerData.hpp"
