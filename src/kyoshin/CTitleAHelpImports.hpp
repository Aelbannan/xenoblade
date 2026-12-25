#pragma once

// Unit-private import declarations split out of CTitleAHelp.hpp so the class header
// stays includable next to other headers.
#include "kyoshin/CTitleAHelp.hpp"
#include <types.h>

struct HelpRow {
    u16 cell[7];
};

extern HelpRow sTitleAHelpRowTable[];

