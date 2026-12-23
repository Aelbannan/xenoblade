// ADX basic decoder: decodes one block of ADX, WAV, AIFF, AU, SPSD or AHX data per call.
// libs/CriWare/src/adx/adxt/adx_bsc.c

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxt/adx_bsc.h"
#include "libs/CriWare/src/adx/adxt/adx_dcd.h"
#include "libs/CriWare/src/adx/adxt/adx_xpnd.h"

void ADXCRS_Lock(void);
void ADXCRS_Unlock(void);
void CRICRW_Sprintf(char* buf, int size, const char* fmt, ...);
void ADXERR_CallErrFunc1_(const char* msg);
void ADXERR_CallErrFunc2_(const char* msg, const char* detail);

#define ADXB_NUM_HN 16

/* Primes the decode keys are picked from. */
const s16 skg_prim_tbl[] = {
    16411, 16417, 16421, 16427, 16433, 16447, 16451, 16453, 16477, 16481, 16487, 16493,
    16519, 16529, 16547, 16553, 16561, 16567, 16573, 16603, 16607, 16619, 16631, 16633,
    16649, 16651, 16657, 16661, 16673, 16691, 16693, 16699, 16703, 16729, 16741, 16747,
    16759, 16763, 16787, 16811, 16823, 16829, 16831, 16843, 16871, 16879, 16883, 16889,
    16901, 16903, 16921, 16927, 16931, 16937, 16943, 16963, 16979, 16981, 16987, 16993,
    17011, 17021, 17027, 17029, 17033, 17041, 17047, 17053, 17077, 17093, 17099, 17107,
    17117, 17123, 17137, 17159, 17167, 17183, 17189, 17191, 17203, 17207, 17209, 17231,
    17239, 17257, 17291, 17293, 17299, 17317, 17321, 17327, 17333, 17341, 17351, 17359,
    17377, 17383, 17387, 17389, 17393, 17401, 17417, 17419, 17431, 17443, 17449, 17467,
    17471, 17477, 17483, 17489, 17491, 17497, 17509, 17519, 17539, 17551, 17569, 17573,
    17579, 17581, 17597, 17599, 17609, 17623, 17627, 17657, 17659, 17669, 17681, 17683,
    17707, 17713, 17729, 17737, 17747, 17749, 17761, 17783, 17789, 17791, 17807, 17827,
    17837, 17839, 17851, 17863, 17881, 17891, 17903, 17909, 17911, 17921, 17923, 17929,
    17939, 17957, 17959, 17971, 17977, 17981, 17987, 17989, 18013, 18041, 18043, 18047,
    18049, 18059, 18061, 18077, 18089, 18097, 18119, 18121, 18127, 18131, 18133, 18143,
    18149, 18169, 18181, 18191, 18199, 18211, 18217, 18223, 18229, 18233, 18251, 18253,
    18257, 18269, 18287, 18289, 18301, 18307, 18311, 18313, 18329, 18341, 18353, 18367,
    18371, 18379, 18397, 18401, 18413, 18427, 18433, 18439, 18443, 18451, 18457, 18461,
    18481, 18493, 18503, 18517, 18521, 18523, 18539, 18541, 18553, 18583, 18587, 18593,
    18617, 18637, 18661, 18671, 18679, 18691, 18701, 18713, 18719, 18731, 18743, 18749,
    18757, 18773, 18787, 18793, 18797, 18803, 18839, 18859, 18869, 18899, 18911, 18913,
    18917, 18919, 18947, 18959, 18973, 18979, 19001, 19009, 19013, 19031, 19037, 19051,
    19069, 19073, 19079, 19081, 19087, 19121, 19139, 19141, 19157, 19163, 19181, 19183,
    19207, 19211, 19213, 19219, 19231, 19237, 19249, 19259, 19267, 19273, 19289, 19301,
    19309, 19319, 19333, 19373, 19379, 19381, 19387, 19391, 19403, 19417, 19421, 19423,
    19427, 19429, 19433, 19441, 19447, 19457, 19463, 19469, 19471, 19477, 19483, 19489,
    19501, 19507, 19531, 19541, 19543, 19553, 19559, 19571, 19577, 19583, 19597, 19603,
    19609, 19661, 19681, 19687, 19697, 19699, 19709, 19717, 19727, 19739, 19751, 19753,
    19759, 19763, 19777, 19793, 19801, 19813, 19819, 19841, 19843, 19853, 19861, 19867,
    19889, 19891, 19913, 19919, 19927, 19937, 19949, 19961, 19963, 19973, 19979, 19991,
    19993, 19997, 20011, 20021, 20023, 20029, 20047, 20051, 20063, 20071, 20089, 20101,
    20107, 20113, 20117, 20123, 20129, 20143, 20147, 20149, 20161, 20173, 20177, 20183,
    20201, 20219, 20231, 20233, 20249, 20261, 20269, 20287, 20297, 20323, 20327, 20333,
    20341, 20347, 20353, 20357, 20359, 20369, 20389, 20393, 20399, 20407, 20411, 20431,
    20441, 20443, 20477, 20479, 20483, 20507, 20509, 20521, 20533, 20543, 20549, 20551,
    20563, 20593, 20599, 20611, 20627, 20639, 20641, 20663, 20681, 20693, 20707, 20717,
    20719, 20731, 20743, 20747, 20749, 20753, 20759, 20771, 20773, 20789, 20807, 20809,
    20849, 20857, 20873, 20879, 20887, 20897, 20899, 20903, 20921, 20929, 20939, 20947,
    20959, 20963, 20981, 20983, 21001, 21011, 21013, 21017, 21019, 21023, 21031, 21059,
    21061, 21067, 21089, 21101, 21107, 21121, 21139, 21143, 21149, 21157, 21163, 21169,
    21179, 21187, 21191, 21193, 21211, 21221, 21227, 21247, 21269, 21277, 21283, 21313,
    21317, 21319, 21323, 21341, 21347, 21377, 21379, 21383, 21391, 21397, 21401, 21407,
    21419, 21433, 21467, 21481, 21487, 21491, 21493, 21499, 21503, 21517, 21521, 21523,
    21529, 21557, 21559, 21563, 21569, 21577, 21587, 21589, 21599, 21601, 21611, 21613,
    21617, 21647, 21649, 21661, 21673, 21683, 21701, 21713, 21727, 21737, 21739, 21751,
    21757, 21767, 21773, 21787, 21799, 21803, 21817, 21821, 21839, 21841, 21851, 21859,
    21863, 21871, 21881, 21893, 21911, 21929, 21937, 21943, 21961, 21977, 21991, 21997,
    22003, 22013, 22027, 22031, 22037, 22039, 22051, 22063, 22067, 22073, 22079, 22091,
    22093, 22109, 22111, 22123, 22129, 22133, 22147, 22153, 22157, 22159, 22171, 22189,
    22193, 22229, 22247, 22259, 22271, 22273, 22277, 22279, 22283, 22291, 22303, 22307,
    22343, 22349, 22367, 22369, 22381, 22391, 22397, 22409, 22433, 22441, 22447, 22453,
    22469, 22481, 22483, 22501, 22511, 22531, 22541, 22543, 22549, 22567, 22571, 22573,
    22613, 22619, 22621, 22637, 22639, 22643, 22651, 22669, 22679, 22691, 22697, 22699,
    22709, 22717, 22721, 22727, 22739, 22741, 22751, 22769, 22777, 22783, 22787, 22807,
    22811, 22817, 22853, 22859, 22861, 22871, 22877, 22901, 22907, 22921, 22937, 22943,
    22961, 22963, 22973, 22993, 23003, 23011, 23017, 23021, 23027, 23029, 23039, 23041,
    23053, 23057, 23059, 23063, 23071, 23081, 23087, 23099, 23117, 23131, 23143, 23159,
    23167, 23173, 23189, 23197, 23201, 23203, 23209, 23227, 23251, 23269, 23279, 23291,
    23293, 23297, 23311, 23321, 23327, 23333, 23339, 23357, 23369, 23371, 23399, 23417,
    23431, 23447, 23459, 23473, 23497, 23509, 23531, 23537, 23539, 23549, 23557, 23561,
    23563, 23567, 23581, 23593, 23599, 23603, 23609, 23623, 23627, 23629, 23633, 23663,
    23669, 23671, 23677, 23687, 23689, 23719, 23741, 23743, 23747, 23753, 23761, 23767,
    23773, 23789, 23801, 23813, 23819, 23827, 23831, 23833, 23857, 23869, 23873, 23879,
    23887, 23893, 23899, 23909, 23911, 23917, 23929, 23957, 23971, 23977, 23981, 23993,
    24001, 24007, 24019, 24023, 24029, 24043, 24049, 24061, 24071, 24077, 24083, 24091,
    24097, 24103, 24107, 24109, 24113, 24121, 24133, 24137, 24151, 24169, 24179, 24181,
    24197, 24203, 24223, 24229, 24239, 24247, 24251, 24281, 24317, 24329, 24337, 24359,
    24371, 24373, 24379, 24391, 24407, 24413, 24419, 24421, 24439, 24443, 24469, 24473,
    24481, 24499, 24509, 24517, 24527, 24533, 24547, 24551, 24571, 24593, 24611, 24623,
    24631, 24659, 24671, 24677, 24683, 24691, 24697, 24709, 24733, 24749, 24763, 24767,
    24781, 24793, 24799, 24809, 24821, 24841, 24847, 24851, 24859, 24877, 24889, 24907,
    24917, 24919, 24923, 24943, 24953, 24967, 24971, 24977, 24979, 24989, 25013, 25031,
    25033, 25037, 25057, 25073, 25087, 25097, 25111, 25117, 25121, 25127, 25147, 25153,
    25163, 25169, 25171, 25183, 25189, 25219, 25229, 25237, 25243, 25247, 25253, 25261,
    25301, 25303, 25307, 25309, 25321, 25339, 25343, 25349, 25357, 25367, 25373, 25391,
    25409, 25411, 25423, 25439, 25447, 25453, 25457, 25463, 25469, 25471, 25523, 25537,
    25541, 25561, 25577, 25579, 25583, 25589, 25601, 25603, 25609, 25621, 25633, 25639,
    25643, 25657, 25667, 25673, 25679, 25693, 25703, 25717, 25733, 25741, 25747, 25759,
    25763, 25771, 25793, 25799, 25801, 25819, 25841, 25847, 25849, 25867, 25873, 25889,
    25903, 25913, 25919, 25931, 25933, 25939, 25943, 25951, 25969, 25981, 25997, 25999,
    26003, 26017, 26021, 26029, 26041, 26053, 26083, 26099, 26107, 26111, 26113, 26119,
    26141, 26153, 26161, 26171, 26177, 26183, 26189, 26203, 26209, 26227, 26237, 26249,
    26251, 26261, 26263, 26267, 26293, 26297, 26309, 26317, 26321, 26339, 26347, 26357,
    26371, 26387, 26393, 26399, 26407, 26417, 26423, 26431, 26437, 26449, 26459, 26479,
    26489, 26497, 26501, 26513, 26539, 26557, 26561, 26573, 26591, 26597, 26627, 26633,
    26641, 26647, 26669, 26681,
};

