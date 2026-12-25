// cf::CArtsComboTimer, which CBattleManager has at 0x19C. A file of its own.

#include "kyoshin/cf/CBattleManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene
#include "kyoshin/cf/object/CAIAction.hpp"   // getObjectAt / isBattleStatusActive
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"

cf::CArtsComboTimer::CArtsComboTimer() {
    mCount = 0;
    mTimeLeft = 0.0f;
    mTime = 1.0f;
}

// Same as the constructor.
void cf::CArtsComboTimer::reset() {
    mCount = 0;
    mTimeLeft = 0.0f;
    mTime = 1.0f;
}

// Counts an attack in time and starts the time for the next one, which grows with the tension.
void cf::CArtsComboTimer::countArts(cf::CActorParam* obj) {
    if (mTimeLeft > 0.0f) {
        mCount++;
    }

    int count = obj->getTensionLevel();

    f32 val = (f32)(count * 2 + 6);
    mTime = val;
    mTimeLeft = val;
}


// Whether an actor of the battle has status 0x10 or 0xF. name-guess
static inline bool hasPtStateActor() {
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE, 0);

    cf::CfObjectActor* actor;
    u32 i = 0;
    while (holder.get()->mObjList.mCount > i) {
        actor = static_cast<cf::CfObjectActor*>(holder.get()->getObjectAt(i));
        if (actor->isStatusActive(cf::BATTLE_STATUS_DOWN) != 0 || actor->isStatusActive(cf::BATTLE_STATUS_FAINT) != 0) {
            return true;
        }
        i++;
    }
    return false;
}

// The time stands still while an actor has status 0x10 or 0xF.
void cf::CArtsComboTimer::updateTimer() {
    // Written with `>`, the test with `<` changes the code.
    if (mTimeLeft > 0.0f) {
        if (!hasPtStateActor()) {
            // No such actor: the time runs down, at the end the block is reset. The product is a statement of its own,
            // in one expression it changes the code.
            f32 decay = 0.033333335f * gmScene->getFrameDelta();
            mTimeLeft -= decay;
            if (mTimeLeft <= 0.0f) {
                mCount = 0;
                mTimeLeft = 0.0f;
                mTime = 1.0f;
            }
        }
    }
}
