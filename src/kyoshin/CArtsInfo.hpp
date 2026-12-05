#pragma once
#include "kyoshin/code_8025FB10.hpp"

#include <types.h>
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CQuestWindow_Pane.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

class CEventFile;

namespace nw4r {
namespace lyt {
    class Pane;
    class Layout;
    class AnimTransform;
    class ArcResourceAccessor;
}
namespace math {
    struct VEC3;
}
}

class CArtsInfo : public IWorkEvent {
public:
    CArtsInfo();
    virtual ~CArtsInfo();
    virtual bool OnFileEvent(CEventFile* event);
    u8 getField48();
    u8 getField49();
    void setField54(u8 val);
    void setField55(u8 val);
    void setField56(u8 val);
    void setField58(u16 val);
    u32 getField5A();
    int isField44GE6();

    // vtable pointer at 0x00 (implicit)
    /* 0x04 */ UnkClass_8045F564 mMemRegion;
    /* 0x14 */ int field_0x14;  // file handle 1
    /* 0x18 */ int field_0x18;  // file handle 2
    /* 0x1C */ int field_0x1C;  // arc resource accessor
    /* 0x20 */ nw4r::lyt::Layout* mpLayout1;
    /* 0x24 */ nw4r::lyt::AnimTransform* mpAnimTrans1;
    /* 0x28 */ nw4r::lyt::AnimTransform* mpAnimTrans2;
    /* 0x2C */ nw4r::lyt::AnimTransform* mpAnimTrans3;
    /* 0x30 */ nw4r::lyt::AnimTransform* mpAnimTrans4;
    /* 0x34 */ nw4r::lyt::Layout* mpLayout2;
    /* 0x38 */ nw4r::lyt::AnimTransform* mpAnimTrans5;
    /* 0x3C */ nw4r::lyt::AnimTransform* mpAnimTrans6;
    /* 0x40 */ u8 field_0x40;
    /* 0x41 */ u8 _41[3];      // padding
    /* 0x44 */ int field_0x44;  // state machine
    /* 0x48 */ u8 field_0x48;
    /* 0x49 */ u8 field_0x49;
    /* 0x4A */ u8 _4A[2];      // padding
    /* 0x4C */ int field_0x4C;
    /* 0x50 */ int field_0x50;
    /* 0x54 */ u8 field_0x54;
    /* 0x55 */ u8 field_0x55;
    /* 0x56 */ u8 field_0x56;
    /* 0x57 */ u8 _57;          // padding
    /* 0x58 */ u16 field_0x58;
    /* 0x5A */ s8 field_0x5A;
    /* 0x5B */ u8 _5B;          // padding
    /* 0x5C */ CCur18 mCursor;
};

// Defined in CMainMenu.cpp with the retail (unmangled) symbol. Callers keep
// the live CArtsInfo in r3, so the declaration intentionally has no argument.
extern "C" void ArtsInfo_SetReadyFlag();










// +0x17C: vptr of the embedded stats object (real owner: cf::CActorParam;
// +0x200 is CActorParam_UnkVirtualFunc91, +0x224 UnkVirtualFunc100).

// Stat block returned by the vtable[0x224] dispatch.
struct CArtsStatBlock {
    u8 _00[0x10];
    float field_0x10;                   // +0x10
    u8 _14[0x08];                       // 0x14..0x1B
    s16 field_0x1C;                     // +0x1C
    s16 field_0x1E;                     // +0x1E
    s16 field_0x20;                     // +0x20
};

// Character-data object returned by CtrlObjectParam_GetCharEntry (see CPartyCharData).
struct CArtsCharData {
    u8 _00[0x1C];
    s16 field_0x1C;                     // +0x1C
    s16 field_0x1E;                     // +0x1E
    s16 field_0x20;                     // +0x20
    s16 field_0x22;                     // +0x22
    s16 field_0x24;                     // +0x24
    s16 field_0x26;                     // +0x26 (weapon id; -1 = none)
    u8 _28[0x17C - 0x28];               // 0x28..0x17B
    u8 stats[4];                        // +0x17C (vptr; see note above)
};

// (List entries come from CItem_kindPtr as CItemExt*; see kyoshin/cf/CItem.hpp.)

// Sub-entry returned by the slot-info virtual (vtable +0x2C). The arts list
// loop reads an id field at +0x4 (bits 4..15 of the u16) and a value at
// +0x0 (bits 10..20 of the u32).
struct CArtsItemInfo {
    u32 field_0x0;                      // +0x00
    u16 field_0x4;                      // +0x04
};


// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// SjisDotToCommaEU is defined in code_80135FDC.cpp (C linkage);
// CArtsInfo_DotToCommaDE is a same-unit retail symbol (unmangled, C linkage).
extern "C" void CArtsInfo_DotToCommaDE(CArtsInfo*, u32, char*);
#include "kyoshin/KyoshinHeap.hpp"
// KEEP (blockers-A 2026-10-23): retail CArtsInfo_CalcDmg52/53 use the 32-bit
// result without the clrlwi a u16 return forces, so this TU keeps its u32 view
// instead of the canonical u16 form in kyoshin/code_80135FDC_Bdat.hpp.
// BdatGetU16ByTableKey/8013600C take byte-keyed lookups: retail masks the 3rd arg
// to 8 bits at the call site, so the param is u8.
extern "C" void SplitU32ToS16s(void*, u32);
// setGXColorS10 is declared once with C++ linkage in kyoshin/CTitle.hpp.
extern "C" void* CtrlObjectParam_GetCharEntry(u32);
extern "C" u32 CtrlObjectParam_GetCurrentRowKey(void*); // character-data category
// Shared retail declaration (same signature as CItemBoxGrid.hpp - MWCC
// rejects differing extern "C" redeclarations as illegal overloading).
extern "C" u32 CtrlObjectParam_GetArtsDataWord(void*);
// Full-width return: retail callers keep the raw result in a register and
// narrow explicitly ((u16) casts); a u16 decl forces an early clrlwi.
// (CItem_kindPtr is declared by kyoshin/cf/CItem.hpp: the real 2-arg
// CItemExt* form. Call sites pass the slot id that retail leaves in r4.)
extern "C" int sprintf(char*, const char*, ...);

// Item-implementation object for an entry (real owner: CItemImpl in
// kyoshin/cf/CItem.hpp; slots +0x2C/+0x30/+0x40/+0x54/+0x90).
// (CItem_initItemImplInstances is declared by kyoshin/cf/CItem.hpp.)

// Imports from the IdTable_SumValues accessor family (code_8025FB10.cpp).
// Retail call sites bind to the unmangled names, so keep C linkage
// (same style as CItemBoxGrid.hpp).
// int-return form: single winning decl shared with chain/CChainActorList.hpp.

// Float -> s32 conversion helper used by the arts-grid percentage functions
// (CArtsInfo_FmtRow09): takes the scaled float in f1 and returns the truncated
// integer in r3.
extern "C" s32 RoundHalfAway0(float);

// Arts bdat file pointer used by CArtsInfo_GetEquipValue's final row lookup
// (BdatGetU16Direct, value passed as the first argument).
// void* (not u32): shared with kyoshin/cf/CItem.hpp (MWCC 10197).

// --- CArtsInfo::OnFileEvent imports (retail C-linkage names) ---
extern "C" void* Bdat_GetTable_AA34();
void CArtsInfo_Refresh(CArtsInfo* self);

// CArtsInfo helpers defined in CArtsInfo.cpp. Retail mangles these names as
// C++ free functions taking CArtsInfo*, so the declarations live here with
// C++ linkage (the definitions inherit it).
void CArtsInfo_LoadFiles(CArtsInfo* self);
void CArtsInfo_UpdateAnims(CArtsInfo* self);
void CArtsInfo_Draw(CArtsInfo* self, void* drawInfo);
void CArtsInfo_Cleanup(CArtsInfo* self);
u32 CArtsInfo_GetFlag48(CArtsInfo* self);
u32 CArtsInfo_GetFlag49(CArtsInfo* self);
void CArtsInfo_ReqState1(CArtsInfo* self);
void CArtsInfo_ReqState4(CArtsInfo* self);
void CArtsInfo_OpenDetail6(CArtsInfo* self);
void CArtsInfo_ToStateA(CArtsInfo* self);
void CArtsInfo_ToStateC(CArtsInfo* self);
void CArtsInfo_SetCharId(CArtsInfo* self, u8 val);
void CArtsInfo_SetField55(CArtsInfo* self, u8 val);
void CArtsInfo_SetField56(CArtsInfo* self, u8 val);
void CArtsInfo_SetLevel58(CArtsInfo* self, u16 val);
void CArtsInfo_RefreshIfReady(CArtsInfo* self);
void CArtsInfo_CursorPrev(CArtsInfo* self);
void CArtsInfo_CursorNext(CArtsInfo* self);
u32 CArtsInfo_IsCursorZero(CArtsInfo* self);
u32 CArtsInfo_IsStateGE6(CArtsInfo* self);
