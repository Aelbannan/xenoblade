// nw4r::ut::detail::ArchiveFontBase - streaming (in-place) font construction
//
// The construct machinery aliases the font object's memory over the resource
// buffer: while a font is being built the object bytes are interpreted as the
// archive layout (BinaryFileHeader at +0x0, first BinaryBlockHeader at +0x10)
// and the ConstructContext doubles as the stream reader.

#include <harness_catalog.h>
#include <string.h>

#include <nw4r/ut/ut_ArchiveFontBase.hpp>
#include <nw4r/ut/ut_ResFontBase.h>
#include <nw4r/ut/ut_algorithm.h>
#include <nw4r/ut/ut_binaryFileFormat.h>

namespace nw4r {
namespace ut {
namespace detail {

class ArchiveFontBase : public ResFontBase {
public:
    class CachedStreamReader;
    struct ConstructContext;

public:
    ArchiveFontBase();
    virtual ~ArchiveFontBase(); // at 0x8

    void SetResourceBuffer(void* pBuffer, FontInformation* pInfo, u16* pWidth);
    void* RemoveResourceBuffer();

    static bool IsValidResource(const void* pResource, u32 size);

    // ------------------------------------------------------------------
    // Streaming construct machinery
    // ------------------------------------------------------------------
    class CachedStreamReader {
    public:
        void Init();
        void Attach(const void* pStream, u32 size);
        u32 GetRemain() const;
        u32 Skip(u32 size) {
            size = ut::Min(size, GetRemain());
            u32 buffered = mBufferEnd - mBufferPos;
            if (buffered > size) {
                mBufferPos += size;
            } else {
                mBufferPos = mBufferEnd;
                mStreamPos += size - buffered;
            }
            return size;
        }
        void CopyTo(void* pDst, u32 size);
        void CopyToMove(u8* pDst, u32 size) {
            u32 buffered = mBufferEnd - mBufferPos;
            if (buffered >= size) {
                memmove(pDst, mBufferPos, size);
                mBufferPos += size;
            } else {
                u32 rest = size - buffered;
                memmove(pDst, mBufferPos, buffered);
                memmove(pDst + buffered, mStreamPos, rest);
                mBufferPos = mBufferEnd;
                mStreamPos += rest;
            }
        }
        int RequestData(ConstructContext* pCtx, u32 size);

        u8* mStreamStart;  // at 0x00
        u8* mStreamPos;    // at 0x04
        u8* mStreamEnd;    // at 0x08
        u8* mBufferStart;  // at 0x0C
        u8* mBufferPos;    // at 0x10
        u8* mBufferEnd;    // at 0x14
        u32 mLastSize;     // at 0x18
    };

    struct ConstructContext {
        u32 field_0x0;  // at 0x00
        u32 field_0x4;  // at 0x04
        u32 field_0x8;  // at 0x08
        u32 field_0xC;  // at 0x0C
        u32 field_0x10; // at 0x10
        u32 field_0x14; // at 0x14
        u32 field_0x18; // at 0x18
        u32 field_0x1C; // at 0x1C
        u32 field_0x20; // at 0x20
        u32 field_0x24; // at 0x24
        u32 field_0x28; // at 0x28
        u32 field_0x2C; // at 0x2C
        u32 field_0x30; // at 0x30
        u32 field_0x34; // at 0x34
        u32 field_0x38; // at 0x38
        u32 field_0x3C; // at 0x3C
        u32 field_0x40; // at 0x40
        u32 field_0x44; // at 0x44
        u32 field_0x48; // at 0x48
        u32 field_0x4C; // at 0x4C
        u32 field_0x50; // at 0x50
        u32 field_0x54; // at 0x54
        u32 field_0x58; // at 0x58
        u32 field_0x5C; // at 0x5C
        u16 field_0x60; // at 0x60
        u16 field_0x62; // at 0x62
    };

    static bool IncludeName(const char* pList, const char* pName);

    virtual bool HasGlyph(u16 ch) const; // at 0x54

