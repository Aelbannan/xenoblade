#pragma once

namespace cf { class CfObjectMove; }
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/menu/MenuSnd.hpp"  // MenuSndManager::stopSe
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

// Three floats, copied as a whole.
struct TagVec3 {
    f32 v[3];
};

