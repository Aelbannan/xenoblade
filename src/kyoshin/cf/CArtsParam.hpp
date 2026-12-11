#pragma once

// CArtsParam/CAttackParam are defined in CArtsSet.hpp (included by the cpp).

#include <types.h>
#include "kyoshin/cf/object/CfObjectActor.hpp"

struct CVoiceModelPos;

namespace cf {

// Word holder behind battle-object field_3F60 (getAnimEff key).
struct CArtsParamField3F60 {
    u8 _pad[0x374];
    u32 field_374; // 0x374
};

} // namespace cf