    virtual CharWidths GetCharWidths(u16 ch) const; // at 0x4C

    u16 AdjustIndex(u16 index) const;

    int RequestData(ConstructContext* pCtx, CachedStreamReader* pReader, u32 size);

    static int ConstructOpCopy(ConstructContext* pCtx,
                               CachedStreamReader* pReader);

    static int ConstructOpSkip(ConstructContext* pCtx,
                               CachedStreamReader* pReader);

    static int ConstructOpAnalyzeFINF(ConstructContext* pCtx,
                                      CachedStreamReader* pReader);
    static int ConstructOpAnalyzeCMAP(ConstructContext* pCtx,
                                      CachedStreamReader* pReader);
    static int ConstructOpAnalyzeCWDH(ConstructContext* pCtx,
                                      CachedStreamReader* pReader);
    static int ConstructOpFatalError(ConstructContext* pCtx,
                                     CachedStreamReader* pReader);

    static int ConstructOpDispatch(ConstructContext* pCtx,
                                   CachedStreamReader* pReader);
    static int ConstructOpAnalyzeFileHeader(ConstructContext* pCtx,
                                            CachedStreamReader* pReader);
    static int ConstructOpAnalyzeTGLP(ConstructContext* pCtx,
                                      CachedStreamReader* pReader);

private:
    u16* mWidth; // at 0x1C
};

/******************************************************************************
 *
 * Constructor / destructor
 *
 ******************************************************************************/

// dont_inline: retail's PackedFont ctor CALLS this base ctor (bl
// __ct__ArchiveFontBase) rather than letting -ipa inline+DSE it away when the
// derived vptr overwrites (CScnBloom.cpp pattern).
ArchiveFontBase::ArchiveFontBase() : mWidth(NULL) {}

ArchiveFontBase::~ArchiveFontBase() {}

/******************************************************************************
 *
 * Resource management
 *
 ******************************************************************************/

void ArchiveFontBase::SetResourceBuffer(void* pBuffer, FontInformation* pInfo,
                                        u16* pWidth) {
    ResFontBase::SetResourceBuffer(pBuffer, pInfo);
    mWidth = pWidth;
}

void* ArchiveFontBase::RemoveResourceBuffer() {
    mWidth = NULL;
    return ResFontBase::RemoveResourceBuffer();
}

/******************************************************************************
 *
 * Validation
 *
 ******************************************************************************/

bool ArchiveFontBase::IsValidResource(const void* pResource, u32 size) {
    const BinaryFileHeader* pHeader =
        static_cast<const BinaryFileHeader*>(pResource);

    if (!IsValidBinaryFile(pHeader, 0x52464E41 /* 'RFNA' */,
                           NW4R_VERSION(1, 4), 2)) {
        return false;
    }

    // First block must be the glyph block ('GLGR'); its header lives at +0x10.
    const BinaryBlockHeader* pBlock =
        reinterpret_cast<const BinaryBlockHeader*>(pHeader + 1);

    if (pBlock->kind != 0x474C4752 /* 'GLGR' */) {
        return false;
    }

    // The resource must be large enough to contain the first block
    // (block size + its 0x10-byte header). Unsigned >= via MWCC's
    // branchless compare idiom.
    u32 blockEnd = pBlock->size + 0x10;
    return size >= blockEnd;
}

/******************************************************************************
 *
 * Construct machinery
 *
 ******************************************************************************/

int ArchiveFontBase::RequestData(ConstructContext* pCtx,
                                 CachedStreamReader* pReader, u32 size) {
    // The construct context aliases the font object being built (in-place
    // construction): accumulate the consumed-byte total on this->0x18.
    ConstructContext* pSelf = reinterpret_cast<ConstructContext*>(this);
    pSelf->field_0x18 +=
        (pCtx->field_0x4 - pCtx->field_0x0) + (pCtx->field_0x10 - pCtx->field_0xC);

    // Note: retail passes the reader pointer where the size argument belongs
    // (the size parameter is unused).
    int result = reinterpret_cast<CachedStreamReader*>(pCtx)->RequestData(
        pSelf, reinterpret_cast<u32>(pReader));
    int ret = 2;
    if (result != 0) {
        ret = 0;
    }
    return ret;
}

int ArchiveFontBase::ConstructOpAnalyzeFINF(ConstructContext* pCtx,
                                            CachedStreamReader* pReader) {
    if (pCtx->field_0x48 - pCtx->field_0x4C < pCtx->field_0x14 - 8) {
        return 2;
    }

    pCtx->field_0x54 = pCtx->field_0x14 - 8;
    pCtx->field_0x0 =
        *reinterpret_cast<volatile u32*>(&pCtx->field_0x4C);
    pCtx->field_0xC = 9;
    pCtx->field_0x50 = 0;
    return 3;
}

int ArchiveFontBase::CachedStreamReader::RequestData(ConstructContext* pCtx,
                                                     u32 size) {
    u32 remain = GetRemain();
    if (remain == 0) {
        mBufferStart = 0;
        mBufferPos = 0;
        mBufferEnd = 0;
        mLastSize = 0;
    } else {
        if (pCtx->field_0x48 - pCtx->field_0x4C < size * 2) {
            return 0;
        }

        u8* pDst = reinterpret_cast<u8*>(
                       *reinterpret_cast<volatile u32*>(&pCtx->field_0x4C)) +
                   size;

        CopyToMove(pDst, remain);

        mBufferStart = pDst;
        mBufferPos = pDst;
        mBufferEnd = pDst + remain;
        mLastSize = size;
    }
    return 1;
}

int ArchiveFontBase::ConstructOpDispatch(ConstructContext* pCtx,
                                         CachedStreamReader* pReader) {
    if (pCtx->field_0x5C >= pCtx->field_0x58) {
        return 1;
    }

    // Need at least an 8-byte block header available across the stream and
    // the font buffer.
    // Diffs are unsigned (retail compares with cmpli).
    if ((u32)(pReader->mStreamEnd - pReader->mStreamPos) +
            (u32)(pReader->mBufferEnd - pReader->mBufferPos) <
        0x8) {
        // Accumulate consumed bytes on the aliased font object, then pull in
        // one more chunk.
        pCtx->field_0x18 = pCtx->field_0x18 +
                           (pReader->mStreamPos - pReader->mStreamStart) +
                           (pReader->mBufferPos - pReader->mBufferStart);
        int result = pReader->RequestData(pCtx, 0x8);
        int ret = 2;
        if (result != 0) {
            ret = 0;
        }
        return ret;
    }

    // Copy the block header (kind + size) into the context at +0x10.
    // Retail recomputes the buffered count here (no CSE across the capacity
    // check), so force the reload with volatile reads.
    int remaining;
    void* pDst;
    u32 avail;

    u32 bufferedPos = *reinterpret_cast<volatile u32*>(&pReader->mBufferPos);
    avail = *reinterpret_cast<volatile u32*>(&pReader->mBufferEnd) - bufferedPos;
    pDst = &pCtx->field_0x10;
    if (avail >= 0x8) {
        memcpy(pDst, reinterpret_cast<u8*>(bufferedPos), 0x8);
        pReader->mBufferPos += 0x8;
    } else {
        // Wrap: consume the buffer tail, then the rest from the stream.
        remaining = 0x8 - avail;
        memcpy(pDst, reinterpret_cast<u8*>(bufferedPos), avail);
        memcpy(static_cast<u8*>(pDst) + avail, pReader->mStreamPos,
               remaining);
        pReader->mBufferPos = pReader->mBufferEnd;
        pReader->mStreamPos += remaining;
    }

    // Dispatch on the block kind to the per-block analyzer.
    switch (pCtx->field_0x10) {
    case 0x474C4752: // 'GLGR'
        pCtx->field_0xC = 2;
        break;
    case 0x46494E46: // 'FINF'
        pCtx->field_0xC = 3;
        break;
    case 0x434D4150: // 'CMAP'
        pCtx->field_0xC = 4;
        break;
    // NOTE: retail's compare literal for this block kind is 0x43574448 (not
    // the ASCII 'CWHD' = 0x43574844); kept byte-identical to retail.
    case 0x43574448:
        pCtx->field_0xC = 5;
        break;
    case 0x54474C50: // 'TGLP'
        pCtx->field_0xC = 6;
        break;
    default:
        pCtx->field_0xC = 0xC;
        return 2;
    }

    pCtx->field_0x5C += 1;
    pCtx->field_0x4C = (pCtx->field_0x4C + 3) & ~3;
    return 3;
}

int ArchiveFontBase::ConstructOpAnalyzeFileHeader(ConstructContext* pCtx,
                                                  CachedStreamReader* pReader) {
    // Need at least a full 0x10-byte block header available across the stream
    // and the font buffer. Diffs are unsigned (retail compares with cmplwi).
    u8* bufferPos = pReader->mBufferPos;
    u8* bufferEnd = pReader->mBufferEnd;
    u8* streamPos = pReader->mStreamPos;
    u8* streamEnd = pReader->mStreamEnd;

    if ((u32)(streamEnd - streamPos) + (u32)(bufferEnd - bufferPos) < 0x10) {
        // Accumulate the total consumed-byte count on the aliased font
        // object (both cursor offsets measured from their buffer starts).
        u32 total = pCtx->field_0x18 +
                    (u32)(streamPos - pReader->mStreamStart);
        pCtx->field_0x18 =
            (u32)(bufferPos - pReader->mBufferStart) + total;
        int result = pReader->RequestData(pCtx, 0x10);
        int ret = 2;
        if (result != 0) {
            ret = 0;
        }
        return ret;
    }

    if (pCtx->field_0x48 - pCtx->field_0x4C < 0x10) {
        return 2;
    }

    // Retail recomputes the buffered count here (fresh loads past the branch).
    // Declaration order drives callee-saved coloring: remaining -> r29,
    // pDst -> r28, avail -> r27 (retail).
    int remaining;
    void* pDst;
    u32 avail;

    u32 bufferedPos =
        *reinterpret_cast<volatile u32*>(&pReader->mBufferPos);
    avail = *reinterpret_cast<volatile u32*>(&pReader->mBufferEnd) -
            bufferedPos;
    pDst = reinterpret_cast<void*>(
        *reinterpret_cast<volatile u32*>(&pCtx->field_0x4C));
    if (avail >= 0x10) {
        memcpy(pDst, reinterpret_cast<u8*>(bufferedPos), 0x10);
        pReader->mBufferPos += 0x10;
    } else {
        // Wrap: consume the buffer tail, then the rest from the stream.
        remaining = 0x10 - avail;
        memcpy(pDst, reinterpret_cast<u8*>(bufferedPos), avail);
        memcpy(static_cast<u8*>(pDst) + avail, pReader->mStreamPos,
               remaining);
        pReader->mBufferPos = pReader->mBufferEnd;
        pReader->mStreamPos += remaining;
    }

    pCtx->field_0xC = 0;
    return 3;
}

int ArchiveFontBase::ConstructOpAnalyzeTGLP(ConstructContext* pCtx,
                                            CachedStreamReader* pReader) {
    // Need at least a full 0x18-byte TGLP header available across the stream
    // and the font buffer. Diffs are unsigned (retail compares with cmplwi).
    if ((u32)(pReader->mStreamEnd - pReader->mStreamPos) +
            (u32)(pReader->mBufferEnd - pReader->mBufferPos) <
        0x18) {
        // Accumulate consumed bytes on the aliased font object, then pull in
        // one more chunk.
        pCtx->field_0x18 = pCtx->field_0x18 +
                           (pReader->mStreamPos - pReader->mStreamStart) +
                           (pReader->mBufferPos - pReader->mBufferStart);
        int result = pReader->RequestData(pCtx, 0x18);
        int ret = 2;
        if (result != 0) {
            ret = 0;
        }
        return ret;
    }

    if (pCtx->field_0x48 - pCtx->field_0x4C < 0x18) {
        return 2;
    }

    // The context's first word aliases the FontInformation of the font being
    // built: point its glyph sheet at the current write position.
    // Retail reloads the write position past the capacity check (no CSE).
    u32 glyphPos = *reinterpret_cast<volatile u32*>(&pCtx->field_0x4C);
    reinterpret_cast<FontInformation*>(pCtx->field_0x0)->pGlyph =
        reinterpret_cast<FontTextureGlyph*>(glyphPos);

    u32 buffered = pReader->mBufferEnd - pReader->mBufferPos;
    u8* dst = reinterpret_cast<u8*>(pCtx->field_0x4C);
    if (buffered >= 0x18) {
        memcpy(dst, pReader->mBufferPos, 0x18);
        pReader->mBufferPos += 0x18;
    } else {
        u32 rest = 0x18 - buffered;
        memcpy(dst, pReader->mBufferPos, buffered);
        memcpy(dst + buffered, pReader->mStreamPos, rest);
        pReader->mBufferPos = pReader->mBufferEnd;
        pReader->mStreamPos += rest;
    }

    pCtx->field_0x4C += 0x18;
    u32 reverse = (reinterpret_cast<FontInformation*>(pCtx->field_0x0)
                       ->pGlyph->sheetFormat >>
                   15) &
                  1;
    reinterpret_cast<FontInformation*>(pCtx->field_0x0)->pGlyph->sheetFormat &=
        0x7FFF;

    u16 count = 0;
    for (int i = 0; i < pCtx->field_0x62; i++) {
        if (reinterpret_cast<const u16*>(pCtx->field_0x40)[i] != 0xFFFF) {
            count++;
        }
    }
    reinterpret_cast<FontInformation*>(pCtx->field_0x0)->pGlyph->sheetNum =
        count;

    // Align the write position to 0x20 and record the sheet image pointer.
    u32 opNext = 7;
    u32 image = reinterpret_cast<u32>(
        reinterpret_cast<FontInformation*>(pCtx->field_0x0)
            ->pGlyph->sheetImage);
    pCtx->field_0x4C = (pCtx->field_0x4C + 0x1F) & ~0x1F;
    reinterpret_cast<FontInformation*>(pCtx->field_0x0)->pGlyph->sheetImage =
        reinterpret_cast<u8*>(pCtx->field_0x4C);

    if (reverse != 0) {
        opNext = 8;
    }

    u32 skipSize =
        image -
        (pCtx->field_0x18 + (pReader->mStreamPos - pReader->mStreamStart) +
         (pReader->mBufferPos - pReader->mBufferStart));
    pCtx->field_0xC = 0xA;
    pCtx->field_0x50 = opNext;
    pCtx->field_0x54 = skipSize;
    return 3;
}

} // namespace detail
} // namespace ut
} // namespace nw4r

