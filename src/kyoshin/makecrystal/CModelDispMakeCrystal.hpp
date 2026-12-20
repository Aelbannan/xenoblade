#pragma once

#include <types.h>

class CScnItemAnim;
namespace nw4r { namespace g3d { struct ResFileData; } }
class CScnItemModel;
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/core/CSchedule.hpp"

// their ctors/dtors run from the compiler-generated ctor/dtor).
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/makecrystal/CMCEffStart.hpp"
#include "kyoshin/makecrystal/CMCCylinderGauge.hpp"
#include "kyoshin/makecrystal/CMCCrystalList.hpp"
#include "kyoshin/makecrystal/CMCCrystalSupport.hpp"
#include "kyoshin/makecrystal/CMCGetItemBox.hpp"

class CEventFile;
class CScn;

namespace cf { class CfObjEnumList; }

namespace nw4r { namespace lyt { class DrawInfo; } }
class CMCEffStart;
// Retail free draw helper for CMCEffStart effects (defined in CMCEffStart.cpp;
// global C++ linkage mangles to draw__FP11CMCEffStartPQ34nw4r3lyt8DrawInfo).
void draw(CMCEffStart*, nw4r::lyt::DrawInfo*);

// Full object layout for CModelDispMakeCrystal (used by C-linkage accessors)
struct CModelDispMakeCrystalFull {
    u8 _00[0x5F0];
    u8 field_5F0;                 // +0x5F0 char state
    u8 _5F1[0xBBC - 0x5F1];
    u8 field_BBC;                 // +0xBBC
    u8 _BBD[0xBDC - 0xBBD];
    u8 field_BDC;                 // +0xBDC
    u8 field_BDD;                 // +0xBDD
    u8 _BDE[0xBE8 - 0xBDE];
    u8 field_BE8;                 // +0xBE8
    u8 _BE9[0x2DC3 - 0xBE9];
    u8 field_2DC3;                // +0x2DC3
    u8 _2DC4[0x2DCC - 0x2DC4];
    f32 field_2DCC;               // +0x2DCC
    u8 _2DD0[0x2DD1 - 0x2DD0];
    s8 field_2DD1;                // +0x2DD1
    u8 field_2DD2;                // +0x2DD2
};

// CMCryAnim folded into cf::CActParamAnimGame (vtable +0xE0 is resetAnimGame) - use void* vptr to avoid header conflict

// (was CMCryMove: virtual dispatch on the crystal-charged actor's embedded
// CfObjectMove at +0x3e9c, at +0x74 (no args) and +0x148 (index arg). These
// are cf::CfObject::CfObject_isMoveActiveNow (int, +0x74) and
// cf::CfObject::CfObject_getSlotBits (u32, +0x148, retail index arity)
// (cf. CModelDispEquip.hpp); call sites now use the owning class directly.)

// (was CMCModel: virtual dispatch on the built model object (sub->field_00)
// at +0x48 (float) and +0x9C (2 ints). Retail table lbl_eu_8056DD70 words 18
// and 39 are CScnItemModel::vfunc48/vfunc9C (cf. CModelDispEquip.hpp); call
// sites now use the owning class directly.)

// (was CMCCryParamObj: virtual dispatch at +0x8 on the per-crystal param
// object. The +0x2C word is a cf::IResInfo (cf. CfResPcTableEntry in
// CfResPcImpl.hpp and CModelDispEquip.hpp); its first virtual is
// getResourceBase(void*, int) at +0x8. Call sites now use the owning class
// directly.)
namespace cf { class IResInfo; }

// Crystal-charged actor container: CfObjectMove embedded at +0x3e9c.
struct CMCCryChgActor {
    u8 _00[0x3e9c];
    u8 move[0x3f28 - 0x3e9c]; // embedded CfObjectMove
    u16 field_3f28;            // +0x3f28
    nw4r::g3d::ResFileData* field_3f2c; // +0x3f2c loaded model ResFile
};

// 12-byte crystal sub-buffer (stride 0xc); 6 per display slot at +0x564.
// initCrystalSubStruct zeroes field_00/field_04/field_08.
struct CMCrySubBuf {
    u32 field_00;   // +0x00
    u32 field_04;   // +0x04
    u8  field_08;   // +0x08
    u8  _09[3];     // +0x09
};

// 12-byte vector holding the ctor's crystal-position groups (copied into the
// slot fields at +0x5b0/+0x5bc as raw words).
struct CMCryVec3 {
    f32 x, y, z;
};


// Per-crystal param slot (stride 0x3c); +0x2c holds a cf::IResInfo.
struct CMCCryParamSlot {
    u8 _00[0x2c];
    cf::IResInfo* field_2c;            // +0x2c
    u8 _30[0x3c - 0x30];
};

// Crystal display sub-object (per 0x5cc slot, embedded at +0x44).
// Real class: retail constructs the two slots with __construct_array
// (element ctor MakeCrystal_InitSlotArray @0x8021E348, element dtor
// __dt__8021C540 @0x8021E398) and destroys them with __destroy_arr, so the
// owner declares `CMCrystalDispSub mSlots[2];` and the compiler emits both.
struct CMCrystalDispSub {
    CMCrystalDispSub();
    ~CMCrystalDispSub();

