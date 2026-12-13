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

    void LoadFiles();
    void UpdateAnims();
    void Draw(void* drawInfo);
    void Cleanup();
    u32 GetFlag48();
    u32 GetFlag49();
    void ReqState1();
    void ReqState4();
    void OpenDetail6();
    void ToStateA();
    void ToStateC();
    void SetCharId(u8 val);
    void SetField55(u8 val);
    void SetField56(u8 val);
    void SetLevel58(u16 val);
    void RefreshIfReady();
    void CursorPrev();
    void CursorNext();
    u32 IsCursorZero();
    u32 IsStateGE6();
    void AnimState0();
    void AnimState1();
    void AnimState2();
    void AnimState3();
    void AnimState4();
    void AnimState5();
    void AnimState6();
    void AnimState7();
    void AnimState8();
    void AnimState9();
    void BindAllPanes();
    void RefreshLayout();
    void UpdateCursor();
    int GetStatId1C();
    int GetStatId20();
    int GetStatF10();
    int GetEquipValue(int arg2);
    int GetSkill5C();
    u32 GetSkill2D();
    int GetGridA(u8 arg2, u8 arg3);
    int GetGridB(u8 arg2, u8 arg3);
    int CalcDmg52();
    int CalcDmg53();
    char* GetSkill20C(u32 arg2);
    char* GetSkillStr(u32 arg2);
    void UpdateArtsRow(u8 arg2, u8 arg3);
    void FmtRow00(u8 arg2, int arg3);
    void FmtRow01(u8 arg2, int arg3);
    void FmtRow02(u8 arg2, int arg3);
    void FmtRow03(u8 arg2, int arg3);
    void FmtRow04(u8 arg2, int arg3, u8 arg4);
    void FmtRow05(u8 arg2, int arg3);
    void FmtRow06(u8 arg2, int arg3);
    void FmtRow07(u8 arg2, int arg3);
    void FmtRow08(u8 arg2, int arg3);
    void FmtRow09(u8 arg2, int arg3);
    void FmtRow0A(u8 arg2, int arg3);
    void FmtRow0B(u8 arg2, int arg3);
    void FmtRow0C(u8 arg2, int arg3);
    void FmtRow0D(u8 arg2, int arg3);
    void FmtRow0E(u8 arg2, int arg3);
    void FmtRow0F(u8 arg2, int arg3);
    void FmtRow10(u8 arg2, int arg3);
    void FmtRow21(u8 arg2, int arg3);
    void FmtRow11(u8 arg2, int arg3);
    void FmtRow12(u8 arg2, int arg3);
    void FmtRow13(u8 arg2, int arg3);
    void FmtRow14(u8 arg2, int arg3);
    void FmtRow15(u8 arg2, int arg3);
    void FmtRow16(u8 arg2, int arg3);
    void FmtRow17(u8 arg2, int arg3);
    void FmtRow18(u8 arg2, int arg3);
    void FmtRow19(u8 arg2, int arg3);
    void FmtRow1A(u8 arg2, int arg3);
    void FmtRow1B(u8 arg2, int arg3);
    void FmtRow1C(u8 arg2, int arg3);
    void FmtRow1D(u8 arg2, int arg3);
    void FmtRow1E(u8 arg2, int arg3);
    void FmtRow1F(u8 arg2, int arg3);
    void FmtRow20(u8 arg2, int arg3);
    void FmtRow22(u8 arg2, int arg3);
    void FmtRow23(u8 arg2, int arg3);
    void FmtRow24(u8 arg2, int arg3);
    void FmtRow25(u8 arg2, int arg3);
    void FmtRow26(u8 arg2, int arg3);
    void FmtRow27(u8 arg2, int arg3);
    void FmtRow2C(u8 arg2, int arg3);
    void DotToCommaDE(u32 arg2, char* str);
    void Refresh();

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
    /* 0x44 */ int field_0x44;  // state machine
    /* 0x48 */ u8 field_0x48;
    /* 0x49 */ u8 field_0x49;
    /* 0x4C */ int field_0x4C;
    /* 0x50 */ int field_0x50;
    /* 0x54 */ u8 field_0x54;
    /* 0x55 */ u8 field_0x55;
    /* 0x56 */ u8 field_0x56;
    /* 0x58 */ u16 field_0x58;
    /* 0x5A */ s8 field_0x5A;
    /* 0x5C */ CCur18 mCursor;
};

// Defined in CMainMenu.cpp with the retail (unmangled) symbol. Callers keep
// the live CArtsInfo in r3, so the declaration intentionally has no argument.
extern "C" void ArtsInfo_SetReadyFlag();


// Stat block returned by the vtable[0x224] dispatch.
struct CArtsStatBlock {
    u8 _00[0x10];
    float field_0x10;                   // +0x10
    u8 _14[0x08];                       // 0x14..0x1B
    s16 field_0x1C;                     // +0x1C
    s16 field_0x1E;                     // +0x1E
    s16 field_0x20;                     // +0x20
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
// SjisDotToCommaEU is defined in code_80135FDC.cpp (C linkage).
#include "kyoshin/KyoshinHeap.hpp"
// KEEP (blockers-A 2026-10-23): retail CArtsInfo::CalcDmg52/53 use the 32-bit
// result without the clrlwi a u16 return forces, so this TU keeps its u32 view
// instead of the canonical u16 form in kyoshin/code_80135FDC_Bdat.hpp.
// BdatGetU16ByTableKey/8013600C take byte-keyed lookups: retail masks the 3rd arg
// to 8 bits at the call site, so the param is u8.
extern "C" void SplitU32ToS16s(void*, u32);
// setGXColorS10 is declared once with C++ linkage in kyoshin/CTitle.hpp.
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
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
// (CArtsInfo::FmtRow09): takes the scaled float in f1 and returns the truncated
// integer in r3.
extern "C" s32 RoundHalfAway0(float);

// Arts bdat file pointer used by CArtsInfo::GetEquipValue's final row lookup
// (BdatGetU16Direct, value passed as the first argument).
// void* (not u32): shared with kyoshin/cf/CItem.hpp (MWCC 10197).

// --- CArtsInfo::OnFileEvent imports (retail C-linkage names) ---
extern "C" void* Bdat_GetTable_AA34();