namespace nw4r {
namespace ut {
namespace detail {

// ArchiveFontBase::GetCharWidths(u16) const - remaps the glyph index through
// the archive width sheet (inlined AdjustIndex: an unmapped sheet yields
// 0xFFFF), falls back to the alternate char, then forwards to
// ResFontBase::GetCharWidthsFromIndex.
CharWidths ArchiveFontBase::GetCharWidths(u16 ch) const {
    u16 index = GetGlyphIndex(ch);

    if (AdjustIndex(index) == 0xFFFF) {
        index = GetFontInfo()->alterCharIndex;
    }
    return GetCharWidthsFromIndex(index);
}

} // namespace detail
} // namespace ut
} // namespace nw4r
// A glyph exists when its sheet-remapped index is valid.
bool nw4r::ut::detail::ArchiveFontBase::HasGlyph(u16 ch) const {
    u16 index = FindGlyphIndex(ch);

    if (index != 0xFFFF) {
        return AdjustIndex(index) != 0xFFFF;
    }

    return false;
}

// Remaps a glyph index through the archive width table; returns 0xFFFF when
// the glyph's sheet is not resident.
u16 nw4r::ut::detail::ArchiveFontBase::AdjustIndex(u16 index) const {
    const FontTextureGlyph* pGlyph = GetFontInfo()->pGlyph;
    int cellsInASheet = pGlyph->sheetRow * pGlyph->sheetLine;

    u16 mapped = mWidth[index / cellsInASheet];
    if (mapped == 0xFFFF) {
        return 0xFFFF;
    }

    return index - mapped;
}

