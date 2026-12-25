#pragma once

#include <types.h>

struct BdatHeader;

// Lean public header for kyoshin/code_80135FDC: the BDAT cell readers and the
// string helpers of that unit (C++ linkage). Single canonical declaration of
// each helper -- do NOT re-declare these anywhere else.
//
//   table  = BDAT table name (resolved through getFP)
//   bdat   = already-loaded BDAT file pointer
//   column = column name
//   row    = row id (1-based)
//
// Return widths follow the cell type (u8/u16/s8/s16). Retail callers that
// keep r3 unextended and mask only at the use site store the result in a
// local of the same narrow width (getEIBProgress, CArtsInfo_CalcDmg52/53,
// QstLogInfo_UpdateClearReasonPane); a conversion to a wider local or a cast
// at the call extends at receipt instead.

// --- cells read through a table name ---
u8 BdatGetU8ByTableKey(const char* table, const char* column, u32 row);
u16 BdatGetU16ByTableKey(const char* table, const char* column, u32 row);
s8 BdatGetS8ByTableKey(const char* table, const char* column, u32 row);
s16 BdatGetS16ByTableKey(const char* table, const char* column, u32 row);
char* BdatTouchStringCell(const char* table, const char* column, int row);

// --- cells read through a loaded BDAT file ---
u8 BdatGetU8Direct(BdatHeader* bdat, const char* column, int row);
u16 BdatGetU16Direct(BdatHeader* bdat, const char* column, int row);
int BdatGetS8Direct(BdatHeader* bdat, const char* column, int row);
s16 BdatGetS16Direct(BdatHeader* bdat, const char* column, int row);
char* BdatGetPtrDirect(BdatHeader* bdat, const char* column, int row);

// --- string helpers ---
u32 Utf8ToWcsCopyFix(const char* src, wchar_t* dst, u32 destLen);
void SjisDotToCommaEU(char* str);
int SplitStringTrim(char* src, char delim, char** outTokens);
int SplitWStringTrim(wchar_t* src, wchar_t delim, wchar_t** outTokens);
void WcsToUpperInPlace(wchar_t* str);
