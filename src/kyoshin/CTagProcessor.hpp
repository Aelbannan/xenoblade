#pragma once

namespace cf { class CfObjectMove; }
#include "kyoshin/menu/MenuSnd.hpp"  // MenuSndManager::stopSe
#include <types.h>
#include "kyoshin/CTaskGameEff.hpp"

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
#include "kyoshin/MenuUtil.hpp"

// Three floats, copied as a whole.
struct TagVec3 {
    f32 v[3];
};

// Text measurement: (width, lines) of buf in the text box's font.
nw4r::lyt::Size TagProcMeasureText(nw4r::lyt::TextBox* textBox, wchar_t* buf);
