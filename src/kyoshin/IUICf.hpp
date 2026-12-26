#pragma once

#include "monolib/work/CTTask.hpp"

class IUICf;

// Common task base of the in-game menus.
class IUICf : public CTTask<IUICf> {
public:
    IUICf() : mRemoveRequest(false), mCloseRequest(0) {}

    bool mRemoveRequest; // 0x54
    u8 mCloseRequest; // 0x55
}; // size: 0x58
