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

class CLayoutRegion;

class CLibLayout : public CWorkThread {
public:
    CLibLayout(const char* pName, CWorkThread* pParent);
    virtual ~CLibLayout();

    DECL_WORKTHREAD_CREATE(CLibLayout);

    static bool isInitialized();
    static CLibLayout* getInstance();
    static CLibLayout* spInstance;
    static nw4r::lyt::ArcResourceAccessor* createArcResourceAccessor();
    static nw4r::lyt::Layout* createLayout();
    static nw4r::lyt::TextBox* createTextbox();
    static nw4r::lyt::Picture* createPicture(TPLPalette* pTplRes);
    static mtl::ALLOC_HANDLE getAllocHandle();
    static void deleteTextboxOrPicture(nw4r::lyt::Pane* pPane);

    // name-guess: takes a pane out of its parent and destroys it. createTextbox and createPicture build in memory of
    // mAllocator, so the destructor runs in place and deleteTextboxOrPicture frees the memory.
    static inline void destroyPane(nw4r::lyt::Pane* pPane) {
        if (pPane != nullptr && pPane->GetParent() != nullptr) {
            pPane->GetParent()->RemoveChild(pPane);
            pPane->~Pane();
            deleteTextboxOrPicture(pPane);
        }
    }

    // Callbacks of mAllocator.
    static void* layoutAllocCallback(MEMAllocator* pAllocator, u32 size);
    static void layoutFreeCallback(MEMAllocator* pAllocator, void* pBlock);

    // Stops tracking a region that is being destroyed.
    static void removeRegion(CLayoutRegion* pRegion);

    virtual void wkUpdate() override;  //0x88
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();

    //0x0: vtable
    //0x0-0x1C4: CWorkThread
    MEMAllocator mAllocator;       // 0x1C4: nw4r layout allocator (0x10)
    MEMAllocatorFuncs mAllocFuncs; // 0x1D4: custom alloc/free fns for mAllocator
    mtl::ALLOC_HANDLE mAllocHandle;   // 0x1DC: the nw4r layout allocation region
    // Regions made current by CLayoutRegionScope, the last one wins.
    mtl::fixed_ring<CLayoutRegion*, 16> mCurrentRegions;  // 0x1E0
    u8* mRangeStart;               // 0x230: address range of the allocation region
    u8* mRangeEnd;                 // 0x234
    CLayoutRegion* mRegions[32]; // 0x238: tracked regions
    u32 mRegionCount;              // 0x2B8
    u8 pad_2BC[0x4];                   // 0x2BC-0x2BF
};
