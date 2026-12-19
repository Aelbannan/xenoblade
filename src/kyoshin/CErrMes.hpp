#pragma once

/**
 * Error-message UI helper (EU region).
 *
 * Trampolines into CBdat for the error-screen bdat index.
 */

#include <types.h>

// Defined in CErrMes.cpp (C++ linkage, retail symbol loadErrMesTable__Fv).
void loadErrMesTable();

// Tail-call trampoline: sets error bdat index 6 and forwards to CBdat.
void touchErrMesEntry();

// Error-screen messages (UTF-8 cells of the code_mes bdat table, by row).
const char* getErrMesText01();
const char* getErrMesText02();
const char* getErrMesText03();
const char* getErrMesText04();
const char* getErrMesText05();
const char* getErrMesText06();
const char* getErrMesText07();
const char* getErrMesText08();
const char* getErrMesText09();
const char* getErrMesText10();
const char* getErrMesText12();
const char* getErrMesText13();
const char* getErrMesText14();
const char* getErrMesText15();
const char* getErrMesText16();
const char* getErrMesText19();
const char* getErrMesText20();

// Small language-entry record patched by setErrMesLanguage. Only bytes +4..+6
// are written by the retail code (two-char language code then '/' separator);
// the leading bytes are unknown/padding.
struct ErrMesLangEntry {
    char field_0; // +0x00
    char field_1; // +0x01
    char field_2; // +0x02
    char field_3; // +0x03
    char mLang0;  // +0x04
    char mLang1;  // +0x05
    char mSep;    // +0x06
};

// Array of bdat table pointers selectable by language (split-1 .data).
extern const u8* lbl_eu_8053A420[];

// Extended language-entry pointer tables (split-1 .data). Each element points
// to an 8-byte .sdata2 string whose +4..+6 bytes are rewritten by
// setErrMesLanguage.
extern ErrMesLangEntry* sErrMesLangTable0[];
extern ErrMesLangEntry* sErrMesLangTable1[];
extern ErrMesLangEntry* sErrMesLangTable2[];
