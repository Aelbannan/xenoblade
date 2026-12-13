#pragma once

#include <types.h>
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"

#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CQuestWindow_Pane.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"

// ---------------------------------------------------------------------------
// CPcKizunaCur - the per-character cursor sub-object (0x18 bytes) embedded at
// offset 0x2C of CPcKizunagram (3-word vtable: only the virtual dtor).
// ---------------------------------------------------------------------------
class CPcKizunaCur {
public:
    CPcKizunaCur(nw4r::lyt::ArcResourceAccessor* accessor);
    virtual ~CPcKizunaCur();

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

    UnkClass_8045F564 mMemRegion;             // 0x04
    CFileHandle* mFileHandle;                 // 0x14
    nw4r::lyt::ArcResourceAccessor* mArcRes;  // 0x18
    nw4r::lyt::Layout* mLayout;               // 0x1C
    nw4r::lyt::AnimTransform* mAnimTransform; // 0x20
    u8 mStateByte1;                           // 0x24 - active flag
    u8 mStateByte2;                           // 0x25 - sub-state (0=hidden, 1=opening, 2=open, 3=closing)
    u8 mIsHidden;                             // 0x26 - set externally to hide/show
    u8 mIsOpen;                               // 0x27 - 1 when in stable visible state (state 2)
    u8 mField28;                              // 0x28
    CPcKizunaCur mKizunaCur;                  // 0x2C
    u8 mByte44;                               // 0x44
    f32 mFloat48;                             // 0x48
};

// C-linkage accessors matching retail unmangled symbols.
// int: the screen tests the result with a full-word compare.
extern "C" int KizunagramIsHidden(CPcKizunagram* pKizunagram);
extern "C" void KizunagramUpdateMainState(CPcKizunagram* self);
extern "C" void KizunagramTerm(CPcKizunagram* self);
extern "C" int KizunagramIsOpen(CPcKizunagram* pKizunagram);


// ---------------------------------------------------------------------------
// Support types for the free functions in this TU (not part of CPcKizunagram).
// ---------------------------------------------------------------------------

// Large object KizunagramSetActiveSlot / KizunagramRebuildSlotList operate on (u32 field at 0x89C).
// KizunagramClearChart clears an array of 11 slots (stride 0xC4) plus tail fields.

// Compact per-slot form (stride 0xD) produced by KizunagramPackChart from a
// cf::CActorParamStatusTable, inverted by KizunagramUnpackChart. Byte order matches the packing
// loops: [0]=data00.lo, [1]=data00.b14, [2,4,6,8,10]=sub[k].lo,
// [3,5,7,9,11]=sub[k].b14, [0xC]=byteC0.
struct CPcKizunaCompactSlot {         // 0xD bytes
    u8 bytes[0xD];
};

// KizunagramPackChart/ECE4 container: 11 compact slots then the reused tail fields.
struct CPcKizunaCompact {             // 0xAD bytes
    CPcKizunaCompactSlot slots[0xb];  // 0x00 .. 0x8E
    u8 _pad8F;                        // 0x8F
    u32 field_0x90;                   // 0x90 (from field_0x884)
    u8 data94[0x14];                  // 0x94 .. 0xA7 (from data888)
    u32 field_0xA8;                   // 0xA8 (from field_0x89C)
};


// KizunaTreeSetLeafPos: nested pointer chain -> leaf struct holding a Vec3 at 0x2C.
struct CPcKizunaTreeLeaf {
    u8 _00[0x2C];
    f32 x;                                    // 0x2C
    f32 y;                                    // 0x30
    f32 z;                                    // 0x34
};

struct CPcKizunaTreeMid {
    u8 _00[0x10];
    CPcKizunaTreeLeaf* field10;               // 0x10
};

struct CPcKizunaTreeRoot {
    u8 _00[0x08];
    CPcKizunaTreeMid* field8;                 // 0x08
};

struct CPcKizunaVec3 {
    f32 x;
    f32 y;
    f32 z;
};

// ---------------------------------------------------------------------------
// C-linkage imports (relocated from the pseudo-import block in
// CPcKizunagram.cpp). Names are the retail symbol names - do not rename or
// "fix" the mangled forms, and keep extern "C" linkage.
// ---------------------------------------------------------------------------

// Intra-TU callees defined in CPcKizunagram.cpp (free unmangled functions).
void KizunagramRefreshRows(CPcKizunagram* self);
void KizunagramStepRow(CPcKizunagram* self, u32 arg);
extern "C" void KizunagramPlaceCursor(CPcKizunagram* self);
void KizunagramFinishOpening(CPcKizunagram* self);
void KizunagramTickPulse(CPcKizunagram* self);
void KizunagramFinishClosing(CPcKizunagram* self);
void KizunagramPulseRise(CPcKizunagram* self);
void KizunagramPulseFall(CPcKizunagram* self);
void KizunagramUpdateMoodIcons(CPcKizunagram* self, u32 value);
void KizunagramRebuildSlotList(cf::CActorParamStatusTable* self);
int KizunagramCheckMappedRowValid(CPcKizunagram* self, const void* table, int val);
int KizunagramCheckRowHighlight(CPcKizunagram* self, const void* table, int id);
int KizunagramCheckRowAvailable(CPcKizunagram* self, const void* table, int id);
extern "C" u32 Bdat_GetMaxRow_B1EC(void*);

// Shared scratch-region guard ctor/dtor spelling used by CPassiveSkill.cpp.
extern "C" void __ct__14Class_8045F858FP17UnkClass_8045F564(void* self, void* base);
extern "C" void __dt__14Class_8045F858Fv(void* self, int dealloc);

// BDAT / random / pane-text helpers with unmangled retail names.
// isPaneVisible is declared once in CQuestWindow_Pane.hpp.
#include "kyoshin/cf/CtrlRemoteApi.hpp"
extern "C" int sprintf(char*, const char*, ...);
void KizunaCurDestroyLayout(CPcKizunaCur* cur);

extern "C" void* Bdat_GetTable_AA34(void);

