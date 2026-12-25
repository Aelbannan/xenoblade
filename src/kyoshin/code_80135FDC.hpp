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

#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

// Data of code_80135FDC.cpp.
extern char gTplNameBuffer[];
extern char gIconNameBuffer[];
extern char gItemNameBuffer[];

extern u8 gMenuEnabled;
extern u8 gSimpleEvent;
extern u8 gKizunaTalk;
extern u8 gQuestAffinity;
extern u8 gQuestAffinityRefused;
extern u32 gQuestAffinityGain;
extern u32 gQuestAffinityShown;
extern u8 gTalkVoiceWait;
extern BdatHeader* gSysFileListBdat;
extern BdatHeader* gSysIconListBdat;
extern u8 gPartyPcIds[7];
extern u8 gPartyCount;
extern u16 gPartyNpcIds[3];
extern u8 gPartyNpcCount;
extern u8 gLastPlayAward;
extern u8 gMenuDepth[8];
extern const wchar_t* gSjisTablePtr;

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
