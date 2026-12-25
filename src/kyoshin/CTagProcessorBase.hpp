#ifndef KYOSHIN_CTAGPROCESSORBASE_HPP
#define KYOSHIN_CTAGPROCESSORBASE_HPP

// Tag-processor class declarations (kyoshin/CTagProcessor.cpp). Kept lean so
// window/menu units can construct a CTagProcessor without pulling in the
// tag-writer internals declared in CTagProcessor.hpp.

#include <types.h>
#include <nw4r/ut/ut_TagProcessorBase.h>
#include <nw4r/ut/ut_Rect.h>

/* What the last tag of a message asks for. */
struct TagParam {
    u8 mCode; // +0x00 ParamCode
    u8 mFlags; // +0x01 Flags: which of the next two are set
    u8 mType; // +0x02 kind of the window. name-guess
    u8 mPos; // +0x03 place of the window. name-guess
    u16 mValue; // +0x04 quest id or shop id
    u8 mFadeKind; // +0x06 fade out or in. name-guess
    u8 pad_07; // +0x07
    f32 mFadeTime; // +0x08 name-guess
    // mFlags. name-guess
    enum Flags {
        TAG_PARAM_FLAG_TAIL_OFF = 1,
        TAG_PARAM_FLAG_POS = 2,
        TAG_PARAM_FLAG_TYPE = 4
    };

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
        mCode = other.mCode;
        mFlags = other.mFlags;
        mType = other.mType;
        mPos = other.mPos;
        mValue = other.mValue;
        mFadeKind = other.mFadeKind;
        mFadeTime = other.mFadeTime;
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
    virtual wchar_t* Proc(const wchar_t* src, u32 flags, f32 a, f32 b);

    // The message from the read position on.
    u16* GetText() { return &mBuf[mReadPos]; }

    // Talk-open text setup: build the display string from the message buffer (or
    // str when non-null) and lay out the pane.
    void buildOpenText(nw4r::lyt::Pane* pane, const wchar_t* str);

    u16 mBuf[0x400];    // +0x04 message buffer (0x800 bytes)
    u32 mSpeakerId; // +0x804 object id of the speaker. name-guess
    f32 field_808; // +0x808 Proc's third argument
    f32 field_80c; // +0x80c Proc's last argument
    u16 mReadPos; // +0x810 next character of mBuf. name-guess
    u8  pad_812[2];     // +0x812
    TagParam mParam; // +0x814
};

struct CTagProcessor : public CTagProcessorBase {
    CTagProcessor();
    virtual ~CTagProcessor();

    int stepMessage(nw4r::lyt::TextBox* textBox, nw4r::lyt::TextBox* window, nw4r::lyt::TextBox* name);
    // Talk-window message pump: run TagProcStepMessage until it reports a page or
    // section end (<= 4); 3 when the message is exhausted.
    int pumpMessage(nw4r::lyt::TextBox* textBox, nw4r::lyt::TextBox* window, nw4r::lyt::TextBox* name);
    // Page layout for the talk window: lay out the message (or text) into the
    // three text boxes.
    void renderPage(nw4r::lyt::TextBox* a, nw4r::lyt::TextBox* b, nw4r::lyt::TextBox* c, const wchar_t* text);
    // Window position clamp: measure the text box string, snap the height to the
    // fixed step table and write the resulting VEC2 to out.
    void calcPageLayout(nw4r::lyt::TextBox* msg, nw4r::lyt::Pane* out);
    void resetPage(nw4r::lyt::Pane* a, nw4r::lyt::Pane* b, nw4r::lyt::Pane* c);

    u16 mShownCount; // +0x820 position in the text box. name-guess
    u8  pad_822[2];      // +0x822
    f32 mWaitTimer; // +0x824 frames spent at a wait tag. name-guess
    u32 mSelectResult; // +0x828 the chosen answer, counted from 1; 0 none. name-guess
    u8 mSelectActive; // +0x82c a choice is open. name-guess
    u8  pad_82d[3];      // +0x82d
    s32 mSelectCount; // +0x830 number of answers. name-guess
    s32 mSelectCursor; // +0x834 answer under the cursor, -1 none. name-guess
    s32 mSelectLengths[3]; // +0x838 characters of each answer. name-guess
    s32 mSelectInputTimer; // +0x844 frames since the choice opened or the cursor moved. name-guess
    u32 mNextAnim1; // +0x848 animation id for the speaker. name-guess
    u8 mNextAnim1Pending; // +0x84c name-guess
    u8  pad_84d[3];      // +0x84d
    u32 mNextAnim2; // +0x850 animation id for the speaker. name-guess
    u8 mNextAnim2Pending; // +0x854 name-guess
    u8  pad_855[3];      // +0x855
};

struct CTagProcessorSE : public CTagProcessorBase {
    CTagProcessorSE();
    virtual ~CTagProcessorSE();

    int stepMessage(nw4r::lyt::TextBox* textBox);
    // Sound-effect variant (CSimpleEveTalkWin): pump / step / page start.
    int pumpMessage(nw4r::lyt::TextBox* textBox);
    int startMessage(nw4r::lyt::Pane* pane);

    u16 mShownCount; // +0x820 position in the text box. name-guess
    u8  pad_822[2];      // +0x822
    f32 mWaitTimer; // +0x824 frames spent at a wait tag. name-guess
    u32 mNextAnim1; // +0x828 name-guess
    u8 mNextAnim1Pending; // +0x82c name-guess
    u8  pad_82d[3];      // +0x82d
    u32 mNextAnim2; // +0x830 name-guess
    u8 mNextAnim2Pending; // +0x834 name-guess
    u8  pad_835[3];      // +0x835
    u32 mNextAnim3; // +0x838 name-guess
    u8 mNextAnim3Pending; // +0x83c name-guess
    u8  pad_83d[3];      // +0x83d
};

#endif
