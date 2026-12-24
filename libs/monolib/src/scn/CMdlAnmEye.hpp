#pragma once

#include <types.h>

// C-ABI imports (retail symbols are unmangled func_* names; declared here so
// the call relocs keep the C names verbatim).
const char* mdlAnmUVGetGlobal74();   // second-eye material-name prefix (CMdlAnmUV.cpp)

// Minimal owner-model view (defined in CMdlAnmEye.cpp).
class CScnItemModelNw4r;

// Eye-blink animation state machine for a material pair (two eyes).
class CMdlAnmEye {
public:
    CMdlAnmEye();
    virtual ~CMdlAnmEye();

    void RegisterMats(CScnItemModelNw4r* model);
    void SetState(u32 val);
    void TickBlink();

    /* 0x04 */ CScnItemModelNw4r* field_04;   // Owner model object
    /* 0x08 */ u32 field_08[2];             // Material ids (field_08[0]=left, [1]=right)
    /* 0x10 */ u32 field_10;
    /* 0x14 */ u32 field_14;
    /* 0x18 */ u8 field_18[4];              // Per-material flag (0 = left eye, 1 = right eye)
    /* 0x1C */ s32 field_1C;                // Number of eye materials registered
    /* 0x20 */ s32 field_20;                // Blink state machine (0=closed,1=opening,2=...)
    /* 0x24 */ s32 field_24;                // Blink timer counter
    /* 0x28 */ f32 field_28;                // Current anim offset
    /* 0x2C */ s32 value2C;                 // Global state
};

