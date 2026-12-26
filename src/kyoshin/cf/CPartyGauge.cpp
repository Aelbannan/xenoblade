#include <types.h>
#include "kyoshin/cf/CPartyGauge.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include <monolib/device/CDeviceVI.hpp>
#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

static inline bool PartyGaugeLocked() {
    return getGameFlag(FLAG_TUTORIAL_CHAIN) == 0;
}

namespace cf {

inline s32 CPartyGauge::setGauge(s32 newVal) {
    if (PartyGaugeLocked()) return gaugeValue;

    s32 oldVal = gaugeValue;
    gaugeValue = newVal;

    if (newVal < 0) {
        gaugeValue = 0;
    } else if (newVal > 0x12c) {
        gaugeValue = 0x12c;
    }

    CCharVoiceMan::enqueuePartyGageVoice(gaugeValue, oldVal);

    s32 clamped = gaugeValue;
    if ((oldVal < 0x64 && clamped >= 0x64) ||
        (oldVal < 0xc8 && clamped >= 0xc8))
    {
        cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, 0x64, 0, 0, 0.6f);
    }

    return gaugeValue;
}

CPartyGauge::CPartyGauge() : gaugeValue(0) {
    tickAccum = 0.0f;
}

static bool hasPartyGaugeHold() {
    reslist<CfObject*>* list = getPcObjList();
    for (reslist<CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        CfObjectActor* actor = static_cast<CfObjectActor*>(*it);
        if ((actor->getSkillTable() != nullptr
                 ? actor->getSkillTable()->TestBit(cf::SKILL_HOLDS_PARTY_GAUGE)
                 : 0) != 0) {
            return true;
        }
    }
    return false;
}

// Timer-based counter decrement: decreases the party gauge over time.
// When the timer elapses and there are no active battles, the counter
// decrements by 1 (if a qualifying party member is present) or by 2.
void CPartyGauge::tickDecay() {
    if (PartyGaugeLocked()) return;
    if (cf::CfGameManager::isSceneStopped()) return;
    if (gmGameFlags & GAME_MASK_BUSY) return;

    tickAccum += CDeviceVI::getSecPerFrame() * gmScene->getFrameDelta();
    if (tickAccum >= 1.0f) {
        tickAccum = 0.0f;

        s32 adjust = 0;
        if (CBattleManager::getInstance()->mActors.size() == 0) {
            // Out of battle the gauge falls by 2, or by 1 when a character holds it.
            bool found = hasPartyGaugeHold();
            adjust = -2;
            if (found) {
                adjust = -1;
            }
        }

        if (adjust != 0) {
            addClamped(adjust);
        }
    }
}

// Adds to the party gauge, which stays between 0 and 300; returns the new value.
s32 CPartyGauge::addClamped(s32 delta) {
    return setGauge(gaugeValue + delta);
}

// Sets the party gauge.
s32 CPartyGauge::setClamped(s32 val) {
    return setGauge(val);
}

} // namespace cf