/* 1 = decode data of any version with the keys of the handle */
s32 adxb_force_flag = 1;

static s32 skg_init_count = 0;
void (*ahxsetextfunc)(struct AHXSJD* ahxsjd, s16* key) = NULL;
void (*pl2encodefunc)(ADXB* self, s16 smpl, s16* out1, s16* out2) = NULL;
void (*pl2resetfunc)(ADXB* self) = NULL;
s16 adxb_def_k0 = 0;
s16 adxb_def_km = 0;
s16 adxb_def_ka = 0;
s32 adxb_dec_err_mode = 0;
ADXB adxb_obj[ADXB_NUM_HN] = {0};

/* Turns a key string into the three ADX decode keys. */
static s32 SKG_GenerateKey(const char* str, s32 len, s16* k0, s16* km, s16* ka) {
    s16 key0;
    s16 keym;
    s16 keya;
    s32 i;

    if (skg_init_count == 0) {
        skg_init_count++;
    }

    *k0 = 0;
    *km = 0;
    *ka = 0;
    if (str == NULL && len <= 0) return 0;

    key0 = 0x4A1D;
    for (i = 0; i < len; i++) {
        key0 = skg_prim_tbl[(key0 * skg_prim_tbl[0x80 + str[i]]) % SKG_TBL_SIZE];
    }
    keym = 0x53FF;
    for (i = 0; i < len; i++) {
        keym = skg_prim_tbl[(keym * skg_prim_tbl[0x80 + str[i]]) % SKG_TBL_SIZE];
    }
    keya = 0x5DC1;
    for (i = 0; i < len; i++) {
        keya = skg_prim_tbl[(keya * skg_prim_tbl[0x80 + str[i]]) % SKG_TBL_SIZE];
    }
    *k0 = key0;
    *km = keym;
    *ka = keya;
    return 0;
}

