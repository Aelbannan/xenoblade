#include <nw4r/lyt.h>
#include <nw4r/ut.h>

#include <cstring>
#include <cwchar>

/******************************************************************************
 *
 * Utility functions
 *
 ******************************************************************************/
namespace nw4r {
namespace lyt {
namespace {

inline u8 ClampColor(s16 value) {
    return value < 0 ? 0 : (value > 255 ? 255 : value);
}

ut::Color GetColor(const GXColorS10& rColor16) {
    GXColor color8 = {ClampColor(rColor16.r), ClampColor(rColor16.g),
                      ClampColor(rColor16.b), ClampColor(rColor16.a)};

    return ut::Color(color8);
}

// CalcStringRectImpl / CalcLineRectImpl: anonymous-namespace helpers (retail
// scope nw4r::lyt::@unnamed@lyt_textBox_cpp@).
template <typename T>
int CalcLineRectImpl(ut::Rect* pRect, ut::TextWriterBase<T>* pWriter,
                     const T* pStr, int len, f32 width, bool* pHasNextLine);

template <typename T>
void CalcStringRectImpl(ut::Rect* pRect, ut::TextWriterBase<T>* pWriter,
                        const T* pStr, int len, f32 width);

template <typename T>
void CalcStringRect(ut::Rect* pRect, ut::TextWriterBase<T>* pWriter,
                    const T* pStr, int len, f32 maxWidth) {
    ut::TextWriterBase<T> myCopy = *pWriter;
    CalcStringRectImpl<T>(pRect, &myCopy, pStr, len, maxWidth);
}

template <typename T>
int CalcLineStrNum(f32* pWidth, ut::TextWriterBase<T>* pWriter, const T* pStr,
                   int len, f32 maxWidth, bool* pOver) {
    ut::Rect rect;
    ut::TextWriterBase<T> myCopy = *pWriter;
    myCopy.SetCursor(0.0f, 0.0f);
    int ret = CalcLineRectImpl(&rect, &myCopy, pStr, len, maxWidth, pOver);

    *pWidth = rect.GetWidth();
    return ret;
}
template <typename T>
int CalcLineRectImpl(ut::Rect* pRect, ut::TextWriterBase<T>* pWriter,
                     const T* pStr, int len, f32 maxWidth, bool* pbOver) {
    ut::PrintContext<T> context = {pWriter, pStr, 0.0f, 0.0f, 0};
    f32 x = 0.0f;

    const ut::Font* pFont = pWriter->GetFont();
    bool bCharSpace = false;
    ut::CharStrmReader reader = pFont->GetCharStrmReader();

    const T* pPrevStrPos = static_cast<const T*>(reader.GetCurrentPos());

    pRect->left = 0.0f;
    pRect->right = 0.0f;
    pRect->top = ut::Min(0.0f, pWriter->GetLineHeight());
    pRect->bottom = ut::Max(0.0f, pWriter->GetLineHeight());

    *pbOver = false;

    reader.Set(pStr);
    ut::Rect prevMaxRect = *pRect;
    u16 code = reader.Next();

    while (static_cast<const T*>(reader.GetCurrentPos()) - pStr <= len) {
        if (code < ' ') {
            typename ut::TagProcessorBase<T>::Operation operation;
            ut::Rect rect(x, 0.0f, 0.0f, 0.0f);

            context.str = static_cast<const T*>(reader.GetCurrentPos());
            context.flags = !bCharSpace;

            pWriter->SetCursorX(x);
            operation =
                pWriter->GetTagProcessor()->CalcRect(&rect, code, &context);
            reader.Set(context.str);

            pRect->left = ut::Min(pRect->left, rect.left);
            pRect->top = ut::Min(pRect->top, rect.top);
            pRect->right = ut::Max(pRect->right, rect.right);
            pRect->bottom = ut::Max(pRect->bottom, rect.bottom);

            x = pWriter->GetCursorX();

            if (pRect->GetWidth() > maxWidth) {
                *pbOver = true;
                break;
            }

            if (operation == ut::TagProcessorBase<T>::OPERATION_END_DRAW) {
                return len;
            } else if (operation ==
                       ut::TagProcessorBase<T>::OPERATION_NO_CHAR_SPACE) {
                bCharSpace = false;
            } else if (operation ==
                       ut::TagProcessorBase<T>::OPERATION_CHAR_SPACE) {
                bCharSpace = true;
            } else if (operation ==
                       ut::TagProcessorBase<T>::OPERATION_NEXT_LINE) {
                break;
            }
        } else {
            if (bCharSpace) {
                x += pWriter->GetCharSpace();
            }

            bCharSpace = true;

            if (pWriter->IsWidthFixed()) {
                x += pWriter->GetFixedWidth();
            } else {
                x += pWriter->GetFont()->GetCharWidth(code) *
                     pWriter->GetScaleH();
            }

            pRect->left = ut::Min(pRect->left, x);
            pRect->right = ut::Max(pRect->right, x);

            if (pRect->GetWidth() > maxWidth) {
                *pbOver = true;
                break;
            }
        }

        pPrevStrPos = static_cast<const T*>(reader.GetCurrentPos());
        code = reader.Next();
        prevMaxRect = *pRect;
    }

    if (*pbOver) {
        if (pPrevStrPos != NULL) {
            *pRect = prevMaxRect;
            return pPrevStrPos - pStr;
        }
    }

    return static_cast<const T*>(reader.GetCurrentPos()) - pStr;
}

template <typename T>
void CalcStringRectImpl(ut::Rect* pRect, ut::TextWriterBase<T>* pWriter,
                        const T* pStr, int len, f32 width) {
    pRect->left = 0.0f;
    pRect->right = 0.0f;
    pRect->top = 0.0f;
    pRect->bottom = 0.0f;

    pWriter->SetCursor(0.0f, 0.0f);

    do {
        ut::Rect r;
        bool hasNextLine;

        int consumed =
            CalcLineRectImpl(&r, pWriter, pStr, len, width, &hasNextLine);

        pStr += consumed;
        len -= consumed;

        // Expand the output rect to encompass this line's rect
        {
            f32 newLeft = r.left;
            pRect->left = pRect->left > newLeft ? newLeft : pRect->left;
        }
        {
            f32 newTop = r.top;
            pRect->top = pRect->top > newTop ? newTop : pRect->top;
        }
        {
            f32 newRight = r.right;
            pRect->right = pRect->right < newRight ? newRight : pRect->right;
        }
        {
            f32 newBottom = r.bottom;
            pRect->bottom = pRect->bottom < newBottom ? newBottom : pRect->bottom;
        }

        // Line overflowed: measure the linebreak itself as a one-char string.
        if (hasNextLine) {
            CalcLineRectImpl(&r, pWriter, L"\n", 1, width, &hasNextLine);

            {
                f32 newLeft = r.left;
                pRect->left = pRect->left > newLeft ? newLeft : pRect->left;
            }
            {
                f32 newTop = r.top;
                pRect->top = pRect->top > newTop ? newTop : pRect->top;
            }
            {
                f32 newRight = r.right;
                pRect->right = pRect->right < newRight ? newRight : pRect->right;
            }
            {
                f32 newBottom = r.bottom;
                pRect->bottom =
                    pRect->bottom < newBottom ? newBottom : pRect->bottom;
            }
        }
    } while (len > 0);
}

} // namespace


/******************************************************************************
 *
 * TextBox
 *
 ******************************************************************************/
// Inlined by both constructors (retail has no out-of-line Init symbol).
inline void TextBox::Init(u16 len) {
    mTextBuf = NULL;
    mTextBufBytes = 0;
    mTextLen = 0;

    mpFont = NULL;
    mFontSize = Size(0.0f, 0.0f);

    SetTextPositionH(HORIZONTALPOSITION_CENTER);
    SetTextPositionV(VERTICALPOSITION_CENTER);

    mLineSpace = 0.0f;
    mCharSpace = 0.0f;

    mpTagProcessor = NULL;

    std::memset(&mBits, 0, sizeof(mBits));

    if (len > 0) {
        AllocStringBuffer(len);
    }
}

// Default constructor - Pane is set up by the implicit base construction and
// mTextColors/mFontSize are default-initialised by the member constructors.
TextBox::TextBox(u16 len) {
    Init(len);

    Material* pMaterialBuf =
        static_cast<Material*>(Layout::AllocMemory(sizeof(Material)));

    Material* pMaterial;
    if (pMaterialBuf != NULL) {
        pMaterial = new (pMaterialBuf) Material();
    } else {
        pMaterial = NULL;
    }

    mpMaterial = pMaterial;

    if (pMaterial != NULL) {
        pMaterial->ReserveGXMem(0, 0, 0, 0, false, 0, 0, false, false, false,
                                false);
    }
}

TextBox::TextBox(const res::TextBox* pRes, const ResBlockSet& rBlockSet)
    : Pane(pRes), mTextColors(), mFontSize() {
    u16 allocStrBufferLen = pRes->textBufBytes / sizeof(wchar_t);
    if (allocStrBufferLen > 0) {
        allocStrBufferLen -= 1;
    }

    Init(allocStrBufferLen);

    if (pRes->textStrBytes >= sizeof(wchar_t) && mTextBuf != NULL) {
        u16 resStringLen = pRes->textStrBytes / sizeof(wchar_t) - 1;
        const wchar_t* pBlockText =
            detail::ConvertOffsToPtr<wchar_t>(pRes, pRes->textStrOffset);

        SetString(pBlockText, 0, resStringLen);
    }

    mTextColors[TEXTCOLOR_TOP] = pRes->textCols[TEXTCOLOR_TOP];
    mTextColors[TEXTCOLOR_BOTTOM] = pRes->textCols[TEXTCOLOR_BOTTOM];
    mFontSize = pRes->fontSize;
    mTextPosition = pRes->textPosition;
    mBits.textAlignment = pRes->textAlignment;
    mCharSpace = pRes->charSpace;
    mLineSpace = pRes->lineSpace;

    int fontIdx = pRes->fontIdx;
    const res::Font* pFonts = detail::ConvertOffsToPtr<res::Font>(
        rBlockSet.pFontList, sizeof(res::FontList));
    const char* pFontName =
        detail::ConvertOffsToPtr<char>(pFonts, pFonts[fontIdx].nameStrOffset);

    ut::Font* pFont = rBlockSet.pResAccessor->GetFont(pFontName);
    if (pFont != NULL) {
        mpFont = pFont;
    } else {
        void* pFontRes = rBlockSet.pResAccessor->GetResource(
            ArcResourceAccessor::RES_TYPE_FONT, pFontName, NULL);

        if (pFontRes != NULL) {
            ut::ResFont* pResFont = Layout::NewObj<ut::ResFont>();
            if (pResFont != NULL) {
                pResFont->SetResource(pFontRes);
                mpFont = pResFont;
                mBits.bAllocFont = true;
            }
        }
    }

    const u32* pMatOffsetTbl = detail::ConvertOffsToPtr<u32>(
        rBlockSet.pMaterialList, sizeof(res::MaterialList));
    const res::Material* pResMaterial = detail::ConvertOffsToPtr<res::Material>(
        rBlockSet.pMaterialList, pMatOffsetTbl[pRes->materialIdx]);

    mpMaterial = Layout::NewObj<Material>(pResMaterial, rBlockSet);
}

const ut::Font* TextBox::GetFont() const {
    return mpFont;
}

void TextBox::SetFont(const ut::Font* pFont) {
    if (mBits.bAllocFont) {
        // Old font kept in a local so it stays live across the dtor call.
        ut::Font* pOldFont = const_cast<ut::Font*>(mpFont);

        if (pOldFont != NULL) {
            pOldFont->~Font();
            Layout::FreeMemory(pOldFont);
        }

        mBits.bAllocFont = false;
    }

    mpFont = pFont;

    if (mpFont != NULL) {
        SetFontSize(Size(mpFont->GetWidth(), mpFont->GetHeight()));
    } else {
        SetFontSize(Size(0.0f, 0.0f));
    }
}

TextBox::~TextBox() {
    SetFont(NULL);

    if (mpMaterial != NULL && !mpMaterial->IsUserAllocated()) {
        Layout::DeleteObj(mpMaterial);
        mpMaterial = NULL;
    }

    FreeStringBuffer();
}

ut::Color TextBox::GetVtxColor(u32 idx) const {
    return GetTextColor(idx / TEXTCOLOR_MAX);
}

void TextBox::SetVtxColor(u32 idx, ut::Color color) {
    SetTextColor(idx / TEXTCOLOR_MAX, color);
}

u8 TextBox::GetVtxColorElement(u32 idx) const {
    return reinterpret_cast<const u8*>(
        &mTextColors[idx / (4 * TEXTCOLOR_MAX)])[idx % 4];
}

void TextBox::SetVtxColorElement(u32 idx, u8 value) {
    reinterpret_cast<u8*>(&mTextColors[idx / (4 * TEXTCOLOR_MAX)])[idx % 4] =
        value;
}

ut::Rect TextBox::GetTextDrawRect(const DrawInfo& rInfo) const {
    ut::WideTextWriter writer;
    ut::Rect rect = GetTextDrawRect(&writer);

    if (rInfo.IsYAxisUp()) {
        rect.top = -rect.top;
        rect.bottom = -rect.bottom;
    }

    return rect;
}

void TextBox::DrawSelf(const DrawInfo& rInfo) {
    if (mTextBuf == NULL || mpFont == NULL || mpMaterial == NULL) {
        return;
    }

    LoadMtx(rInfo);

    ut::TextWriterBase<wchar_t> writer;
    ut::Rect rect = GetTextDrawRect(&writer);

    ut::Color top =
        detail::MultipleAlpha(mTextColors[TEXTCOLOR_TOP], mGlbAlpha);
    ut::Color bottom =
        detail::MultipleAlpha(mTextColors[TEXTCOLOR_BOTTOM], mGlbAlpha);

    writer.SetGradationMode(top != bottom ? ut::CharWriter::GRADMODE_V
                                          : ut::CharWriter::GRADMODE_NONE);
    writer.SetTextColor(top, bottom);

    // Clamp the material TEV colors (GXColorS10 s16 -> u8) for color mapping.
    ut::Color min = GetColor(mpMaterial->GetTevColor(TEVCOLOR_REG0));
    ut::Color max = GetColor(mpMaterial->GetTevColor(TEVCOLOR_REG1));

    writer.SetColorMapping(min, max);
    writer.SetupGX();

    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    f32 hMag = GetTextAlignMag();

    const wchar_t* pStrPos = mTextBuf;
    writer.SetCursor(rect.left, -rect.top);
    f32 texWidth = rect.GetWidth();
    int remain = mTextLen;

    while (remain > 0) {
        bool bOver;
        f32 lineWidth;
        int lineStrNum = CalcLineStrNum(&lineWidth, &writer, pStrPos, remain,
                                        mSize.width, &bOver);
        f32 textPosX = rect.left + hMag * (texWidth - lineWidth);
        writer.SetCursorX(textPosX);
        writer.PrintMutable(pStrPos, lineStrNum);
        if (bOver) {
            writer.PrintMutable(L"\n", 1);
        }
        pStrPos += lineStrNum;
        remain -= lineStrNum;
    }
}

u16 TextBox::GetStringBufferLength() const {
    if (mTextBufBytes == 0) {
        return 0;
    }

    return mTextBufBytes / sizeof(wchar_t) - 1;
}

void TextBox::AllocStringBuffer(u16 minLen) {
    if (minLen == 0) {
        return;
    }

    u32 allocLen = minLen;
    u32 textBufBytes = (minLen + 1) * sizeof(wchar_t);

    if (textBufBytes > mTextBufBytes) {
        FreeStringBuffer();
        mTextBuf = Layout::NewArray<wchar_t>(allocLen + 1);
        if (mTextBuf != NULL) {
            mTextBufBytes = textBufBytes;
        }
    }
}

void TextBox::FreeStringBuffer() {
    if (mTextBuf != NULL) {
        if (mTextBuf != NULL) {  // retail keeps the redundant re-check
            // Layout::FreeMemory spelled out so the allocator is referenced by
            // its retail label (lbl_eu_80665478) instead of the mangled
            // static-member name (mspAllocator -> lbl_eu_80665488 postprocess).
            Layout::FreeMemory(mTextBuf);
        }
        mTextBuf = NULL;
        mTextBufBytes = 0;
    }
}

u16 TextBox::SetString(const wchar_t* pStr, u16 pos, u16 len) {
    if (mTextBuf == NULL) {
        return 0;
    }

    // Retail inlines GetStringBufferLength() here.
    const u16 maxlen = GetStringBufferLength();
    if (pos >= maxlen) {
        return 0;
    }

    // Retail computes the clamp bound first, then copies len.
    const u32 diff = maxlen - pos;
    u32 chars = len;
    if (chars > diff) {
        chars = diff;
    }

    memcpy(&mTextBuf[pos], pStr, chars * sizeof(wchar_t));

    mTextLen = pos + chars;
    mTextBuf[mTextLen] = L'\0';

    return chars;
}

// Defined after the 3-arg overload so MWCC inlines it here (retail shape).
// The 3-arg overload is virtual, so delegating would emit a vtable dispatch -
// the body is spelled out instead.
u16 TextBox::SetString(const wchar_t* pStr, u16 pos) {
    const size_t len = std::wcslen(pStr);

    if (mTextBuf == NULL) {
        return 0;
    }

    // Retail inlines GetStringBufferLength() here.
    const u16 maxlen = GetStringBufferLength();
    if (pos >= maxlen) {
        return 0;
    }

    // Retail computes the clamp bound first, then copies len.
    const u32 diff = maxlen - pos;
    u32 chars = len;
    if (chars > diff) {
        chars = diff;
    }

    memcpy(&mTextBuf[pos], pStr, chars * sizeof(wchar_t));

    mTextLen = pos + chars;
    mTextBuf[mTextLen] = L'\0';

    return chars;
}

ut::Rect TextBox::GetTextDrawRect(ut::WideTextWriter* pWriter) const {
    ut::Rect textRect;

    pWriter->SetCursor(0.0f, 0.0f);
    pWriter->SetFont(*mpFont);
    pWriter->SetFontSize(mFontSize.width, mFontSize.height);
    pWriter->SetLineSpace(mLineSpace);
    pWriter->SetCharSpace(mCharSpace);

    if (mpTagProcessor != NULL) {
        pWriter->SetTagProcessor(mpTagProcessor);
    }

    CalcStringRect(&textRect, pWriter, mTextBuf, mTextLen, mSize.width);

    Size textSize(textRect.GetWidth(), textRect.GetHeight());
    math::VEC2 ltPos = GetVtxPos();

    ltPos.x += (mSize.width - textSize.width) * GetTextMagH();
    ltPos.y -= (mSize.height - textSize.height) * GetTextMagV();

    textRect.left = ltPos.x;
    textRect.top = ltPos.y;
    textRect.right = ltPos.x + textSize.width;
    textRect.bottom = ltPos.y - textSize.height;

    return textRect;
}

f32 TextBox::GetTextMagH() const {
    f32 mag = 0.0f;

    switch (GetTextPositionH()) {
    default:
    case HORIZONTALPOSITION_LEFT: {
        mag = 0.0f;
        break;
    }

    case HORIZONTALPOSITION_CENTER: {
        mag = 0.5f;
        break;
    }

    case HORIZONTALPOSITION_RIGHT: {
        mag = 1.0f;
        break;
    }
    }

    return mag;
}

f32 TextBox::GetTextMagV() const {
    f32 mag = 0.0f;

    switch (GetTextPositionV()) {
    default:
    case VERTICALPOSITION_TOP: {
        mag = 0.0f;
        break;
    }

    case VERTICALPOSITION_CENTER: {
        mag = 0.5f;
        break;
    }

    case VERTICALPOSITION_BOTTOM: {
        mag = 1.0f;
        break;
    }
    }

    return mag;
}

f32 TextBox::GetTextAlignMag() const {
    switch (mBits.textAlignment) {
    case 0:
    default:
        return GetTextMagH();
    case 1:
        return 0.0f;
    case 2:
        return 0.5f;
    case 3:
        return 1.0f;
    }
}

u32 TextBox::MakeDrawFlag() const {
    u32 flag = 0;

    switch (GetTextPositionH()) {
    case HORIZONTALPOSITION_CENTER: {
        flag |= ut::WideTextWriter::DRAWFLAG_ALIGN_TEXT_CENTER;
        break;
    }

    case HORIZONTALPOSITION_RIGHT: {
        flag |= ut::WideTextWriter::DRAWFLAG_ALIGN_TEXT_RIGHT;
        break;
    }

    default: {
        break;
    }
    }

    return flag;
}

void TextBox::LoadMtx(const DrawInfo& rInfo) {
    math::MTX34 mtx;

    if (rInfo.IsMultipleViewMtxOnDraw()) {
        PSMTXConcat(rInfo.GetViewMtx(), GetGlobalMtx(), mtx);
    } else {
        PSMTXCopy(GetGlobalMtx(), mtx);
    }

    // Flip the Y axis - text is drawn from a Y-down origin.
    mtx._01 = -mtx._01;
    mtx._11 = -mtx._11;
    mtx._21 = -mtx._21;

    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
}

NW4R_UT_RTTI_DEF_DERIVED(TextBox, Pane);

const nw4r::ut::detail::RuntimeTypeInfo* TextBox::GetRuntimeTypeInfo() const {
    return &typeInfo;
}

} // namespace lyt
} // namespace nw4r