    CScnItemModel* field_00;   // +0x00 built display model (CScn::loadModel)
    CScnItemAnim* field_04;    // +0x04 anim item (initMcaFile result)
    cf::CActParamAnimGame mAnim; // +0x08 inline act-param anim object (ends 0x544)
    u32 mCrystalVals[6];       // +0x544
    u8 _55c[0x5a0 - 0x55c];
    u32 field_5a0;             // +0x5a0 file handle
    u32 field_5a4;             // +0x5a4
    u8 _5a8[0x5ac - 0x5a8];
    u8 field_5ac;              // +0x5ac state (character index; signed when used as an index)
    u8 _5ad[0x5b0 - 0x5ad];
    u32 field_5b0;             // +0x5b0 pos group 1
    u32 field_5b4;             // +0x5b4
    u32 field_5b8;             // +0x5b8
    u32 field_5bc;             // +0x5bc pos group 2
    u32 field_5c0;             // +0x5c0
    u32 field_5c4;             // +0x5c4
    u8 field_5c8;              // +0x5c8 built flag
};

// CModelDispMakeCrystal fields used by CModelDispMakeCrystal::BuildCrystalList.
struct CMCCrySelfFields {
    u8 _00[0xc];
    CScn* field_0c;          // +0x0c owning scene
    u8 _10[0xbe0 - 0x10];
    f32 field_be0;             // +0xbe0
};

// Bases: public IWorkEvent (+0x0), private IActParamEvent (+0x4) and private
// CScheduleChild (+0x8); the retail RTTI base list names only IWorkEvent.
class CModelDispMakeCrystal : public IWorkEvent, IActParamEvent, CScheduleChild {
public:
    CModelDispMakeCrystal(CScn* scene);
    ~CModelDispMakeCrystal();
    virtual bool OnFileEvent(CEventFile* ev);
    virtual void OnScheduleDelete(CSchedule* pSchedule);

    void initCrystalSubStruct();
    u32 getCrystalStateA();
    u32 getCrystalStateB();
    u32 getCrystalStateC();
    void setCrystalCursor(u32 val);

    void InitFiles();
    void TickAll();
    void CleanupFiles();
    void DrawAll(nw4r::lyt::DrawInfo* drawInfo);
    int CheckReady();
    void StartCharge();
    void TickCharge();
    void StateChargeWait();
    void StateSlotCheck();
    void StateStartFx();
    void TickRise();
    void StateChargeStep();
    void FinishRound();
    void NopD3E4();
    void StateChargeLoop();
    void StateCrystalFull();
    void StatePlacedDone();
    void StateFailWait();
    void StateDivideSel();
    void StateCrystalChk();
    void StateRankUp();
    void StateDivideDone();
    void StateCrystalDone();
    void StateSuccessChk();
    void NopDF84();
    void DispatchTuneInput();
    void FinalizeCylCount();
    void StateCylDone();
    void StateChargeFinal();
    void PickPassFail();
    void MoveCursorPane();
    void StateSysWinPrompt();
    void ShowCursorPane();
    void StateConfirmStep();
    void StateItemMenuWait();
    void StateConfirmPrompt();
    void CheckItemMenuDone();
    void StateSuccessMenu();
    void StateSuccessWait();
    void OpenResultDialog();
    void StateResultPrompt();
    void ReadResultInput();
    void StateConfirmDone();
    void ReleaseAnimObj(u8* obj);
    void ResetSlotList(u8 arg4);
    void RefreshSlotEntries();
    void DispatchState();
    void PlaceCrystals();
    void TeardownUI();
    void SetupDispBuffers();
    void BuildCrystalList(CMCrystalDispSub* sub);
    void RebuildSubStruct(CMCrystalDispSub* sub);
    void UnlinkFileSlot(u8 slotA, u8 slotB);
    int GetPromptState();
    void TrySlots();
    void AdvanceSlotEntries();
    void AppendItemSteps();
    void SpawnCrystalItem(int sel, u8 chIn);
    void openItemBoxIfStepType3(); // name-guess: state 0x19, opens the item box if a step entry has type 3
    void handleItemBoxPadInput();  // name-guess: state 0x1f, pad-input handling for the item box

