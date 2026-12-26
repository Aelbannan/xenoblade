#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"

#include "kyoshin/CTagProcessor.hpp"
#include "kyoshin/menu/CMenuFade.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"

#include <wchar.h>  // wcstol

namespace {

// The character that stands for a tag in the prepared message. name-guess
enum TagCode {
    TAG_NONE = 0, // the tag leaves nothing in the message
    TAG_RUBY = 1,
    TAG_COLOR = 2,
    TAG_PAGE = 3,
    TAG_DEL = 4,
    TAG_WAIT = 5,
    TAG_SELECT = 6,
    TAG_SELECT2 = 7,
    TAG_ACT = 8,
    TAG_JAW = 9,
    TAG_TRUST = 11,
    TAG_LINE = 13
};

// Whose affinity a TRUST tag changes. name-guess
enum TrustKind {
    TRUST_TOWN = 1, // P: the party with a town, flag FLAG_POPULAR + target
    TRUST_PARTY = 2 // F: two members of the party, flag FLAG_PC_RELATE + 1 + target
};

}  // namespace

// The linker removed this function from the game; its body and its name are a guess. Evidence: the destructor of
// ut::Color stands before those of the tag classes in all three versions, so a function here made a color. It did not
// copy one: the assignment operator first comes out after stepMessage.
// Writes the code of a <COL> tag for a color given by its parts, in the form of CTagCodeCol::writeTag.
u16* CTagProcessor::writeColorTag(u16* out, u8 r, u8 g, u8 b, u8 a) {
    nw4r::ut::Color color(r, g, b, a);
    u32 v = color.ToU32();
    out[0] = TAG_COLOR;
    out[1] = v >> 16;
    out[2] = v;
    return out + 3;
}

// One class for every tag a message can hold. They stand in the order of the tag table; Process and CalcRect are the
// defaults except for Col, Ruby and Line, and writeTag (a guessed name) writes the tag into the message. The members
// stay inline: the original emits them after all other functions of the file.
namespace {

class __declspec(novtable) ITagCode {
public:
    typedef nw4r::ut::TagProcessorBase<wchar_t>::Operation Operation;

    virtual ~ITagCode();
    virtual Operation Process(u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx);
    virtual Operation CalcRect(nw4r::ut::Rect* rect, u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx);
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm) = 0;
};

