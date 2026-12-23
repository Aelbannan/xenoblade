#pragma once

#include <types.h>
#include "monolib/work/CWorkThread.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/util/fixed_ring.hpp"
#include <revolution/mem/mem_allocator.h>
#include <revolution/mem/mem_frameHeap.h>
#include <nw4r/lyt/lyt_arcResourceAccessor.h>
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_picture.h>
#include <nw4r/lyt/lyt_texMap.h>
#include <nw4r/lyt/lyt_textBox.h>

class UnkClass_8045F564;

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

    // Callbacks of mAllocator.
    static void* layoutAllocCallback(MEMAllocator* pAllocator, u32 size);
    static void layoutFreeCallback(MEMAllocator* pAllocator, void* pBlock);

    // Stops tracking a region that is being destroyed.
    static void removeRegion(UnkClass_8045F564* pRegion);

    virtual void wkUpdate() override;  //0x88
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();

    //0x0: vtable
    //0x0-0x1C4: CWorkThread
    MEMAllocator mAllocator;       // 0x1C4: nw4r layout allocator (0x10)
    MEMAllocatorFuncs mAllocFuncs; // 0x1D4: custom alloc/free fns for mAllocator
    mtl::ALLOC_HANDLE mAllocHandle;   // 0x1DC: the nw4r layout allocation region
    // Regions made current by Class_8045F858, the last one wins.
    mtl::fixed_ring<UnkClass_8045F564*, 16> mCurrentRegions;  // 0x1E0
    u32 mRangeStart;               // 0x230: address range of the allocation region
    u32 mRangeEnd;                 // 0x234
    UnkClass_8045F564* mRegions[32]; // 0x238: tracked regions
    u32 mRegionCount;              // 0x2B8
    u8 pad_2BC[0x4];                   // 0x2BC-0x2BF
};