s32 ADXB_GetDecErrMode(void) { return adxb_dec_err_mode; }

void ADXB_Init(void) {
    ADXPD_Init();
    skg_init_count++;
    memset(adxb_obj, 0, sizeof(adxb_obj));
    adxb_dec_err_mode = 0;
}

s16* adxb_DefGetWr(void* obj, s32* wpos, s32* nroom, s32* ntrap) {
    ADXB* self = obj;
    *wpos = self->decPos;
    *nroom = self->pcmBufSmpl - self->decPos;
    *ntrap = self->totalSmpl - self->readSmpl;
    return self->pcmBuf;
}

void adxb_DefAddWr(void* obj, s32 ndata, s32 nsmpl) {
    ADXB* self = obj;
    self->decPos += nsmpl;
    self->readSmpl += nsmpl;
}

static inline void adxb_Destroy(ADXB* self) {
    ADXPD* pd;
    if (self == NULL) return;
    pd = self->pd;
    self->pd = NULL;
    ADXPD_Destroy(pd);
    memset(self, 0, sizeof(*self));
    self->used = 0;
}

ADXB* ADXB_Create(s32 maxChan, s16* pcmBuf, s32 bufSmpl, s32 bufDist) {
    s32 i;
    ADXB* self;

    for (i = 0; i < ADXB_NUM_HN; i++) {
        if (adxb_obj[i].used == 0) break;
    }
    if (i == ADXB_NUM_HN) return NULL;

    self = &adxb_obj[i];
    memset(self, 0, sizeof(*self));
    self->used = 1;
    self->pd = ADXPD_Create();
    if (self->pd == NULL) {
        adxb_Destroy(self);
        return NULL;
    }
    self->maxChan = maxChan;
    self->pcmBuf = pcmBuf;
    self->pcmBufSmpl = bufSmpl;
    self->pcmBufDist = bufDist;
    self->getWr = adxb_DefGetWr;
    self->getWrObj = self;
    self->addWr = adxb_DefAddWr;
    self->addWrObj = self;
    self->ainfLen = 0;
    self->defOutVol = 0;
    self->defPan[0] = -128;
    self->defPan[1] = -128;
    memset(self->loopTbl, 0, sizeof(self->loopTbl));
    return self;
}

