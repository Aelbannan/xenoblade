#pragma once

#include <types.h>

struct BdatHeader;

// Readers for the cells of a table, and helpers for texts. `table` is the name of a table, `bdat` a loaded one, and
// rows count from 1. The callers keep a value in a variable of the same width.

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
