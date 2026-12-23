#pragma once

#include "monolib/work/CTTask.hpp"

class IUICf;

// Common task base of the in-game menus.
class IUICf : public CTTask<IUICf> {
public:
    IUICf() : mField54(0), mField55(0) {}

    u8 mField54; // 0x54
    u8 mField55; // 0x55
}; // size: 0x58