void ADXB_Destroy(ADXB* self) {
    adxb_Destroy(self);
}

s32 adxb_get_key(ADXB* self, s32 totalSmpl, s16* k0, s16* km, s16* ka);

s32 ADXB_DecodeHeaderAdx(ADXB* self, u8* data, s32 size) {
    s16 key[4];
    s16 dly1[2];
    s16 dly2[2];
    s16 hp;
    s16 l1;
    s16 l2;
    s16 l3;

    if (((u32)data & 1) != 0 && adxb_dec_err_mode == 0) {
        ADXERR_CallErrFunc2_("E04102501 adxsjd_decode_prep: ", "The data alignment is illegal.");
        return -1;
    }

    self->hdrDone = 1;

    if (ADX_DecodeInfo(data, size, &hp,
            &self->encoding, &self->bitPerSmpl, &self->blkByte, &self->numChan,
            &self->sfreq, &self->totalSmpl, &self->blkSmpl) < 0) {
        return 0;
    }

    if (self->encoding > 4) {
        if (self->ahxsjd == NULL) {
            ADXERR_CallErrFunc2_("E1060101 ADXB_DecodeHeaderAdx: ", "can't play AHX data by this handle");
            return -1;
        }

        self->bitPerSmpl = 8;
        self->blkByte = self->numChan * 192;
        self->blkSmpl = 96;
        self->fmt = ADXB_FMT_AHX;
        self->coefPos = 0;
        self->numLoop = 0;
        self->lpType = 0;
        self->lpInsNsmpl = 0;
        self->lpStartPos = 0;
        self->lpStartOfst = 0;
        self->lpEndPos = 0;
        self->lpEndOfst = 0;
        self->readSmpl = 0;

        if (ADX_DecodeInfoExVer(data, size, &self->version, &self->flags) < 0) {
            return 0;
        }

        key[0] = 0;

        if (adxb_get_key(self, self->totalSmpl, &key[1], &key[2], &key[3]) < 0) {
            return -1;
        }

        if (ahxsetextfunc != NULL) {
            ahxsetextfunc(self->ahxsjd, key);
        }
    } else {
        if (ADX_DecodeInfoExVer(data, size, &self->version, &self->flags) < 0) {
            return 0;
        }

        if (adxb_get_key(self, self->totalSmpl, &l1, &l2, &l3) < 0) {
            return -1;
        }

        ADXPD_SetExtPrm(self->pd, l1, l2, l3);

        if (ADX_DecodeInfoExADPCM2(data, size, &self->coefPos) < 0) {
            return 0;
        }

        if (ADX_DecodeInfoExIdly(data, size, dly1, dly2) < 0) {
            return 0;
        }

        ADXPD_SetCoef(self->pd, self->sfreq, self->coefPos);
        ADXPD_SetDly(self->pd, dly1, dly2);
        /* Loop/ainf header info results are intentionally unchecked. */
        ADX_DecodeInfoExLoop(data, size,
            &self->lpInsNsmpl, &self->numLoop, &self->lpType, &self->lpStartPos,
            &self->lpStartOfst, &self->lpEndPos, &self->lpEndOfst);
        ADX_DecodeInfoAinf(data, size,
            &self->ainfLen, self->loopTbl, &self->defOutVol, self->defPan);
        self->fmt = ADXB_FMT_ADX;
    }

    self->decNumChan = self->numChan;
    self->decBlkByte = self->blkByte;
    self->decBlkSmpl = self->blkSmpl;
    self->decBuf = self->pcmBuf;
    self->decBufSmpl = self->pcmBufSmpl;
    self->decBufDist = self->pcmBufDist;
    self->decPos = 0;

    return hp;
}

