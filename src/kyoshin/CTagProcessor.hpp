#pragma once

namespace cf { class CfObjectMove; }
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/menu/MenuSndApi.hpp"  // MenuSnd_SilenceByName_8986C
#include <types.h>
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/CTagProcessorApi.hpp"

#include <nw4r/db/db_assert.h>
#include <nw4r/ut/ut_TagProcessorBase.h>
#include "kyoshin/CTagProcessorBase.hpp"
#include <nw4r/ut/ut_Rect.h>
#include <nw4r/ut/ut_Color.h>
#include <nw4r/ut/ut_Font.h>
#include <nw4r/ut/ut_CharWriter.h>
#include <nw4r/ut/ut_TextWriterBase.h>
#include <nw4r/lyt/lyt_pane.h>
#include <nw4r/lyt/lyt_textBox.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"


/* 12-byte vector copied as an aggregate (MWCC emits lwz/stw pairs) by
 * TagProcRenderPage's pane-position shuffling. */
struct TagVec3 {
    f32 v[3];
};

// The tag-writer family's free functions are declared once in
// kyoshin/CTagProcessorApi.hpp (included above).
void copyTagParam(TagParam* dst, const TagParam* src);  // 12-byte tag-param copy

// Shared-bit write (cf/CtrlRemote.cpp; C linkage there). startAnimSlot comes
// from kyoshin/action/CActParamAnim.hpp.
extern "C" void CtrlRemote_SetSharedBit(u32 owner, u32 value);

// The tag-code singleton instances (retail .sbss:0x80663FE0..0x80664038)
// are real file-local objects defined in CTagProcessor.cpp; no extern
// declarations are needed here.

