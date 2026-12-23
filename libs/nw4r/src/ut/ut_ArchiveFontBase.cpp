// nw4r::ut::detail::ArchiveFontBase - streaming (in-place) font construction
//
// The construct machinery aliases the font object's memory over the resource
// buffer: while a font is being built the object bytes are interpreted as the
// archive layout (BinaryFileHeader at +0x0, first BinaryBlockHeader at +0x10)
// and the ConstructContext doubles as the stream reader.

#include <harness_catalog.h>
#include <string.h>

#include <nw4r/ut/ut_ArchiveFontBase.hpp>
#include <nw4r/ut/ut_binaryFileFormat.h>

namespace nw4r {
namespace ut {
namespace detail {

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
 * Glyph queries
 *
 ******************************************************************************/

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

// A glyph exists when its sheet-remapped index is valid.
bool ArchiveFontBase::HasGlyph(u16 ch) const {
    u16 index = FindGlyphIndex(ch);

    if (index != 0xFFFF) {
        return AdjustIndex(index) != 0xFFFF;
    }

    return false;
}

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

// Remaps a glyph index through the archive width table; returns 0xFFFF when
// the glyph's sheet is not resident.
u16 ArchiveFontBase::AdjustIndex(u16 index) const {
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
bool ArchiveFontBase::IncludeName(const char* pList, const char* pName) {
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
    // Accumulate the consumed-byte total before asking for more data.
    pCtx->mStreamOffset += (pReader->mStreamPos - pReader->mStreamStart) +
                        (pReader->mBufferPos - pReader->mBufferStart);

    int result = pReader->RequestData(pCtx, size);
    int ret = 2;
    if (result != 0) {
        ret = 0;
    }
    return ret;
}

int ArchiveFontBase::ConstructOpDispatch(ConstructContext* pCtx,
                                         CachedStreamReader* pReader) {
    if (pCtx->mBlockIndex >= pCtx->mBlockCount) {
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
        pCtx->mStreamOffset = pCtx->mStreamOffset +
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
    pDst = &pCtx->mBlock.kind;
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
    switch (pCtx->mBlock.kind) {
    case 0x474C4752: // 'GLGR'
        pCtx->mOp = CONSTRUCT_OP_ANALYZE_GLGR;
        break;
    case 0x46494E46: // 'FINF'
        pCtx->mOp = CONSTRUCT_OP_ANALYZE_FINF;
        break;
    case 0x434D4150: // 'CMAP'
        pCtx->mOp = CONSTRUCT_OP_ANALYZE_CMAP;
        break;
    // NOTE: retail's compare literal for this block kind is 0x43574448 (not
    // the ASCII 'CWHD' = 0x43574844); kept byte-identical to retail.
    case 0x43574448:
        pCtx->mOp = CONSTRUCT_OP_ANALYZE_CWDH;
        break;
    case 0x54474C50: // 'TGLP'
        pCtx->mOp = CONSTRUCT_OP_ANALYZE_TGLP;
        break;
    default:
        pCtx->mOp = CONSTRUCT_OP_FATAL_ERROR;
        return 2;
    }

    pCtx->mBlockIndex += 1;
    pCtx->mBufferPos = static_cast<u8*>(ut::RoundUp(pCtx->mBufferPos, 4));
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
        u32 total = pCtx->mStreamOffset +
                    (u32)(streamPos - pReader->mStreamStart);
        pCtx->mStreamOffset =
            (u32)(bufferPos - pReader->mBufferStart) + total;
        int result = pReader->RequestData(pCtx, 0x10);
        int ret = 2;
        if (result != 0) {
            ret = 0;
        }
        return ret;
    }

    if (pCtx->GetRemainBufferSize() < 0x10) {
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
    pDst = pCtx->mBufferPos;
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

    pCtx->mOp = CONSTRUCT_OP_DISPATCH;
    return 3;
}

int ArchiveFontBase::ConstructOpAnalyzeFINF(ConstructContext* pCtx,
                                            CachedStreamReader* pReader) {
    if (pCtx->GetRemainBufferSize() < pCtx->mBlock.size - 8) {
        return 2;
    }

    pCtx->mOpSize = pCtx->mBlock.size - 8;
    pCtx->mFontInfo = reinterpret_cast<FontInformation*>(pCtx->mBufferPos);
    pCtx->mOp = CONSTRUCT_OP_COPY;
    pCtx->mNextOp = CONSTRUCT_OP_DISPATCH;
    return 3;
}

int ArchiveFontBase::ConstructOpAnalyzeCMAP(ConstructContext* pCtx,
                                            CachedStreamReader* pReader) {
    // Link the new code map after the previous one (or as the font's first).
    FontCodeMap* pMap = reinterpret_cast<FontCodeMap*>(pCtx->mBufferPos);
    if (pCtx->mLastMap != NULL) {
        pCtx->mLastMap->pNext = pMap;
    } else {
        pCtx->mFontInfo->pMap = pMap;
    }
    pCtx->mLastMap = pMap;

    if (pCtx->GetRemainBufferSize() < pCtx->mBlock.size - 8) {
        return 2;
    }

    pCtx->mOpSize = pCtx->mBlock.size - 8;
    pCtx->mOp = CONSTRUCT_OP_COPY;
    pCtx->mNextOp = CONSTRUCT_OP_DISPATCH;
    return 3;
}

int ArchiveFontBase::ConstructOpAnalyzeCWDH(ConstructContext* pCtx,
                                            CachedStreamReader* pReader) {
    // Link the new width block after the previous one (or as the font's first).
    FontWidth* pWidth = reinterpret_cast<FontWidth*>(pCtx->mBufferPos);
    if (pCtx->mLastWidth != NULL) {
        pCtx->mLastWidth->pNext = pWidth;
    } else {
        pCtx->mFontInfo->pWidth = pWidth;
    }
    pCtx->mLastWidth = pWidth;

    if (pCtx->GetRemainBufferSize() < pCtx->mBlock.size - 8) {
        return 2;
    }

    pCtx->mOpSize = pCtx->mBlock.size - 8;
    pCtx->mOp = CONSTRUCT_OP_COPY;
    pCtx->mNextOp = CONSTRUCT_OP_DISPATCH;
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
        pCtx->mStreamOffset = pCtx->mStreamOffset +
                           (pReader->mStreamPos - pReader->mStreamStart) +
                           (pReader->mBufferPos - pReader->mBufferStart);
        int result = pReader->RequestData(pCtx, 0x18);
        int ret = 2;
        if (result != 0) {
            ret = 0;
        }
        return ret;
    }

    if (pCtx->GetRemainBufferSize() < 0x18) {
        return 2;
    }

    // The context's first word aliases the FontInformation of the font being
    // built: point its glyph sheet at the current write position.
    // Retail reloads the write position past the capacity check (no CSE).
    u8* glyphPos = pCtx->mBufferPos;
    pCtx->mFontInfo->pGlyph =
        reinterpret_cast<FontTextureGlyph*>(glyphPos);

    u32 buffered = pReader->mBufferEnd - pReader->mBufferPos;
    u8* dst = pCtx->mBufferPos;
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

    pCtx->mBufferPos += 0x18;
    u32 reverse = (pCtx->mFontInfo->pGlyph->sheetFormat >> 15) & 1;
    pCtx->mFontInfo->pGlyph->sheetFormat &= 0x7FFF;

    u16 count = 0;
    for (int i = 0; i < pCtx->mSheetCount; i++) {
        if (pCtx->mGlyphMap[i] != 0xFFFF) {
            count++;
        }
    }
    pCtx->mFontInfo->pGlyph->sheetNum = count;

    // Align the write position to 0x20 and record the sheet image pointer.
    u32 opNext = CONSTRUCT_OP_PREPARE_COPY_SHEET;
    u32 image =
        reinterpret_cast<u32>(pCtx->mFontInfo->pGlyph->sheetImage);
    pCtx->mBufferPos = static_cast<u8*>(ut::RoundUp(pCtx->mBufferPos, 32));
    pCtx->mFontInfo->pGlyph->sheetImage = pCtx->mBufferPos;

    if (reverse != 0) {
        opNext = CONSTRUCT_OP_PREPARE_COPY_PACKED_SHEET;
    }

    u32 skipSize =
        image -
        (pCtx->mStreamOffset + (pReader->mStreamPos - pReader->mStreamStart) +
         (pReader->mBufferPos - pReader->mBufferStart));
    pCtx->mOp = CONSTRUCT_OP_SKIP;
    pCtx->mNextOp = opNext;
    pCtx->mOpSize = skipSize;
    return 3;
}

int ArchiveFontBase::ConstructOpCopy(ConstructContext* pCtx,
                                     CachedStreamReader* pReader) {
    // Copy as much as the stream cache holds, bounded by the op's remaining
    // byte count. The second clamp re-reads the remaining count like retail
    // (the compiler does not know the first clamp capped it).
    u32 amount = pReader->mStreamEnd - pReader->mStreamPos;
    if (amount > pCtx->mOpSize) {
        amount = pCtx->mOpSize;
    }

    memcpy(pCtx->mBufferPos, pReader->mStreamPos, amount);
    pReader->mStreamPos += amount;
    pCtx->mBufferPos += amount;

    u32 remaining = pCtx->mOpSize;
    if (amount > remaining) {
        amount = remaining;
    }
    pCtx->mOpSize -= amount;

    if (pCtx->mOpSize == 0) {
        pCtx->mOp = pCtx->mNextOp;
    } else {
        // Still more to copy: account consumed bytes and pull in more data.
        pCtx->mStreamOffset += (pReader->mStreamPos - pReader->mStreamStart) +
                            (pReader->mBufferPos - pReader->mBufferStart);
        int result = pReader->RequestData(pCtx, pCtx->mOpSize);
        int ret = 2;
        if (result != 0) {
            ret = 0;
        }
        return ret;
    }
    return 3;
}

int ArchiveFontBase::ConstructOpSkip(ConstructContext* pCtx,
                                     CachedStreamReader* pReader) {
    // Skip up to what the stream cache holds, bounded by the op's remaining
    // byte count (field_0x54). Retail re-reads the remaining count around the
    // cursor updates, so each clamp/subtract performs its own reload.
    // Retail keeps the call's `this` in a separate copy that interferes with
    // the parameter (both stay live), so it survives as its own register web.
    CachedStreamReader* pStream = pReader;

    u32 amount = pReader->Skip(pCtx->mOpSize);
    amount = ut::Min(amount, pCtx->mOpSize);

    pCtx->mOpSize -= amount;

    if (pCtx->mOpSize == 0) {
        pCtx->mOp = pCtx->mNextOp;
    } else {
        // Still more to skip: accumulate consumed bytes and pull in more data.
        pCtx->mStreamOffset += (pReader->mStreamPos - pReader->mStreamStart) +
                            (pReader->mBufferPos - pReader->mBufferStart);
        int result = pStream->RequestData(pCtx, pCtx->mOpSize);
        int ret = 2;
        if (result != 0) {
            ret = 0;
        }
        return ret;
    }
    return 3;
}

int ArchiveFontBase::ConstructOpFatalError(ConstructContext* pCtx,
                                           CachedStreamReader* pReader) {
    pCtx->mOp = CONSTRUCT_OP_FATAL_ERROR;
    return 2;
}

/******************************************************************************
 *
 * CachedStreamReader
 *
 ******************************************************************************/

void ArchiveFontBase::CachedStreamReader::Init() {
    u32* p = reinterpret_cast<u32*>(this);
    p[0] = 0;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0;
    p[4] = 0;
    p[5] = 0;
    p[6] = 0;
}

void ArchiveFontBase::CachedStreamReader::Attach(
    const void* pStream, u32 size) {
    u32* p = reinterpret_cast<u32*>(this);
    p[0] = (unsigned int)pStream;
    p[1] = (unsigned int)pStream;
    p[2] = (unsigned int)pStream + size;
}

u32 ArchiveFontBase::CachedStreamReader::GetRemain() const {
    return (u32)(mStreamEnd - mStreamPos) +
           (u32)(mBufferEnd - mBufferPos);
}

void ArchiveFontBase::CachedStreamReader::CopyTo(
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

int ArchiveFontBase::CachedStreamReader::RequestData(ConstructContext* pCtx,
                                                     u32 size) {
    u32 remain = GetRemain();
    if (remain == 0) {
        mBufferStart = 0;
        mBufferPos = 0;
        mBufferEnd = 0;
        mLastSize = 0;
    } else {
        if (pCtx->GetRemainBufferSize() < size * 2) {
            return 0;
        }

        u8* pDst = pCtx->mBufferPos + size;

        CopyToMove(pDst, remain);

        mBufferStart = pDst;
        mBufferPos = pDst;
        mBufferEnd = pDst + remain;
        mLastSize = size;
    }
    return 1;
}

} // namespace detail
} // namespace ut
} // namespace nw4r
