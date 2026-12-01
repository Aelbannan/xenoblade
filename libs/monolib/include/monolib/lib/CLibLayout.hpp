#pragma once

#include <types.h>
#include "monolib/work/CWorkThread.hpp"
#include "monolib/util/MemManager.hpp"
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
    static mtl::ALLOC_HANDLE getAllocHandle();
    static nw4r::lyt::Layout* createLayout();
    // r3 is the 'timg' TPL resource (forwarded to TexMap), not `this`.
    static nw4r::lyt::Picture* createPicture(TPLPalette* pTplRes);
    static nw4r::lyt::TextBox* createTextbox();
    // r3 is the pane block handed back to the layout allocator.
    static void deleteTextboxOrPicture(nw4r::lyt::Pane* pPane);
    void layoutAllocCallback();
    void layoutFreeCallback();

    virtual void wkUpdate() override;  //0x88
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();

    //0x0: vtable
    //0x0-1c4: CWorkThread
    u32 unk1C4;                       // 0x1C4: unknown field
    u8 pad_1C8[0x58];                 // 0x1C8-0x21F
    UnkClass_8045F564** hashTable;            // 0x220-0x223: hash table of tracked mem-region instances
    s32 hashAccum;                     // 0x224-0x227
    s32 hashCount;                     // 0x228-0x22B
    s32 hashDivisor;                   // 0x22C-0x22F
    u8 pad_230[0x8];                   // 0x230-0x237
    UnkClass_8045F564** instanceArray;        // 0x238-0x23B: tracking array for UnkClass_8045F564
    u8 pad_23C[0x7C];                  // 0x23C-0x2B7
    u32 instanceCount;                 // 0x2B8-0x2BB
    u8 pad_2BC[0x4];                   // 0x2BC-0x2BF
};
