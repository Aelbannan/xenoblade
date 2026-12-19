// Error-message UI helper (EU region).

#include "kyoshin/CErrMes.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/device/CDeviceSC.hpp"

void* sErrMesBdatData;  // name-guess: only CErrMes.cpp reads/writes this .sbss slot as the cached error-message bdat entry

extern const u8 lbl_eu_80510E18[];
extern const u8 lbl_eu_805115A4[];
extern const u8 lbl_eu_80511AF0[];
extern const u8 lbl_eu_805121AC[];
extern const u8 lbl_eu_805127C8[];
extern const u8 lbl_eu_80512DB4[];

const u8* lbl_eu_8053A420[6] = {
    lbl_eu_80510E18,
    lbl_eu_805115A4,
    lbl_eu_80511AF0,
    lbl_eu_805121AC,
    lbl_eu_805127C8,
    lbl_eu_80512DB4,
};

// Loads the error-screen bdat table for the current (clamped) language, adds
// it to CBdat index 6, and caches the table pointer for the column getters.
void loadErrMesTable() {
    u8 lang = CDeviceSC::getLanguage();
    if (lang > 5) {
        lang = 1;
    }
    CBdat::setBdatEntry(6, (void*)lbl_eu_8053A420[lang]);
    sErrMesBdatData = CBdat::getFP("code_mes");
}

void touchErrMesEntry() { CBdat::getEntry(6); }

// Error-screen bdat string getters: forward the column index to the shared
// bdat helper (bdat data from sErrMesBdatData, column "name").
void getErrMesText02() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 2);
}

void getErrMesText03() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 3);
}

void getErrMesText04() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 4);
}

void getErrMesText05() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 5);
}

void getErrMesText06() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 6);
}

void getErrMesText07() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 7);
}

void getErrMesText08() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 8);
}









void getErrMesText09() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 9);
}

void getErrMesText10() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 10);
}

void getErrMesText12() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 12);
}

void getErrMesText13() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 13);
}

void getErrMesText14() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 14);
}

void getErrMesText15() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 15);
}

void getErrMesText16() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 16);
}

void getErrMesText19() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 19);
}

void getErrMesText20() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 20);
}

// name-guess: retail table has no real name in any region symbols.txt.
ErrMesLangEntry* sErrMesLangTable0[8] = { (ErrMesLangEntry*)"ime/jp1", (ErrMesLangEntry*)"ime/en2", (ErrMesLangEntry*)"ime/en3", (ErrMesLangEntry*)"ime/en4", (ErrMesLangEntry*)"ime/en5", (ErrMesLangEntry*)"ime/en6", (ErrMesLangEntry*)"ime/en7" };

// name-guess: retail table has no real name in any region symbols.txt.
ErrMesLangEntry* sErrMesLangTable1[8] = { (ErrMesLangEntry*)"ahx/jp1", (ErrMesLangEntry*)"ahx/en2", (ErrMesLangEntry*)"ahx/en3", (ErrMesLangEntry*)"ahx/en4", (ErrMesLangEntry*)"ahx/en5", (ErrMesLangEntry*)"ahx/en6", (ErrMesLangEntry*)"ahx/en7" };

// name-guess: retail table has no real name in any region symbols.txt.
ErrMesLangEntry* sErrMesLangTable2[8] = { (ErrMesLangEntry*)"chr/jp1", (ErrMesLangEntry*)"chr/en2", (ErrMesLangEntry*)"chr/en3", (ErrMesLangEntry*)"chr/en4", (ErrMesLangEntry*)"chr/en5", (ErrMesLangEntry*)"chr/en6", (ErrMesLangEntry*)"chr/en7" };

ErrMesLangEntry** getErrMesLangTable0(void) { return sErrMesLangTable0; }

ErrMesLangEntry** getErrMesLangTable1(void) { return sErrMesLangTable1; }

ErrMesLangEntry** getErrMesLangTable2(void) { return sErrMesLangTable2; }

// Language codes patched into the extended language-entry tables.
extern "C" void removePackFile(char* pStr);
extern "C" void registerPackFile(const char* pName, int pPartitionId);

extern "C" void setErrMesLanguage(s32 lang) {
    // Reset the '/' separator byte on every entry of all three tables.
    int i;
    for (i = 0; i < 7; i++) {
        sErrMesLangTable0[i]->mSep = '/';
        sErrMesLangTable1[i]->mSep = '/';
        sErrMesLangTable2[i]->mSep = '/';
    }

    // Pick the two-char language code ('en' or 'jp') from the argument.
    char c0 = 'e';
    char c1 = 'n';
    if (lang != 0) { c0 = 'j'; c1 = 'p'; }
    bool changed = false;
    for (i = 1; i < 7; i++) {
        sErrMesLangTable0[i]->mLang0 = c0;
        sErrMesLangTable0[i]->mLang1 = c1;
        // Only the middle table reports whether anything actually changed.
        if (sErrMesLangTable1[i]->mLang0 != c0 || sErrMesLangTable1[i]->mLang1 != c1) {
            changed = true;
        }
        sErrMesLangTable1[i]->mLang0 = c0;
        sErrMesLangTable1[i]->mLang1 = c1;
        sErrMesLangTable2[i]->mLang0 = c0;
        sErrMesLangTable2[i]->mLang1 = c1;
    }

    if (changed) {
        removePackFile("ahx");
        removePackFile("chr");
        s32 flag = (lang == 0);
        registerPackFile("ahx/jp/ahx.pkh", flag);
        registerPackFile("chr/jp/chr.pkh", flag);
    }
}

void getErrMesText01() {
    getBdatStringColumnValue(sErrMesBdatData, "name", 1);
}
