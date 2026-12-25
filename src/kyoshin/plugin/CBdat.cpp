// The loaded bdat files and the search in their columns. The name of this file is a guess.

#include "kyoshin/plugin/ocBdat.hpp"
#include <string.h>

// name-guess: the seven loaded files; there is room for eight.
BdatNameIndexHdr* sBdatTables[8];

CBdat* CBdat::getInstance() {
    static CBdat instance;
    return &instance;
}

void CBdat::clearEntries() {
    sBdatTables[0] = nullptr;
    sBdatTables[1] = nullptr;
    sBdatTables[2] = nullptr;
    sBdatTables[3] = nullptr;
    sBdatTables[4] = nullptr;
    sBdatTables[5] = nullptr;
    sBdatTables[6] = nullptr;
}

void CBdat::setBdatEntry(u32 idx, void* p) {
    BdatNameIndexHdr* file = static_cast<BdatNameIndexHdr*>(p);
    sBdatTables[idx] = file;
    decodeEntries(file);
}

// Forget a loaded table file.
void CBdat::clearEntry(u32 idx) {
    sBdatTables[idx] = nullptr;
}

BdatHeader* CBdat::getFP(const char* pName) {
    BdatNameIndexHdr** tableSlot;
    BdatNameIndexHdr* hdr;
    s32 tableIdx;
    char* entry;
    BdatHeader* table;
    s32 lo;

    tableSlot = sBdatTables;
    tableIdx = 0;
    while (tableIdx < 7) {
        hdr = *tableSlot;
        if (hdr != nullptr) {
            char* base = reinterpret_cast<char*>(hdr);
            lo = 0;
            s32 hi = hdr->count;
            while (lo < hi) {
                s32 mid = (lo + hi) / 2;
                entry = base + *(u32*)(base + (mid * 4 + 8));
                table = reinterpret_cast<BdatHeader*>(entry);
                s32 cmp = strcmp(entry + table->nameOff, pName);
                if (cmp < 0) {
                    lo = static_cast<s32>(mid + 1);
                } else if (cmp > 0) {
                    hi = static_cast<s32>(mid);
                } else {
                    return table;
                }
            }
        }
        tableIdx++;
        tableSlot++;
    }
    return nullptr;
}

// name-guess: what lies at the offset from the start of a table.
template <typename T> static inline const T* tablePtr(const BdatHeader* bdat, u32 offset) {
    return reinterpret_cast<const T*>(reinterpret_cast<const char*>(bdat) + offset);
}

// name-guess: turns a row id into a row index; false outside the table.
static inline bool toRowIndex(const BdatHeader* bdat, s32& row) {
    s32 index = row - bdat->rowBase;
    if (bdat->maxRow < index || index < 0) {
        return false;
    }
    row = index;
    return true;
}

// name-guess: cell of a value column in the row with this index, 0 for the other columns.
static inline u32 readValueCell(const BdatHeader* bdat, const BdatColEntry* col, s32 row) {
    const char* base = reinterpret_cast<const char*>(bdat);
    const BdatColHdrValue* colHdr = reinterpret_cast<const BdatColHdrValue*>(base + col->colHdrRel);
    if (colHdr->type != 1) {
        return 0;
    }
    const char* data = base + bdat->dataOff;
    data += row * bdat->stride;
    data += colHdr->dataOff;
    return CBdat::decodeValue(bdat, data, colHdr->elemType);
}

const BdatColEntry* CBdat::findColumnEntry(const BdatHeader* bdat, const char* col) {
    if (bdat == nullptr) {
        return nullptr;
    }
    u16 bucketCount = bdat->bucketCount;
    const u16* buckets = tablePtr<u16>(bdat, bdat->hashBaseOff);
    int length = strlen(col);
    if (length > 8) {
        length = 8;
    }
    int hash = 0;
    for (int i = 0; i < length; i++) {
        hash = hash * 7 + static_cast<s8>(col[i]);
    }
    u16 offset = buckets[static_cast<u32>(hash) % bucketCount];
    if (offset == 0) {
        return nullptr;
    }
    const BdatColEntry* entry = tablePtr<BdatColEntry>(bdat, offset);
    while (true) {
        if (strcmp(col, entry->name) == 0) {
            return entry;
        }
        offset = entry->nextOff;
        if (offset == 0) {
            break;
        }
        entry = tablePtr<BdatColEntry>(bdat, offset);
    }
    return nullptr;
}

