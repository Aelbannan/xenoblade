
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

void unloadErrMesTable() { CBdat::clearEntry(6); }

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

const char* getDamageLabelText1() { return getErrMesText(12); }

const char* getDamageLabelText2() { return getErrMesText(13); }

const char* getDamageLabelText3() { return getErrMesText(14); }

const char* getFixedGemMarkText() { return getErrMesText(15); }

const char* getGemSlotMarkText() { return getErrMesText(16); }

const char* getBannerTitleText() { return getErrMesText(19); }

const char* getBannerSubtitleText() { return getErrMesText(20); }

char* sImePaths[8] = { "ime/jp1", "ime/en2", "ime/en3", "ime/en4", "ime/en5", "ime/en6", "ime/en7", nullptr };

char* sAhxPaths[8] = { "ahx/jp1", "ahx/en2", "ahx/en3", "ahx/en4", "ahx/en5", "ahx/en6", "ahx/en7", nullptr };

char* sChrPaths[8] = { "chr/jp1", "chr/en2", "chr/en3", "chr/en4", "chr/en5", "chr/en6", "chr/en7", nullptr };

char** getImePaths() { return sImePaths; }

char** getAhxPaths() { return sAhxPaths; }

char** getChrPaths() { return sChrPaths; }

// Points the paths of the voice and character files at the Japanese or English directory. The digit behind the
// language code only keeps the paths apart and becomes a slash.
void setVoiceLanguage(s32 lang) {
    int i;
    for (i = 0; i < 7; i++) {
        sImePaths[i][6] = '/';
        sAhxPaths[i][6] = '/';
        sChrPaths[i][6] = '/';
    }

    char firstLetter = 'e';
    char secondLetter = 'n';
    if (lang != 0) { firstLetter = 'j'; secondLetter = 'p'; }
    bool changed = false;
    for (i = 1; i < 7; i++) {
        sImePaths[i][4] = firstLetter;
        sImePaths[i][5] = secondLetter;
        if (sAhxPaths[i][4] != firstLetter || sAhxPaths[i][5] != secondLetter) {
            changed = true;
        }
        sAhxPaths[i][4] = firstLetter;
        sAhxPaths[i][5] = secondLetter;
        sChrPaths[i][4] = firstLetter;
        sChrPaths[i][5] = secondLetter;
    }

    if (changed) {
        CWorkSystemPack::removePackFile("ahx");
        CWorkSystemPack::removePackFile("chr");
        s32 flag = (lang == 0);
        CWorkSystemPack::registerPackFile("ahx/jp/ahx.pkh", flag);
        CWorkSystemPack::registerPackFile("chr/jp/chr.pkh", flag);
    }
}
