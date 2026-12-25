
#include "kyoshin/CErrMes.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/work/CWorkSystemPack.hpp"

BdatHeader* sErrMesBdatData;  // name-guess

// The code_mes bdat image for each SC language (SC_LANG_JAPANESE .. SC_LANG_ITALIAN).
// The bytes are game text: the build reads them from the disc image (config.yml, extract).
const u8 sErrMesBdatJapanese[] = {
#include "assets/sErrMesBdatJapanese.inc"
};

const u8 sErrMesBdatEnglish[] = {
#include "assets/sErrMesBdatEnglish.inc"
};

const u8 sErrMesBdatGerman[] = {
#include "assets/sErrMesBdatGerman.inc"
};

const u8 sErrMesBdatFrench[] = {
#include "assets/sErrMesBdatFrench.inc"
};

const u8 sErrMesBdatSpanish[] = {
#include "assets/sErrMesBdatSpanish.inc"
};

const u8 sErrMesBdatItalian[] = {
#include "assets/sErrMesBdatItalian.inc"
};

const u8* sErrMesBdatTable[6] = {
    sErrMesBdatJapanese,
    sErrMesBdatEnglish,
    sErrMesBdatGerman,
    sErrMesBdatFrench,
    sErrMesBdatSpanish,
    sErrMesBdatItalian,
};

// Loads the table with the error messages of the console's language.
void loadErrMesTable() {
    u8 lang = CDeviceSC::getLanguage();
    if (lang > 5) {
        lang = 1;
    }
    CBdat::setBdatEntry(6, (void*)sErrMesBdatTable[lang]);
    sErrMesBdatData = CBdat::getFP("code_mes");
}

void touchErrMesEntry() { CBdat::clearEntry(6); }

// Error-screen message N: the UTF-8 "name" cell of row N of the code_mes table.
static inline const char* getErrMesText(s32 index) {
    return getBdatStringColumnValue(sErrMesBdatData, "name", index).str;
}

const char* getNoDiscText() { return getErrMesText(1); }

const char* getDiscErrorText() { return getErrMesText(2); }

const char* getRetryText() { return getErrMesText(3); }

const char* getWiimoteLostText() { return getErrMesText(4); }

const char* getNunchuckLostText() { return getErrMesText(5); }

const char* getClassicLostText() { return getErrMesText(6); }

const char* getNoExtensionText() { return getErrMesText(7); }

const char* getNandErrorText() { return getErrMesText(8); }

const char* getSaveNandErrorText() { return getErrMesText(9); }

const char* getExtraNandErrorText() { return getErrMesText(10); }

const char* getErrMesText12() { return getErrMesText(12); }

const char* getErrMesText13() { return getErrMesText(13); }

const char* getErrMesText14() { return getErrMesText(14); }

const char* getFixedGemMarkText() { return getErrMesText(15); }

const char* getGemSlotMarkText() { return getErrMesText(16); }

const char* getBannerTitleText() { return getErrMesText(19); }

const char* getBannerSubtitleText() { return getErrMesText(20); }

char* sErrMesLangTable0[8] = { "ime/jp1", "ime/en2", "ime/en3", "ime/en4", "ime/en5", "ime/en6", "ime/en7", nullptr };

char* sErrMesLangTable1[8] = { "ahx/jp1", "ahx/en2", "ahx/en3", "ahx/en4", "ahx/en5", "ahx/en6", "ahx/en7", nullptr };

char* sErrMesLangTable2[8] = { "chr/jp1", "chr/en2", "chr/en3", "chr/en4", "chr/en5", "chr/en6", "chr/en7", nullptr };

char** getErrMesLangTable0() { return sErrMesLangTable0; }

char** getErrMesLangTable1() { return sErrMesLangTable1; }

char** getErrMesLangTable2() { return sErrMesLangTable2; }

// Points the paths of the voice and character files at the Japanese or English directory. The digit behind the
// language code only keeps the paths apart and becomes a slash.
void setErrMesLanguage(s32 lang) {
    // Reset the '/' separator byte on every entry of all three tables.
    int i;
    for (i = 0; i < 7; i++) {
        sErrMesLangTable0[i][6] = '/';
        sErrMesLangTable1[i][6] = '/';
        sErrMesLangTable2[i][6] = '/';
    }

    // Pick the two-char language code ('en' or 'jp') from the argument.
    char firstLetter = 'e';
    char secondLetter = 'n';
    if (lang != 0) { firstLetter = 'j'; secondLetter = 'p'; }
    bool changed = false;
    for (i = 1; i < 7; i++) {
        sErrMesLangTable0[i][4] = firstLetter;
        sErrMesLangTable0[i][5] = secondLetter;
        // Only the middle table reports whether anything actually changed.
        if (sErrMesLangTable1[i][4] != firstLetter || sErrMesLangTable1[i][5] != secondLetter) {
            changed = true;
        }
        sErrMesLangTable1[i][4] = firstLetter;
        sErrMesLangTable1[i][5] = secondLetter;
        sErrMesLangTable2[i][4] = firstLetter;
        sErrMesLangTable2[i][5] = secondLetter;
    }

    if (changed) {
        CWorkSystemPack::removePackFile("ahx");
        CWorkSystemPack::removePackFile("chr");
        s32 flag = (lang == 0);
        CWorkSystemPack::registerPackFile("ahx/jp/ahx.pkh", flag);
        CWorkSystemPack::registerPackFile("chr/jp/chr.pkh", flag);
    }
}
