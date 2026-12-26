#ifndef KYOSHIN_CTAGPROCESSORBASE_HPP
#define KYOSHIN_CTAGPROCESSORBASE_HPP

// The message processors alone, without the tags of CTagProcessor.hpp.

#include <types.h>
#include <nw4r/ut/ut_TagProcessorBase.h>
#include <nw4r/ut/ut_Rect.h>

namespace nw4r {
namespace lyt {
class Pane;
class TextBox;
struct Size;
}
} // namespace nw4r

/* What the last tag of a message asks for. */
struct TagParam {
    u8 mCode; // +0x00 ParamCode
    u8 mFlags; // +0x01 Flags: which of the next two are set
    u8 mType; // +0x02 a WindowKind
    u8 mPos; // +0x03 place of the window. name-guess
    u16 mValue; // +0x04 quest id or shop id
    u8 mFadeKind; // +0x06 a CMenuFade::Kind. name-guess
    u8 pad_07; // +0x07
    f32 mFadeTime; // +0x08 frames the screen stays away with KIND_OUT_IN. name-guess

    // The talk window of a <TYPE> tag.
    enum WindowKind {
        WINDOW_DEF = 0,
        WINDOW_ANGER = 1,
        WINDOW_SAD = 2,
        WINDOW_THINK = 3
    };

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
    TagParam(u8 code, u8 fadeKind, f32 fadeTime);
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

// Prepares a message with tags and shows it step by step.
struct CTagProcessorBase
    : public nw4r::ut::TagProcessorBase<wchar_t> {
    // What stepMessage and pumpMessage return. name-guess
    enum Result {
        RESULT_GO_ON = -1,
        RESULT_CLOSE = 0,     // <DEL=THIS>: the window closes
        RESULT_CLOSE_ALL = 1, // <DEL=ALL>: every talk window closes (CUIWindowManager::Move)
        RESULT_WAIT = 2,      // a wait or a selection
        RESULT_END = 3,       // the message has ended
        RESULT_NEXT_PAGE = 4  // the page has ended, nextPage shows the one after it
    };

    CTagProcessorBase();
    virtual ~CTagProcessorBase();
    virtual Operation Process(u16 ch, nw4r::ut::PrintContext<wchar_t>* pCtx);
    virtual Operation CalcRect(nw4r::ut::Rect* pRect, u16 ch,
                               nw4r::ut::PrintContext<wchar_t>* pCtx);
    // 0x14: message pre-processor (copy the raw message, strip CRLF, consume
    // '<name=value>' tags); returns the buffer.
    virtual wchar_t* Proc(const wchar_t* src, u32 speakerId, f32 margin, f32 b);

    // The message from the read position on.
    u16* GetText() { return &mBuf[mReadPos]; }

    // Puts the page at the read position (or str when non-null) into the pane and centres it at the lower edge of the
    // screen.
    void layoutEventPage(nw4r::lyt::Pane* pane, const wchar_t* str);

    u16 mBuf[0x400];    // +0x04 message buffer (0x800 bytes)
    u32 mSpeakerId; // +0x804 object id of the speaker. name-guess
    f32 mMargin; // +0x808 name-guess: room on the left and right of the text
    f32 field_80c; // +0x80c Proc's last argument
    u16 mReadPos; // +0x810 next character of mBuf. name-guess
    u8  pad_812[2];     // +0x812
    TagParam mParam; // +0x814
};

struct CTagProcessor : public CTagProcessorBase {
    CTagProcessor();
    virtual ~CTagProcessor();

    int stepMessage(nw4r::lyt::TextBox* textBox, nw4r::lyt::TextBox* window, nw4r::lyt::TextBox* name);
    // Shows the message until it waits, the page ends or the message ends.
    int pumpMessage(nw4r::lyt::TextBox* textBox, nw4r::lyt::TextBox* window, nw4r::lyt::TextBox* name);
    // Page layout for the talk window: lay out the message (or text) into the
    // three text boxes.
    void renderPage(nw4r::lyt::TextBox* textBox, nw4r::lyt::TextBox* window, nw4r::lyt::TextBox* namePlate, const wchar_t* text);
    // Max line width and font height of a string.
    nw4r::lyt::Size measureText(nw4r::lyt::TextBox* textBox, const wchar_t* str);
    void calcPageLayout(nw4r::lyt::TextBox* msg, nw4r::lyt::Pane* out);
    void nextPage(nw4r::lyt::Pane* textBox, nw4r::lyt::Pane* window, nw4r::lyt::Pane* namePlate);
    static u16* writeColorTag(u16* out, u8 r, u8 g, u8 b, u8 a); // name-guess: removed by the linker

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
    // The same for CSimpleEveTalkWin, the messages of an event.
    int pumpMessage(nw4r::lyt::TextBox* textBox);
    void nextPage(nw4r::lyt::Pane* pane);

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