void ADXB_SetDefFmt(ADXB* self, void* fmt) {
    self->fmt = 0;
}

void criware_eu_8038A864(ADXB* self) {
    self->fmt = self->defFmt;
    ADXB_SetDefPrm(self);
}

void ADXB_SetDefPrm(ADXB* self) {
    self->hdrDone = 1;
    self->sfreq = 48000;
    self->numChan = 2;
    self->bitPerSmpl = 16;
    self->totalSmpl = 0x7fffffff;
    self->blkByte = 0x7f;
    self->blkSmpl = 0x400;
    self->decNumChan = 2;
    self->decBlkByte = 0x7f;
    self->decBlkSmpl = 0x400;
    self->decBuf = self->pcmBuf;
    self->decBufSmpl = self->pcmBufSmpl;
    self->decBufDist = self->pcmBufDist;
    self->decPos = 0;
    self->coefPos = 0;
    self->numLoop = 0;
    self->lpType = 0;
    self->lpInsNsmpl = 0;
    self->lpStartPos = 0;
    self->lpStartOfst = 0;
    self->lpEndPos = 0;
    self->lpEndOfst = 0;
    self->readSmpl = 0;
    self->version = 0;
    self->flags = 0;
}

s32 ADXB_DecodeHeader(ADXB* self, u8* data, s32 size) {
    u16 magic;

    self->ainfLen = 0;
    self->defOutVol = 0;
    self->defPan[0] = -128;
    self->defPan[1] = -128;
    memset(self->loopTbl, 0, 16);

    magic = (u16)((data[0] << 8) | data[1]);

    if (magic == 0x8000) {
        return ADXB_DecodeHeaderAdx(self, data, size);
    }
    if (ADXB_CheckSpsd(data)) {
        return ADXB_DecodeHeaderSpsd(self, data, size);
    }
    if (ADXB_CheckWav(data)) {
        return ADXB_DecodeHeaderWav(self, data, size);
    }
    if (ADXB_CheckAiff(data)) {
        return ADXB_DecodeHeaderAiff(self, data, size);
    }
    if (ADXB_CheckAu(data)) {
        return ADXB_DecodeHeaderAu(self, data, size);
    }
    return -1;
}