// Cell of a value column in the row, 0 outside the table.
BdatValue getBdatStringColumnValue(const BdatHeader* bdat, const char* col, s32 index) {
    BdatValue value;
    value.w = 0;
    const BdatColEntry* colEntry = CBdat::findColumnEntry(bdat, col);
    if (colEntry == nullptr) {
        return value;
    }
    value.w = CBdat::readCell(bdat, col, colEntry, index);
    return value;
}

u32 CBdat::queryCell(const BdatHeader* bdat, const char* col, s32 row, s32 index) {
    if (bdat == nullptr) {
        return 0;
    }
    const BdatColEntry* colEntry = CBdat::findColumnEntry(bdat, col);
    if (colEntry == nullptr) {
        return 0;
    }
    if (bdat == nullptr) {
        return 0;
    }
    if (!toRowIndex(bdat, row)) {
        return 0;
    }
    return readBdatArrayCell(bdat, colEntry, row, index);
}

u32 CBdat::getArrayCount(const BdatHeader* bdat, const char* col) {
    if (bdat == nullptr) {
        return 0;
    }
    const BdatColEntry* colEntry = CBdat::findColumnEntry(bdat, col);
    if (colEntry == nullptr) {
        return 0;
    }
    if (bdat == nullptr) {
        return 0;
    }
    const BdatColHdrArray* colHdr = tablePtr<BdatColHdrArray>(bdat, colEntry->colHdrRel);
    if (colHdr->type != 2) {
        return 0;
    }
    return colHdr->count;
}

u32 CBdat::getMaxRow(const BdatHeader* bdat) {
    if (bdat == nullptr) {
        return 0;
    }
    return bdat->maxRow;
}

u32 CBdat::readCell(const BdatHeader* bdat, const char*, const BdatColEntry* col, s32 row) {
    if (bdat == nullptr) {
        return 0;
    }
    if (!toRowIndex(bdat, row)) {
        return 0;
    }
    return readValueCell(bdat, col, row);
}

u32 CBdat::getElemType(const BdatHeader* bdat, const char* col) {
    if (bdat == nullptr) {
        return 0;
    }
    const BdatColEntry* colEntry = CBdat::findColumnEntry(bdat, col);
    if (colEntry == nullptr) {
        return 0;
    }
    if (bdat == nullptr) {
        return 0;
    }
    return tablePtr<BdatColHdrValue>(bdat, colEntry->colHdrRel)->elemType;
}

u32 CBdat::getRowBase(const BdatHeader* bdat) {
    if (bdat == nullptr) {
        return 0;
    }
    return bdat->rowBase;
}

u32 CBdat::getFlagValue(const BdatHeader* bdat, const char* col1, s32 row, const char* col2) {
    if (bdat == nullptr) {
        return 0;
    }
    if (!toRowIndex(bdat, row)) {
        return 0;
    }
    const BdatColEntry* valueCol = CBdat::findColumnEntry(bdat, col1);
    if (valueCol == nullptr) {
        return 0;
    }
    const BdatColEntry* flagCol = CBdat::findColumnEntry(bdat, col2);
    if (flagCol == nullptr) {
        return 0;
    }
    const BdatColHdrFlag* flagHdr = tablePtr<BdatColHdrFlag>(bdat, flagCol->colHdrRel);
    // The flag column has to take its bits from the value column.
    do {
        if (flagHdr->type == 3) {
            u16 offset = reinterpret_cast<const char*>(valueCol) - reinterpret_cast<const char*>(bdat);
            if (offset == flagHdr->colEntryRel) {
                break;
            }
        }
        return 0;
    } while (0);
    u32 value = readValueCell(bdat, valueCol, row);
    return (value & flagHdr->mask) >> flagHdr->shift;
}

