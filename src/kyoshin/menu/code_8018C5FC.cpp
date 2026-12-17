#include <types.h>
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include <monolib/device/CDeviceVI.hpp>
#include <functions.hpp>
#include "kyoshin/ObjListAccess.hpp"

// Flag-memory bit 0x3357 unlocks the party gauge.
static inline bool PartyGaugeLocked() {
    return CtrlRemote_TouchBitByArg(0x3357) == 0;
}

// Global-scope lbl_* (data imports); declaring them outside namespace cf keeps
// their global (unmangled) symbol name instead of cf::-mangling them.
extern const f32 lbl_eu_80667A30;
extern const f32 lbl_eu_80667A34;
extern const f32 lbl_eu_80667A38[2];
void CCharVoiceMan_EnqueuePartyGageVoice(int a, int b);

namespace cf {

static inline s32 applyGaugeClamped(UnkClass_8018C5FC* gauge, s32 newVal) {
    if (PartyGaugeLocked()) return gauge->gaugeValue;

    s32 oldVal = gauge->gaugeValue;
    gauge->gaugeValue = newVal;

    if (newVal < 0) {
        gauge->gaugeValue = 0;
    } else if (newVal > 0x12c) {
        gauge->gaugeValue = 0x12c;
    }

    CCharVoiceMan_EnqueuePartyGageVoice(gauge->gaugeValue, oldVal);

    s32 clamped = gauge->gaugeValue;
    if ((oldVal < 0x64 && clamped >= 0x64) ||
        (oldVal < 0xc8 && clamped >= 0xc8))
    {
        cf::CfSoundMan::playActorSound(0, 0x64, 0, 0, lbl_eu_80667A38[0]);
    }

    return gauge->gaugeValue;
}

UnkClass_8018C5FC::UnkClass_8018C5FC() : gaugeValue(0) {
    tickAccum = lbl_eu_80667A30;
}

static bool hasPartyGaugeHold() {
    reslist<CfObject*>* list = getListB28();
    for (reslist<CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        CfObjectActor* actor = static_cast<CfObjectActor*>(*it);
        if ((actor->CActorParam_getStatusTable() != 0
                 ? Counter_TestBit(actor->CActorParam_getStatusTable(), 0x69)
                 : 0) != 0) {
            return true;
        }
    }
    return false;
}

// Timer-based counter decrement: decreases the party gauge over time.
// When the timer elapses and there are no active battles, the counter
// decrements by 1 (if a qualifying party member is present) or by 2.
void UnkClass_8018C5FC::tickDecay() {
    if (PartyGaugeLocked()) return;
    if (cf::CfGameManager::isSceneLoading()) return;
    if (gmGameFlags & 0xafa40000) return;

    this->tickAccum += CDeviceVI::getSecPerFrame() * gmScene->getFrameDelta();
    if (this->tickAccum >= lbl_eu_80667A34) {
        this->tickAccum = lbl_eu_80667A30;

        // Count active battles by walking the battle manager's actor list.
        s32 adjust = 0;
        if (CBattleManager::getInstance()->mActorList1.size() == 0) {
            // No active battle: scan the party member list for a qualifying
            // character (virtual call via vtable+0x290 on CfObjectActor) to
            // decide whether to drop the gauge by 1 or 2.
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

// Add a delta to the party gauge counter, clamp to [0, 300], and return the new value.
s32 UnkClass_8018C5FC::addClamped(s32 delta) {
    return applyGaugeClamped(this, this->gaugeValue + delta);
}

// Set the party gauge counter
s32 UnkClass_8018C5FC::setClamped(s32 val) {
    return applyGaugeClamped(this, val);
}

} // namespace cf

// Retail .sdata2 (this TU's split 0x80667A30-0x80667A40): the float constants
// the gauge code loads. 80667A38 is an 8-byte pair (0.6f + trailing 0.0f),
// hence the [2]. Defined here at file bottom (cf. CChainTime): the earlier
// extern-view coloring of the matched functions is preserved.
const float lbl_eu_80667A30 = 0.0f;
const float lbl_eu_80667A34 = 1.0f;
const float lbl_eu_80667A38[2] = { 0.6f, 0.0f };