void ADXB_EntryGetWrFunc(ADXB* self, ADXB_GETWR func, void* obj) {
    self->getWr = func;
    self->getWrObj = obj;
}

s16* ADXB_GetPcmBuf(ADXB* self) { return self->pcmBuf; }

s32 ADXB_GetFormat(ADXB* self) { return self->fmt; }

s32 ADXB_GetSfreq(ADXB* self) { return self->sfreq; }

s32 ADXB_GetNumChan(ADXB* self) {
    int ch = (u8)self->numChan;
    if (ch == 1 && self->pl2 != NULL)
        return 2;
    if (self == NULL) {
        ADXERR_CallErrFunc1_("E2005042701 : NULL pointer is passed.");
        return -1;
    }
    return (s8)ch;
}

s32 ADXB_GetFmtBps(ADXB* self) {
    return self->bitPerSmpl;
}

s32 ADXB_GetOutBps(ADXB* self) {
    s16 val = self->fmt;
    if (val == 0) return 0x10;
    if (val == 2) {
        s16 sub = self->fmtSub;
        if (sub == 2) return 4;
        if (sub == 1) return 8;
        return 0x10;
    }
    if (val == 1) {
        s16 sub = self->fmtSub;
        if (sub == 2) return 4;
        return 0x10;
    }
    return 0x10;
}

s32 ADXB_GetBlkSmpl(ADXB* self) { return self->blkSmpl; }

s32 ADXB_GetTotalNumSmpl(ADXB* self) { return self->totalSmpl; }

s32 ADXB_GetNumLoop(ADXB* self) { return self->numLoop; }

s32 ADXB_GetLpStartPos(ADXB* self) { return self->lpStartPos; }

s32 ADXB_GetLpStartOfst(ADXB* self) {
    if (self == NULL) return 0;
    return self->lpStartOfst;
}

s32 ADXB_GetLpEndPos(ADXB* self) { return self->lpEndPos; }

s32 ADXB_GetLpEndOfst(ADXB* self) { return self->lpEndOfst; }

s32 ADXB_GetAinfLen(ADXB* self) { return self->ainfLen; }

s16 ADXB_GetDefOutVol(ADXB* self) { return self->defOutVol; }

s16 ADXB_GetDefPan(ADXB* self, s32 ch) {
    return self->defPan[ch];
}

void ADXB_TakeSnapshot(ADXB* self) {
    ADXPD_GetDly(self->pd, self->dly, self->dly2);
    ADXPD_GetExtPrm(self->pd, &self->extPrm[0], &self->extPrm[1], &self->extPrm[2]);
}

void ADXB_RestoreSnapshot(ADXB* self) {
    ADXPD_SetDly(self->pd, self->dly, self->dly2);
    ADXPD_SetExtPrm(self->pd,
        self->extPrm[0],
        self->extPrm[1],
        self->extPrm[2]);
}

s32 adxb_get_key(ADXB* self, s32 totalSmpl, s16* k0, s16* km, s16* ka) {
    if (adxb_force_flag == 0) {
        if (self->version < 4) {
            *k0 = 0;
            *km = 0;
            *ka = 0;
        } else if (self->flags >= 0x10) {
            char buf[16];
            CRICRW_Sprintf(buf, 16, "%08X", totalSmpl);
            SKG_GenerateKey(buf, 8, k0, km, ka);
        } else if (self->flags >= 8) {
            if (self->key[0] == 0 && self->key[1] == 0 && self->key[2] == 0) {
                self->key[0] = adxb_def_k0;
                self->key[1] = adxb_def_km;
                self->key[2] = adxb_def_ka;
            }
            *k0 = self->key[0];
            *km = self->key[1];
            *ka = self->key[2];
        } else {
            *k0 = 0;
            *km = 0;
            *ka = 0;
        }
    } else {
        if (self->version < 4) {
            if (self->key[0] == 0 && self->key[1] == 0 && self->key[2] == 0 &&
                adxb_def_k0 == 0 && adxb_def_km == 0 && adxb_def_ka == 0) {
                *k0 = 0;
                *km = 0;
                *ka = 0;
                return 0;
            }
            *k0 = -0x1000;
            *km = -0x7F24;
            *ka = 0x7FFF;
            ADXERR_CallErrFunc1_("E0909040 : Can not play the old format.");
            return -1;
        } else {
            if (self->key[0] == 0 && self->key[1] == 0 && self->key[2] == 0) {
                self->key[0] = adxb_def_k0;
                self->key[1] = adxb_def_km;
                self->key[2] = adxb_def_ka;
            }
            *k0 = self->key[0];
            *km = self->key[1];
            *ka = self->key[2];
        }
    }
    return 0;
}

