#pragma once

// Unit-private import declarations split out of CTitleAHelp.hpp so the class header
// stays includable next to other headers.
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CUICfManager_Res.hpp"



struct HelpRow {
    u16 cell[7];
};

extern HelpRow sTitleAHelpRowTable[];

// Global (retail-unmangled) helper returning the UI layout resource accessor.

// Retail-unmangled CfGameManager static helper (takes a selector mask).