// Returns true if pName appears in the comma-separated pList (entries may be
// padded with spaces on either side of the name).
bool nw4r::ut::detail::ArchiveFontBase::IncludeName(const char* pList, const char* pName) {
    u32 len = strlen(pName);
    const char* pIt = pList - 1;

    while (true) {
        pIt = strstr(pIt + 1, pName);
        if (pIt == NULL) {
            return false;
        }

        // The match must start at a list boundary: either the very start of
        // the list or right after a comma (skipping back over spaces).
        const char* pCheck = pIt;
        if (pCheck != pList) {
            pCheck--;
            while (pCheck > pList && *pCheck == ' ') {
                pCheck--;
            }
            if (*pCheck != ',') {
                continue;
            }
        }

        // The match must also end at a boundary: skip spaces after the name
        // and require the next character to be the entry terminator.
        const char* pEnd = strchr(pIt, ',');
        u32 entryLen =
            (pEnd != NULL) ? (u32)(pEnd - pIt) : strlen(pIt);
        const char* pAfter = pIt + len;
        const char* pStop = pIt + entryLen;
        while (pAfter < pStop && *pAfter == ' ') {
            pAfter++;
        }
        if (pAfter == pStop) {
            return true;
        }
    }
}

int nw4r::ut::detail::ArchiveFontBase::ConstructOpAnalyzeCMAP(ConstructContext* pCtx,
                                                              CachedStreamReader* pReader) {
    // Link the new code map after the previous one (or as the font's first).
    FontCodeMap* pMap = reinterpret_cast<FontCodeMap*>(pCtx->field_0x4C);
    if (pCtx->field_0x8 != 0) {
        reinterpret_cast<FontCodeMap*>(pCtx->field_0x8)->pNext = pMap;
    } else {
        reinterpret_cast<FontInformation*>(pCtx->field_0x0)->pMap = pMap;
    }
    pCtx->field_0x8 = reinterpret_cast<u32>(pMap);

    if (pCtx->field_0x48 - pCtx->field_0x4C < pCtx->field_0x14 - 8) {
        return 2;
    }

    pCtx->field_0x54 = pCtx->field_0x14 - 8;
    pCtx->field_0xC = 9;
    pCtx->field_0x50 = 0;
    return 3;
}

