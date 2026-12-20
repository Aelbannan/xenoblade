#pragma once

namespace cf { class CfObjectMove; }
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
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


/* Tag-processor message object (retail tag-proc layout, 0x858 heap block):
 * 1024-wchar message buffer at +0x00, then u16 state fields. The tag-writer
 * family (TagProcPumpMessage / TagProcStartMessage) reads/writes the position counters. */
struct CTagProcMsg {
    u16 buf[0x400];    // +0x000 message buffer (0x800 bytes)
    u8  pad_800[0x4];  // +0x800
    u32 field_804;     // +0x804 talk-source index (findObjectById arg)
    f32 field_808;     // +0x808 current char scale
    u8  pad_80c[0x4];  // +0x80C
    u16 field_810;     // +0x810 next-tag write position / index
    u8  pad_812[0xE];  // +0x812
    u16 field_820;     // +0x820 text-done flag
    u8  pad_822[0x2];  // +0x822
    f32 field_824;     // +0x824 auto-advance speed (negative steps)
    u32 field_828;     // +0x828
    u8  field_82c;     // +0x82c name-display active flag
    u8  pad_82d[0x3];  // +0x82d
    u32 field_830;     // +0x830 name count
    s32 field_834;     // +0x834 current name index (-1 = none)
    u32 m838[3];       // +0x838 per-name char counts (0xC bytes)
    u32 field_844;     // +0x844 input hold counter
    u32 field_848;     // +0x848 icon 1 id
    u8  field_84c;     // +0x84c icon 1 pending flag
    u8  pad_84d[0x3];  // +0x84d
    u32 field_850;     // +0x850 icon 2 id
    u8  field_854;     // +0x854 icon 2 pending flag
    u8  pad_855[0x3];  // +0x855
};

/* 12-byte vector copied as an aggregate (MWCC emits lwz/stw pairs) by
 * TagProcRenderPage's pane-position shuffling. */
struct TagVec3 {
    f32 v[3];
};

/* Party-member object (TagProcStepMessage's r29->field_98): the +0x58 virtual
 * toggles the member's auto-follow/emphasis state (called with (this, on, 0)). */
struct TagMemberObj {
    virtual void v08();
    virtual void v0C();
    virtual void v10();
    virtual void v14();
    virtual void v18();
    virtual void v1C();
    virtual void v20();
    virtual void v24();
    virtual void v28();
    virtual void v2C();
    virtual void v30();
    virtual void v34();
    virtual void v38();
    virtual void v3C();
    virtual void v40();
    virtual void v44();
    virtual void v48();
    virtual void v4C();
    virtual void v50();
    virtual void v54();
    virtual void v58(int a, int b);  // +0x58
};

/* Talk-window/icon object (TagProcStepMessage's r29->field_C4): the +0x80
 * virtual is a busy/accept query; the object is passed to startAnimSlot
 * for icon display. field_270 is the event-flag word polled by
 * TagProcStepSEMessage's icon handler and pending-icon tail. */
struct TagC4Obj {
    virtual void v08();
    virtual void v0C();
    virtual void v10();
    virtual void v14();
    virtual void v18();
    virtual void v1C();
    virtual void v20();
    virtual void v24();
    virtual void v28();
    virtual void v2C();
    virtual void v30();
    virtual void v34();
    virtual void v38();
    virtual void v3C();
    virtual void v40();
    virtual void v44();
    virtual void v48();
    virtual void v4C();
    virtual void v50();
    virtual void v54();
    virtual void v58();
    virtual void v5C();
    virtual void v60();
    virtual void v64();
    virtual void v68();
    virtual void v6C();
    virtual void v70();
    virtual void v74();
    virtual void v78();
    virtual void v7C();
    virtual int v80(int a);  // +0x80
    u8  pad_04[0x26C];       // +0x04
    u32 field_270;           // +0x270 event-flag word
};

/* Talk-source object (func_800BBC0C result): the member object at +0x98
 * and the icon window at +0xC4; the player variant carries a u16 at +0x8C. */
struct TagTalkSrc {
    u8 pad_00[0x8C];
    u16 field_8C;          // +0x8C
    u8 pad_8E[0xA];
    TagMemberObj* field_98;  // +0x98
    u8 pad_9C[0x28];
    TagC4Obj* field_C4;    // +0xC4
};

// The tag-writer family's free functions are declared once in
// kyoshin/CTagProcessorApi.hpp (included above).
void copyTagParam(u8* dst, const u8* src);  // 12-byte tag-param copy

// Imports defined in other units, still C linkage there:
// sound-slot busy check / stop voice by name (menu/code_80187F14.cpp),
extern "C" s32 MenuSnd_QuerySlotLive_89A04(s32 index);
extern "C" void MenuSnd_SilenceByName_8986C(const char* name, f32 fadeTime);
// icon animation start (action/CActParamAnim.cpp),
extern "C" void startAnimSlot(void* w, int a, int b, int c, int d);
// shared-bit write (cf/CtrlRemote.cpp).
extern "C" void CtrlRemote_SetSharedBit(u32 owner, u32 value);

// The tag-code singleton instances (retail .sbss:0x80663FE0..0x80664038)
// are real file-local objects defined in CTagProcessor.cpp; no extern
// declarations are needed here.

