// nw4r::ut::detail::ArchiveFontBase - streaming (in-place) font construction
//
// The archive is read in pieces of any size; ConstructContext keeps the state
// between two pieces. Each ConstructOp* step handles one part of the file.

#include <harness_catalog.h>
#include <string.h>

#include <nw4r/ut/ut_ArchiveFontBase.hpp>
#include <nw4r/ut/ut_algorithm.h>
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
ArchiveFontBase::ArchiveFontBase() : mAdjustTable(NULL) {}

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
                                        u16* pAdjustTable) {
    ResFontBase::SetResourceBuffer(pBuffer, pInfo);
    mAdjustTable = pAdjustTable;
}

void* ArchiveFontBase::RemoveResourceBuffer() {
    mAdjustTable = NULL;
    return ResFontBase::RemoveResourceBuffer();
}

// Index of a glyph among the loaded sheets; 0xFFFF if its sheet is not loaded.
u16 ArchiveFontBase::AdjustIndex(u16 index) const {
    const FontTextureGlyph* pGlyph = GetFontInfo()->pGlyph;
    int cellsInASheet = pGlyph->sheetRow * pGlyph->sheetLine;

    u16 mapped = mAdjustTable[index / cellsInASheet];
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
    pCtx->streamOffset += pReader->GetOffset();
    return pReader->RequestData(pCtx, size) ? CONSTRUCT_MORE_DATA
                                            : CONSTRUCT_ERROR;
}

int ArchiveFontBase::ConstructOpDispatch(ConstructContext* pCtx,
                                         CachedStreamReader* pReader) {
    if (pCtx->blockIndex >= pCtx->numBlock) {
        return CONSTRUCT_FINISH;
    }

    if (pReader->GetRemain() < sizeof(BinaryBlockHeader)) {
        return RequestData(pCtx, pReader, sizeof(BinaryBlockHeader));
    }

    pReader->CopyTo(&pCtx->blockHeader, sizeof(BinaryBlockHeader));

    switch (pCtx->blockHeader.kind) {
    case 'GLGR':
        pCtx->op = CONSTRUCT_OP_ANALYZE_GLGR;
        break;
    case 'FINF':
        pCtx->op = CONSTRUCT_OP_ANALYZE_FINF;
        break;
    case 'CMAP':
        pCtx->op = CONSTRUCT_OP_ANALYZE_CMAP;
        break;
    case 'CWDH':
        pCtx->op = CONSTRUCT_OP_ANALYZE_CWDH;
        break;
    case 'TGLP':
        pCtx->op = CONSTRUCT_OP_ANALYZE_TGLP;
        break;
    default:
        pCtx->op = CONSTRUCT_OP_FATAL_ERROR;
        return CONSTRUCT_ERROR;
    }

    pCtx->blockIndex++;
    pCtx->pBufferPos = static_cast<u8*>(ut::RoundUp(pCtx->pBufferPos, 4));
    return CONSTRUCT_CONTINUE;
}

int ArchiveFontBase::ConstructOpAnalyzeFileHeader(ConstructContext* pCtx,
                                                  CachedStreamReader* pReader) {
    if (pReader->GetRemain() < sizeof(BinaryFileHeader)) {
        return RequestData(pCtx, pReader, sizeof(BinaryFileHeader));
    }

    if (pCtx->GetRemainBufferSize() < sizeof(BinaryFileHeader)) {
        return CONSTRUCT_ERROR;
    }

    // The header stays in the buffer: the 'GLGR' block is analyzed behind it.
    pReader->CopyTo(pCtx->pBufferPos, sizeof(BinaryFileHeader));
    pCtx->op = CONSTRUCT_OP_DISPATCH;
    return CONSTRUCT_CONTINUE;
}

int ArchiveFontBase::ConstructOpAnalyzeFINF(ConstructContext* pCtx,
                                            CachedStreamReader* pReader) {
    u32 size = pCtx->blockHeader.size - sizeof(BinaryBlockHeader);

    if (pCtx->GetRemainBufferSize() < size) {
        return CONSTRUCT_ERROR;
    }

    pCtx->pFontInfo = reinterpret_cast<FontInformation*>(pCtx->pBufferPos);
    pCtx->opSize = size;
    pCtx->op = CONSTRUCT_OP_COPY;
    pCtx->nextOp = CONSTRUCT_OP_DISPATCH;
    return CONSTRUCT_CONTINUE;
}

int ArchiveFontBase::ConstructOpAnalyzeCMAP(ConstructContext* pCtx,
                                            CachedStreamReader* pReader) {
    FontCodeMap* pMap = reinterpret_cast<FontCodeMap*>(pCtx->pBufferPos);

    if (pCtx->pPrevMap != NULL) {
        pCtx->pPrevMap->pNext = pMap;
    } else {
        pCtx->pFontInfo->pMap = pMap;
    }
    pCtx->pPrevMap = pMap;

    u32 size = pCtx->blockHeader.size - sizeof(BinaryBlockHeader);

    if (pCtx->GetRemainBufferSize() < size) {
        return CONSTRUCT_ERROR;
    }

    pCtx->opSize = size;
    pCtx->op = CONSTRUCT_OP_COPY;
    pCtx->nextOp = CONSTRUCT_OP_DISPATCH;
    return CONSTRUCT_CONTINUE;
}