int nw4r::ut::detail::ArchiveFontBase::ConstructOpAnalyzeCWDH(ConstructContext* pCtx,
                                                              CachedStreamReader* pReader) {
    // Link the new width block after the previous one (or as the font's first).
    FontWidth* pWidth = reinterpret_cast<FontWidth*>(pCtx->field_0x4C);
    if (pCtx->field_0x4 != 0) {
        reinterpret_cast<FontWidth*>(pCtx->field_0x4)->pNext = pWidth;
    } else {
        reinterpret_cast<FontInformation*>(pCtx->field_0x0)->pWidth = pWidth;
    }
    pCtx->field_0x4 = reinterpret_cast<u32>(pWidth);

    if (pCtx->field_0x48 - pCtx->field_0x4C < pCtx->field_0x14 - 8) {
        return 2;
    }

    pCtx->field_0x54 = pCtx->field_0x14 - 8;
    pCtx->field_0xC = 9;
    pCtx->field_0x50 = 0;
    return 3;
}

int nw4r::ut::detail::ArchiveFontBase::ConstructOpCopy(ConstructContext* pCtx,
                                                       CachedStreamReader* pReader) {
    // Copy as much as the stream cache holds, bounded by the op's remaining
    // byte count. The second clamp re-reads the remaining count like retail
    // (the compiler does not know the first clamp capped it).
    u32 amount = pReader->mStreamEnd - pReader->mStreamPos;
    if (amount > pCtx->field_0x54) {
        amount = pCtx->field_0x54;
    }

    memcpy((void*)pCtx->field_0x4C, pReader->mStreamPos, amount);
    pReader->mStreamPos += amount;
    pCtx->field_0x4C += amount;

    u32 remaining = *reinterpret_cast<volatile u32*>(&pCtx->field_0x54);
    if (amount > remaining) {
        amount = remaining;
    }
    pCtx->field_0x54 -= amount;

    if (pCtx->field_0x54 == 0) {
        pCtx->field_0xC = pCtx->field_0x50;
    } else {
        // Still more to copy: account consumed bytes and pull in more data.
        pCtx->field_0x18 += (pReader->mStreamPos - pReader->mStreamStart) +
                            (pReader->mBufferPos - pReader->mBufferStart);
        int result = pReader->RequestData(pCtx, pCtx->field_0x54);
        int ret = 2;
        if (result != 0) {
            ret = 0;
        }
        return ret;
    }
    return 3;
}

