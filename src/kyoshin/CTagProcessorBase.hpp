#ifndef KYOSHIN_CTAGPROCESSORBASE_HPP
#define KYOSHIN_CTAGPROCESSORBASE_HPP

// Tag-processor class declarations (kyoshin/CTagProcessor.cpp). Kept lean so
// window/menu units can construct a CTagProcessor without pulling in the
// tag-writer internals declared in CTagProcessor.hpp.

#include <types.h>
#include <nw4r/ut/ut_TagProcessorBase.h>
#include <nw4r/ut/ut_Rect.h>

/* Tag parameter block (12 bytes, retail tag-proc layout). */
struct TagParam {
    u8 field_00;   // +0x00
    u8 field_01;   // +0x01
    u8 field_02;   // +0x02
    u8 field_03;   // +0x03
    u16 field_04;  // +0x04
    u8 field_06;   // +0x06
    u8 field_07;   // +0x07 (unused/padding)
    f32 field_08;  // +0x08

    enum ParamCode {
        TAG_PARAM_CODE_CLEAR = 0,
        TAG_PARAM_CODE_FADE = 1,
        TAG_PARAM_CODE_QUEST = 2,
        TAG_PARAM_CODE_INVISIBLE = 3,
        TAG_PARAM_CODE_PRESENT = 4,
        TAG_PARAM_CODE_EXCHANGE = 5,
        TAG_PARAM_CODE_SHOP = 6,
        TAG_PARAM_CODE_MAKE_CRYSTAL = 7,
        TAG_PARAM_CODE_SELECTOR = 8
    };

    TagParam();
    TagParam(u8 code);
    TagParam(u8 code, u16 value);
    TagParam(u8 code, u8 kind, f32 speed);
    ~TagParam();

    TagParam& operator=(const TagParam& other) {
        field_00 = other.field_00;
        field_01 = other.field_01;
        field_02 = other.field_02;
        field_03 = other.field_03;
        field_04 = other.field_04;
        field_06 = other.field_06;
        field_08 = other.field_08;
        return *this;
    }
};

/* Tag-processor objects (0x858 / 0x840 heap blocks). Layout: vtable pointer
 * at +0x00 (the nw4r TagProcessorBase subobject), then the 0x800-byte message
 * buffer, then state fields. Vtables are emitted in reverse declaration order
 * (SE, CTagProcessor, Base), matching retail .data. */
struct CTagProcessorBase
    : public nw4r::ut::TagProcessorBase<wchar_t> {
    CTagProcessorBase();
    virtual ~CTagProcessorBase();
    virtual Operation Process(u16 ch, nw4r::ut::PrintContext<wchar_t>* pCtx);
    virtual Operation CalcRect(nw4r::ut::Rect* pRect, u16 ch,
                               nw4r::ut::PrintContext<wchar_t>* pCtx);
    // 0x14: message pre-processor (copy the raw message, strip CRLF, consume
    // '<name=value>' tags); returns the buffer.
    virtual u16* Proc(const void* src, u32 flags, f32 a, f32 b);

    // The message from the read position on.
    u16* GetText() { return &mBuf[field_810]; }

    u16 mBuf[0x400];    // +0x04 message buffer (0x800 bytes)
    u32 field_804;      // +0x804 talk-source index (findObjectById arg)
    f32 field_808;      // +0x808 current char scale
    f32 field_80c;      // +0x80c
    u16 field_810;      // +0x810 next-tag write position
    u8  pad_812[2];     // +0x812
    TagParam field_814; // +0x814
};

struct CTagProcessor : public CTagProcessorBase {
    CTagProcessor();
    virtual ~CTagProcessor();

    u16 field_820;       // +0x820 text-done flag
    u8  pad_822[2];      // +0x822
    f32 field_824;       // +0x824 auto-advance speed (negative steps)
    u32 field_828;       // +0x828
    u8  field_82c;       // +0x82c name-display active flag
    u8  pad_82d[3];      // +0x82d
    s32 field_830;       // +0x830 name count
    s32 field_834;       // +0x834 current name index (-1 = none)
    s32 m838[3];         // +0x838 per-name char counts
    s32 field_844;       // +0x844 input hold counter (init 10)
    u32 field_848;       // +0x848 icon 1 id
    u8  field_84c;       // +0x84c icon 1 pending flag
    u8  pad_84d[3];      // +0x84d
    u32 field_850;       // +0x850 icon 2 id
    u8  field_854;       // +0x854 icon 2 pending flag
    u8  pad_855[3];      // +0x855
};

struct CTagProcessorSE : public CTagProcessorBase {
    CTagProcessorSE();
    virtual ~CTagProcessorSE();

    u16 field_820;       // +0x820 text-done flag
    u8  pad_822[2];      // +0x822
    f32 field_824;       // +0x824
    u32 field_828;       // +0x828
    u8  field_82c;       // +0x82c
    u8  pad_82d[3];      // +0x82d
    u32 field_830;       // +0x830
    u8  field_834;       // +0x834
    u8  pad_835[3];      // +0x835
    u32 field_838;       // +0x838
    u8  field_83c;       // +0x83c
    u8  pad_83d[3];      // +0x83d
};

#endif