// Read one BDAT column element of the given type from data,
// widening to u32. A string becomes its address.
u32 CBdat::decodeValue(const BdatHeader* bdat, const void* data, u32 elemType) {
    const BdatValue* cell = static_cast<const BdatValue*>(data);
    BdatValue val;
    val.w = 0;
    switch (elemType) {
    case BDAT_CELL_U8:
        val.b = cell->b;
        break;
    case BDAT_CELL_U16:
        val.h = cell->h;
        break;
    case BDAT_CELL_U32:
        val.w = cell->w;
        break;
    case BDAT_CELL_S8:
        val.b = cell->b;
        break;
    case BDAT_CELL_S16:
        val.s = cell->s;
        break;
    case BDAT_CELL_S32:
        val.w = cell->w;
        break;
    case BDAT_CELL_STRING:
        val.w = reinterpret_cast<uintptr_t>(bdat) + cell->w;
        break;
    case BDAT_CELL_FIXED:
        val.w = cell->w;
        break;
    }
    return val.w;
}

// Element `index` of an array column (column type 2) in the row; 0 outside the array.
u32 readBdatArrayCell(const BdatHeader* bdat, const BdatColEntry* col, s32 row, s32 index) {
    const BdatColHdrArray* colHdr = tablePtr<BdatColHdrArray>(bdat, col->colHdrRel);
    if (colHdr->type != 2) {
        return 0;
    }
    if (colHdr->count <= index) {
        return 0;
    }
    const char* data = tablePtr<char>(bdat, bdat->dataOff);
    data += row * bdat->stride;
    data += colHdr->dataOff;
    int elemType = colHdr->elemType;
    switch (elemType) {
    case BDAT_CELL_U8:
    case BDAT_CELL_S8:
        data += index;
        break;
    case BDAT_CELL_U16:
    case BDAT_CELL_S16:
        data += index * 2;
        break;
    case BDAT_CELL_U32:
    case BDAT_CELL_S32:
    case BDAT_CELL_STRING:
        data += index * 4;
        break;
    default:
        break;
    }
    return CBdat::decodeValue(bdat, data, elemType);
}

// name-guess: unscramble the bytes [start, end) of a bdat table. Each byte pair
// is XORed with two running key bytes; each key byte then advances by the
// scrambled byte it just consumed.
static inline void unscramble(u8* data, int start, int end, u8 keyLo, u8 keyHi) {
    for (int pos = start; pos < end; pos += 2) {
        u8 b = data[pos];
        data[pos] = b ^ keyHi;
        keyHi += b;
        b = data[pos + 1];
        data[pos + 1] = b ^ keyLo;
        keyLo += b;
    }
}

// Unscramble every table of a loaded bdat file that still has
// the scrambled flag. The string block is unscrambled first, then the name/hash
// block, each starting from the complemented scramble key.
void CBdat::decodeEntries(BdatNameIndexHdr* file) {
    u8* base = reinterpret_cast<u8*>(file);
    u32 count = file->count;
    u8* data;
    int start;
    int size;
    u32 i;
    u32* offsets;
    for (i = 0, offsets = file->offsets; i < count; offsets++, i++) {
        data = base + *offsets;
        BdatHeader* table = reinterpret_cast<BdatHeader*>(data);
        if ((table->flags & 2) == 0) {
            continue;
        }
        u16 key = table->scrambleKey;
        u8 seedHi = (key >> 8) & 0xFF;
        u8 seedLo = key & 0xFF;
        start = table->strOff;
        size = table->strLen;
        unscramble(data, start, start + size, ~seedLo, ~seedHi);
        start = table->nameOff;
        int end = table->hashBaseOff;
        unscramble(data, start, end, ~seedLo, ~seedHi);
        table->flags &= ~2;
    }
}
