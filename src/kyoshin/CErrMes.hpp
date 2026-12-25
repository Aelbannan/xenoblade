#pragma once

// The table with the error messages, and the language of the voices.

#include <types.h>

void loadErrMesTable();

// Tail-call trampoline: sets error bdat index 6 and forwards to CBdat.
void touchErrMesEntry();

// Messages (UTF-8 cells of the code_mes bdat table), named after where they are shown. name-guess: the names.
const char* getNoDiscText();
const char* getDiscErrorText();
const char* getRetryText();
const char* getWiimoteLostText();
const char* getNunchuckLostText();
const char* getClassicLostText();
const char* getNoExtensionText();
const char* getNandErrorText();
const char* getSaveNandErrorText();
const char* getExtraNandErrorText();
const char* getErrMesText12();
const char* getErrMesText13();
const char* getErrMesText14();
const char* getFixedGemMarkText();
const char* getGemSlotMarkText();
const char* getBannerTitleText();
const char* getBannerSubtitleText();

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
