#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_ORDER.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "monolib/math/Random.hpp"

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/ObjListAccess.hpp"

// A row of the table: character, speaker and voice.
struct OrderConfigEntry {
    s32 key;           // +0x00
    s16 subStateIndex; // +0x04
    s16 voiceId;       // +0x06
};

extern OrderConfigEntry sOrderConfigTable[];

