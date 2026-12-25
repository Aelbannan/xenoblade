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
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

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
    u32 IsReady();
    u32 IsIdle();
    void Open();
    void Close();
    void OpenLevelUp(); // name-guess
    void CancelLevelUp(); // name-guess
    void ApplyLevelUp(); // name-guess
    void SetCharId(u8 val);
    void SetArtsId(u8 val);
    void SetLevel(u8 val);
    void SetNeedAp(u16 val); // name-guess
    void RefreshIfReady();
    void CursorPrev();
    void CursorNext();
    u32 IsCursorZero();
    u32 IsLevelUpOpen();
    void TickOpenAnim();
    void TickInfoOpenAnim();
    void TickInfoCloseAnim();
    void TickCloseAnim();
    void TickLvupOut();
    void TickLvupIn();
    void TickNextLvupIn();
    void TickLvupCancel();
    void TickLvupReturn();
    void TickLvupApply();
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
    void FmtRow01(u8 arg2, int arg3);
    void FmtRow02(u8 arg2, int arg3);
    void FmtRow03(u8 arg2, int arg3);
    void FmtRow04(u8 arg2, int arg3);
    void FmtRow05(u8 arg2, int arg3, u8 arg4);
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
    void FmtRow11(u8 arg2, int arg3);
    void FmtRow22(u8 arg2, int arg3);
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
    void FmtRow21(u8 arg2, int arg3);
    void FmtRow23(u8 arg2, int arg3);
    void FmtRow24(u8 arg2, int arg3);
    void FmtRow25(u8 arg2, int arg3);
    void FmtRow26(u8 arg2, int arg3);
    void FmtRow27(u8 arg2, int arg3);
    void FmtRow28(u8 arg2, int arg3);
    void FmtRow2C(u8 arg2, int arg3);
    void DotToCommaDE(u32 arg2, char* str);
    void Refresh();

    // vtable pointer at 0x00 (implicit)
    /* 0x04 */ CLayoutRegion mMemRegion;
    /* 0x14 */ CFileHandle* mArcFile;                       // menu/jp/ArtsInfo.arc
    /* 0x18 */ CFileHandle* mBdatFile;                      // common/jp/bdat_menu_arts.bin
    /* 0x1C */ nw4r::lyt::ArcResourceAccessor* mArcResAcc;
    /* 0x20 */ nw4r::lyt::Layout* mpLayout;                 // "mf15_arts30_set_inf"
    /* 0x24 */ nw4r::lyt::AnimTransform* mAnimIn;           // "_in"
    /* 0x28 */ nw4r::lyt::AnimTransform* mAnimInfoIn;       // "_info_in"
    /* 0x2C */ nw4r::lyt::AnimTransform* mAnimLvupOut;      // "_lvup_out"
    /* 0x30 */ nw4r::lyt::AnimTransform* mAnimLvupIn;       // "_lvup_in"
    /* 0x34 */ nw4r::lyt::Layout* mpNextLayout;             // the same layout beside it, for the next level
    /* 0x38 */ nw4r::lyt::AnimTransform* mNextAnimLvupIn;   // "_lvup_in"
    /* 0x3C */ nw4r::lyt::AnimTransform* mNextAnimLvup;     // "_lvup"
    /* 0x40 */ u8 mLoaded;
    /* 0x44 */ int mState;                                  // a State
    /* 0x48 */ u8 mReady;
    /* 0x49 */ u8 mIdle;                                    // no animation runs
    /* 0x4C */ BdatHeader* mArtsBdat;                       // MNU_arts
    /* 0x50 */ BdatHeader* mTagBdat;                        // MNU_arts_tag
    /* 0x54 */ u8 mCharId;
    /* 0x55 */ u8 mArtsId;                                  // row of pc_arts and MNU_arts
    /* 0x56 */ u8 mLevel;
    /* 0x58 */ u16 mNeedAp;                                 // name-guess: points the next level costs ("txt_ap")
    /* 0x5A */ s8 mCursorIndex;                             // 0 "txt_slct01", 1 "txt_slct02"
    /* 0x5C */ CCur18 mCursor;

    // The states of mState; 6 and up belong to the level-up question. The names are name-guess.
    enum State {
        ARTS_INFO_STATE_CLOSED = 0,
        ARTS_INFO_STATE_OPENING = 1,
        ARTS_INFO_STATE_OPENING_INFO = 2,
        ARTS_INFO_STATE_OPEN = 3,
        ARTS_INFO_STATE_CLOSING_INFO = 4,
        ARTS_INFO_STATE_CLOSING = 5,
        ARTS_INFO_STATE_LVUP_OUT = 6,
        ARTS_INFO_STATE_LVUP_IN = 7,
        ARTS_INFO_STATE_LVUP_NEXT_IN = 8,
        ARTS_INFO_STATE_LVUP = 9,
        ARTS_INFO_STATE_LVUP_CANCEL = 10,
        ARTS_INFO_STATE_LVUP_RETURN = 11,
        ARTS_INFO_STATE_LVUP_APPLY = 12
    };
};



// Stat block returned by the vtable[0x224] dispatch.
struct CArtsStatBlock {
    u8 _00[0x10];
    float field_0x10;                   // +0x10
    u8 _14[0x08];                       // 0x14..0x1B
    s16 field_0x1C;                     // +0x1C
    s16 field_0x1E;                     // +0x1E
    s16 field_0x20;                     // +0x20
};


// (List entries come from CItem_kindPtr as CItemData*; see kyoshin/cf/CItem.hpp.)

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// SjisDotToCommaEU is defined in code_80135FDC.cpp (C linkage).
#include "kyoshin/KyoshinHeap.hpp"
// KEEP (blockers-A 2026-10-23): retail CArtsInfo::CalcDmg52/53 use the 32-bit
// result without the clrlwi a u16 return forces, so this TU keeps its u32 view
// instead of the canonical u16 form in kyoshin/code_80135FDC_Bdat.hpp.
// BdatGetU16ByTableKey/8013600C take byte-keyed lookups: retail masks the 3rd arg
// to 8 bits at the call site, so the param is u8.
// setGXColorS10 is declared once with C++ linkage in kyoshin/CTitle.hpp.
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include <stdio.h>

// Item-implementation object for an entry (real owner: CItemImpl in
// kyoshin/cf/CItem.hpp; slots +0x2C/+0x30/+0x40/+0x54/+0x90).
// (CItem_initItemImplInstances is declared by kyoshin/cf/CItem.hpp.)

// Float -> s32 rounding helper used by the arts-grid percentage functions
// (CArtsInfo::FmtRow0A).
#include "kyoshin/CItemBoxGridApi.hpp"

// Arts bdat file pointer used by CArtsInfo::GetEquipValue's final row lookup
// (BdatGetU16Direct, value passed as the first argument).
// void* (not u32): shared with kyoshin/cf/CItem.hpp (MWCC 10197).

// --- CArtsInfo::OnFileEvent imports (retail C-linkage names) ---
