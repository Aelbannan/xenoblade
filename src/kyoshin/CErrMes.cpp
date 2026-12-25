// Error-message UI helper (EU region).

#include "kyoshin/CErrMes.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/work/CWorkSystemPack.hpp"

BdatHeader* sErrMesBdatData;  // name-guess: only CErrMes.cpp reads/writes this .sbss slot as the cached error-message bdat entry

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

// Loads the error-screen bdat table for the current (clamped) language, adds
// it to CBdat index 6, and caches the table pointer for the column getters.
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

const char* getErrMesText01() { return getErrMesText(1); }

const char* getErrMesText02() { return getErrMesText(2); }

const char* getErrMesText03() { return getErrMesText(3); }

const char* getErrMesText04() { return getErrMesText(4); }

const char* getErrMesText05() { return getErrMesText(5); }

const char* getErrMesText06() { return getErrMesText(6); }

const char* getErrMesText07() { return getErrMesText(7); }

const char* getErrMesText08() { return getErrMesText(8); }

const char* getErrMesText09() { return getErrMesText(9); }

const char* getErrMesText10() { return getErrMesText(10); }

const char* getErrMesText12() { return getErrMesText(12); }

const char* getErrMesText13() { return getErrMesText(13); }

const char* getErrMesText14() { return getErrMesText(14); }

const char* getErrMesText15() { return getErrMesText(15); }

const char* getErrMesText16() { return getErrMesText(16); }

const char* getErrMesText19() { return getErrMesText(19); }

const char* getErrMesText20() { return getErrMesText(20); }

char* sErrMesLangTable0[8] = { "ime/jp1", "ime/en2", "ime/en3", "ime/en4", "ime/en5", "ime/en6", "ime/en7", nullptr };

char* sErrMesLangTable1[8] = { "ahx/jp1", "ahx/en2", "ahx/en3", "ahx/en4", "ahx/en5", "ahx/en6", "ahx/en7", nullptr };

char* sErrMesLangTable2[8] = { "chr/jp1", "chr/en2", "chr/en3", "chr/en4", "chr/en5", "chr/en6", "chr/en7", nullptr };

char** getErrMesLangTable0() { return sErrMesLangTable0; }

char** getErrMesLangTable1() { return sErrMesLangTable1; }

char** getErrMesLangTable2() { return sErrMesLangTable2; }

// Points the voice/character pack paths at the jp or en directory: each path
// "xxx/LLn" is rewritten to "xxx/LL/" (the digit only keeps the literals apart),
// and the ahx/chr pack headers are re-registered when the language changed.
void setErrMesLanguage(s32 lang) {
    // Reset the '/' separator byte on every entry of all three tables.
    int i;
    for (i = 0; i < 7; i++) {
        sErrMesLangTable0[i][6] = '/';
        sErrMesLangTable1[i][6] = '/';
        sErrMesLangTable2[i][6] = '/';
    }

    // Pick the two-char language code ('en' or 'jp') from the argument.
    char c0 = 'e';
    char c1 = 'n';
    if (lang != 0) { c0 = 'j'; c1 = 'p'; }
    bool changed = false;
    for (i = 1; i < 7; i++) {
        sErrMesLangTable0[i][4] = c0;
        sErrMesLangTable0[i][5] = c1;
        // Only the middle table reports whether anything actually changed.
        if (sErrMesLangTable1[i][4] != c0 || sErrMesLangTable1[i][5] != c1) {
            changed = true;
        }
        sErrMesLangTable1[i][4] = c0;
        sErrMesLangTable1[i][5] = c1;
        sErrMesLangTable2[i][4] = c0;
        sErrMesLangTable2[i][5] = c1;
    }

    if (changed) {
        CWorkSystemPack::removePackFile("ahx");
        CWorkSystemPack::removePackFile("chr");
        s32 flag = (lang == 0);
        CWorkSystemPack::registerPackFile("ahx/jp/ahx.pkh", flag);
        CWorkSystemPack::registerPackFile("chr/jp/chr.pkh", flag);
    }
}
