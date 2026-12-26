#pragma once

#include "kyoshin/IUICf.hpp"
#include "kyoshin/CErrMes.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/MenuUtil.hpp"
#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"

namespace nw4r {
namespace lyt {
class Layout;
class AnimTransform;
}
} // namespace nw4r

class CScn;

// One popup, either a damage number or a label.
struct CMenuBattleDamageEntry {
    CMenuBattleDamageEntry()
        : mDamageLayout(nullptr), mSelectedAnim(nullptr), mAnimDot(nullptr), mAnimDef(nullptr),
          mAnimCritical(nullptr), mBuffLayout(nullptr), mBuffAnimIn(nullptr), mActive(0), mValue(0),
          mActorId(0), mScreenX(0.0f), mScreenY(0.0f), mDirection(0),
          mZOrder(0), mIsNumber(0), mDelay(0.0f) {}

    nw4r::lyt::Layout* mDamageLayout; // 0x00 the damage number
    nw4r::lyt::AnimTransform* mSelectedAnim; // 0x04 mAnimDot, mAnimDef or mAnimCritical
    nw4r::lyt::AnimTransform* mAnimDot; // 0x08
    nw4r::lyt::AnimTransform* mAnimDef; // 0x0C
    nw4r::lyt::AnimTransform* mAnimCritical; // 0x10
    nw4r::lyt::Layout* mBuffLayout; // 0x14 the name of a buff
    nw4r::lyt::AnimTransform* mBuffAnimIn; // 0x18 "_in"
    u8 mActive; // 0x1C
    u32 mValue;                       // 0x20 the number, or the row or message of the label
    u32 mActorId;                     // 0x24 the actor it stands over
    f32 mScreenX;                     // 0x28 x position
    f32 mScreenY;                     // 0x2C y position
    u8 mDirection;                    // 0x30 0 = centred, 1 = left, 2 = right
    u8 mZOrder;                       // 0x31 highest in front
    u8 mIsNumber;                     // 0x32 1: mDamageLayout, 0: mBuffLayout
    f32 mDelay;                    // 0x34 frames until it appears
};

// The numbers and labels that pop up over the actors in battle. The setters describe the next number.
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
    u8 mDamageType;               // 0x774 cf::DamageType
    u8 mDamageDir;                // 0x775 mDirection of the next popup
    u8 mActiveCount;              // 0x776 live popup count
    u8 mAsteriskNum;              // 0x777 asterisks in front of the number, 0 to 2
    u8 mShowEfctPic;              // 0x778 shows the pane "pic_efct"
    u8 mIsCritical;              // 0x779 the number has mAnimCritical

    // name-guess: what a label is about. Without a bit it is a damage number.
    enum LabelFlag {
        LABEL_BUFF = 0x1, // value is a row of the buff list
        LABEL_DEBUFF = 0x2,
        LABEL_GEM = 0x4, // a status from a gem or a skill
        LABEL_SKILL = 0x8, // value is a row of the skill list
        LABEL_MESSAGE = 0x10, // value is a LabelMessage
        LABEL_SPIKE = 0x20 // a debuff from a spike
    };

    // name-guess: the value of a label with LABEL_MESSAGE.
    enum LabelMessage {
        LABEL_MESSAGE_DOUBLE_ATTACK = 1,
        LABEL_MESSAGE_COUNTER = 2,
        LABEL_MESSAGE_BARRIER = 3 // BATTLE_STATUS_BARRIER takes the damage
    };

    void spawnPopup(int actorId, int value, u32 flags);

    static void showNumber(int actorId, int value);
    static void setDamageType(u8 val);
    static void setDamageDir(u8 val);
    // Not shown when the labels are off in the options or the status or skill has no name.
    static void showLabel(int actorId, int value, u32 flags);
    static void setAsteriskNum(u8 val);
    static void setShowEfctPic(u8 val);
    static void setCritical(u8 val);
};

extern CMenuBattleDamage* spBattleDamageMenu;

// Owner: CBattleState.cpp (bdat "name" column of the buff list).
const char* getTelopString(int index);
