#pragma once

#include <types.h>

namespace cf {

// 0x10-byte reload-info record (reload timer/count/params/location), saved in
// the NAND image's weather block. Written by initReloadInfoStruct and read back
// by loadReloadInfo (code_8016F2E0).
struct ReloadInfo {
    /* 0x00 */ f32 field_00;
    /* 0x04 */ u16 field_04;
    /* 0x06 */ u16 field_06;
    /* 0x08 */ u16 field_08;
    /* 0x0A */ u16 field_0A;
    /* 0x0C */ u16 field_0C;
    /* 0x0E */ u16 field_0E;
};

} // namespace cf

void initReloadInfoStruct(cf::ReloadInfo* info);
extern "C" void loadReloadInfo(const cf::ReloadInfo* info);