int nw4r::ut::detail::ArchiveFontBase::ConstructOpSkip(ConstructContext* pCtx,
                                                       CachedStreamReader* pReader) {
    // Skip up to what the stream cache holds, bounded by the op's remaining
    // byte count (field_0x54). Retail re-reads the remaining count around the
    // cursor updates, so each clamp/subtract performs its own reload.
    // Retail keeps the call's `this` in a separate copy that interferes with
    // the parameter (both stay live), so it survives as its own register web.
    CachedStreamReader* pStream = pReader;

    u32 amount = pReader->Skip(pCtx->field_0x54);
    amount = ut::Min(amount, pCtx->field_0x54);

    pCtx->field_0x54 -= amount;

    if (pCtx->field_0x54 == 0) {
        pCtx->field_0xC = pCtx->field_0x50;
    } else {
        // Still more to skip: accumulate consumed bytes and pull in more data.
        pCtx->field_0x18 += (pReader->mStreamPos - pReader->mStreamStart) +
                            (pReader->mBufferPos - pReader->mBufferStart);
        int result = pStream->RequestData(pCtx, pCtx->field_0x54);
        int ret = 2;
        if (result != 0) {
            ret = 0;
        }
        return ret;
    }
    return 3;
}

int nw4r::ut::detail::ArchiveFontBase::ConstructOpFatalError(ConstructContext* pCtx,
                                                             CachedStreamReader* pReader) {
    pCtx->field_0xC = 12;
    return 2;
}

