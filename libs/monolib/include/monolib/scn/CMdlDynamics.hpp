#pragma once

// Owner header for monolib/src/scn/CMdlDynamics.cpp. CScnItemModelNw4r
// embeds a CMdlDynamics at +0x17A0.
#include <types.h>
#include <nw4r/math/math_types.h>

// Buffer-holder object torn down by the address-named destructors below
// (retail symbols carry no class name). field_0xC == 0xFFFFFFFF marks an
// unallocated buffer; otherwise field_0x0 is released via MemManager.
struct CMdlDynBuffer {
    u8* field_0x0; // 0x0 heap buffer
    u32 field_0x4; // 0x4
    u32 field_0x8; // 0x8
    u32 field_0xC; // 0xC allocation sentinel

    ~CMdlDynBuffer();
};

class CScnItemModelNw4r;

class CMdlDynamics {
public:
    CMdlDynamics();
    virtual ~CMdlDynamics();

    // 0x0: vtable
    CScnItemModelNw4r* field_0x4;  // 0x4 owning model
    // Two dynamic buffers; destroyed in reverse declaration order.
    CMdlDynBuffer buf08;    // 0x8 (list-pointer array)
    CMdlDynBuffer buf18;    // 0x18 (element-kind array)
    void Dyn_SolveContacts(nw4r::math::MTX34* matrices);
};


// Real C++ entry points defined in CMdlDynamics.cpp (retail mangles them).
void MdlDyn_MarkAllDynamic(CMdlDynamics* dynamics);
extern "C" void MdlDyn_AddVecAll(CMdlDynamics* dynamics, const nw4r::math::VEC3* src);
void MdlDyn_FreeAll(CMdlDynamics* self);
void MdlDyn_UpdateAnimSpeed(CMdlDynamics* dynamics);