void ADXB_SetLnkSw(ADXB* self, s32 sw) {
    if (sw == 0) {
        self->lnkSw = 0;
    } else {
        self->lnkSw = 1;
    }
}

s32 ADXB_GetStat(ADXB* self) { return self->stat; }

void ADXB_EntryData(ADXB* self, const u8* data, s32 size) {
    if (self->fmt == 0) {
        s32 q;
        self->data = data;
        q = size / self->blkByte;
        self->field_0x74 = 0;
        self->maxBlks = q;
    } else {
        s32 t = self->bitPerSmpl;
        s32 ch = self->numChan;
        s32 q = size / ((t / 8) * ch);
        self->data = data;
        self->field_0x74 = 0;
        self->maxBlks = q;
    }
    self->decNumSmpl = 0;
    self->decDtLen = 0;
    self->field_0xf4 = 0;
    self->prevDecDtLen = 0;
}

void ADXB_Start(ADXB* self) {
    if (self->stat != 0) return;
    self->stat = 1;
}

void ADXB_Stop(ADXB* self) {
    if (self->pl2 != NULL) {
        pl2resetfunc(self);
    }
    ADXPD_Stop(self->pd);
    self->stat = 0;
}

void ADXB_Reset(ADXB* self) {
    if (self->stat == 3) {
        ADXPD_Reset(self->pd);
        self->decPos = 0;
        self->stat = 0;
    }
}

s32 ADXB_GetDecDtLen(ADXB* self) { return self->decDtLen; }

s32 ADXB_GetDecNumSmpl(ADXB* self) { return self->decNumSmpl; }

/* Where the block being decoded goes. */
static inline s16* adxb_GetWrPtr(const ADXB* self) {
    return self->decBuf + self->wrPos;
}

void ADXB_EvokeDecode(ADXB* self) {
    ADXPD* pd;
    s32 nblk;
    s32 over;
    s32 bufSmpl;
    s32 numChan;
    s32 ntrap;
    s32 trapBlk;
    s32 nroom;
    s32 endBlk;
    s32 wpos;
    s32 blkSmpl;
    s32 endSmpl;

    blkSmpl = self->decBlkSmpl;
    ntrap = self->wrTrap;
    wpos = self->wrPos;
    bufSmpl = self->decBufSmpl;
    numChan = self->decNumChan;
    nblk = self->maxBlks;
    nroom = self->wrRoom;
    trapBlk = (ntrap + blkSmpl - 1) / blkSmpl;
    over = blkSmpl - 1 - (ntrap + blkSmpl - 1) % blkSmpl;
    endBlk = (bufSmpl - wpos + blkSmpl - 1) / blkSmpl;
    nblk /= numChan;
    endSmpl = endBlk * blkSmpl;

    if (trapBlk < endBlk && wpos + endSmpl - over < bufSmpl) {
        endBlk++;
    }
    if (ntrap < nroom) {
        nroom += over;
    }
    if (nblk > nroom / blkSmpl) nblk = nroom / blkSmpl;
    if (nblk > trapBlk) nblk = trapBlk;
    if (nblk > endBlk) nblk = endBlk;

    if (numChan == 2) {
        s16* out1 = adxb_GetWrPtr(self);
        s16* out2 = out1 + self->decBufDist;
        pd = self->pd;
        ADXPD_EntrySte(pd, self->data, nblk * 2, out1, out2);
        ADXPD_Start(pd);
    } else if (self->pl2 != NULL) {
        s16* out1 = adxb_GetWrPtr(self);
        s16* out2 = out1 + self->decBufDist;
        pd = self->pd;
        ADXPD_EntryPl2(pd, self->data, nblk, out1, out2);
        ADXPD_Start(pd);
    } else {
        s16* out1 = adxb_GetWrPtr(self);
        pd = self->pd;
        ADXPD_EntryMono(pd, self->data, nblk, out1, NULL);
        ADXPD_Start(pd);
    }
}

