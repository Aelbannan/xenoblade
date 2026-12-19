#pragma once

namespace cf { class CfObjectMove; }
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include <types.h>
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/TagProcCompareIds.hpp"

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





// C-ABI imports used by the tag-writer family. These retail symbols are
// unmangled, so they must stay C-linkage or MWCC appends a __F<argtypes>
// suffix to the emitted reloc names (MWCC_CASES core pattern 2).
// TagProcPumpMessage / TagProcStepMessage / TagProcStartMessage / TagProcBuildOpenText are also
// declared in CTalkWindow.hpp / CSimpleEveTalkWin.hpp with these signatures.
extern "C" {
void TagParamClear(TagParam* p);  // reset a tag-param block
void initTagParam(u8* obj, unsigned char a, unsigned char b, float c);  // 12-byte tag-param init

int TagProcPumpMessage(nw4r::lyt::AnimTransform* tag, nw4r::lyt::Pane* a,
                  nw4r::lyt::Pane* b, nw4r::lyt::Pane* c);
int TagProcStepMessage(nw4r::lyt::AnimTransform* tag, nw4r::lyt::Pane* a,
                  nw4r::lyt::Pane* b, nw4r::lyt::Pane* c);
// SE message pump (CTagProcessorSE variant of TagProcStepMessage, no name list).
int TagProcStepSEMessage(nw4r::lyt::AnimTransform* tag, nw4r::lyt::Pane* pane);
// Voice/sound helpers used by TagProcStepSEMessage's auto-advance gate.
s32 MenuSnd_QuerySlotLive_89A04(s32 index);                                // sound-slot busy check
void MenuSnd_SilenceByName_8986C(const char* name, f32 fadeTime);          // stop voice by name
// Plugin UI mode query (pluginUi.cpp).

// Retail r5 is a string (wcscpy source), not a flag. The CSimpleEveTalkWin.hpp
// copy still declares the older int-flag shape; the two headers are never
// included together, and extern "C" keeps the symbol flat either way.
void TagProcBuildOpenText(CTagProcessorBase* tagProc, nw4r::lyt::Pane* pane,
                   const wchar_t* str);
// Same signatures as the CTalkWindow.hpp declarations (shared C-ABI symbols).
void TagProcRenderPage(CTagProcMsg* msg, nw4r::lyt::TextBox* a, nw4r::lyt::TextBox* b,
                   nw4r::lyt::TextBox* c, const wchar_t* text);
void TagProcResetPage(nw4r::lyt::AnimTransform* tag, nw4r::lyt::Pane* a,
                   nw4r::lyt::Pane* b, nw4r::lyt::Pane* c);

// Tag-code singleton ctors (retail C-ABI names). Each stores its class
// vtable into the sbss singleton at the given address; sinit_8012BA00 calls
// them in tag order. The anonymous-namespace classes themselves are not
// declared here - only the C-ABI ctor entry points are needed by sinit (the
// class dtors are the __dt___unnamed_CTagProcessor_cpp_CTagCode* stubs).
void __ct__CTagCodeCL(void* self);
void __ct__CTagCodeCP(void* self);
void __ct__CTagCodeWait(void* self);
void __ct__CTagCodeDel(void* self);
void __ct__CTagCodeRuby(void* self);
void __ct__CTagCodeCol(void* self);
void __ct__CTagCodeTrust(void* self);
void __ct__CTagCodeType(void* self);
void __ct__CTagCodePos(void* self);
void __ct__CTagCodeMouth(void* self);
void __ct__CTagCodeLine(void* self);
void __ct__CTagCodeSelect(void* self);
void __ct__CTagCodeSelect2(void* self);
void __ct__CTagCodeAct(void* self);
void __ct__CTagCodeFade(void* self);
void __ct__CTagCodeQuest(void* self);
void __ct__CTagCodeInvisible(void* self);
void __ct__CTagCodeQstStart(void* self);
void __ct__CTagCodePresent(void* self);
void __ct__CTagCodeTailOff(void* self);
void __ct__CTagCodeExchange(void* self);
void __ct__CTagCodeShop(void* self);
void __ct__CTagCodeMakeCrystal(void* self);

// Text-position measurement for the tag-writer position clamp (TagProcCalcPageLayout):
// out = (x, y) computed from the message context + string.
void TagProcMeasureText(f32* out, nw4r::lyt::TextBox* msg, wchar_t* buf);
// Tag-writer position clamp: copy the message into a local buffer, measure
// it, clamp/snap the y position to the fixed step table, and write the
// resulting VEC2 to out->field_4C.
void TagProcCalcPageLayout(void* unused, nw4r::lyt::TextBox* msg, nw4r::lyt::Pane* out);
// Tag-writer helper: max line width + font height of a string (uses the
// TextBox's font height getter and char-width getter).
void TagMeasureTextWidth(f32* out, void* unused,
                                        nw4r::lyt::TextBox* textbox,
                   const wchar_t* str);
// String splitter (code_80135FDC.cpp): split src on delim into outTokens,
// returns the token count.
// BDAT s16-keyed lookup (code_80135FDC.cpp): maps a key into the table pair
// to an s16 value (the Trust tag's name chain).
// Talk-open text setup (TagProcStartMessage's callee): build the display string from
// the message buffer (or the caller's string) and lay out the pane.

// Color-name tag writer: map the uppercased string to a packed RGB value.
u16* TagParseColor(void* unused, u16* out, wchar_t* str);
// Accumulated pane translate (code_80135FDC.cpp).

// TagProcStepMessage's C-ABI imports: flat (or pre-mangled) retail names.
extern "C" cf::CfObjectMove* func_800BBC0C(void* obj);  // talk-source getter (retail r3 = prior call's result)
extern "C" void startAnimSlot(void* w, int a, int b, int c, int d);

void CtrlRemote_SetSharedBit(u32 owner, u32 value);
void UIWin_CreateMenuUpdate(u32 a, u32 b, u32 c, u32 d);
// cf::CfGameManager controller-mode query. Retail name keeps the Fv suffix
// but the call passes -1 in r3 (same convention as CTalkWindow.hpp).
// Local context-walk helpers (defined in CTagProcessor.cpp).
void* TagCtxGetNodeHeader(void* self);
// TagProcCompareIds is declared once in kyoshin/TagProcCompareIds.hpp.
void* TagCtxAdvanceHead(void* self, int a);


void copyVEC2(float* dst, const float* src);
}
void copyTagParam(u8* dst, const u8* src);  // 12-byte tag-param copy
int TagProcStartMessage(void* tagProc, nw4r::lyt::Pane* pane);
const wchar_t* getContextStr(u8* self);
const wchar_t** getContextStrPtr(u8* self);

// C++-linkage imports (retail emits the mangled forms).
void* findObjectById(int id);  // findObjectById__Fi (talk-source index lookup)

// The tag-code singleton instances (retail .sbss:0x80663FE0..0x80664038)
// are real file-local objects defined in CTagProcessor.cpp; no extern
// declarations are needed here.

