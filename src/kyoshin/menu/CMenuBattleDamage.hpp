#pragma once

#include "kyoshin/IUICf.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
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

// One popup, either a damage number or a label.
struct CMenuBattleDamageEntry {
    CMenuBattleDamageEntry()
        : mDamageLayout(nullptr), mSelectedAnim(nullptr), mAnimDot(nullptr), mAnimDef(nullptr),
          mAnimCritical(nullptr), mBuffLayout(nullptr), mBuffAnimIn(nullptr), mActive(0), mDamageValue(0),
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
    u32 mDamageValue;                 // 0x20 damage value (spawnPopup arg)
    u32 mActorId;                     // 0x24 actor/target id
    f32 mScreenX;                     // 0x28 x position
    f32 mScreenY;                     // 0x2C y position
    u8 mDirection;                    // 0x30 0 = centred, 1 = left, 2 = right
    u8 mZOrder;                       // 0x31 z-order (cbRenderBefore sort key)
    u8 mUseBigLayout;                 // 0x32 which layout to draw (1 = mDamageLayout)
    f32 mLifetime;                    // 0x34 popup lifetime countdown (anim frames)
};

// The numbers that pop up in battle.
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
    u8 mAsteriskNum;              // 0x777 asterisks in front of the number, 0 to 2
    u8 mShowEfctPic;              // 0x778 shows the pane "pic_efct"
    // 0x779 (CMenuBattleDamage::setSelectAnim2Flag setter) // name-guess: selects mAnimCritical in
    // spawnPopup
    u8 mSelectAnim2Flag;

    // name-guess: what a label is about. Without a bit it is a damage number.
    enum LabelFlag {
        LABEL_BUFF = 0x1, // value is a row of the buff list
        LABEL_DEBUFF = 0x2,
        LABEL_GEM = 0x4, // a status from a gem or a skill
        LABEL_SKILL = 0x8, // value is a row of the skill list
        LABEL_MESSAGE = 0x10, // value 1 to 3 is one of the error messages
        LABEL_SPIKE = 0x20 // a debuff from a spike
    };

    void spawnPopup(int actorId, int value, u32 flags);

    static void notifyDamage(int actorId, int value);
    static void setDamageType(u8 val);
    static void setDamageDir(u8 val);
    static void filterNotifyDamage(int actorId, int value, u32 flags);
    static void setAsteriskNum(u8 val);
    static void setShowEfctPic(u8 val);
    static void setSelectAnim2Flag(u8 val);
};

extern CMenuBattleDamage* spBattleDamageMenu;

// Owner: CBattleState.cpp (bdat "name" column of the buff list).
const char* getTelopString(int index);

#include "kyoshin/cf/CfGameManagerData.hpp"
