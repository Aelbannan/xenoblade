#ifndef NW4R_UT_TEXT_WRITER_BASE_H
#define NW4R_UT_TEXT_WRITER_BASE_H
#include <nw4r/types_nw4r.h>
#include <nw4r/db/db_assert.h>

#include <nw4r/ut/ut_CharWriter.h>
#include <nw4r/ut/ut_TagProcessorBase.h>

#include <nw4r/math.h>

#include <cstdio>
#include <cwchar>

namespace nw4r {
namespace ut {

template <typename T> class TextWriterBase : public CharWriter {
public:
    typedef TagProcessorBase<T> TagProcessorType;

public:
    enum DrawFlag {
        // Align text lines
        DRAWFLAG_ALIGN_TEXT_BASELINE = 0,
        DRAWFLAG_ALIGN_TEXT_CENTER = (1 << 0),
        DRAWFLAG_ALIGN_TEXT_RIGHT = (1 << 1),

        // Align text block (horizontal)
        DRAWFLAG_ALIGN_H_BASELINE = 0,
        DRAWFLAG_ALIGN_H_CENTER = (1 << 4),
        DRAWFLAG_ALIGN_H_RIGHT = (1 << 5),

        // Align text block (vertical)
        DRAWFLAG_ALIGN_V_BASELINE = 0,
        DRAWFLAG_ALIGN_V_CENTER = (1 << 8),
        DRAWFLAG_ALIGN_V_TOP = (1 << 9),

        // Mask constants
        DRAWFLAG_MASK_ALIGN_TEXT = DRAWFLAG_ALIGN_TEXT_BASELINE |
                                   DRAWFLAG_ALIGN_TEXT_CENTER |
                                   DRAWFLAG_ALIGN_TEXT_RIGHT,

        DRAWFLAG_MASK_ALIGN_H = DRAWFLAG_ALIGN_H_BASELINE |
                                DRAWFLAG_ALIGN_H_CENTER |
                                DRAWFLAG_ALIGN_H_RIGHT,

        DRAWFLAG_MASK_ALIGN_V = DRAWFLAG_ALIGN_V_BASELINE |
                                DRAWFLAG_ALIGN_V_CENTER | DRAWFLAG_ALIGN_V_TOP,
    };

public:
    TextWriterBase();
    ~TextWriterBase();

    void SetLineSpace(f32 space) {
#line 93 "TextWriterBase.h"
        NW4R_ASSERT_VALID_PTR(this);
        mLineSpace = space;
    }

    void SetCharSpace(f32 space) {
#line 98 "TextWriterBase.h"
        NW4R_ASSERT_VALID_PTR(this);
        mCharSpace = space;
    }

    f32 GetLineSpace() const {
        return mLineSpace;
    }

    f32 GetCharSpace() const {
#line 108 "TextWriterBase.h"
        NW4R_ASSERT_VALID_PTR(this);
        return mCharSpace;
    }

    void SetTabWidth(int width) {
        mTabWidth = width;
    }

    int GetTabWidth() const {
        return mTabWidth;
    }

    void SetWidthLimit(f32 limit) {
#line 123 "TextWriterBase.h"
        NW4R_ASSERT_VALID_PTR(this);
        mWidthLimit = limit;
    }

    void ResetWidthLimit() {
        SetWidthLimit(NW4R_MATH_FLT_MAX);
    }

    f32 GetWidthLimit() const {
#line 132 "TextWriterBase.h"
        NW4R_ASSERT_VALID_PTR(this);
        return mWidthLimit;
    }

    void SetDrawFlag(u32 flag) {
#line 139 "TextWriterBase.h"
        NW4R_ASSERT_VALID_PTR(this);
        mDrawFlag = flag;
    }

    u32 GetDrawFlag() const {
#line 144 "TextWriterBase.h"
        NW4R_ASSERT_VALID_PTR(this);
        return mDrawFlag;
    }

    TagProcessorBase<T>* GetTagProcessor() const {
        return mTagProcessor;
    }
    void SetTagProcessor(TagProcessorBase<T>* tagProcessor) {
#line 151 "TextWriterBase.h"
        NW4R_ASSERT_VALID_PTR(this);
        NW4R_ASSERT_VALID_PTR(tagProcessor);
        mTagProcessor = tagProcessor;
    }
    void ResetTagProcessor() {
        mTagProcessor = &mDefaultTagProcessor;
    }

    f32 GetLineHeight() const;

    f32 CalcLineWidth(const T* pStr, int len);
    f32 CalcStringWidth(const T* pStr, int len) const;
    void CalcStringRect(Rect* pRect, const T* pStr, int len) const;

    int VSNPrintf(T* buffer, u32 count, const T* pStr, std::va_list args);
    f32 VPrintf(const T* pStr, std::va_list args);
    f32 Print(const T* pStr, int len);
    f32 Print(const T* str) {
#line 256 "TextWriterBase.h"
        NW4R_ASSERT_VALID_PTR(this);
        NW4R_ASSERT_VALID_PTR(str);
        return Print(str, StrLen(str));
    }
    f32 PrintMutable(const T* pStr, int len);

    static T* GetBuffer() {
        return mFormatBuffer;
    }
    static T* SetBuffer(T* pBuffer, u32 size) {
        T* pOldBuffer = mFormatBuffer;
        mFormatBuffer = pBuffer;
        mFormatBufferSize = size;
        return pOldBuffer;
    }

    static u32 GetBufferSize() {
        return mFormatBufferSize;
    }

private:
    static const int DEFAULT_FORMAT_BUFFER_SIZE = 256;

    static const u32 DRAWFLAG_MASK_ALL = DRAWFLAG_MASK_ALIGN_TEXT |
                                         DRAWFLAG_MASK_ALIGN_H |
                                         DRAWFLAG_MASK_ALIGN_V;

private:
    static int StrLen(const char* str) {
        return static_cast<int>(std::strlen(str));
    }
    static int StrLen(const wchar_t* str) {
        return static_cast<int>(std::wcslen(str));
    }

    bool IsDrawFlagSet(u32 mask, u32 flag) const {
        return (mDrawFlag & mask) == flag;
    }

    bool CalcLineRectImpl(Rect* pRect, const T** ppStr, int len);
    void CalcStringRectImpl(Rect* pRect, const T* pStr, int len);

    f32 PrintImpl(const T* pStr, int len, bool bMutable);
    f32 AdjustCursor(f32* pX, f32* pY, const T* pStr, int len);

private:
    f32 mWidthLimit;                    // at 0x4C
    f32 mCharSpace;                     // at 0x50
    f32 mLineSpace;                     // at 0x54
    int mTabWidth;                      // at 0x58
    u32 mDrawFlag;                      // at 0x5C
    TagProcessorBase<T>* mTagProcessor; // at 0x60

    static T* mFormatBuffer;
    static u32 mFormatBufferSize;
    static TagProcessorBase<T> mDefaultTagProcessor;
};

template <>
inline int TextWriterBase<char>::VSNPrintf(char* pBuffer, u32 count,
                                           const char* pStr,
                                           std::va_list args) {

    return std::vsnprintf(pBuffer, count, pStr, args);
}

template <>
inline int TextWriterBase<wchar_t>::VSNPrintf(wchar_t* pBuffer, u32 count,
                                              const wchar_t* pStr,
                                              std::va_list args) {

    return std::vswprintf(pBuffer, count, pStr, args);
}

} // namespace ut
} // namespace nw4r

#endif
