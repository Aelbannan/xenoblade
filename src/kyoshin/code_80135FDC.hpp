#pragma once

#include <types.h>
#include "kyoshin/plugin/ocBdat.hpp"

#include "monolib/device/CFileHandle.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include "revolution/gx/GXTypes.h"
#include <revolution/mtx/vec.h>

#include <nw4r/lyt.h>
#include <nw4r/math/math_types.h>
#include <nw4r/ut/ut_Font.h>

#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "kyoshin/cf/object/CfObject.hpp"
#include <nw4r/lyt/material.h>

class CScn;

// The single canonical declarations of this unit's functions live in the
// lean headers below.
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"


// LayoutSetTextBoxText/SetLayoutSelfText dispatch through real classes (no local pads):
// - tagProc slot 0x14 is CTagProcessorBase::Proc (kyoshin/CTagProcessorBase.hpp).
// - the slot-0x7C string setter is nw4r::lyt::TextBox::SetString.


// Pane colour / material dispatches (PaneSetVtxColorByName and siblings) go through
// real nw4r virtuals: slot 0x28 is Pane::SetVtxColor, slot 0x3C is
// Pane::FindPaneByName, slot 0x68 is Pane::GetMaterial, slots 0x58/0x64/0x6C
// are Pane::FindAnimationLinkSelf/GetMaterialNum/GetMaterial, and slot 0x24
// is Material::FindAnimationLink. No local pads.

// ---------------------------------------------------------------------------
// Data owned by code_80135FDC.cpp (defined at the end of the TU). Global
// variables are not name-mangled by MWCC, so plain C++ declarations name the
// same retail symbols.
// ---------------------------------------------------------------------------
extern char gTplNameBuffer[];
extern char gIconNameBuffer[];
extern char gItemNameBuffer[];

// menu state globals
extern u8 gSysMenuActive;
extern u8 gMenuStateMain;
extern u8 gMenuNotifyFlag;
extern u8 gMenuStateSecondary;
extern u8 gMenuStateReady;
extern u32 gMenuParamA;
extern u32 gMenuParamB;
extern u8 gMenuBlockedFlag;
extern BdatHeader* gSysFileListBdat;
extern BdatHeader* gSysIconListBdat;
// 7-byte indexed buffer (GetCollectedFlagByte indexes &lbl[idx]).
extern u8 gCollectedFlags[7];
extern u8 gCollectedFlagCount;
extern u16 gSlotItemIds[3];
extern u8 gSlotItemCount;
extern u8 gMenuSubStateFlag;
extern u8 gMenuDepth[8];
extern u32 gSjisTablePtr;
// Defined in cf/CfBdat.cpp.
extern u32 gCurFldMapRow;

extern const u8 sSjisWordTable[];
struct Table_80500188;
extern const Table_80500188 sThresholdPairTable;

// (Bdat_GetMaxRow_B1EC / CtrlRemote_SetSharedBit stay inline in
//  code_80135FDC.cpp - functions.hpp / CChainActorPc.hpp / CKizunaTalkList.hpp
//  declare them with different signatures and are co-included by callers)
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"

// getBdatStringColumnValue: canonical decl in plugin/ocBdat.hpp (included above).
