#pragma once

#include <types.h>

#include "kyoshin/cf/IResInfo.hpp"

// Resource-table slots entries[2..5] (CfRes instance +0x80/+0xBC/+0xF8/+0x134)
// returned by the CfRes_getInstPtr* getters (null when no CfRes exists).
ResInfoEntry* CfRes_getInstPtr80();
extern "C" ResInfoEntry* CfRes_getInstPtrBC();
ResInfoEntry* CfRes_getInstPtrF8();
ResInfoEntry* CfRes_getInstPtr134();