class CTagCodeCL : public ITagCode {
public:
    CTagCodeCL() {}
    virtual ~CTagCodeCL();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeCP : public ITagCode {
public:
    CTagCodeCP() {}
    virtual ~CTagCodeCP();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeWait : public ITagCode {
public:
    CTagCodeWait() {}
    virtual ~CTagCodeWait();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeDel : public ITagCode {
public:
    CTagCodeDel() {}
    virtual ~CTagCodeDel();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeRuby : public ITagCode {
public:
    CTagCodeRuby() {}
    virtual ~CTagCodeRuby();
    virtual Operation Process(u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx);
    virtual Operation CalcRect(nw4r::ut::Rect* rect, u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx);
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeCol : public ITagCode {
public:
    CTagCodeCol() {}
    virtual ~CTagCodeCol();
    virtual Operation Process(u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx);
    virtual Operation CalcRect(nw4r::ut::Rect* rect, u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx);
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeTrust : public ITagCode {
public:
    CTagCodeTrust() {}
    virtual ~CTagCodeTrust();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeType : public ITagCode {
public:
    CTagCodeType() {}
    virtual ~CTagCodeType();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodePos : public ITagCode {
public:
    CTagCodePos() {}
    virtual ~CTagCodePos();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeMouth : public ITagCode {
public:
    CTagCodeMouth() {}
    virtual ~CTagCodeMouth();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeLine : public ITagCode {
public:
    CTagCodeLine() {}
    virtual ~CTagCodeLine();
    virtual Operation Process(u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx);
    virtual Operation CalcRect(nw4r::ut::Rect* rect, u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx);
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeSelect : public ITagCode {
public:
    CTagCodeSelect() {}
    virtual ~CTagCodeSelect();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeSelect2 : public ITagCode {
public:
    CTagCodeSelect2() {}
    virtual ~CTagCodeSelect2();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeAct : public ITagCode {
public:
    CTagCodeAct() {}
    virtual ~CTagCodeAct();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeFade : public ITagCode {
public:
    CTagCodeFade() {}
    virtual ~CTagCodeFade();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeQuest : public ITagCode {
public:
    CTagCodeQuest() {}
    virtual ~CTagCodeQuest();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeInvisible : public ITagCode {
public:
    CTagCodeInvisible() {}
    virtual ~CTagCodeInvisible();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeQstStart : public ITagCode {
public:
    CTagCodeQstStart() {}
    virtual ~CTagCodeQstStart();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodePresent : public ITagCode {
public:
    CTagCodePresent() {}
    virtual ~CTagCodePresent();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeTailOff : public ITagCode {
public:
    CTagCodeTailOff() {}
    virtual ~CTagCodeTailOff();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeExchange : public ITagCode {
public:
    CTagCodeExchange() {}
    virtual ~CTagCodeExchange();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeShop : public ITagCode {
public:
    CTagCodeShop() {}
    virtual ~CTagCodeShop();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

class CTagCodeMakeCrystal : public ITagCode {
public:
    CTagCodeMakeCrystal() {}
    virtual ~CTagCodeMakeCrystal();
    virtual wchar_t* writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm);
};

ITagCode::~ITagCode() {}
CTagCodeCL::~CTagCodeCL() {}
CTagCodeCP::~CTagCodeCP() {}
CTagCodeWait::~CTagCodeWait() {}
CTagCodeDel::~CTagCodeDel() {}
CTagCodeRuby::~CTagCodeRuby() {}
CTagCodeCol::~CTagCodeCol() {}
CTagCodeTrust::~CTagCodeTrust() {}
CTagCodeType::~CTagCodeType() {}
CTagCodePos::~CTagCodePos() {}
CTagCodeMouth::~CTagCodeMouth() {}
CTagCodeLine::~CTagCodeLine() {}
CTagCodeSelect::~CTagCodeSelect() {}
CTagCodeSelect2::~CTagCodeSelect2() {}
CTagCodeAct::~CTagCodeAct() {}
CTagCodeFade::~CTagCodeFade() {}
CTagCodeQuest::~CTagCodeQuest() {}
CTagCodeInvisible::~CTagCodeInvisible() {}
CTagCodeQstStart::~CTagCodeQstStart() {}
CTagCodePresent::~CTagCodePresent() {}
CTagCodeTailOff::~CTagCodeTailOff() {}
CTagCodeExchange::~CTagCodeExchange() {}
CTagCodeShop::~CTagCodeShop() {}
CTagCodeMakeCrystal::~CTagCodeMakeCrystal() {}

CTagCodeCL s_CL;
CTagCodeCP s_CP;
CTagCodeWait s_Wait;
CTagCodeDel s_Del;
CTagCodeRuby s_Ruby;
CTagCodeCol s_Col;
CTagCodeTrust s_Trust;
CTagCodeType s_Type;
CTagCodePos s_Pos;
CTagCodeMouth s_Mouth;
CTagCodeLine s_Line;
CTagCodeSelect s_Select;
CTagCodeSelect2 s_Select2;
CTagCodeAct s_Act;
CTagCodeFade s_Fade;
CTagCodeQuest s_Quest;
CTagCodeInvisible s_Invisible;
CTagCodeQstStart s_QstStart;
CTagCodePresent s_Present;
CTagCodeTailOff s_TailOff;
CTagCodeExchange s_Exchange;
CTagCodeShop s_Shop;
CTagCodeMakeCrystal s_MakeCrystal;

// <ACT=name:name:name>: up to three animations of the speaker, by name. 0xFF where a name is missing.
inline wchar_t* CTagCodeAct::writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm) {
    wchar_t* tokens[16];
    int count = SplitWStringTrim(argText, L':', tokens);
    int ids[55] = {
        1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
        12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
        23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33,
        34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44,
        45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55
    };
    const wchar_t* names[56] = {
        L"DEF", L"TALK1", L"EVT1", L"EVT2", L"EVT3", L"EVT4",
        L"EVT5", L"EVT6", L"EVT7", L"EVT8", L"EVT_EXT1", L"EVT_EXT2",
        L"EVT_EXT3", L"EVT_EXT4", L"EVT_EXT5", L"EVT_EXT6", L"EVT_EXT7", L"EVT_EXT8",
        L"EVT_EXT9", L"EVT_EXT10", L"EVT_EXT11", L"EVT_EXT12", L"EVT_EXT13", L"EVT_EXT14",
        L"EVT_EXT15", L"EVT_EXT16", L"EVT_EXT17", L"EVT_EXT18", L"EVT_EXT19", L"EVT_EXT20",
        L"EVT_EXT21", L"EVT_EXT22", L"EVT_EXT23", L"EVT_EXT24", L"EVT_EXT25", L"EVT_EXT26",
        L"EVT_EXT27", L"EVT_EXT28", L"EVT_EXT29", L"EVT_EXT30", L"EVT_EXT31", L"EVT_EXT32",
        L"EVT_EXT33", L"EVT_EXT34", L"EVT_EXT35", L"EVT_EXT36", L"EVT_EXT37", L"EVT_EXT38",
        L"EVT_EXT39", L"EVT_EXT40", L"EVT_EXT41", L"EVT_EXT42", L"EVT_EXT43", L"EVT_EXT44",
        L"EVT_EXT45",
        nullptr
    };
    s16 out[3] = { 0xff, 0xff, 0xff };
    for (int i = 0; i < count; i++) {
        WcsToUpperInPlace(tokens[i]);
        for (int j = 0; j < 0x40; j++) {
            if (names[j] == nullptr)
                break;
            if (wcscmp(tokens[i], names[j]) == 0) {
                out[i] = ids[j];
                break;
            }
        }
    }
    buf[0] = TAG_ACT;
    buf[1] = ((u8)out[0] << 8) | (u8)out[1];
    buf[2] = ((u8)out[2] << 8) | 0xff;
    return buf + 3;
}

struct TagTableEntry {
    u16 tag;              // +0x00 TagCode
    const wchar_t* name;  // +0x04 tag name (<NAME=value>); null terminates
    ITagCode* obj;
};

TagTableEntry s_tagTable[] = {
    { TAG_NONE, L"N", &s_CL },
    { TAG_PAGE, L"P", &s_CP },
    { TAG_WAIT, L"WAIT", &s_Wait },
    { TAG_DEL, L"DEL", &s_Del },
    { TAG_RUBY, L"RUBY", &s_Ruby },
    { TAG_COLOR, L"COL", &s_Col },
    { TAG_COLOR, L"C", &s_Col },
    { TAG_TRUST, L"TRUST", &s_Trust },
    { TAG_NONE, L"TYPE", &s_Type },
    { TAG_NONE, L"POS", &s_Pos },
    { TAG_JAW, L"JAW", &s_Mouth },
    { TAG_LINE, L"LINE", &s_Line },
    { TAG_SELECT, L"SEL", &s_Select },
    { TAG_SELECT2, L"SEL2", &s_Select2 },
    { TAG_ACT, L"ACT", &s_Act },
    { TAG_NONE, L"FADE", &s_Fade },
    { TAG_NONE, L"QST", &s_Quest },
    { TAG_NONE, L"INV", &s_Invisible },
    { TAG_NONE, L"QST_START", &s_QstStart },
    { TAG_NONE, L"PRESENT", &s_Present },
    { TAG_NONE, L"TAIL_OFF", &s_TailOff },
    { TAG_NONE, L"EX", &s_Exchange },
    { TAG_NONE, L"SHP", &s_Shop },
    { TAG_NONE, L"CRYSTAL", &s_MakeCrystal },
    { 0, nullptr, nullptr }
};
}  // namespace

TagParam::TagParam() {
    mCode = TAG_PARAM_CODE_CLEAR;
    mFlags = 0;
    mType = 0;
    mPos = 0;
    mValue = 0;
    mFadeKind = 0;
    mFadeTime = 0.0f;
}

TagParam::TagParam(u8 code, u8 fadeKind, f32 fadeTime) {
    mCode = code;
    mFlags = 0;
    mType = 0;
    mPos = 0;
    mValue = 0;
    mFadeKind = fadeKind;
    mFadeTime = fadeTime;
}

TagParam::TagParam(u8 code, u16 value) {
    mCode = code;
    mFlags = 0;
    mType = 0;
    mPos = 0;
    mValue = value;
    mFadeKind = 0;
    mFadeTime = 0.0f;
}

TagParam::TagParam(u8 code) {
    mCode = code;
    mFlags = 0;
    mType = 0;
    mPos = 0;
    mValue = 0;
    mFadeKind = 0;
    mFadeTime = 0.0f;
}

TagParam::~TagParam() {}

// The members have to be set here: placement new would add a null test.
CTagProcessorBase::CTagProcessorBase()
    : mSpeakerId(0), mMargin(0.0f), field_80c(0.0f), mReadPos(0) {
    memset(mBuf, 0, sizeof(mBuf));
    mParam = TagParam();
}

// Not inline: the derived destructors call it.
CTagProcessorBase::~CTagProcessorBase() {}

// Hands a tag of the message to its class; other characters go to the base class.
nw4r::ut::TagProcessorBase<wchar_t>::Operation CTagProcessorBase::Process(
    u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx) {
    for (int i = 0;; i++) {
        const TagTableEntry* e = &s_tagTable[i];
        if (e->name == nullptr) {
            return TagProcessorBase<wchar_t>::Process(tag, ctx);
        }
        if (tag == e->tag) {
            return e->obj->Process(tag, ctx);
        }
    }
}

nw4r::ut::TagProcessorBase<wchar_t>::Operation ITagCode::Process(u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx) { return nw4r::ut::TagProcessorBase<wchar_t>::OPERATION_DEFAULT; }

// Hands a tag of the message to its class for measuring; other characters go to the base class.
nw4r::ut::TagProcessorBase<wchar_t>::Operation CTagProcessorBase::CalcRect(
    nw4r::ut::Rect* rect, u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx) {
    for (int i = 0;; i++) {
        const TagTableEntry* e = &s_tagTable[i];
        if (e->name == nullptr) {
            return TagProcessorBase<wchar_t>::CalcRect(rect, tag, ctx);
        }
        if (tag == e->tag) {
            return e->obj->CalcRect(rect, tag, ctx);
        }
    }
}

nw4r::ut::TagProcessorBase<wchar_t>::Operation ITagCode::CalcRect(nw4r::ut::Rect* rect, u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx) { return nw4r::ut::TagProcessorBase<wchar_t>::OPERATION_DEFAULT; }

// Prepares a message: drops the line break at its start and replaces every <name=value> by the short form that its
// class writes. Unknown tags are dropped. Returns the buffer.
wchar_t* CTagProcessorBase::Proc(const wchar_t* src, u32 speakerId, f32 margin, f32 b) {
    wchar_t bigbuf[0x400];
    wchar_t scratchA[0x80];
    wchar_t* tokens[16];
    memcpy(mBuf, src, 0x800);
    mSpeakerId = speakerId;
    wchar_t* p = (wchar_t*)mBuf;
    mMargin = margin;
    field_80c = b;
    mReadPos = 0;
    while (*p != 0) {
        int count = 0;
        memset(bigbuf, 0, sizeof(bigbuf));
        memset(scratchA, 0, sizeof(scratchA));
        if (p[0] == L'\r' && p[1] == L'\n') {
            wcscpy(bigbuf, p + 2);
            wcscpy(p, bigbuf);
            continue;
        }
        if (p[0] == L'<') {
            for (; p[count + 1] != L'>' && p[count + 1] != 0; count++) {
                scratchA[count] = p[count + 1];
            }
            SplitWStringTrim(scratchA, L'=', tokens);
            WcsToUpperInPlace(tokens[0]);
            wcscpy(bigbuf, p + 1 + (count + 1));
            for (const TagTableEntry* e = s_tagTable; e->name != nullptr; e++) {
                if (wcscmp(tokens[0], e->name) == 0) {
                    p = e->obj->writeTag(p, tokens[1], &mParam);
                    break;
                }
            }
            wcscpy(p, bigbuf);
            p--;
        }
        p++;
    }
    return (wchar_t*)mBuf;
}

// Measures a message: the widest line and the number of lines. Control codes
// are skipped with their operands; <1 skip,count> counts its base characters
// and <6/7 count,...> each of its lines.
nw4r::lyt::Size TagProcMeasureText(nw4r::lyt::TextBox* msg, wchar_t* buf) {
    int vals[16];
    const nw4r::ut::Font* font = msg->GetFont();
    f32 width;
    f32 max;
    f32 lineCount = 1.0f;
    width = 0.0f;
    max = 0.0f;
    int i = 0;
    for (;;) {
        u16 ch = buf[i];
        if (ch == 0) {
            if (width > max)
                max = width;
            break;
        }
        if (ch == L'\n') {
            lineCount += 1.0f;
            if (width > max)
                max = width;
            width = 0.0f;
        } else {
        // The tags in their short form: ruby counts only its base text, the selections have one line for each answer, the
        // others are skipped.
        switch (ch) {
        case TAG_RUBY: {
            // <1 skip,cnt>: advance past `skip` chars, then accumulate the
            // width of the following `cnt` chars.
            u16 v = buf[i + 1];
            u8 skip = (v >> 8) & 0xFF;
            u8 cnt = v;
            i += 2;
            i += skip;
            for (int j = 0; j < cnt; j++) {
                width += font->GetCharWidth(buf[i + j]) + msg->GetCharSpace();
            }
            i += cnt;
            i--;
            break;
        }
        case TAG_COLOR:
            i += 2;
            break;
        case TAG_PAGE:
            break;
        case TAG_DEL:
            i += 1;
            break;
        case TAG_WAIT:
            i += 1;
            break;
        case TAG_SELECT:
        case TAG_SELECT2: {
            // <6/7 cnt,...>: each following char carries a per-char count in
            // its high/low byte; for each of `cnt` rows accumulate the width
            // of that many chars and step the line between rows.
            u32 next = i + 1;
            u16 v = buf[next];
            int cnt = v & 0xFF;
            int pairs = cnt;
            if (v & 1)
                pairs = cnt + 1;
            pairs /= 2;
            i += 2;
            for (int j = 0; j < pairs; j++) {
                vals[2 * j] = (buf[i + j] >> 8) & 0xFF;
                vals[2 * j + 1] = buf[i + j] & 0xFF;
            }
            i += pairs;
            for (int row = 0; row < cnt; row++) {
                for (int k = 0; k < vals[row]; k++) {
                    width += font->GetCharWidth(buf[i + k]) + msg->GetCharSpace();
                }
                if (row < cnt - 1) {
                    lineCount += 1.0f;
                    if (width > max)
                        max = width;
                    width = 0.0f;
                }
                i += vals[row];
            }
            i--;
        }
            /* fallthrough */
        case TAG_ACT:
            i += 1;
            break;
        case TAG_JAW:
            i += 1;
            break;
        case TAG_TRUST:
            i += 5;
            break;
        case TAG_LINE: {
            // A line counts as two characters 0x2500.
            width += 2.0f * (font->GetCharWidth(0x2500) + msg->GetCharSpace());
            break;
        }
        default: {
            width += font->GetCharWidth(ch) + msg->GetCharSpace();
            break;
        }
        }
        }
        i++;
    }
    return nw4r::lyt::Size(max, lineCount);
}

CTagProcessor::CTagProcessor() {
    mShownCount = 0;
    mWaitTimer = 0.0f;
    mSelectResult = 0;
    mSelectActive = 0;
    mSelectCount = 0;
    mSelectCursor = -1;
    mSelectInputTimer = 10;
    mNextAnim1 = 0;
    mNextAnim1Pending = 0;
    mNextAnim2 = 0;
    mNextAnim2Pending = 0;
    memset(mSelectLengths, 0, sizeof(mSelectLengths));
}

// Empty; the base destructor does the work.
CTagProcessor::~CTagProcessor() {}

// Handles the next character or tag of the message and returns a Result. A selection tag first builds one text box per
// line and then reads the pad.
int CTagProcessor::stepMessage(nw4r::lyt::TextBox* textBox,
                       nw4r::lyt::TextBox* window, nw4r::lyt::TextBox* name) {
    wchar_t text[0x100];
    cf::CfObjectMove* speaker;
    cf::CfObjectMove* player;

    wchar_t code = GetText()[0];
    if (code == 0) {
        return RESULT_END;
    }

    text[0] = 0;
    CScnItemModelNw4r* model = nullptr;
    speaker = getMoveObject(findObjectById(mSpeakerId));
    if (speaker != nullptr) {
        model = speaker->mModel;
    }
    player = getMoveObject(cf::CfGameManager::getPlayer(0));

    for (int i = 0;; i++) {
        const TagTableEntry* entry = &s_tagTable[i];
        if (entry->name == nullptr) {
            // An ordinary character.
            u16 out = 0;
            text[out++] = code;
            text[out] = 0;
            mReadPos++;
            textBox->SetString(text, mShownCount);
            mShownCount++;
            break;
        }
        if (code == entry->tag) {
            switch (entry->tag) {
            case TAG_PAGE:
                return RESULT_NEXT_PAGE;

            case TAG_WAIT: {
                // <5 frames>: wait. -1 waits for the confirm button.
                s16 frames = GetText()[1];
                if (frames == -1) {
                    if (mWaitTimer < 3.0f) {
                        mWaitTimer += 1.0f;
                    } else {
                        CPad* pad = cf::CfGameManager::getCurrentPad();
                        bool pressed;
                        if (cf::CfGameManager::isClassicController(-1)) {
                            pressed = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CLASSIC_A |
                                    PAD_INPUT_FLAG_CLASSIC_B)) != 0;
                        } else {
                            pressed = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CORE_A | PAD_INPUT_FLAG_CORE_B)) != 0;
                        }
                        if (pressed) {
                            mWaitTimer = 0.0f;
                            mReadPos += 2;
                            mShownCount += 2;
                        }
                    }
                } else if (mWaitTimer < frames) {
                    if (mWaitTimer < 1.0f && model != nullptr) {
                        model->setTalking(0, 0);
                    }
                    mWaitTimer += 1.0f;
                } else {
                    if (model != nullptr) {
                        model->setTalking(1, 0);
                    }
                    mWaitTimer = 0.0f;
                    mReadPos += 2;
                    mShownCount += 2;
                }
                return RESULT_WAIT;
            }

            case TAG_DEL: {
                // <4 v>: closes the window; -1 (ALL) is RESULT_CLOSE_ALL, everything else RESULT_CLOSE.
                s16 v = GetText()[1];
                mReadPos += 2;
                mShownCount = 0;
                return v == -1;
            }

            case TAG_RUBY: {
                // <1 ruby|base, characters...>: ruby text.
                u16 out = 0;
                text[out++] = code;
                u16 counts = GetText()[1];
                text[out++] = counts;
                int ruby = (counts >> 8) & 0xFF;
                int base = counts & 0xFF;
                for (int j = 0; j < ruby + base; j++) {
                    text[out++] = GetText()[2 + j];
                }
                text[out] = 0;
                int length = 2 + ruby + base;
                mReadPos += length;
                textBox->SetString(text, mShownCount);
                mShownCount += length;
                return RESULT_GO_ON;
            }

            case TAG_COLOR: {
                // <2 hi lo>: text colour.
                u16 out = 0;
                text[out++] = code;
                text[out++] = GetText()[1];
                text[out++] = GetText()[2];
                text[out] = 0;
                mReadPos += 3;
                textBox->SetString(text, mShownCount);
                mShownCount += 3;
                return RESULT_GO_ON;
            }

            case TAG_TRUST: {
                // <11 kind|.., target, amount, flag, value>: affinity change, with a town (TRUST_TOWN) or between two
                // members of the party (TRUST_PARTY). That with a town changes only while the affinity between two
                // people, FLAG_RELATE + flag, differs from value.
                int total;
                int id;
                int gain;
                s16 kindWord = GetText()[1];
                s16 target = GetText()[2];
                s16 amount = GetText()[3];
                s16 flag = GetText()[4];
                s16 value = GetText()[5];
                s8 kind = kindWord >> 8;
                s16 shown = 0;
                if (isQuestAffinity()) {
                    if (isQuestAffinityRefused()) {
                        if (amount < 0) {
                            amount = getQuestAffinityGain() * -1;
                            shown = getQuestAffinityShown() * -1;
                            endQuestAffinity();
                        }
                    } else {
                        total = getGameFlag(target + (FLAG_PC_RELATE + 1));
                        total += amount;
                        if (total < 0) {
                            total = 0;
                        }
                        if (total > 5000) {
                            gain = amount - (total - 5000);
                            if (gain < 0) {
                                gain = 0;
                            }
                        } else {
                            gain = amount;
                        }
                        u32 questGain = getQuestAffinityGain();
                        questGain += gain;
                        u32 questShown = getQuestAffinityShown();
                        questShown += amount;
                        setQuestAffinity(questGain, questShown);
                    }
                }
                bool skip = false;
                switch (kind) {
                case TRUST_TOWN:
                    if (value != getGameFlag(flag + FLAG_RELATE)) {
                        id = target + FLAG_POPULAR;
                        total = getGameFlag(id);
                        total += amount;
                        if (total < 0) {
                            total = 0;
                        }
                        if (total > 10000) {
                            total = 10000;
                        }
                        setGameFlag(id, total);
                    } else {
                        skip = true;
                    }
                    break;
                case TRUST_PARTY: {
                    id = target + (FLAG_PC_RELATE + 1);
                    total = getGameFlag(id);
                    total += amount;
                    if (total < 0) {
                        total = 0;
                    }
                    if (total > 5000) {
                        shown = amount;
                        amount -= total - 5000;
                        if (amount < 0) {
                            amount = 0;
                        }
                        total = 5000;
                    }
                    setGameFlag(id, total);
                    break;
                }
                }
                if (shown != 0) {
                    amount = shown;
                }
                if (amount == 0) {
                    skip = true;
                }
                if (!skip) {
                    u32 effect = 0;
                    if (amount > 0) {
                        effect = kind == TRUST_TOWN ? 0xC6 : 0xAC;
                        playUISound(0x34);
                    } else if (amount < 0) {
                        effect = kind == TRUST_TOWN ? 0xC8 : 0xAE;
                        playUISound(0x36);
                    }
                    if (speaker != nullptr) {
                        CTaskGameEff::createCasterEffect(effect, speaker);
                    }
                    if (player != nullptr) {
                        CTaskGameEff::createCasterEffect(effect, player);
                    }
                    switch (kind) {
                    case TRUST_TOWN:
                        if (player != nullptr) {
                            CUIWindowManager::createMenuUpdate(CUIWindowManager::NOTICE_TOWN_AFFINITY, player->mDataIndex, target, amount);
                        }
                        break;
                    case TRUST_PARTY:
                        CUIWindowManager::createMenuUpdate(CUIWindowManager::NOTICE_PARTY_AFFINITY, 0, target + 1, amount);
                        break;
                    }
                }
                mReadPos += 6;
                mShownCount += 6;
                return RESULT_GO_ON;
            }

            case TAG_JAW: {
                // <9 v>: mouth animation, 0 starts it and -1 stops it.
                s16 v = GetText()[1];
                if (model != nullptr) {
                    if (v == 0) {
                        model->setTalking(1, 0);
                    } else if (v == -1) {
                        model->setTalking(0, 0);
                    }
                }
                mReadPos += 2;
                mShownCount += 2;
                return RESULT_GO_ON;
            }

            case TAG_LINE: {
                u16 out = 0;
                text[out++] = code;
                text[out] = 0;
                mReadPos++;
                textBox->SetString(text, mShownCount);
                mShownCount++;
                return RESULT_GO_ON;
            }

            case TAG_SELECT:
            case TAG_SELECT2: {
                // <6/7 count, lengths..., names...>: selection. The first step
                // builds the lines, later ones read the pad.
                if (mSelectActive == 0) {
                    u16 header = GetText()[1];
                    u8 count = header & 0xFF;
                    mSelectCount = count;
                    if (header & 1) {
                        count++;
                    }
                    count /= 2;
                    memset(mSelectLengths, 0, sizeof(mSelectLengths));
                    for (int i = 0; i < count; i++) {
                        mSelectLengths[i * 2] = (GetText()[2 + i] >> 8) & 0xFF;
                        mSelectLengths[i * 2 + 1] = GetText()[2 + i] & 0xFF;
                    }
                    wchar_t lines[3][0x20];
                    memset(lines, 0, sizeof(lines));
                    int pos = 0;
                    for (int i = 0; i < mSelectCount; i++) {
                        wcscpy(lines[i], (const wchar_t*)(GetText() + count + pos + 2));
                        pos += mSelectLengths[i];
                        lines[i][mSelectLengths[i]] = 0;
                    }
                    wchar_t page[0x400];
                    page[0] = 0;
                    int start = 0;
                    for (int i = 0; i < mSelectCount; i++) {
                        wcscpy(&page[start], lines[i]);
                        start += mSelectLengths[i];
                        if (i < mSelectCount - 1) {
                            page[start++] = L'\n';
                        }
                    }
                    page[start] = 0;
                    textBox->FreeStringBuffer();
                    textBox->AllocStringBuffer(0x40);
                    renderPage(textBox, window, name, page);

                    nw4r::lyt::Pane::PaneList& panes = textBox->GetParent()->GetChildList();
                    nw4r::lyt::Pane::PaneList::Iterator it = panes.GetBeginIter();
                    for (; it != panes.GetEndIter(); ++it) {
                        if (strcmp(it->GetName(), textBox->GetName()) == 0) {
                            break;
                        }
                    }
                    it++;
                    for (int i = 0; it != panes.GetEndIter() && i < mSelectCount; ++it, i++) {
                        nw4r::lyt::Pane* parent = textBox->GetParent();
                        nw4r::lyt::TextBox* line = static_cast<nw4r::lyt::TextBox*>(
                            parent->FindPaneByName(it->GetName(), true));
                        line->SetSize(textBox->GetSize());
                        line->FreeStringBuffer();
                        line->AllocStringBuffer(0x20);
                        line->SetString(lines[i], 0);
                        line->SetTextColor(nw4r::ut::Color(0x5A5A5AFF), nw4r::ut::Color(0x5A5A5AFF));
                    }
                    mSelectResult = 0;
                    mSelectActive = 1;
                    mSelectInputTimer = 10;
                    if (entry->tag == TAG_SELECT2) {
                        mSelectInputTimer = 0;
                        mSelectCursor = mSelectCount - 1;
                        nw4r::lyt::Pane::PaneList& panes = textBox->GetParent()->GetChildList();
                        nw4r::lyt::Pane::PaneList::Iterator it = panes.GetBeginIter();
                        for (; it != panes.GetEndIter(); ++it) {
                            if (strcmp(it->GetName(), textBox->GetName()) == 0) {
                                break;
                            }
                        }
                        it++;
                        for (int i = 0; it != panes.GetEndIter() && i < mSelectCount; ++it, i++) {
                            nw4r::lyt::Pane* parent = textBox->GetParent();
                            nw4r::lyt::TextBox* line = static_cast<nw4r::lyt::TextBox*>(
                                parent->FindPaneByName(it->GetName(), true));
                            if (i == mSelectCursor) {
                                line->SetTextColor(nw4r::ut::Color(0x006400FF), nw4r::ut::Color(0x006400FF));
                            } else {
                                line->SetTextColor(nw4r::ut::Color(0x5A5A5AFF), nw4r::ut::Color(0x5A5A5AFF));
                            }
                        }
                    }
                } else {
                    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
                    bool decide;
                    bool up;
                    bool down;
                    if (cf::CfGameManager::isClassicController(-1)) {
                        decide = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0;
                        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
                        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
                    } else {
                        decide = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0;
                        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
                        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
                    }
                    mSelectInputTimer++;
                    if (decide) {
                        if (mSelectInputTimer > 10) {
                            if (mSelectCursor >= 0) {
                                nw4r::lyt::Pane::PaneList& panes = textBox->GetParent()->GetChildList();
                                nw4r::lyt::Pane::PaneList::Iterator it = panes.GetBeginIter();
                                for (; it != panes.GetEndIter(); ++it) {
                                    if (strcmp(it->GetName(), textBox->GetName()) == 0) {
                                        break;
                                    }
                                }
                                it++;
                                for (int i = 0; it != panes.GetEndIter() && i < mSelectCount; ++it, i++) {
                                    nw4r::lyt::Pane* parent = textBox->GetParent();
                                    nw4r::lyt::TextBox* line = static_cast<nw4r::lyt::TextBox*>(
                                        parent->FindPaneByName(it->GetName(), true));
                                    line->FreeStringBuffer();
                                    line->AllocStringBuffer(0x20);
                                    line->SetTextColor(nw4r::ut::Color(0x483A21FF), nw4r::ut::Color(0x483A21FF));
                                }
                                int count = mSelectCount;
                                if (count & 1) {
                                    count++;
                                }
                                mReadPos += count / 2 + 2;
                                for (int i = 0; i < mSelectCount; i++) {
                                    mReadPos += mSelectLengths[i];
                                }
                                mShownCount = 0;
                                mWaitTimer = 0.0f;
                                mSelectCount = 0;
                                mSelectResult = mSelectCursor + 1;
                                mSelectCursor = -1;
                                mSelectActive = 0;
                            } else {
                                mSelectInputTimer = 0;
                                mSelectCursor = 0;
                                nw4r::lyt::Pane::PaneList& panes = textBox->GetParent()->GetChildList();
                                nw4r::lyt::Pane::PaneList::Iterator it = panes.GetBeginIter();
                                for (; it != panes.GetEndIter(); ++it) {
                                    if (strcmp(it->GetName(), textBox->GetName()) == 0) {
                                        break;
                                    }
                                }
                                it++;
                                for (int i = 0; it != panes.GetEndIter() && i < mSelectCount; ++it, i++) {
                                    nw4r::lyt::Pane* parent = textBox->GetParent();
                                    nw4r::lyt::TextBox* line = static_cast<nw4r::lyt::TextBox*>(
                                        parent->FindPaneByName(it->GetName(), true));
                                    if (i == mSelectCursor) {
                                        line->SetTextColor(nw4r::ut::Color(0x006400FF), nw4r::ut::Color(0x006400FF));
                                    } else {
                                        line->SetTextColor(nw4r::ut::Color(0x5A5A5AFF), nw4r::ut::Color(0x5A5A5AFF));
                                    }
                                }
                            }
                        }
                    } else if (up) {
                        mSelectCursor--;
                        if (mSelectCursor < 0) {
                            mSelectCursor = mSelectCount - 1;
                        }
                        nw4r::lyt::Pane::PaneList& panes = textBox->GetParent()->GetChildList();
                        nw4r::lyt::Pane::PaneList::Iterator it = panes.GetBeginIter();
                        for (; it != panes.GetEndIter(); ++it) {
                            if (strcmp(it->GetName(), textBox->GetName()) == 0) {
                                break;
                            }
                        }
                        it++;
                        for (int i = 0; it != panes.GetEndIter() && i < mSelectCount; ++it, i++) {
                            nw4r::lyt::Pane* parent = textBox->GetParent();
                            nw4r::lyt::TextBox* line = static_cast<nw4r::lyt::TextBox*>(
                                parent->FindPaneByName(it->GetName(), true));
                            if (i == mSelectCursor) {
                                line->SetTextColor(nw4r::ut::Color(0x006400FF), nw4r::ut::Color(0x006400FF));
                            } else {
                                line->SetTextColor(nw4r::ut::Color(0x5A5A5AFF), nw4r::ut::Color(0x5A5A5AFF));
                            }
                        }
                    } else if (down) {
                        mSelectCursor++;
                        if (mSelectCursor > mSelectCount - 1) {
                            mSelectCursor = 0;
                        }
                        nw4r::lyt::Pane::PaneList& panes = textBox->GetParent()->GetChildList();
                        nw4r::lyt::Pane::PaneList::Iterator it = panes.GetBeginIter();
                        for (; it != panes.GetEndIter(); ++it) {
                            if (strcmp(it->GetName(), textBox->GetName()) == 0) {
                                break;
                            }
                        }
                        it++;
                        for (int i = 0; it != panes.GetEndIter() && i < mSelectCount; ++it, i++) {
                            nw4r::lyt::Pane* parent = textBox->GetParent();
                            nw4r::lyt::TextBox* line = static_cast<nw4r::lyt::TextBox*>(
                                parent->FindPaneByName(it->GetName(), true));
                            if (i == mSelectCursor) {
                                line->SetTextColor(nw4r::ut::Color(0x006400FF), nw4r::ut::Color(0x006400FF));
                            } else {
                                line->SetTextColor(nw4r::ut::Color(0x5A5A5AFF), nw4r::ut::Color(0x5A5A5AFF));
                            }
                        }
                    }
                }
                return RESULT_WAIT;
            }

            case TAG_ACT: {
                // <8 first|second, third|..>: up to three animations; 0xFF ends
                // the list.
                s16 firstPair = GetText()[1];
                s16 lastWord = GetText()[2];
                s16 args[3];
                args[2] = (lastWord >> 8) & 0xFF;
                args[1] = firstPair & 0xFF;
                args[0] = (firstPair >> 8) & 0xFF;
                u32 anims[54] = {
                    0x00, 0x01, 0x1F, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39,
                    0x3A, 0x00, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41,
                    0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A,
                    0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51, 0x52, 0x53,
                    0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C,
                    0x5D, 0x5E, 0x5F, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65,
                };
                u32 ids[3] = {0};
                for (int k = 0; k < 3; k++) {
                    if (args[k] == 0xFF) {
                        break;
                    }
                    ids[k] = anims[args[k]];
                    switch (k) {
                    case 0:
                        speaker->mTarget[0]->startAnimSlot(ids[k], 0, -1, 0);
                        break;
                    case 1:
                        mNextAnim1 = ids[k];
                        mNextAnim1Pending = 1;
                        break;
                    case 2:
                        mNextAnim2 = ids[k];
                        mNextAnim2Pending = 1;
                        break;
                    }
                }
                mReadPos += 3;
                mShownCount += 3;
                break;
            }
            }
            break;
        }
    }

    // Start the second and third animations as the previous one ends.
    if (mNextAnim1Pending != 0) {
        if (speaker != nullptr && speaker->mTarget[0]->hasReachedEnd(0)) {
            speaker->mTarget[0]->startAnimSlot(mNextAnim1, 0, -1, 0);
            mNextAnim1Pending = 0;
        }
    } else if (mNextAnim2Pending != 0) {
        if (speaker != nullptr && speaker->mTarget[0]->hasReachedEnd(0)) {
            speaker->mTarget[0]->startAnimSlot(mNextAnim2, 0, -1, 0);
            mNextAnim2Pending = 0;
        }
    }
    return RESULT_GO_ON;
}

// Shows the rest of the page at once, up to a wait or a selection.
int CTagProcessor::pumpMessage(nw4r::lyt::TextBox* textBox,
                       nw4r::lyt::TextBox* window, nw4r::lyt::TextBox* name) {
    if (mBuf[mReadPos] == 0)
        return RESULT_END;
    u32 r;
    do {
        r = stepMessage(textBox, window, name);
    } while (r > RESULT_NEXT_PAGE);
    return r;
}

// Characters that hold the entry lengths of a name list, two lengths in each.
static inline int getLengthCharCount(int count) { // name-guess
    count /= 2;
    return count;
}

// Lays out a page: either the given text or the message from the read position
// up to code 0, 3 or 4. The window goes around the text; the name plate
// goes on the window's top left corner.
void CTagProcessor::renderPage(nw4r::lyt::TextBox* textBox, nw4r::lyt::TextBox* window,
                   nw4r::lyt::TextBox* namePlate, const wchar_t* text) {
    wchar_t buf[0x400];
    memset(buf, 0, sizeof(buf));
    if (text == nullptr) {
        // Copy one page out of the message buffer; codes 0/3/4 end the page.
        u16 out = 0;
        u16 pos = mReadPos;
        u16 code;
        while ((code = mBuf[pos]) != 0 && code != TAG_PAGE && code != TAG_DEL) {
            if (pos - mReadPos >= 0x3ff) {
                break;
            }
            if (code == TAG_SELECT) {
                // <6> name list: the low byte of the next char is the entry
                // count, then two entry lengths per char, then the entries.
                u32 counts[0x10];
                buf[out++] = code;
                pos++;
                u16 hdr = mBuf[pos];
                buf[out++] = hdr;
                int n = hdr & 0xff;
                int m = n;
                pos++;
                if (hdr & 1) {
                    m = n + 1;
                }
                for (int i = 0; i < getLengthCharCount(m); i++) {
                    buf[out++] = mBuf[pos];
                    counts[i * 2] = (mBuf[pos] >> 8) & 0xff;
                    counts[i * 2 + 1] = mBuf[pos] & 0xff;
                    pos++;
                }
                for (int i = 0; i < n; i++) {
                    int len = counts[i];
                    for (int k = 0; k < len; k++) {
                        buf[out++] = mBuf[pos++];
                    }
                }
            } else if (code == TAG_TRUST) {
                pos += 6;
            } else if (code == TAG_JAW) {
                pos += 2;
            } else {
                buf[out++] = code;
                pos++;
            }
        }
        buf[out] = 0;
    } else {
        wcscpy(buf, text);
    }

    textBox->SetString(buf, 0);
    textBox->SetLineSpace(2.0f);

    nw4r::lyt::Size meas = TagProcMeasureText(textBox, buf);
    meas.height = 16.0f * meas.height;
    nw4r::lyt::Size box = meas;
    box.height += 112.0f;
    nw4r::lyt::Size name;
    if (namePlate != nullptr) {
        wchar_t str[0x80];
        memset(str, 0, sizeof(str));
        wcscpy(str, namePlate->GetStringBuffer());
        name = measureText(namePlate, str);
        if (box.width < 44.0f + name.width) {
            box.width = 44.0f + name.width;
        }
    }
    box.width += 2.0f * mMargin;
    if (box.width <= 160.0f) {
        box.width = 160.0f;
    } else if (box.width >= 432.0f) {
        box.width = 440.0f;
    }
    window->SetSize(box);

    nw4r::math::VEC3 pos = window->GetTranslate();
    pos.y -= 6.0f;
    textBox->SetTranslate(pos);
    textBox->SetSize(meas);
    textBox->FreeStringBuffer();
    textBox->AllocStringBuffer(0x400);

    if (namePlate != nullptr) {
        nw4r::math::VEC3 trans = textBox->GetTranslate();
        nw4r::lyt::Size paneSize = textBox->GetSize();
        trans = window->GetTranslate();
        paneSize = window->GetSize();
        namePlate->SetTranslate(trans);
        trans = namePlate->GetTranslate();
        paneSize = namePlate->GetSize();
        namePlate->SetSize(nw4r::lyt::Size(name.width, paneSize.height));
        name = namePlate->GetSize();
        trans = window->GetTranslate();
        box = window->GetSize();
        // Put the name plate on the window's top-left corner.
        trans.x -= box.width / 2.0f;
        trans.y += box.height / 2.0f;
        trans.x += name.width / 2.0f;
        trans.y -= name.height / 2.0f;
        trans.x += 46.0f;
        trans.y -= 44.0f;
        namePlate->SetTranslate(trans);
    }
}

// Sizes the window for the message: 70 for one line and 20 more for each further one, up to 170.
void CTagProcessor::calcPageLayout(nw4r::lyt::TextBox* msg, nw4r::lyt::Pane* out) {
    wchar_t buf[0x400];
    wcscpy(buf, msg->GetStringBuffer());
    nw4r::lyt::Size size = TagProcMeasureText(msg, buf);
    size.height = 20.0f * (size.height - 1.0f) + 70.0f;
    size.width += 64.0f;
    if (size.height < 70.0f)
        size.height = 70.0f;
    if (size.height >= 170.0f)
        size.height = 170.0f;
    else if (size.height >= 150.0f)
        size.height = 150.0f;
    else if (size.height >= 130.0f)
        size.height = 130.0f;
    else if (size.height >= 110.0f)
        size.height = 110.0f;
    else if (size.height >= 90.0f)
        size.height = 90.0f;
    else if (size.height >= 70.0f)
        size.height = 70.0f;
    out->SetSize(size);
}

// Width of a string in one line and the height of the font.
nw4r::lyt::Size CTagProcessor::measureText(nw4r::lyt::TextBox* textbox, const wchar_t* str) {
    wchar_t buf[0x400];
    memset(buf, 0, sizeof(buf));
    wcscpy(buf, str);
    const nw4r::ut::Font* font = textbox->GetFont();
    f32 sum = 0.0f;
    u32 i = 0;
    // Compared at the end, not in the loop: there the loop has other code.
    f32 max = 0.0f;
    f32 height = font->GetLineFeed();
    for (;;) {
        u16 c = str[i];
        if (c == 0) {
            if (sum > max)
                max = sum;
            break;
        }
        sum += font->GetCharWidth(c) + 2;
        i++;
    }
    return nw4r::lyt::Size(max, height);
}

// Shows the next page of the message from its start.
void CTagProcessor::nextPage(nw4r::lyt::Pane* textBox,
                   nw4r::lyt::Pane* window, nw4r::lyt::Pane* namePlate) {
    nw4r::lyt::TextBox* tb = static_cast<nw4r::lyt::TextBox*>(textBox);
    tb->FreeStringBuffer();
    tb->AllocStringBuffer(0x400);
    mReadPos++;
    renderPage(static_cast<nw4r::lyt::TextBox*>(textBox), static_cast<nw4r::lyt::TextBox*>(window), static_cast<nw4r::lyt::TextBox*>(namePlate), nullptr);
    mShownCount = 0;
}

// The processor of the event windows, which also start animations.
CTagProcessorSE::CTagProcessorSE() {
    mShownCount = 0;
    mWaitTimer = 0.0f;
    mNextAnim1 = 0;
    mNextAnim1Pending = 0;
    mNextAnim2 = 0;
    mNextAnim2Pending = 0;
    mNextAnim3 = 0;
    mNextAnim3Pending = 0;
}

// Empty; the base destructor does the work.
CTagProcessorSE::~CTagProcessorSE() {}

// CTagProcessor::stepMessage for the voiced event windows. There is no selection, and
// the waiting tag also ends with the voice.
int CTagProcessorSE::stepMessage(nw4r::lyt::TextBox* textBox) {
    if (GetText()[0] == 0) {
        return RESULT_END;
    }

    CScnItemModelNw4r* model = nullptr;
    cf::CfObjectMove* speaker = getMoveObject(findObjectById(mSpeakerId));
    if (speaker != nullptr) {
        model = speaker->mModel;
    }

    wchar_t text[0x100];
    text[0] = 0;
    u16 code = GetText()[0];
    switch (code) {
    case TAG_RUBY: {
        // <1 ruby|base, characters...>: ruby text.
        u16 out = 0;
        text[out++] = code;
        u16 counts = GetText()[1];
        text[out++] = counts;
        int ruby = (counts >> 8) & 0xFF;
        int base = counts & 0xFF;
        for (int j = 0; j < ruby + base; j++) {
            text[out++] = GetText()[2 + j];
        }
        text[out] = 0;
        int length = 2 + ruby + base;
        mReadPos += length;
        textBox->SetString(text, mShownCount);
        mShownCount += length;
        break;
    }

    case TAG_COLOR: {
        // <2 hi lo>: text colour.
        u16 out = 0;
        text[out++] = code;
        text[out++] = GetText()[1];
        text[out++] = GetText()[2];
        text[out] = 0;
        mReadPos += 3;
        textBox->SetString(text, mShownCount);
        mShownCount += 3;
        break;
    }

    case TAG_PAGE:
        return RESULT_NEXT_PAGE;

    case TAG_DEL: {
        // <4 v>: closes the window; -1 (ALL) is RESULT_CLOSE_ALL, everything else RESULT_CLOSE.
        s16 v = GetText()[1];
        mReadPos += 2;
        mShownCount = 0;
        return v == -1;
    }

    case TAG_WAIT: {
        // <5 frames>: wait. -1 waits for the confirm button, -2 for the voice.
        s16 frames = GetText()[1];
        if (frames == -1) {
            if (mWaitTimer < 3.0f) {
                mWaitTimer += 1.0f;
            } else {
                if (mWaitTimer < 10.0f && !isTalkVoiceWait() &&
                    MenuSndManager::isSeStopped(nullptr)) {
                    if (mSpeakerId != 0 && model != nullptr) {
                        model->setTalking(0, 0);
                    }
                    mWaitTimer = 20.0f;
                }
                CPad* pad = cf::CfGameManager::getCurrentPad();
                bool pressed;
                if (cf::CfGameManager::isClassicController(-1)) {
                    pressed = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CLASSIC_A | PAD_INPUT_FLAG_CLASSIC_B)) != 0;
                } else {
                    pressed = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CORE_A | PAD_INPUT_FLAG_CORE_B)) != 0;
                }
                if (pressed) {
                    mWaitTimer = 0.0f;
                    mReadPos += 2;
                    mShownCount += 2;
                    MenuSndManager::stopSe(nullptr, 0.0f);
                } else if (MenuSndManager::isSeStopped(nullptr) && isTalkVoiceWait()) {
                    mWaitTimer = 0.0f;
                    mReadPos += 2;
                    mShownCount += 2;
                }
            }
        } else if (frames == -2) {
            if (MenuSndManager::isSeStopped(nullptr)) {
                mWaitTimer = 0.0f;
                mReadPos += 2;
                mShownCount += 2;
            }
        } else if (mWaitTimer < frames) {
            if (mWaitTimer < 1.0f && mSpeakerId != 0 && model != nullptr) {
                model->setTalking(0, 0);
            }
            mWaitTimer += 1.0f;
        } else {
            if (mSpeakerId != 0 && model != nullptr) {
                model->setTalking(1, 0);
            }
            mWaitTimer = 0.0f;
            mReadPos += 2;
            mShownCount += 2;
        }
        return RESULT_WAIT;
    }

    case TAG_ACT: {
        // <8 first|second, third|..>: up to three animations; 0xFF ends the list.
        s16 firstPair = GetText()[1];
        s16 lastWord = GetText()[2];
        s16 args[3];
        args[2] = (lastWord >> 8) & 0xFF;
        args[1] = firstPair & 0xFF;
        args[0] = (firstPair >> 8) & 0xFF;
        if (mSpeakerId != 0 && speaker != nullptr) {
            u32 anims[54] = {
                0x00, 0x01, 0x1F, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39,
                0x3A, 0x00, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41,
                0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A,
                0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51, 0x52, 0x53,
                0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C,
                0x5D, 0x5E, 0x5F, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65,
            };
            u32 ids[3] = {0};
            for (int k = 0; k < 3; k++) {
                if (args[k] == 0xFF) {
                    break;
                }
                ids[k] = anims[args[k]];
                switch (k) {
                case 0: {
                    cf::CActParamAnimGame* anim = speaker->mTarget[0];
                    if (anim->mData.mMain.mFlags.test(ACT_FLAG_TURN_OVER_ANIM)) {
                        mNextAnim1 = ids[k];
                        mNextAnim1Pending = 1;
                    } else {
                        anim->startAnimSlot(ids[k], 0, -1, 0);
                    }
                    break;
                }
                case 1:
                    mNextAnim2 = ids[k];
                    mNextAnim2Pending = 1;
                    break;
                case 2:
                    mNextAnim3 = ids[k];
                    mNextAnim3Pending = 1;
                    break;
                }
            }
        }
        mReadPos += 3;
        break;
    }

    case TAG_JAW: {
        // <9 v>: mouth animation, 0 starts it and -1 stops it.
        s16 v = GetText()[1];
        if (mSpeakerId != 0 && model != nullptr) {
            if (v == 0) {
                model->setTalking(1, 0);
            } else if (v == -1) {
                model->setTalking(0, 0);
            }
        }
        mReadPos += 2;
        break;
    }

    default: {
        // An ordinary character.
        u16 out = 0;
        text[out++] = code;
        text[out] = 0;
        mReadPos++;
        textBox->SetString(text, mShownCount);
        mShownCount++;
        break;
    }
    }

    // Start each pending animation as the previous one ends.
    if (mNextAnim1Pending != 0) {
        if (mSpeakerId != 0 && speaker != nullptr) {
            cf::CActParamAnimGame* anim = speaker->mTarget[0];
            if (!anim->mData.mMain.mFlags.test(ACT_FLAG_TURN_OVER_ANIM) || anim->mData.mMain.mFlags.test(ACT_FLAG_MAY_MOVE)) {
                anim->startAnimSlot(mNextAnim1, 0, -1, 0);
                mNextAnim1Pending = 0;
            }
        }
    } else if (mNextAnim2Pending != 0) {
        if (mSpeakerId != 0 && speaker != nullptr &&
            speaker->mTarget[0]->hasReachedEnd(0)) {
            speaker->mTarget[0]->startAnimSlot(mNextAnim2, 0, -1, 0);
            mNextAnim2Pending = 0;
        }
    } else if (mNextAnim3Pending != 0) {
        if (mSpeakerId != 0 && speaker != nullptr &&
            speaker->mTarget[0]->hasReachedEnd(0)) {
            speaker->mTarget[0]->startAnimSlot(mNextAnim3, 0, -1, 0);
            mNextAnim3Pending = 0;
        }
    }
    return RESULT_GO_ON;
}

// CTagProcessor::pumpMessage for the event windows.
int CTagProcessorSE::pumpMessage(nw4r::lyt::TextBox* textBox) {
    if (mBuf[mReadPos] == 0)
        return RESULT_END;
    u32 r;
    do {
        r = stepMessage(textBox);
    } while (r > RESULT_NEXT_PAGE);
    return r;
}

// Shows the next page of an event message from its start.
void CTagProcessorSE::nextPage(nw4r::lyt::Pane* pane) {
    nw4r::lyt::TextBox* tb = static_cast<nw4r::lyt::TextBox*>(pane);
    tb->FreeStringBuffer();
    tb->AllocStringBuffer(0x400);
    mReadPos++;
    layoutEventPage(pane, nullptr);
    mShownCount = 0;
}

// Centres an event message at the lower edge of the screen. The lines stand wider when a ruby follows a line break.
void CTagProcessorBase::layoutEventPage(nw4r::lyt::Pane* pane,
                   const wchar_t* str) {
    wchar_t text[0x400];
    int hasRubyBelow = 0;
    u16 ch;
    memset(text, 0, sizeof(text));
    int lineBreaks = 0;
    if (str == nullptr) {
        u16 j = 0;
        u16 i = mReadPos;
        while ((ch = mBuf[i]) != 0 && ch != TAG_PAGE && ch != TAG_DEL) {
            if (i - mReadPos >= 0x3ff)
                break;
            if (ch == L'\n')
                lineBreaks++;
            if (ch == TAG_RUBY && lineBreaks > 0)
                hasRubyBelow = 1;
            text[j++] = ch;
            i++;
        }
        text[j] = 0;
    } else {
        wcscpy(text, str);
    }
    nw4r::lyt::TextBox* textBox = (nw4r::lyt::TextBox*)pane;
    textBox->SetString(text, 0);
    if (hasRubyBelow)
        textBox->SetLineSpace(15.0f);
    else
        textBox->SetLineSpace(2.0f);
    nw4r::lyt::Size size = TagProcMeasureText(textBox, text);
    if (hasRubyBelow)
        size.height = 16.0f * size.height + 15.0f;
    else
        size.height = 16.0f * size.height;
    nw4r::math::VEC3 pos = AccumPaneWorldPos(pane);
    nw4r::lyt::Size paneSize = textBox->GetSize();
    f32 dx = paneSize.width - size.width;
    f32 dy = paneSize.height - size.height;
    paneSize.width = dx / 2.0f;
    paneSize.height = dy / 2.0f;
    pos.x = paneSize.width;
    pos.y = -193.0f - paneSize.height;
    textBox->SetTranslate(pos);
    textBox->FreeStringBuffer();
    textBox->AllocStringBuffer(0x400);
}

inline wchar_t* CTagCodeMakeCrystal::writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm) {
    *prm = TagParam(TagParam::TAG_PARAM_CODE_MAKE_CRYSTAL);
    return buf;
}

// <SHP=number>
inline wchar_t* CTagCodeShop::writeTag(wchar_t* buf, wchar_t* str, TagParam* prm) {
    WcsToUpperInPlace(str);
    wchar_t* endptr = nullptr;
    long val = wcstol(str, &endptr, 10);
    *prm = TagParam(TagParam::TAG_PARAM_CODE_SHOP, val);
    return buf;
}

inline wchar_t* CTagCodeExchange::writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm) {
    *prm = TagParam(TagParam::TAG_PARAM_CODE_EXCHANGE);
    return buf;
}

// <TAIL_OFF>: a window without its tail.
inline wchar_t* CTagCodeTailOff::writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm) {
    TagParam* target = prm;
    *target = TagParam(TagParam::TAG_PARAM_CODE_SELECTOR);
    target->mFlags |= TagParam::TAG_PARAM_FLAG_TAIL_OFF;
    return buf;
}

// A present of the quest `number`.
inline wchar_t* CTagCodePresent::writeTag(wchar_t* buf, wchar_t* str, TagParam* prm) {
    WcsToUpperInPlace(str);
    wchar_t* endptr = nullptr;
    long val = wcstol(str, &endptr, 10);
    *prm = TagParam(TagParam::TAG_PARAM_CODE_PRESENT, val);
    return buf;
}

inline wchar_t* CTagCodeQstStart::writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm) {
    startQuestAffinity();
    return buf;
}

inline wchar_t* CTagCodeInvisible::writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm) {
    *prm = TagParam(TagParam::TAG_PARAM_CODE_INVISIBLE);
    return buf;
}

// The offer of the quest `number`.
inline wchar_t* CTagCodeQuest::writeTag(wchar_t* buf, wchar_t* str, TagParam* prm) {
    WcsToUpperInPlace(str);
    wchar_t* endptr = nullptr;
    long val = wcstol(str, &endptr, 10);
    *prm = TagParam(TagParam::TAG_PARAM_CODE_QUEST, val);
    return buf;
}

// <FADE=OUT|OUTIN|IN:frames>. Without a time it is -1.
inline wchar_t* CTagCodeFade::writeTag(wchar_t* ret, wchar_t* str, TagParam* dst) {
    wchar_t* tokens[16];
    int count = SplitWStringTrim(str, L':', tokens);
    u8 kind = CMenuFade::KIND_OUT;
    WcsToUpperInPlace(tokens[0]);
    if (wcscmp(tokens[0], L"OUT") == 0)
        kind = CMenuFade::KIND_OUT;
    else if (wcscmp(tokens[0], L"OUTIN") == 0)
        kind = CMenuFade::KIND_OUT_IN;
    else if (wcscmp(tokens[0], L"IN") == 0)
        kind = CMenuFade::KIND_IN;
    if (count > 1) {
        WcsToUpperInPlace(tokens[1]);
        wchar_t* endptr = nullptr;
        long val = wcstol(tokens[1], &endptr, 10);
        *dst = TagParam(TagParam::TAG_PARAM_CODE_FADE, kind, val);
    } else {
        *dst = TagParam(TagParam::TAG_PARAM_CODE_FADE, kind, -1.0f);
    }
    return ret;
}

// <SEL2=answer/answer>: the number of answers, their lengths and their texts.
inline wchar_t* CTagCodeSelect2::writeTag(wchar_t* dst, wchar_t* str, TagParam* prm) {
    wchar_t* tokens[16];
    int count = SplitWStringTrim(str, L'/', tokens);
    u8 lens[16];
    memset(lens, 0, sizeof(lens));
    for (int i = 0; i < count; i++)
        lens[i] = wcslen(tokens[i]);
    dst[0] = TAG_SELECT2;
    dst[1] = (u8)count;
    dst += 2;
    for (int i = 0; i < count; i += 2)
        *dst++ = (lens[i] << 8) | lens[i + 1];
    for (int i = 0; i < count; i++) {
        wcscpy(dst, tokens[i]);
        dst += lens[i];
    }
    return dst;
}

// <SEL=answer/answer>: the same as SEL2 with tag 6.
inline wchar_t* CTagCodeSelect::writeTag(wchar_t* dst, wchar_t* str, TagParam* prm) {
    wchar_t* tokens[16];
    int count = SplitWStringTrim(str, L'/', tokens);
    u8 lens[16];
    memset(lens, 0, sizeof(lens));
    for (int i = 0; i < count; i++)
        lens[i] = wcslen(tokens[i]);
    dst[0] = TAG_SELECT;
    dst[1] = (u8)count;
    dst += 2;
    for (int i = 0; i < count; i += 2)
        *dst++ = (lens[i] << 8) | lens[i + 1];
    for (int i = 0; i < count; i++) {
        wcscpy(dst, tokens[i]);
        dst += lens[i];
    }
    return dst;
}

// Width of a ruby pair: the wider one of the base text and the ruby at 0.6 of its size.
inline nw4r::ut::TagProcessorBase<wchar_t>::Operation CTagCodeRuby::CalcRect(nw4r::ut::Rect* rect, u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx) {
    const wchar_t* buf = ctx->str;
    nw4r::ut::TextWriterBase<wchar_t>* writer = ctx->writer;
    u8 rubyLen;
    u32 lengths = buf[0];
    const wchar_t* rubyText = buf + 1;
    rubyLen = lengths >> 8;
    u8 textLen = lengths & 0xFF;
    const wchar_t* baseText = rubyText + rubyLen;
    nw4r::ut::TextWriterBase<wchar_t> rubyWriter(*writer);
    rubyWriter.SetDrawFlag(0);
    rubyWriter.SetCharSpace(0.0f);
    rubyWriter.SetScale(0.6f * rubyWriter.GetScaleH(), 0.6f * rubyWriter.GetScaleV());
    rubyWriter.ResetWidthLimit();
    f32 wlimit = writer->GetWidthLimit();
    writer->ResetWidthLimit();
    u32 addSpace = (ctx->flags & 1) ^ 1; // without FLAGS_CHARSPACE
    f32 width = writer->CalcStringWidth(baseText, textLen);
    f32 rubyWidth = rubyWriter.CalcStringWidth(rubyText, rubyLen);
    if (width < rubyWidth)
        width = rubyWidth;
    width += addSpace ? writer->GetCharSpace() : 0.0f;
    writer->SetWidthLimit(wlimit);
    writer->MoveCursorX(width);
    rect->right = rect->left + width;
    rect->SetHeight(writer->GetFontHeight());
    ctx->str = baseText + textLen;
    return nw4r::ut::TagProcessorBase<wchar_t>::OPERATION_CHAR_SPACE;
}

// Draws a ruby pair. The ruby stands above the text at 0.6 of its size; a narrower ruby is spread over the text, under
// a wider one the text is centred.
inline nw4r::ut::TagProcessorBase<wchar_t>::Operation CTagCodeRuby::Process(u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx) {
    nw4r::ut::TextWriterBase<wchar_t>* msg;
    u8 rubyLen;
    f32 cursorX;
    msg = ctx->writer;
    f32 savedWidth = msg->GetWidthLimit();
    msg->SetWidthLimit(3.4028235e+38f);
    // Without the flag the space before the character is still missing.
    if ((ctx->flags & nw4r::ut::PrintContext<wchar_t>::FLAGS_CHARSPACE) == 0)
        msg->MoveCursorX(msg->GetCharSpace());

    const wchar_t* buf = ctx->str;
    u32 lengths = buf[0];
    const wchar_t* rubyText = buf + 1;
    rubyLen = lengths >> 8;
    u8 textLen = lengths & 0xFF;
    const wchar_t* baseText = rubyText + rubyLen;

    u32 savedDrawFlag = msg->GetDrawFlag();
    cursorX = msg->GetCursorX();
    f32 cursorY = msg->GetCursorY();
#line 288
    NW4R_ASSERT(rubyLen > 0);

    nw4r::ut::TextWriterBase<wchar_t> rubyWriter(*msg);
    rubyWriter.SetDrawFlag(0x300);
    rubyWriter.SetCharSpace(0.0f);
    rubyWriter.SetLineSpace(0.0f);
    rubyWriter.SetScale(0.6f * rubyWriter.GetScaleH(), 0.6f * rubyWriter.GetScaleV());

    f32 textWidth = msg->CalcStringWidth(baseText, textLen);
    f32 rubyWidth = rubyWriter.CalcStringWidth(rubyText, rubyLen);
    f32 excess = textWidth - rubyWidth;
    if (excess > 0.0f) {
        f32 share = excess / (int)rubyLen;
        cursorX += share / 2.0f;
        rubyWriter.SetCharSpace(share);
    }

    rubyWriter.SetCursor(cursorX, cursorY - (msg->GetFontAscent() + rubyWriter.GetFontDescent()));
    rubyWriter.Print(rubyText, rubyLen);
    if (excess < 0.0f) {
        msg->MoveCursorX(-excess / 2.0f);
    }
    msg->SetDrawFlag(0x300);
    msg->Print(baseText, textLen);
    msg->SetDrawFlag(savedDrawFlag);
    if (excess < 0.0f) {
        msg->MoveCursorX(-excess / 2.0f);
    }
    ctx->str = baseText + textLen;
    msg->SetWidthLimit(savedWidth);
    return nw4r::ut::TagProcessorBase<wchar_t>::OPERATION_CHAR_SPACE;
}

inline wchar_t* CTagCodeLine::writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm) {
    *buf++ = TAG_LINE;
    return buf;
}

// Width of the line.
inline nw4r::ut::TagProcessorBase<wchar_t>::Operation CTagCodeLine::CalcRect(nw4r::ut::Rect* rect, u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx) {
    nw4r::ut::TextWriterBase<wchar_t>* tw = ctx->writer;
    f32 sp = tw->GetWidthLimit();
    tw->ResetWidthLimit();
    f32 w = tw->CalcStringWidth(L"──", 2);
    tw->SetWidthLimit(sp);
    tw->MoveCursorX(w);
    rect->top = ctx->writer->GetCursorY();
    rect->right = rect->left + w;
    rect->SetHeight(tw->GetFontHeight());
    return nw4r::ut::TagProcessorBase<wchar_t>::OPERATION_CHAR_SPACE;
}

// Draws the line: the character 0x2500 at twice its width.
inline nw4r::ut::TagProcessorBase<wchar_t>::Operation CTagCodeLine::Process(u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx) {
    nw4r::ut::TextWriterBase<wchar_t>* tw = ctx->writer;
    f32 x = tw->GetCursorX();
    f32 y = tw->GetCursorY();
    f32 sx = tw->GetScaleH();
    f32 sy = tw->GetScaleV();
    nw4r::ut::TextWriterBase<wchar_t> local(*tw);
    local.SetDrawFlag(0x300);
    local.SetWidthLimit(3.4028235e+38f);
    local.SetScale(2.0f * sx, sy);
    local.SetCursor(x, y);
    local.Print(L"─", 1);
    local.SetCursor(x + local.GetFont()->GetCharWidth(L'─') * 2, y);
    tw->SetCursorX(local.GetCursorX());
    return nw4r::ut::TagProcessorBase<wchar_t>::OPERATION_CHAR_SPACE;
}

// <JAW=ON|OFF>: moves the mouth of the speaker or stops it.
inline wchar_t* CTagCodeMouth::writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm) {
    WcsToUpperInPlace(argText);
    s16 v = 0xff;
    if (wcscmp(argText, L"ON") == 0)
        v = 0;
    else if (wcscmp(argText, L"OFF") == 0)
        v = -1;
    buf[0] = TAG_JAW;
    buf[1] = v;
    return buf + 2;
}

// <POS=...>: one of nine places of the window.
inline wchar_t* CTagCodePos::writeTag(wchar_t* ret, wchar_t* str, TagParam* dst) {
    u8 v = 0;
    WcsToUpperInPlace(str);
    if (wcscmp(str, L"TLEFT") == 0)
        v = 1;
    else if (wcscmp(str, L"TCENTER") == 0)
        v = 2;
    else if (wcscmp(str, L"TRIGHT") == 0)
        v = 3;
    else if (wcscmp(str, L"CLEFT") == 0)
        v = 4;
    else if (wcscmp(str, L"CCENTER") == 0)
        v = 5;
    else if (wcscmp(str, L"CRIGHT") == 0)
        v = 6;
    else if (wcscmp(str, L"BLEFT") == 0)
        v = 7;
    else if (wcscmp(str, L"BCENTER") == 0)
        v = 8;
    else if (wcscmp(str, L"BRIGHT") == 0)
        v = 9;
    *dst = TagParam(TagParam::TAG_PARAM_CODE_SELECTOR);
    dst->mPos = v;
    dst->mFlags |= TagParam::TAG_PARAM_FLAG_POS;
    return ret;
}

// <TYPE=...>: one of four windows.
inline wchar_t* CTagCodeType::writeTag(wchar_t* ret, wchar_t* str, TagParam* dst) {
    u8 v = TagParam::WINDOW_DEF;
    WcsToUpperInPlace(str);
    if (wcscmp(str, L"DEF") == 0)
        v = TagParam::WINDOW_DEF;
    else if (wcscmp(str, L"ANGER") == 0)
        v = TagParam::WINDOW_ANGER;
    else if (wcscmp(str, L"SAD") == 0)
        v = TagParam::WINDOW_SAD;
    else if (wcscmp(str, L"THINK") == 0)
        v = TagParam::WINDOW_THINK;
    *dst = TagParam(TagParam::TAG_PARAM_CODE_SELECTOR);
    dst->mType = v;
    dst->mFlags |= TagParam::TAG_PARAM_FLAG_TYPE;
    return ret;
}

// <TRUST=P|F:target:amount:flag:value>: affinity change, P with a town, F between two members of the party. The amount
// is a letter, a row of JNL_trustup, or a number.
inline wchar_t* CTagCodeTrust::writeTag(wchar_t* out, wchar_t* str, TagParam* prm) {
    wchar_t* tokens[16];
    int count = SplitWStringTrim(str, L':', tokens);
    u8 kind = 0xff;
    int flag = 0xff;
    int value = 0xff;
    WcsToUpperInPlace(tokens[0]);
    if (wcscmp(tokens[0], L"P") == 0)
        kind = TRUST_TOWN;
    else if (wcscmp(tokens[0], L"F") == 0)
        kind = TRUST_PARTY;
    WcsToUpperInPlace(tokens[1]);
    wchar_t* end1 = 0;
    int target = wcstol(tokens[1], &end1, 10);
    WcsToUpperInPlace(tokens[2]);
    int amount;
    if (wcscmp(tokens[2], L"A") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 1);
    else if (wcscmp(tokens[2], L"B") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 2);
    else if (wcscmp(tokens[2], L"C") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 3);
    else if (wcscmp(tokens[2], L"D") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 4);
    else if (wcscmp(tokens[2], L"E") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 5);
    else if (wcscmp(tokens[2], L"F") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 6);
    else if (wcscmp(tokens[2], L"G") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 7);
    else if (wcscmp(tokens[2], L"H") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 8);
    else if (wcscmp(tokens[2], L"I") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 9);
    else if (wcscmp(tokens[2], L"J") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0xa);
    else if (wcscmp(tokens[2], L"K") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0xb);
    else if (wcscmp(tokens[2], L"L") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0xc);
    else if (wcscmp(tokens[2], L"M") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0xd);
    else if (wcscmp(tokens[2], L"N") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0xe);
    else if (wcscmp(tokens[2], L"O") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0xf);
    else if (wcscmp(tokens[2], L"P") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0x10);
    else if (wcscmp(tokens[2], L"Q") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0x11);
    else if (wcscmp(tokens[2], L"R") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0x12);
    else if (wcscmp(tokens[2], L"S") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0x13);
    else if (wcscmp(tokens[2], L"T") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0x14);
    else if (wcscmp(tokens[2], L"U") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0x15);
    else if (wcscmp(tokens[2], L"V") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0x16);
    else if (wcscmp(tokens[2], L"W") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0x17);
    else if (wcscmp(tokens[2], L"X") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0x18);
    else if (wcscmp(tokens[2], L"Y") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0x19);
    else if (wcscmp(tokens[2], L"Z") == 0)
        amount = BdatGetS16ByTableKey("JNL_trustup", "trust_up", 0x1a);
    else {
        wchar_t* end2 = 0;
        amount = wcstol(tokens[2], &end2, 10);
    }
    if (count > 3) {
        WcsToUpperInPlace(tokens[3]);
        wchar_t* end3 = 0;
        flag = wcstol(tokens[3], &end3, 10);
    }
    if (count > 4) {
        WcsToUpperInPlace(tokens[4]);
        wchar_t* end4 = 0;
        value = wcstol(tokens[4], &end4, 10);
    }
    if (count >= 3) {
        out[0] = TAG_TRUST;
        out[1] = (kind << 8) | 0xff;
        out[2] = target;
        out[3] = amount;
        out[4] = flag;
        out[5] = value;
        out += 6;
    }
    return out;
}

// <COL=name> or <COL=#digits>: colour of the text that follows.
inline wchar_t* CTagCodeCol::writeTag(wchar_t* out, wchar_t* str, TagParam* prm) {
    WcsToUpperInPlace(str);
    u32 v = 0;
    if (wcscmp(str, L"DEF") == 0)
        v = 0x483A21FF;
    else if (wcscmp(str, L"D") == 0)
        v = 0x483A21FF;
    else if (wcscmp(str, L"DEF2") == 0)
        v = 0xFFFFFAFF;
    else if (wcscmp(str, L"D2") == 0)
        v = 0xFFFFFAFF;
    else if (wcscmp(str, L"DEF3") == 0)
        v = 0x483A21FF;
    else if (wcscmp(str, L"D3") == 0)
        v = 0x483A21FF;
    else if (wcscmp(str, L"RED") == 0)
        v = 0xFF0000FF;
    else if (wcscmp(str, L"ITEM") == 0)
        v = 0xC81E1EFF;
    else if (wcscmp(str, L"I") == 0)
        v = 0xC81E1EFF;
    else if (wcscmp(str, L"S1") == 0)
        v = 0xC81E1EFF;
    else if (wcscmp(str, L"S2") == 0)
        v = 0x509CCCFF;
    else if (str[0] == L'#') {
        int len = wcslen(str + 1);
        for (int i = 0; i < len; i++) {
            switch (str[i + 1]) {
            case '1': v += 1; break;
            case '2': v += 2; break;
            case '3': v += 3; break;
            case '4': v += 4; break;
            case '5': v += 5; break;
            case '6': v += 6; break;
            case '7': v += 7; break;
            case '8': v += 8; break;
            case '9': v += 9; break;
            case 'A': v += 10; break;
            case 'B': v += 11; break;
            case 'C': v += 12; break;
            case 'D': v += 13; break;
            case 'E': v += 14; break;
            case 'F': v += 15; break;
            }
            v <<= 4;
        }
        v <<= 4;
        v += 0xFF;
    }
    out[0] = TAG_COLOR;
    out[1] = v >> 16;
    out[2] = v;
    return out + 3;
}

inline nw4r::ut::TagProcessorBase<wchar_t>::Operation CTagCodeCol::CalcRect(nw4r::ut::Rect* rect, u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx) {
    ctx->str += 2;  // skip the packed RGBA argument
    return nw4r::ut::TagProcessorBase<wchar_t>::OPERATION_DEFAULT;
}

// Sets the colour and keeps the alpha.
inline nw4r::ut::TagProcessorBase<wchar_t>::Operation CTagCodeCol::Process(u16 tag, nw4r::ut::PrintContext<wchar_t>* ctx) {
    nw4r::ut::Color c = *reinterpret_cast<const nw4r::ut::Color*>(ctx->str);
    c.a = ctx->writer->GetTextColor().a;
    ctx->writer->SetTextColor(c);
    ctx->str += 2;
    return nw4r::ut::TagProcessorBase<wchar_t>::OPERATION_DEFAULT;
}

// <RUBY=ruby/text>: the two lengths and the two texts.
inline wchar_t* CTagCodeRuby::writeTag(wchar_t* dst, wchar_t* str, TagParam* prm) {
    wchar_t* tokens[16];
    int count = SplitWStringTrim(str, L'/', tokens);
    u8 lens[16];
    memset(lens, 0, sizeof(lens));
    for (int i = 0; i < count; i++)
        lens[i] = wcslen(tokens[i]);
    dst[0] = TAG_RUBY;
    dst[1] = (lens[0] << 8) | lens[1];
    dst += 2;
    for (int i = 0; i < count; i++) {
        wcscpy(dst, tokens[i]);
        dst += lens[i];
    }
    return dst;
}

// <DEL=ALL|THIS>
inline wchar_t* CTagCodeDel::writeTag(wchar_t* dst, wchar_t* str, TagParam* prm) {
    WcsToUpperInPlace(str);
    s16 v = 0xff;
    if (wcscmp(str, L"ALL") == 0)
        v = -1;
    else if (wcscmp(str, L"THIS") == 0)
        v = 0;
    dst[0] = TAG_DEL;
    dst[1] = v;
    return dst + 2;
}

// <WAIT=KEY|VOICE|frames>: -1 and -2 stand for the button and the voice.
inline wchar_t* CTagCodeWait::writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm) {
    WcsToUpperInPlace(argText);
    s32 v;
    if (wcscmp(argText, L"KEY") == 0)
        v = -1;
    else if (wcscmp(argText, L"VOICE") == 0)
        v = -2;
    else {
        wchar_t* endptr = 0;
        v = wcstol(argText, &endptr, 10);
    }
    buf[0] = TAG_WAIT;
    buf[1] = v;
    return buf + 2;
}

inline wchar_t* CTagCodeCP::writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm) {
    *buf++ = TAG_PAGE;
    return buf;
}

inline wchar_t* CTagCodeCL::writeTag(wchar_t* buf, wchar_t* argText, TagParam* prm) {
    *buf++ = L'\n';
    return buf;
}