void nw4r::ut::detail::ArchiveFontBase::CachedStreamReader::Init() {
    u32* p = reinterpret_cast<u32*>(this);
    p[0] = 0;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0;
    p[4] = 0;
    p[5] = 0;
    p[6] = 0;
}

void nw4r::ut::detail::ArchiveFontBase::CachedStreamReader::Attach(
    const void* pStream, u32 size) {
    u32* p = reinterpret_cast<u32*>(this);
    p[0] = (unsigned int)pStream;
    p[1] = (unsigned int)pStream;
    p[2] = (unsigned int)pStream + size;
}

u32 nw4r::ut::detail::ArchiveFontBase::CachedStreamReader::GetRemain() const {
    return (u32)(mStreamEnd - mStreamPos) +
           (u32)(mBufferEnd - mBufferPos);
}

void nw4r::ut::detail::ArchiveFontBase::CachedStreamReader::CopyTo(
    void* pDst, u32 size) {
    u32 buffered = mBufferEnd - mBufferPos;
    u8* dst = static_cast<u8*>(pDst);
    if (buffered >= size) {
        memcpy(dst, mBufferPos, size);
        mBufferPos += size;
    } else {
        u32 rest = size - buffered;
        memcpy(dst, mBufferPos, buffered);
        memcpy(dst + buffered, mStreamPos, rest);
        mBufferPos = mBufferEnd;
        mStreamPos += rest;
    }
}

