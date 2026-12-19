#pragma once
#include "monolib/core/CDesktop.hpp"

// Retail linker names for main.cpp's imports - declared here so the
// single-TU extern "C" block in main.cpp can be replaced by a header
// include (lint rule: no local extern "C" imports, use a proper header).

extern "C" {
// Registers a null-terminated language path table (defined in CDeviceFile.cpp).
void func_eu_804520B0(const char* const* fileName);
}

// Data imports - at global scope plain extern is sufficient (no mangling).
extern signed char gErrMesInitFlag;
