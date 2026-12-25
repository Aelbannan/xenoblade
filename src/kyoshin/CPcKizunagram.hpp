#pragma once

#include <types.h>
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"

#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"

// CPcKizunaCur - the per-character cursor sub-object (0x18 bytes) embedded at
// offset 0x2C of CPcKizunagram (3-word vtable: only the virtual dtor).
class CPcKizunaCur {
public:
    CPcKizunaCur(nw4r::lyt::ArcResourceAccessor* accessor);
    virtual ~CPcKizunaCur();

    void initLayout();
    void update();
    void destroyLayout();
    void advanceSwapAnim();
    void setPos(nw4r::math::VEC3 pos);

    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x04
    nw4r::lyt::Layout* mpLayout;              // 0x08
    nw4r::lyt::AnimTransform* mpAnim0;        // 0x0C
    nw4r::lyt::AnimTransform* mpAnim1;        // 0x10
    u8 mField14;                              // 0x14
    u8 mField15;                              // 0x15
    u8 mField16;                              // 0x16
};

// PC Kizunagram (affinity chart) per-character window; receives its archive
// through IWorkEvent::OnFileEvent.
class CPcKizunagram : public IWorkEvent {
public:
    CPcKizunagram();
    virtual ~CPcKizunagram();
    virtual bool OnFileEvent(CEventFile* event);

    CLayoutRegion mMemRegion;             // 0x04
    CFileHandle* mFileHandle;                 // 0x14
    nw4r::lyt::ArcResourceAccessor* mArcRes;  // 0x18
    nw4r::lyt::Layout* mLayout;               // 0x1C
    nw4r::lyt::AnimTransform* mAnimTransform; // 0x20
    u8 mStateByte1;                           // 0x24 - active flag
    u8 mStateByte2;                           // 0x25 - sub-state (0=hidden, 1=opening, 2=open, 3=closing)
    u8 mIsHidden;                             // 0x26 - set externally to hide/show
    u8 mIsOpen;                               // 0x27 - 1 when in stable visible state (state 2)
    s8 mCursorRow; // 0x28 row of JNL_PCrelatelist under the cursor, from 0
    CPcKizunaCur mKizunaCur;                  // 0x2C
    u8 mByte44;                               // 0x44
    f32 mFloat48;                             // 0x48
    int isHidden();
    void updateMainState();
    void term();
    int isOpen();
    void beginFileRead();
    void refreshRows();
    void stepRow(u32 arg);
    void placeCursor();
    void finishOpening();
    void tickPulse();
    void finishClosing();
    void pulseRise();
    void pulseFall();
    void updateMoodIcons(u32 value);
    int checkMappedRowValid(BdatHeader* table, int val);
    int checkRowHighlight(BdatHeader* table, int id);
    int checkRowAvailable(BdatHeader* table, int id);
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void open();
    void close();
    void cursorUp();
    void cursorDown();
    void cursorPageUp();
    void cursorPageDown();

    // Forward declarations of intra-TU callees.
    void buildRowLookup();
};



// Support types for the free functions in this TU (not part of CPcKizunagram).

// Large object SetActiveSlot / KizunagramRebuildSlotList operate on (u32 field at 0x89C).

// Compact per-slot form (stride 0xD) produced by CPcKizunaCompact::pack from a
// cf::CActorParamStatusTable, inverted by CPcKizunaCompact::unpack. Byte order matches the packing
// loops: [0]=data00.lo, [1]=data00.b14, [2,4,6,8,10]=sub[k].lo,
// [3,5,7,9,11]=sub[k].b14, [0xC]=byteC0.
struct CPcKizunaCompactSlot {         // 0xD bytes
    u8 bytes[0xD];
};

// CPcKizunaCompact::pack/ECE4 container: 11 compact slots then the reused tail fields.
struct CPcKizunaCompact {             // 0xAD bytes

    void pack(cf::CActorParamStatusTable* src);
    void unpack(cf::CActorParamStatusTable* dst);
    CPcKizunaCompactSlot slots[0xb];  // 0x00 .. 0x8E
    u8 _pad8F;                        // 0x8F
    u32 mLinkPoints;                   // 0x90 (from mLinkPoints)
    u8 mRowSp[0x14];                  // 0x94 .. 0xA7 (from mRowSp)
    u32 mActiveSlot;                   // 0xA8 (from mActiveSlot)
};






// BDAT / random / pane-text helpers with unmangled retail names.
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include <stdio.h>


