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

// Error-screen message N: the UTF-8 "name" cell of row N of the code_mes table.
static inline const char* getErrMesText(s32 index) {
    return reinterpret_cast<const char*>(getBdatStringColumnValue(sErrMesBdatData, "name", index));
}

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

const char* getErrMesText01() { return getErrMesText(1); }
