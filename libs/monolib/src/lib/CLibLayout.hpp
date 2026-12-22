#pragma once

#include <types.h>
#include "monolib/work/CWorkThread.hpp"
#include "monolib/util/MemManager.hpp"
#include <revolution/mem/mem_allocator.h>
#include <revolution/mem/mem_frameHeap.h>
#include <nw4r/lyt/lyt_arcResourceAccessor.h>
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_picture.h>
#include <nw4r/lyt/lyt_texMap.h>
#include <nw4r/lyt/lyt_textBox.h>

class UnkClass_8045F564;

// Hash-table element referenced by CLibLayout's creator ebook. field_0 is an
// allocation handle for the accelerator allocator; field_4 (when non-NULL) is a
// frame heap that takes priority for the buffer.
struct CLibLayoutHashElem {
    mtl::ALLOC_HANDLE field_0; // 0x0: allocation handle
    MEMiHeapHead* field_4;     // 0x4: optional frame heap
};

class CLibLayout : public CWorkThread {
public:
    CLibLayout(const char* pName, CWorkThread* pParent);
    virtual ~CLibLayout();

    DECL_WORKTHREAD_CREATE(CLibLayout);

    static bool isInitialized();
    static CLibLayout* getInstance();
    static CLibLayout* spInstance; // retail .sbss symbol spInstance__10CLibLayout
    static nw4r::lyt::ArcResourceAccessor* createArcResourceAccessor();
    static nw4r::lyt::Layout* createLayout();
    static nw4r::lyt::TextBox* createTextbox();
    // r3 is the 'timg' TPL resource (forwarded to TexMap), not `this`.
    static nw4r::lyt::Picture* createPicture(TPLPalette* pTplRes);
    static mtl::ALLOC_HANDLE getAllocHandle();
    // r3 is the pane block handed back to the layout allocator.
    static void deleteTextboxOrPicture(nw4r::lyt::Pane* pPane);

    virtual void wkUpdate() override;  //0x88
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();

    //0x0: vtable
    //0x0-0x1C4: CWorkThread
    MEMAllocator mAllocator;       // 0x1C4: nw4r layout allocator (0x10)
    MEMAllocatorFuncs mAllocFuncs; // 0x1D4: custom alloc/free fns for mAllocator
    mtl::ALLOC_HANDLE mAllocHandle;   // 0x1DC: handle for the nw4r layout allocation region
    u8 mHashData[0x40];               // 0x1E0-0x21F: inline hash-table slot storage (16 slots)
    CLibLayoutHashElem** hashTable;    // 0x220: -> &mHashData[0]
    s32 hashAccum;                     // 0x224
    s32 hashCount;                     // 0x228
    s32 hashDivisor;                   // 0x22C
    u32 mRangeStart;                   // 0x230
    u32 mRangeEnd;                     // 0x234
    UnkClass_8045F564* instanceArray[32];     // 0x238-0x2B7: tracked layout-instance pointers
    u32 instanceCount;                 // 0x2B8
    u8 pad_2BC[0x4];                   // 0x2BC-0x2BF
};

// Default layout-region name: the compiler pools the two retail strings in
// CLibLayout.cpp, where lbl_eu_805231BC is declared; no duplicate extern here
// (that spelling trips MWCC 10322 at the definition site).


// layoutAllocCallback/layoutFreeCallback are the CLibLayout allocator callbacks. Their
// retail symbols use synthetic "Fv" names even though the callbacks genuinely
// take (MEMAllocator*, size) args, so they are declared extern "C" to emit the
// exact retail linker symbols instead of C++-mangled member names.
extern "C" void* layoutAllocCallback__10CLibLayoutFv(MEMAllocator* allocator, u32 size);
extern "C" void layoutFreeCallback__10CLibLayoutFv(MEMAllocator* allocator, void* block);

