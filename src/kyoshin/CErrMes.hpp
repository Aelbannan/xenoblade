#pragma once

// The table with the error messages, and the language of the voices.

#include <types.h>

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

// The code_mes bdat image per SC language, indexed by CDeviceSC::getLanguage().
extern const u8* sErrMesBdatTable[];

// Paths with a language code, which setErrMesLanguage changes.
extern char* sErrMesLangTable0[];
extern char* sErrMesLangTable1[];
extern char* sErrMesLangTable2[];

char** getErrMesLangTable0();
char** getErrMesLangTable1();
char** getErrMesLangTable2();

void setErrMesLanguage(s32 lang);
