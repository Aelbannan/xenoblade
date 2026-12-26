#pragma once

// The table with the error messages, and the language of the voices.

#include <types.h>

void loadErrMesTable();
void unloadErrMesTable();

// Messages (UTF-8 cells of the code_mes bdat table), named after where they are shown. The three damage labels are
// those that CMenuBattleDamage shows for LABEL_MESSAGE 1 to 3. name-guess: the names.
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
const char* getDamageLabelText1();
const char* getDamageLabelText2();
const char* getDamageLabelText3();
const char* getFixedGemMarkText();
const char* getGemSlotMarkText();
const char* getBannerTitleText();
const char* getBannerSubtitleText();

// The code_mes bdat image per SC language, indexed by CDeviceSC::getLanguage().
extern const u8* sErrMesBdatTable[];

// Paths with a language code, which setVoiceLanguage changes. ahx holds the voices.
extern char* sImePaths[];
extern char* sAhxPaths[];
extern char* sChrPaths[];

char** getImePaths();
char** getAhxPaths();
char** getChrPaths();

void setVoiceLanguage(s32 lang);
