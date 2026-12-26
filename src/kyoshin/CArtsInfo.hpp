#pragma once
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"

#include <types.h>
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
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

    void LoadFiles();
    void UpdateAnims();
    void Draw(nw4r::lyt::DrawInfo* drawInfo);
    void Cleanup();
    bool IsReady();
    bool IsIdle();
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
    bool IsCursorZero();
    bool IsLevelUpOpen();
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
    int GetStr(); // name-guess
    int GetEther(); // name-guess
    int GetMaxHp(); // name-guess
    int GetGemSkillValue(int skillId); // name-guess
    int GetSkill5C();
    u32 GetSkill2D();
    int GetRate1(u8 level, u8 artsId); // name-guess
    int GetRate2(u8 level, u8 artsId); // name-guess
    int CalcWeaponDmgLow(); // name-guess
    int CalcWeaponDmgHi(); // name-guess
    char* GetTagPrefix(u32 tag); // name-guess
    char* GetTagSuffix(u32 tag); // name-guess
    void UpdateArtsRow(u8 tag, u8 row);
    void FmtRowCast(u8 tag, int row);
    void FmtRowRecast(u8 tag, int row);
    void FmtRowTp(u8 tag, int row);
    void FmtRowStTime(u8 tag, int row);
    void FmtRowStrDamage(u8 tag, int row, u8 artsId);
    void FmtRowEthDamage(u8 tag, int row);
    void FmtRowStrDamageOverTime(u8 tag, int row);
    void FmtRowEthDamageOverTime(u8 tag, int row);
    void FmtRow09(u8 tag, int row);
    void FmtRowEthRates(u8 tag, int row);
    void FmtRowMaxHpStVal(u8 tag, int row);
    void FmtRowMaxHpRates(u8 tag, int row);
    void FmtRowRates(u8 tag, int row);
    void FmtRow0E(u8 tag, int row);
    void FmtRow0F(u8 tag, int row);
    void FmtRowStValTimes10(u8 tag, int row);
    void FmtRowStValTenths(u8 tag, int row);
    void FmtRowOnePlusStVal(u8 tag, int row);
    void FmtRow12(u8 tag, int row);
    void FmtRowStVal2PlusHalfLevel(u8 tag, int row);
    void FmtRow14(u8 tag, int row);
    void FmtRow15(u8 tag, int row);
    void FmtRowEthTimes2(u8 tag, int row);
    void FmtRow17(u8 tag, int row);
    void FmtRowSpVal1Tenths(u8 tag, int row);
    void FmtRow19(u8 tag, int row);
    void FmtRow1A(u8 tag, int row);
    void FmtRow1B(u8 tag, int row);
    void FmtRow1C(u8 tag, int row);
    void FmtRow1D(u8 tag, int row);
    void FmtRow1E(u8 tag, int row);
    void FmtRow1F(u8 tag, int row);
    void FmtRow20(u8 tag, int row);
    void FmtRow21(u8 tag, int row);
    void FmtRowStVal2(u8 tag, int row);
    void FmtRow24(u8 tag, int row);
    void FmtRowLevel(u8 tag, int row);
    void FmtRow26(u8 tag, int row);
    void FmtRowStValFrom5(u8 tag, int row);
    void FmtRowSpVal1Decimal(u8 tag, int row);
    void FmtRowSpVal2(u8 tag, int row);
    void DotToCommaDE(u32 tag, char* str);
    void Refresh();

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
    /* 0x48 */ bool mReady;
    /* 0x49 */ bool mIdle;                                  // no animation runs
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

#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include <stdio.h>

#include "kyoshin/CItemBoxGridApi.hpp"