int ArchiveFontBase::ConstructOpAnalyzeCWDH(ConstructContext* pCtx,
                                            CachedStreamReader* pReader) {
    FontWidth* pWidth = reinterpret_cast<FontWidth*>(pCtx->pBufferPos);

    if (pCtx->pPrevWidth != NULL) {
        pCtx->pPrevWidth->pNext = pWidth;
    } else {
        pCtx->pFontInfo->pWidth = pWidth;
    }
    pCtx->pPrevWidth = pWidth;

    u32 size = pCtx->blockHeader.size - sizeof(BinaryBlockHeader);

    if (pCtx->GetRemainBufferSize() < size) {
        return CONSTRUCT_ERROR;
    }

    pCtx->opSize = size;
    pCtx->op = CONSTRUCT_OP_COPY;
    pCtx->nextOp = CONSTRUCT_OP_DISPATCH;
    return CONSTRUCT_CONTINUE;
}

int ArchiveFontBase::ConstructOpAnalyzeTGLP(ConstructContext* pCtx,
                                            CachedStreamReader* pReader) {
    if (pReader->GetRemain() < sizeof(FontTextureGlyph)) {
        return RequestData(pCtx, pReader, sizeof(FontTextureGlyph));
    }

    if (pCtx->GetRemainBufferSize() < sizeof(FontTextureGlyph)) {
        return CONSTRUCT_ERROR;
    }

    pCtx->pFontInfo->pGlyph =
        reinterpret_cast<FontTextureGlyph*>(pCtx->pBufferPos);
    pReader->Read(reinterpret_cast<FontTextureGlyph*>(pCtx->pBufferPos));
    pCtx->pBufferPos += sizeof(FontTextureGlyph);

    // The top bit of the format says that the sheets are compressed.
    u32 isPacked = pCtx->pFontInfo->pGlyph->sheetFormat >> 15 & 1;
    pCtx->pFontInfo->pGlyph->sheetFormat &= 0x7FFF;

    u16 numLoaded = 0;
    for (int i = 0; i < pCtx->numSheet; i++) {
        if (pCtx->pAdjustTable[i] != 0xFFFF) {
            numLoaded++;
        }
    }
    pCtx->pFontInfo->pGlyph->sheetNum = numLoaded;

    // sheetImage is still an offset from the start of the archive.
    u32 imageOffset =
        reinterpret_cast<u32>(pCtx->pFontInfo->pGlyph->sheetImage);
    pCtx->pBufferPos = static_cast<u8*>(ut::RoundUp(pCtx->pBufferPos, 32));
    pCtx->pFontInfo->pGlyph->sheetImage = pCtx->pBufferPos;

    ConstructOp nextOp = isPacked ? CONSTRUCT_OP_PREPAIR_COPY_PACKED_SHEET
                                  : CONSTRUCT_OP_PREPAIR_COPY_SHEET;
    pCtx->opSize = imageOffset - (pCtx->streamOffset + pReader->GetOffset());
    pCtx->op = CONSTRUCT_OP_SKIP;
    pCtx->nextOp = nextOp;
    return CONSTRUCT_CONTINUE;
}

int ArchiveFontBase::ConstructOpCopy(ConstructContext* pCtx,
                                     CachedStreamReader* pReader) {
    u32 size = ut::Min<u32>(pReader->mStreamEnd - pReader->mStreamPos,
                            pCtx->opSize);
    memcpy(pCtx->pBufferPos, pReader->mStreamPos, size);
    pReader->mStreamPos += size;
    pCtx->pBufferPos += size;
    pCtx->opSize -= ut::Min(size, pCtx->opSize);

    if (pCtx->opSize == 0) {
        pCtx->op = pCtx->nextOp;
    } else {
        return RequestData(pCtx, pReader, pCtx->opSize);
    }
    return CONSTRUCT_CONTINUE;
}

int ArchiveFontBase::ConstructOpSkip(ConstructContext* pCtx,
                                     CachedStreamReader* pReader) {
    u32 size = pReader->Skip(pCtx->opSize);
    pCtx->opSize -= ut::Min(size, pCtx->opSize);

    if (pCtx->opSize == 0) {
        pCtx->op = pCtx->nextOp;
    } else {
        return RequestData(pCtx, pReader, pCtx->opSize);
    }
    return CONSTRUCT_CONTINUE;
}

int ArchiveFontBase::ConstructOpFatalError(ConstructContext* pCtx,
                                           CachedStreamReader* pReader) {
    pCtx->op = CONSTRUCT_OP_FATAL_ERROR;
    return CONSTRUCT_ERROR;
}

/******************************************************************************
 *
 * CachedStreamReader
 *
 ******************************************************************************/

void ArchiveFontBase::CachedStreamReader::Init() {
    mStreamBegin = NULL;
    mStreamPos = NULL;
    mStreamEnd = NULL;
    mBufferBegin = NULL;
    mBufferPos = NULL;
    mBufferEnd = NULL;
    mRequestSize = 0;
}

void ArchiveFontBase::CachedStreamReader::Attach(const void* pStream,
                                                 u32 size) {
    const u8* pBegin = static_cast<const u8*>(pStream);

    mStreamBegin = pBegin;
    mStreamPos = pBegin;
    mStreamEnd = pBegin + size;
}

u32 ArchiveFontBase::CachedStreamReader::GetRemain() const {
    return (mStreamEnd - mStreamPos) + (mBufferEnd - mBufferPos);
}

void ArchiveFontBase::CachedStreamReader::CopyTo(void* pDst, u32 size) {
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
        mBufferBegin = NULL;
        mBufferPos = NULL;
        mBufferEnd = NULL;
        mRequestSize = 0;
    } else {
        if (pCtx->GetRemainBufferSize() < size * 2) {
            return 0;
        }

        u8* pDst = pCtx->pBufferPos + size;

        CopyToMove(pDst, remain);

        mBufferBegin = pDst;
        mBufferPos = pDst;
        mBufferEnd = pDst + remain;
        mRequestSize = size;
    }
    return 1;
}

} // namespace detail
} // namespace ut
} // namespace nw4r
