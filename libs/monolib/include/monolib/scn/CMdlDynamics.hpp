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
    void AppendRec(const u32* pSrc);
    u8* GetAnchorBase();
};

class CScnItemModelNw4r;
// Element and list records walked by the solver (defined in CMdlDynamics.cpp).
struct CMdlDynList;
struct CMdlDynElem;
struct CMdlDynTarget;
struct CMdlDynElem98;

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

    // Setup: scan the model's shapes, then build the anchor/element lists.
    void buildLists(CScnItemModelNw4r* root);
    void scanShapes();
    void buildElem(CMdlDynList* list, u32 index);
    void freeAll();

    void markAllDynamic();
    void addVecAll(const nw4r::math::VEC3* src);
    void updateAnimSpeed();

    // Per-frame world-matrix sync and the solver helpers it drives.
    void update(nw4r::math::MTX34* matrices);
    void solveElem(CMdlDynTarget* tgt, nw4r::math::MTX34* matrices);
    void clampToBounds(nw4r::math::VEC3* vec, CMdlDynElem* elem);
    s32 pushSphere(nw4r::math::VEC3* pos, nw4r::math::VEC3* out, u32* idxPtr,
                   nw4r::math::MTX34* matrices);
    s32 pushPole(nw4r::math::VEC3* pos, nw4r::math::VEC3* out, CMdlDynElem98* elem,
                 nw4r::math::MTX34* matrices);
};

