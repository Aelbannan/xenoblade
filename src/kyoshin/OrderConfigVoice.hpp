#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_ORDER.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "monolib/math/Random.hpp"

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

// What a party member says when a battle against an enemy starts. name-guess
struct EncounterVoice {
    s32 enemyId;  // +0x00 enemy list row, 0 ends the table
    s16 memberId; // +0x04 the speaker, see getVoiceMemberId
    s16 voiceId;  // +0x06
};

extern EncounterVoice sEncounterVoices[];

