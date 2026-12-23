#pragma once

#include <types.h>
#include "monolib/vm/yvm2.h"

struct BdatHeader;

BdatHeader* getFP(const char* pName);

// A bdat cell value as getBdatStringColumnValue returns it (one 32-bit word).
// Narrow columns are read from its first byte/halfword: retail spills the word
// (stw r3) and reloads it with lbz/lhz/lha +0, which is this union's .b/.h/.s.
union BdatValue {
    u32 w;
    u16 h;
    s16 s;
    u8 b;
    s8 sb;
    char* str;

    // name-guess: const read of the byte column. MWCC keeps this load apart from
    // the caller's own accesses, as CfMapObjList::checkAvail's retail code needs.
    u8 asU8() const { return b; }

    // name-guess: narrow a returned cell word.  CtrlMoveEne_InitMoveList's
    // retail reads each column through a fresh stack word placed below its
    // named locals, the shape an inlined helper's local gives.
    static u8 toU8(u32 word) {
        BdatValue v;
        v.w = word;
        return v.b;
    }
    static u16 toU16(u32 word) {
        BdatValue v;
        v.w = word;
        return v.h;
    }
    static s32 toS32(u32 word) {
        BdatValue v;
        v.w = word;
        return v.w;
    }
    static s16 toS16(u32 word) {
        BdatValue v;
        v.w = word;
        return v.s;
    }
};

#pragma pack(push, 1)

// Fixed header at the start of every bdat table.
struct BdatHeader {
    char magic[4];    // +0x00: "BDAT"
    u8 flags;         // +0x04: bit 1 set while the table is still scrambled
    u8 _05;           // +0x05
    u16 nameOff;      // +0x06: table name; the scrambled name/hash block
                      //        runs from here to hashBaseOff
    u16 stride;       // +0x08: row stride in bytes
    u16 hashBaseOff;  // +0x0A: offset from table start to hash bucket table
    u16 bucketCount;  // +0x0C: number of hash buckets
    u16 dataOff;      // +0x0E: offset from table start to row data
    u16 maxRow;       // +0x10: maximum valid row index
    u16 rowBase;      // +0x12: minimum valid row index (rowBase)
    u16 _14;          // +0x14
    u16 scrambleKey;  // +0x16: seed of both scrambled blocks
    u32 strOff;       // +0x18: scrambled string block offset
    u32 strLen;       // +0x1C: scrambled string block length
};

// Column entry in bdat hash chain.
struct BdatColEntry {
    u16 colHdrRel;    // +0x00: relative offset to column header (from table start)
    u16 nextOff;      // +0x02: next entry offset (0 = end of chain)
    char name[1];     // +0x04: null-terminated name (variable length)
};

// Column header for type 1 (value).
struct BdatColHdrValue {
    u8 type;          // +0x00: 1
    u8 elemType;      // +0x01: element type enum
    u16 dataOff;      // +0x02: column data offset within row
};

// Column header for type 2 (array).
struct BdatColHdrArray {
    u8 type;          // +0x00: 2
    u8 elemType;      // +0x01: element type
    u16 dataOff;      // +0x02: column data offset within row
    u16 count;        // +0x04: array element count
};

// Column header for type 3 (flag).
struct BdatColHdrFlag {
    u8 type;          // +0x00: 3
    u8 shift;         // +0x01: right-shift amount
    u32 mask;         // +0x02: bitmask
    u16 colEntryRel;  // +0x06: relative offset to the value column entry
};

// Name-index table (one loaded bdat file): s32 count at +0x00, then u32 at
// +0x04, then u32 offsets from the file start to each BdatHeader table
// (retail loads each with lwz; the binary search indexes by `mid`).
struct BdatNameIndexHdr {
    s32 count;       // +0x00
    u32 _pad;        // +0x04
    u32 offsets[];   // +0x08 (flexible array of u32 table offsets)
};

#pragma pack(pop)

// Utility class for handling bdat files.
class CBdat {
public:
    static void* clearEntries();
    static void setBdatEntry(u32, void*);
    static void getEntry(u32 val);

    // Raw-table queries; `bdat` is a loaded table image (BdatHeader at +0).
    static void decodeEntries(void* tbl);
    static u32 decodeValue(void* bdat, void* data, u32 type);
    static BdatColEntry* findColumnEntry(void* bdat, const char* col);
    static u32 queryCell(void* bdat, const char* col, s32 row, s32 index);
    static u32 getArrayCount(void* bdat, const char* col);
    static u32 readCell(void* bdat, const char* col, BdatColEntry* colEntry, s32 row);
    static u32 getElemType(void* bdat, const char* col);
    static u32 getFlagValue(void* bdat, const char* col1, s32 row, const char* col2);
    static BdatHeader* getFP(const char* pName) { return ::getFP(pName); }
};

// Table-state helpers (defined in ocBdat.cpp). Retail emits the first two
// unmangled and the row-base query with C++ mangling (Bdat_GetRowBase_B41C__FPv).
extern "C" void* Bdat_GetTable_AA34();
extern "C" u32 Bdat_GetMaxRow_B1EC(void* bdat);
u32 Bdat_GetRowBase_B41C(void* bdat);

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// Canonical declaration of the shared bdat column reader (defining TU:
// ocBdat.cpp; retail signature `u32 (void*, const char*, s32)`). The third
// parameter MUST be spelled s32 (= signed long under MWCC), never int - the
// two are distinct types and extern "C" names cannot be overloaded.
extern "C" u32 getBdatStringColumnValue(void* bdat, const char* col, s32 index);
u32 func_8003B748(void* table, void* col, s32 row, s32 index);
void Bdat_WriteVmArg_B800(VMArg* out, BdatValue* value, u32 type);
int getVal(VMThread* t, void* bdat);
int getArrayVal(VMThread* t, void* bdat);
extern "C" BOOL vmOCRegist(OCData* pOC);





void ocBdatRegist();




