#pragma once

#include <types.h>

// Thin owner-API header for kyoshin/code_800B06A4 (the cf object-manager
// singleton TU; full owner header include/kyoshin/code_800B06A4.hpp includes
// this one). TUs whose include closure cannot take the full owner header
// include this instead.

namespace cf {
class CfObject;
}
cf::CfObject* findObjectById(int id);