void ADXB_EndDecode(ADXB* self) {
    s32 blkSmpl = self->decBlkSmpl;
    s32 ntrap = self->wrTrap;
    s32 blkByte = self->decBlkByte;
    s32 wpos = self->wrPos;
    s16* buf = self->decBuf;
    s32 bufSmpl = self->pcmBufSmpl;
    s32 dist = self->pcmBufDist;
    s32 over = blkSmpl - 1 - (blkSmpl + ntrap - 1) % blkSmpl;
    s32 trapBlk;
    s32 nblk;
    s32 nsmpl;

    nblk = ADXPD_GetNumBlk(self->pd);
    trapBlk = (blkSmpl + ntrap - 1) / blkSmpl;
    nsmpl = nblk * blkSmpl / self->decNumChan;
    if (trapBlk * self->decNumChan <= nblk) {
        nsmpl -= over;
    }
    self->decNumSmpl = nsmpl;
    self->decDtLen = nblk * blkByte;

    /* The last block may run past the end of the buffer: move that part to the front. */
    wpos += nsmpl;
    if (wpos >= bufSmpl) {
        s32 i;
        const s16* src;
        s16* dst;

        wpos -= bufSmpl;
        if (self->decNumChan == 2 || self->pl2 != NULL) {
            i = wpos;
            src = buf + bufSmpl;
            dst = buf;
            for (; i > 0; i--) {
                *dst++ = *src++;
            }
            i = wpos;
            src = buf + (dist + bufSmpl);
            dst = buf + dist;
            for (; i > 0; i--) {
                *dst++ = *src++;
            }
        } else {
            i = wpos;
            src = buf + bufSmpl;
            dst = buf;
            for (; i > 0; i--) {
                *dst++ = *src++;
            }
        }
    }
}

void ADXB_ExecOneAdx(ADXB* self) {
    if (self->stat == ADXB_STAT_START) {
        if (ADXPD_GetStat(self->pd) == 0) {
            self->getWr(self->getWrObj, &self->wrPos, &self->wrRoom, &self->wrTrap);
            ADXB_EvokeDecode(self);
            self->stat = ADXB_STAT_DECODE;
        }
    }

    if (self->stat == ADXB_STAT_DECODE) {
        ADXPD_ExecHndl(self->pd);
        if (ADXPD_GetStat(self->pd) == 3) {
            if (self->pl2 != NULL) {
                s32 i;
                ADXPD* pd = self->pd;
                ADXCRS_Lock();
                for (i = 0; i < pd->numBlk * 32; i++) {
                    s16* out1 = pd->out1;
                    s16* out2 = pd->out2;
                    pl2encodefunc(self, out1[i], &out1[i], &out2[i]);
                }
                ADXCRS_Unlock();
            }
            ADXB_EndDecode(self);
            ADXPD_Reset(self->pd);
            self->addWr(self->addWrObj, self->decDtLen, self->decNumSmpl);
            self->stat = ADXB_STAT_END;
        }
    }
}

void ADXB_ExecHndl(ADXB* self) {
    if (self->fmt == ADXB_FMT_ADX) {
        ADXB_ExecOneAdx(self);
    } else if (self->fmt == ADXB_FMT_AHX) {
        ADXB_ExecOneAhx(self);
    } else if (self->fmt == ADXB_FMT_SPSD) {
        ADXB_ExecOneSpsd(self);
    } else if (self->fmt == ADXB_FMT_AIFF) {
        ADXB_ExecOneAiff(self);
    } else if (self->fmt == ADXB_FMT_AU) {
        ADXB_ExecOneAu(self);
    } else if (self->fmt == ADXB_FMT_WAV) {
        ADXB_ExecOneWav(self);
    }

    if (self->wrCb != NULL) {
        s32 nsmpl;
        s32 dtLen;
        s32 prev;
        s32 ndata;
        prev = self->prevDecDtLen;
        dtLen = self->decDtLen;
        nsmpl = self->decNumSmpl;
        ndata = dtLen - prev;
        if (ndata < 0) {
            ndata = 0x7FFFFFFF - prev + dtLen;
        }
        self->wrCb(self->wrCbObj, ndata, self->numChan * (nsmpl * 2));
        self->prevDecDtLen = self->decDtLen;
    }
}