    // Retail layout. The class is not polymorphic in retail (the dtor resets no
    // vptr, cf. CModelDisp::mVtbl): the three vtable pointers are plain data
    // members written by the ctor. Everything up to +0x13BF is a real typed
    // member so that its ctor runs from the ctor init list in declaration
    // (= retail store) order; the tail is still raw.
    // +0x000/+0x004/+0x008 are the three base vptrs emitted by MWCC.
    CScn* mScene;                 // 0x00C owning scene
    void* mField10;               // 0x010
    void* mField14;               // 0x014
    CFileHandle* mFileHandle18;        // 0x018 (CModelDispMakeCrystal::InitFiles readFile slot)
    void* mField1C;               // 0x01C
    CScnItemModel* mField20;      // 0x020
    CFileHandle* mFileHandle24;        // 0x024 (CModelDispMakeCrystal::InitFiles readFile slot)
    nw4r::g3d::ResFileData* mField28;// 0x028
    UnkClass_8045F564 mRegion;    // 0x02C
    CFileHandle* mFileHandle3C;        // 0x03C (CModelDispMakeCrystal::InitFiles readFile slot)
    nw4r::lyt::ArcResourceAccessor* mField40;// 0x040
    CMCrystalDispSub mSlots[2];   // 0x044 (2 x 0x5CC crystal display slots)
    u8 field_BDC;                 // 0xBDC
    u8 field_BDD;                 // 0xBDD
    f32 field_BE0;                // 0xBE0
    f32 field_BE4;                // 0xBE4
    u8 field_BE8;                 // 0xBE8 (getCrystalStateA)
    u8 field_BE9;                 // 0xBE9
    CMCCylinderGauge mGauge;      // 0x0BEC
    CMCCrystalList mCrystalList;  // 0xC18
    CMCCrystalSupport mSupport;   // 0xC70
    CMCEffStart mEffStart;        // 0xC8C
    CMCEffUpRed mEffUpRed;        // 0xCA4
    CMCEffUpBlue mEffUpBlue;      // 0xCBC
    CMCEffUpGreen mEffUpGreen;    // 0xCD4
    CMCEffUpPrm mEffUpPrm;        // 0xCEC
    CMCEffSuccess mEffSuccess;    // 0xD5C
    CMCEffFailure mEffFailure;    // 0xD78
    CMCEffCrystal mEffCrystal;    // 0xD90
    CMCEffUpRank mEffUpRank;      // 0xDCC
    CMCEffDivide mEffDivide;      // 0xDE4
    CMCEffCylinder mEffCylinder;  // 0xDFC
    u8* mEntries;                 // 0xE1C // name-guess: dereferenced as u8** slot table at +0xE1C
    CCur18 mCurE20;               // 0xE20
    CScrollBar mScrollBar;        // 0xE38
    CSysWin mSysWin;              // 0xE78
    CCur18 mCurEB4;               // 0xEB4
    CMCGetItemBox mItemBox;       // 0xECC (0x4EC bytes)
    u8 mCrystalIds[7];            // 0x13B8
    u8 mCrystalNum;               // 0x13BF
    CItemExt mStepTable[0x80];    // 0x13C0 (128 step item records)
    u8 field_2DC0;                // 0x2DC0
    s8 mRow;                      // 0x2DC1 tune-list cursor row within the page (0..7)
    s8 mPage;                     // 0x2DC2 tune-list first visible entry
    u8 field_2DC3;                // 0x2DC3
    s16 field_2DC4;               // 0x2DC4 tune value
    u8 field_2DC6;                // 0x2DC6 (tune value / 30)
    u8 field_2DC7;                // 0x2DC7 (tune value / 20)
    u8 field_2DC8;                // 0x2DC8 tune step counter
    f32 field_2DCC;               // 0x2DCC
    u8 field_2DD0;                // 0x2DD0
    s8 mResultSel;                // 0x2DD1 result dialog cursor (0/1)
    u8 field_2DD2;                // 0x2DD2
    u8 field_2DD3;                // 0x2DD3 success threshold
    u8 field_2DD4;                // 0x2DD4
    u8 field_2DD5;                // 0x2DD5
};


// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)

extern "C" u8 sCrystalProbState[0x8]; // name-guess: crystal-probability state bytes at sbss 0x80664718
void initCrystalData(u8* p); // clears the sCrystalProbState bytes (defined after the sinit that calls it)
// Color table: rows of 3 bytes, indexed by character state - 1.
struct CMCryColorRow { u8 c[3]; };
extern "C" const CMCryColorRow sCrystalColorTable[]; // name-guess: 8 color rows indexed by collected-flag byte


// CTaskGame_openVision is owned by kyoshin/CTaskGame.hpp (single unified decl).

// C-linkage helpers for the cylinder-count finalize (CModelDispMakeCrystal::FinalizeCylCount):
// item-step-list setup and scrollbar refresh.
extern "C" void CItem_initKind9Rec(void* item, int mode);
extern "C" void CItemData_callVf0C(void* item, u8 flag);
// CItem_initItemImplInstances: canonical CItemImpl*(CItemData*) declaration
// comes from kyoshin/cf/CfGameManager.hpp.

// C-linkage imports for the constructor (retail bare-name symbols - the
// member ctors in the sub-object headers would mangle differently).
// (removed unused premangled __ct__17UnkClass_8045F564Fv / __as__17UnkClass_8045F564)
extern "C" void __construct_array(void*, void*, void*, u32, u32);
// (line-neutral)
extern "C" size_t strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);
// Defined in CMenuItem.cpp with C++ linkage.
unsigned long ItemMenu_IsPresent();


