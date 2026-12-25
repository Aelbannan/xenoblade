#pragma once

namespace cf { class CfObjectMove; class CfObjectActor; }
#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/code_802405F4.hpp" // FxParams
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
// CfSoundMan is included by the .cpp; keeping it out of this widely-included
// header avoids pulling real nw4r/ut headers into TU-local ut:: color views.

namespace cf { class CActParamAnimGame; }

// Action event that starts an effect (CfObjectImplMove::driveRequest).
struct CfMoveParam {
    u8 _00_09[0xa];
    u8 mMode;                     // 0x0a 0 = common effect, 1 = effect of the object, 2 = map effect
    u8 _pad0B;
    u16 mEffectId;                // 0x0c
    u8 mTypeFlags;                // 0x0e low 7 bits: what it is attached to, bit 7: fixed scale
    u8 mCount;                    // 0x0f frame step of the effect, 0 = as it is
};

#include "kyoshin/cf/CfMapItemManager.hpp"

void CCharVoiceMan_FlushPendingActorVoice(cf::CfObjectActor* actor);

// Action event that shakes the camera (CfObjectImplMove::triggerCamShake).
struct CfMoveCd460Arg {
    u8 _00_0B[0xc];
    FxParams shake;               // 0x0c shake next to the camera
    f32 mRange;                   // 0x40 0 = by the size of the model
};

#include <string.h>
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

// Action event that plays a sound (CfObjectImplMove::driveMoveSounds).
struct CfMoveSndParam {
    u8 _00_09[0xa];
    u8 mode;                      // 0x0a 0 = plain, 1 = linked, 2 = played by the object
    u8 volume;                    // 0x0b (percent)
    u16 relayId;                  // 0x0c
    u16 soundId;                  // 0x0e
    u16 range;                    // 0x10 (0 = default 30)
    char boneName[1];             // 0x12 (NUL-terminated)
};

#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
