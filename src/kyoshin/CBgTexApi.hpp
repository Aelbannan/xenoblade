#pragma once

#include "kyoshin/CBgTex.hpp"

// Retail ABI names for the CBgTex helpers defined in kyoshin/CBgTex.cpp.
// US/EU strip the C++ member manglings from these symbols, so every caller
// binds them through these canonical C-linkage declarations instead of a
// per-TU copy. Return types follow the definitions (bool/void) and the
// load-query follows its retail cmpwi call sites (int).
