#include "kyoshin/cf/CfCam.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/cf/CfCamEventApi.hpp"
#include "kyoshin/code_8027513C.hpp" // cam-control dispatch helpers (owning header)
#include "kyoshin/cf/CfTFile.hpp"
#include "monolib/coli/code_804B2FF0.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/scn/CScn.hpp" // Scn_GetFrameDelta / Scn_SetTimeScale
#include "monolib/util/MemManager.hpp"  // canonical mtl::MemManager::allocate

// Camera-depth bdat table names (cfCam_reloadDefaults indexes it by camera id).
// First object in this TU's .data; its literals open the .sdata2 pool.
const char* sCamBdatTableNameTable[3] = {"High", "Normal", "Low"};

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/code_80296898.hpp"

#include <nw4r/math.h>
#include <math.h>
#include <string.h>
#include "monolib/math.hpp"
#include "kyoshin/cf/CfCam_ps.inl"
#include "monolib/math/FloatUtils.hpp"
// Scn_QueryUnk80State: retail branches here WITHOUT setting up r3 (stale-register
// call), so this TU keeps a private no-arg declaration and must not include
// libs/monolib/src/scn/CScn_8049603C.hpp (owner: monolib CScn).
extern "C" ml::CCol4* Scn_QueryUnk80State(); // returns the scene fade-colour block
extern "C" void ScnCamPointAt(void* cam, f32 f, void* pos, void* arg);

// (C++11 static_assert / illegal offsetof constant expressions) and
// CDeviceRemotePad.hpp pulls it in. This TU only needs CDeviceRemotePad::
// getMainGCPad(), so declare that locally; restore the real includes once the
// header compiles again.
class CPad {
public:
    u8 field_0x0[0xE8];
    u32 mPadType; // 0xE8
};
enum PadType { PAD_TYPE_NONE, PAD_TYPE_GC, PAD_TYPE_CORE, PAD_TYPE_FS,
               PAD_TYPE_CLASSIC, PAD_TYPE_5, PAD_TYPE_6, PAD_TYPE_7 };
class CDeviceRemotePad {
public:
    static CPad* getMainGCPad();
};
// MWCC 10140 rejects CfGameManager.hpp's qualified cf::CfObjectMove uses
// inside class CfGameManager even though the fwd decl sits in the same
// namespace. Rename the type for the duration of the include so the lookup
// hits a name this TU pre-declares; pointer params/members keep their layout,
// and the only affected mangled symbol (member getPlayerSlotPtr) is never called
// here.
#define CfObjectMove cfCamGameManagerObjMoveFwd
namespace cf {
class cfCamGameManagerObjMoveFwd;
}
#include "kyoshin/cf/CfGameManager.hpp"
#undef CfObjectMove
#include <revolution/mtx/quat.h>
#include <revolution/mtx/mtxvec.h>
#include "kyoshin/menu/CMenuBattleCommu.hpp"
// Runtime RTTI helper + typeinfo pair for cfCam_copyCamState's dynamic_cast
// (extern "C" keeps the retail unmangled __dynamic_cast reloc; fixed-size
// 8-byte typeinfo decls keep them sdata-eligible -> li @sda21).
extern "C" void* __dynamic_cast(void* obj, long offset, const void* src_type,
                                const void* dst_type, void* src2dst);
extern const void* __RTTI__Q22cf11CfCamFollow[2];
extern const void* lbl_eu_80661B30[2];

// Cross-TU imports (flat retail names).
// ScnRes_VertRayForward_E398's retail ABI passes two FP args after the four GPR args
// (same shape as CtrlMoveBase.hpp / CfCamEvent.hpp).
extern "C" int ScnRes_VertRayForward_E398(void* vec, u32 a, u32 b, u32 c, f32 d, f32 e);
extern "C" int cfCam_isVecNear0(void* v);
// C++ free function; MWCC mangles it to the retail getFP__FPCc.
void* getFP(const char* name);
// In-TU definitions further down this file.
extern "C" int cfCam_probeKeepClosest(ml::CVec3* out, u32 probeArg, f32 lift, f32 rayArg);
int cfCam_maintainFlg(cf::CfCamFollow* self, float val);
extern "C" void resetCamConsts(cf::CfCamFollow* self);
void cfCam_updateFrame(cf::CfCamFollow* self);
void cfCam_blendCamHistory(cf::CfCamFollow* self, float argF, ml::CVec3* outPos,
                   ml::CVec3* target, int flag);
int cfCam_selectCamTarget(cf::CfCamFollow* self, void* arg, float* out1, float* out2);
void cfCam_syncFollowSnapshot(cf::CfCamFollow* self, void* arg, void* srcPos);
void cfCam_updateCamHeading(cf::CfCamFollow* self, const nw4r::math::VEC3* arg, float input);
void cfCam_decayCamHeading(cf::CfCamFollow* self, const ml::CVec3* dir, float input);
void cfCam_rampFollowY(cf::CfCamFollow* self, int flag);
void cfCam_advanceFollowCam(cf::CfCamFollow* self, ml::CVec3* arg2);
void cfCam_syncSelFlags(cf::CfCamFollow* self);
extern "C" void cfCam_syncCamFlags(cf::CfCamFollow* self, void* arg);
void cfCam_updateFollowCam(cf::CfCamFollow* self, void* arg);
extern "C" void cfCam_copyBlock48(void* dst, const void* src);
bool cfCam_nop2194(cf::CfCamFollow* self, void* arg);
extern "C" int cfCam_getBit19_0C(void* self);
extern "C" int cfCam_getE24Bit6();
extern "C" f32 cfCam_getFloat14(void* self);
int cfCam_groundReset(cf::CfCamFollow* arg1, ml::CVec3* arg2, ml::CVec3* arg3, ml::CVec3* arg4);
// extern "C": retail symbol is flat cfCam_pickFollowAim (CfCamEvent.hpp declares
// it with C linkage; keep this TU's decl/def consistent so call relocs and
// the definition use the unmangled name).
extern "C" void cfCam_pickFollowAim(ml::CVec3* out, cf::CfObject* src, ml::CVec3* pos, int sel);
extern "C" void cfCam_applyBasis(void* a, void* b, void* c, float f);
// In-TU definitions further down this file.
extern "C" void cfCam_posFromLookat(ml::CVec3* out, ml::CVec3* lookat, const ml::CVec3* dir, f32 speed);
extern "C" void cfCam_buildDirFrame(ml::CMat33* out, const ml::CVec3* dir);

// cf::CfCam base ctor, C linkage so the retail symbol name is emitted verbatim.
// noinline keeps the `bl __ct__cf_CfCam` in the follow ctor (body is in-TU).
extern "C" void* __ct__cf_CfCam(void* self, void* arg);
// In-TU CVec3::zero copy; noinline keeps the retail `bl cfCam_zeroVec3` sites.
extern "C" void cfCam_zeroVec3(void* self);
extern "C" {
void noopAnimVec3(void* self);
void* writeVec3f(void* self, f32 x, f32 y, f32 z);
void* memset(void* dest, int val, u32 count);

char lbl_eu_80527260[];
char lbl_eu_805272E8[];
/* (80663DEC moved to the retail-ordered .sbss block below) */

/* Step-1 nobits for copy_data_sections removal (cannot affect codegen:
 * zero-init nobits emit no pool/values, only symbols).
 * .bss vec3s owned by this split (hpp extern-declares them). */
float cfCamFollowRelativePos[3];
float cfCamFollowRelativePosMirror[3];
float cfCamProbeVec[3];
float cfCamProbeWeights[6];
/* .sbss owned words missing from this TU's emission. */
/* (moved to the retail-ordered .sbss block below) */

/* (sdata/sdata2 labels now come from the typed pool structs below via
 * macros; the old extern decls are removed so no dormant symbols linger.) */

// NOTE: this declaration went missing from the include closure (concurrent
// edit); restored TU-locally so the TU keeps compiling. Definition is at the
// bottom of this file (_declspec(noinline) bool cfCam_isClassicPad).
extern "C" bool cfCam_isClassicPad(void* self, f32 argF);
}

/* Step-1 nobits, C++ linkage (match the hpp/cpp decls exactly). */
/* .bss fallback buffer: hpp declares incomplete u8[]; complete to retail. */
u8 cfCamStateBackupBuffer[0x204];
/* Retail-ordered .sbss true-zero block (retail 0x80663DC8-0x80663DF8).
 * Declaration order sets emission order; explicit = 0 forces emission.
 * Adjacent u8 DE0/DE1 are declared together to pack like retail. */
float cfCamTuneScratch0 = 0;
float cfCamTuneScratch1 = 0;
float cfCamTuneScratch2 = 0;
float cfCamTuneScratch3 = 0;
float cfCamTuneScratch4 = 0;
float cfCamTuneScratch5 = 0;
extern "C" u8 cfCamInitGate = 0;
u8 cfCamTuneInitFlag = 0;
extern "C" float cfCamFollowDistance = 0;
extern "C" float cfCamFollowDistanceMirror = 0;
extern "C" cf::CfCamFollow* cfCamActiveInstance = 0;
int cfCamEventManagerPtr = 0;
int cfcam_sbss_pad_DF4 = 0;

// ----- typified retail data (replaces copy_data_sections) -----
// .rodata RTTI class names (exact sizes; 804FB4E0's 6-byte pad gap to
// 804FB4F0 is filled by MWCC's alignment of the blob array).
__attribute__((used, aligned(8)))
const char cfCamFollowTypeName[0x10] = "cf::CfCamFollow";
__attribute__((used, aligned(8)))
const char cfCamBaseTypeName[0x0A] = "cf::CfCam";
// .rodata camera message-format pool. Offsets match every
// lbl_eu_804FB4F0+N site in code; tail zero-pads to 0xE0.
__attribute__((used, aligned(8)))
const char lbl_eu_804FB4F0[0xE0] =
    "opt_camlist\0"
    "at\0"
    "pitch\0"
    "CROSS WATER\0"
    "WATER AT\0"
    "water high wa:%.3f map:%.3f %.2f %.2f\n\0"
    "blend:%.2f l:%.2f\0"
    "water:%.2f y:%.3f\0"
    "blend:%.2f %.1f\0"
    "cliff adj:%d\0"
    "water\0"
    "[%.2f %.2f %.2f] [%.2f %.2f %.2f] l:%.3f %.3f\0"
    "WALL [%.2f %.2f %.2f]\0";
// .sdata typeinfo pairs (Select precedent). B28/B30 point at this TU's
// rodata names above; the dispatch halves ship from other TUs.
extern char lbl_eu_80527154[];
__attribute__((used, aligned(8)))
const void* __RTTI__Q22cf11CfCamFollow[2] = { cfCamFollowTypeName, lbl_eu_80527154 };
__attribute__((used, aligned(8)))
const void* lbl_eu_80661B30[2] = { cfCamBaseTypeName, 0 };
// .sdata scalar pool as a struct (Eve/Item recipe): individual scalars with
// duplicated values would merge, and the code writes several members, so the
// struct is volatile (loads/stores stay real pool accesses, Item-proven).
// Only this TU uses these names (verified), so retail names are macros.
// .sdata scalar pool as MUTABLE individuals (NOT a struct: struct-member
// accesses compile to base+offset (extra address insn per access), while
// direct globals use single SDA loads/stores like the retail shape.
// Mutable (never const): same-valued objects must keep distinct addresses
// (no merging) and visible values must not fold code loads. Only this TU
// uses these names (verified), and sdata holds no zeros (no exile risk).
__attribute__((used, aligned(4)))
float cfCamVar_1p25f = 1.25f;
__attribute__((used, aligned(4)))
float cfCamVar_0p07f = 0.07f;
__attribute__((used, aligned(4)))
float cfCamVar_0p3f = 0.3f;
__attribute__((used, aligned(4)))
float cfCamVar_0p3f_alt2 = 0.3f;
__attribute__((used, aligned(4)))
float cfCamVar_0p65f = 0.65f;
__attribute__((used, aligned(4)))
float cfCamVar_7p5f = 7.5f;
__attribute__((used, aligned(4)))
float cfCamVar_40p0f = 40.0f;
__attribute__((used, aligned(4)))
float cfCamVar_0p5f = 0.5f;
__attribute__((used, aligned(4)))
float sCamGroundProbeOffsetY = 0.5f;
__attribute__((used, aligned(4)))
float cfCamVar_1p0f = 1.0f;
__attribute__((used, aligned(4)))
float cfCamVar_8p0f = 8.0f;
__attribute__((used, aligned(4)))
float cfCamVar_2p0f = 2.0f;
__attribute__((used, aligned(4)))
float cfCamVar_20p0f = 20.0f;
__attribute__((used, aligned(4)))
float cfCamVar_20p0f_alt2 = 20.0f;
__attribute__((used, aligned(4)))
float cfCamVar_0p25f = 0.25f;
__attribute__((used, aligned(4)))
float cfCamVar_0p07f_alt2 = 0.07f;
__attribute__((used, aligned(4)))
float cfCamVar_24p0f = 24.0f;
__attribute__((used, aligned(4)))
u32 cfCamVar_4 = 4;
__attribute__((used, aligned(4)))
float cfCamVar_0p3f_alt3 = 0.3f;
__attribute__((used, aligned(4)))
float cfCamVar_0p25f_alt2 = 0.25f;
__attribute__((used, aligned(4)))
float cfCamVar_0p5f_alt3 = 0.5f;
__attribute__((used, aligned(4)))
float cfCamVar_12p0f = 12.0f;
__attribute__((used, aligned(4)))
float cfCamVar_18p0f = 18.0f;
__attribute__((used, aligned(4)))
float cfCamVar_30p0f = 30.0f;
__attribute__((used, aligned(4)))
float cfCamVar_20p0f_alt3 = 20.0f;
__attribute__((used, aligned(4)))
float cfCamVar_30p0f_alt2 = 30.0f;
__attribute__((used, aligned(4)))
float cfCamVar_45p0f = 45.0f;
__attribute__((used, aligned(4)))
u32 cfCamVar_1 = 1;
__attribute__((used, aligned(4)))
float cfCamVar_0p13f = 0.13f;
__attribute__((used, aligned(4)))
float cfCamVar_30p0f_alt3 = 30.0f;
__attribute__((used, aligned(4)))
u8 cfCamVar_1_alt2 = 1;
__attribute__((used, aligned(4)))
float cfCamVar_0p4f = 0.4f;
// .sdata2 storage (const cam_-named; unread by code so values never
// fold; code uses the added lbl_ symbols via extern decls, compiling to
// single SDA loads with CSE like retail). Zero words use const-float.
// f374 + f378 + pad word + dead double-zero as exact u32 words (float
// arrays pad starts/ends to 8; u32 arrays pack; the nonzero f374/f378 words
// keep the object in .sdata2; only f374 is code-read, via plain deref).

extern int cfCamEventManagerPtr;
// In-TU definition (bottom of file); noinline keeps the retail bl from
// cfCam_applyRelPos.
extern "C" bool cfCam_set1E0Check(cf::CfCamFollow* self, float val);

// In-TU forward declarations (definitions below, in retail .text order).
extern "C" void cfCam_extractTrans(float* dst, const float* src);
extern "C" bool cfCam_testGlobalE24();


// Tiny accessors (retail thunks).
extern "C" void* cfCam_getPlus10(void* self) { return static_cast<char*>(self) + 16; }
extern "C" void* cfCam_loadUnk164(void* self) { return *reinterpret_cast<void**>(reinterpret_cast<char*>(self) + 356); }
extern "C" void* cfCam_getPlus40(void* self) { return static_cast<char*>(self) + 64; }
extern "C" void* cfCam_getPlus1C(void* self) { return static_cast<char*>(self) + 28; }

extern "C" bool cfCam_alwaysTrue() { return true; }

// Class_80296898 is owned by kyoshin/code_80296898.hpp (real singleton
// class); this TU uses it only through getInstance() with explicit byte
// casts, so no local struct is needed.

// cfCam_loadTuneTbl: refresh the shared camera tables from the Class_80296898
// instance's selection bytes. inst[3] picks the 0x80527208 table entry (copied
// cfCam_reloadDefaults: camera-default reload for camera id arg1. Builds two bdat
// column names from the message string table, resolves the active game-manager
// camera row (vtable slot 0x60 gate supplies the row override at +0x8C), reads
// both cells and scales them into cfCamTuneScaledVec[1] / cfCamVar_7p5f. When
// arg2 is set, flags word +0x4 of the state object gets bit 0x20000000.
extern "C" void cfCam_reloadDefaults(int arg1, int arg2) {
    cfCamVar_1 = arg1;
    int col = 1;
    // Two separate getter calls (retail emits both; no CSE).
    if (getActiveCameraObject__Q22cf13CfGameManagerFv() != 0) {
        cf::CfCamFollow* cam = static_cast<cf::CfCamFollow*>(
            getActiveCameraObject__Q22cf13CfGameManagerFv());
        void* ret = cam->cfCam_loadUnk164();
        if (ret != 0) {
            col = reinterpret_cast<cf::CfCamRowView*>(ret)->rowId;
        }
    }

    void* fp = getFP(lbl_eu_804FB4F0);
    const char* base = lbl_eu_804FB4F0;
    struct NameBuf {
        char str[0x20];
        int len;
    };
    // Declared in retail stack-slot order: cellB, cellA, nameB, nameA,
    // convA, convB (execution order below still matches retail's).
    short* cellB;
    short* cellA;
    NameBuf nameB;
    NameBuf nameA;
    union {
        double d;
        u32 w[2];
    } convA;
    union {
        double d;
        u32 w[2];
    } convB;
    const char* srcA = base + 0xC;
    nameA.len = strlen(srcA);
    strcpy(nameA.str, srcA);
    const char* srcB = base + 0xF;
    nameB.len = strlen(srcB);
    strcpy(nameB.str, srcB);
    const char* entry = sCamBdatTableNameTable[arg1];
    int entryLen = strlen(entry);
    strcat(nameA.str, entry);
    nameA.len += entryLen;
    entry = sCamBdatTableNameTable[arg1]; // retail reloads the table entry here
    entryLen = strlen(entry);
    strcat(nameB.str, entry);
    nameB.len += entryLen;

    // s16 -> f32 via the 0x43300000 double trick; subtracting the named retail
    // blob keeps the lfd reloc on lbl_eu_806662A8 instead of a TU-local pool.
    cellA = reinterpret_cast<short*>(getBdatStringColumnValue(fp, nameA.str, col));
    f32 scaledA = 0.01f * (f32)(s16)*cellA;
    cellB = reinterpret_cast<short*>(getBdatStringColumnValue(fp, nameB.str, col));
    cfCamTuneScaledVec[1] = scaledA;
    cfCamVar_7p5f = 0.1f * (f32)(s16)*cellB;

    if (arg2 != 0) {
        UnkClass_800821F8* state = cf::CfGameManager::getCameraDataBlock();
        if (state != 0) {
            reinterpret_cast<cf::UnkClass800821F8FlagView*>(state)->flags |= 0x20000000;
        }
    }
}

// into the .sdata float 0x80661B3C); inst[2] picks the 0x8052721C table entry
// and the +0x40/+0x44/+0x48/+0x74 .sdata floats. The two .sdata2 constants
// stay in FPRs (f1/f0).
void cfCam_loadTuneTbl() {
    const unsigned char* inst = reinterpret_cast<const unsigned char*>(Class_80296898::getInstance());
    unsigned int idx3 = inst[3];
    cfCamVar_0p07f = cfCamTuneRatesA[idx3];
    unsigned int idx2 = inst[2];
    cfCamVar_0p07f_alt2 = cfCamTuneRatesB[idx2];
    cfCamVar_0p3f = 0.045f;
    cfCamVar_0p3f_alt2 = 0.045f;
    cfCamVar_0p65f = 0.65f;
}
// Retail cfCam_refreshBA8: refresh cfCamVar_0p13f from the 0x80527230 table
// using Class_80296898 selection byte 4.
extern "C" void cfCam_refreshBA8() {
    const unsigned char* inst = reinterpret_cast<const unsigned char*>(Class_80296898::getInstance());
    unsigned char idx = inst[4];
    cfCamVar_0p13f = cfCamTuneRatesC[idx];
}

// cfCam_initCamConsts: camera-constant init + selection-byte table refresh. Stores
// the initial .sdata camera globals (positions, follow distance, flag word,
// selection byte) from .sdata2 constants, then mirrors the three
// Class_80296898 selection bytes through the 0x80527208 / 0x8052721C /
// 0x80527230 tables (cfCam_loadTuneTbl plus the +0x4 entry) and hands both args
// to cfCam_reloadDefaults.
extern "C" void cfCam_initCamConsts(int arg1, int arg2) {
    cfCamVar_8p0f = 8.0f;
    cfCamVar_20p0f_alt3 = 2e+01f;
    cfCamVar_30p0f_alt2 = 3e+01f;
    cfCamVar_4 = 4;
    cfCamVar_12p0f = 12.0f;
    cfCamVar_18p0f = 18.0f;
    cfCamTuneInitFlag = 0;
    cfCamVar_1p25f = 1.25f;
    cfCamTuneScratch2 = 1.0f / cfCamVar_1p25f;
    const_cast<float&>(cfCamTuneScratch4) = ml::deg2rad * -40.0f;
    const u8* inst = reinterpret_cast<const u8*>(Class_80296898::getInstance());
    cfCamVar_0p07f = cfCamTuneRatesA[inst[3]];
    unsigned int idx2 = inst[2];
    cfCamVar_0p07f_alt2 = cfCamTuneRatesB[idx2];
    cfCamVar_0p3f = 0.045f;
    cfCamVar_0p3f_alt2 = 0.045f;
    cfCamVar_0p65f = 0.65f;
    const u8* inst2 = reinterpret_cast<const u8*>(Class_80296898::getInstance());
    cfCamVar_0p13f = cfCamTuneRatesC[inst2[4]];
    cfCam_reloadDefaults(arg1, arg2);
}
// .data float lookup tables, defined after their first users (retail
// addresses each table with its own lis/addi pair). C linkage
// comes from the CfCam.hpp declarations.
// name-guess: cfCamTuneRatesA/B/C (no JP symbol at these addresses)
float cfCamTuneRatesA[5] = { 0.1f, 0.08f, 0.06f, 0.045f, 0.03f };
float cfCamTuneRatesB[5] = { 0.07f, 0.05f, 0.03f, 0.02f, 0.01f };
float cfCamTuneRatesC[5] = { 0.27f, 0.2f, 0.13f, 0.1f, 0.07f };

// cfCam_isVecNear0: zero-vector test - true when every component magnitude is
// within the shared 0x8066A208 epsilon. Two-stage boolean structure mirrors
// retail (|x|,|y| checked first, then |z| behind a temp flag).
// noinline keeps the retail `bl cfCam_isVecNear0` inside cfCam_pickFollowAim.
extern "C" int cfCam_isVecNear0(void* v) {
    int result = 0;
    int temp = 0;
    if (ml::math::abs(((const ml::CVec3*)v)->x) <= ml::epsilon && ml::math::abs(((const ml::CVec3*)v)->y) <= ml::epsilon) {
        temp = 1;
    }
    if (temp != 0 && ml::math::abs(((const ml::CVec3*)v)->z) <= ml::epsilon) {
        result = 1;
    }
    return result;
}
// cfCam_absFloat: |*self| (single-precision abs of a float). Callers keep a real
// `bl` because the unit is built with -inline noauto (retail never auto-inlines).
extern "C" float cfCam_absFloat(const f32* self) {
    double x = *self;
    x = __fabs(x);
    return (float)x;
}
extern "C" float cfCam_vecLength(const void* v) {
    return PSVECMag(reinterpret_cast<const Vec*>(v));
}
// cfCam_sineBlend: ease-out blend factor. Past 0.75 the input is mapped to
// 1 - (x - 0.75) / 0.25, clamped into [0,1] and fed through sin(pi/2 * phase);
// below that the factor stays 1. With arg set, a factor above 0.1 is truncated
// to a multiple of 0.01.
float cfCam_sineBlend(void* arg, float angle) {
    f32 x = angle - 0.75f;
    f32 v = 1.0f;
    if (x > 0.0f) {
        f32 t = 1.0f - x / 0.25f;
        t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
        v = ml::math::sin(t * ml::halfpi);
        if (arg != 0 && v > 0.1f) {
            f32 m = fmod(v, 0.01f);
            if (v >= 0.0f) {
                v -= m;
            } else {
                v += m;
            }
        }
    }
    return v;
}
// Retail cfCam_setClear04: set/clear the shared flag word at +4.
extern "C" void cfCam_setClear04(void* obj, u32 mask, int flag) {
    if (flag != 0)
        static_cast<cf::CfCamFollow*>(obj)->field_0x04 |= mask;
    else
        static_cast<cf::CfCamFollow*>(obj)->field_0x04 &= ~mask;
}
// cfCam_andcUnk04: clear the flag word at +4 (retail: lwz/andc/stw +0x4(r3)).
void cfCam_andcUnk04(void* self, int mask) {
    static_cast<cf::CfCamFollow*>(self)->field_0x04 &= ~static_cast<unsigned int>(mask);
}


extern "C" cf::CfCamFollow* __ct__cf_CfCamFollow(cf::CfCamFollow* self, void* arg1,
                                                 void* arg2) {
    __ct__cf_CfCam(self, arg2);
    self->vtbl() = lbl_eu_80527260;

    noopAnimVec3(&self->mTarget);
    writeVec3f(&self->mEye, 0.0f, 0.0f, 0.0f);
    writeVec3f(&self->field_0x34, 0.0f, 0.0f, 0.0f);
    noopAnimVec3(&self->field_0x40);
    noopAnimVec3(&self->field_0x4C);
    noopAnimVec3(&self->field_0x58);
    writeVec3f(&self->field_0x64, 0.0f, 0.0f, 0.0f);
    cfCam_nopBef8(self->unk70);
    cfCam_nopCtorSlot(self->unk130);

    self->unk164 = static_cast<cf::CfObject*>(arg1);

    noopAnimVec3(&self->mRotA);
    noopAnimVec3(&self->mRotB);
    writeVec3f(&self->field_0x180, 0.0f, 0.0f, 0.0f);
    writeVec3f(&self->field_0x18C, 0.0f, 0.0f, 0.0f);
    noopAnimVec3(&self->field_0x198);
    noopAnimVec3(&self->field_0x1A4);
    noopAnimVec3(&self->field_0x1B0);
    noopAnimVec3(&self->field_0x1BC);
    writeVec3f(&self->field_0x1C8, 0.0f, 0.0f, 0.0f);
    cfCam_storeZeroU32(&self->unk1D4);
    cfCam_storeZeroU16(&self->unk1D8);

    self->unk1DC = 0.0f;
    self->unk1E0 = cfCamVar_40p0f;
    self->unk1E4 = 0.0f;
    self->unk1E8 = 0.0f;
    self->unk1EC = 0.0f;
    self->unk1F0 = 0.0f;
    self->unk1F4 = 0.0f;
    self->unk1F8 = 0.0f;
    self->unk1FC = 8.0f;
    self->unk200 = 0.0f;
    self->unk204 = 0.1f;
    self->unk21C = 0.0f;
    self->unk220 = 0.0f;
    self->unk224 = 0.0f;
    self->unk228 = 0.4f;
    self->unk234 = 0.0f;
    self->unk238 = 0.0f;
    self->unk24C = 0;
    self->unk252 = 0;
    self->unk254 = 0;
    self->unk256 = 0;
    self->unk258 = 0;

    cfCamActiveInstance = self;
    self->unk160 = arg2;

    cfCam_zeroVec3(&self->field_0x10);
    cfCam_zeroVec3(&self->field_0x1A4);
    cfCam_zeroVec3(&self->field_0x1B0);
    cfCam_zeroVec3(&self->field_0x1BC);
    cfCam_zeroUnk04(self);
    memset(cfCam_vec3AtIndex(self->unk70, 0), 0, 0xC0);

    self->unk250 = 0;
    self->unk22C = 1.0f;
    self->unk230 = 1.0f;

    // Real virtual calls: MWCC loads the vtable into r12 (lwz r12, 0(r29);
    // lwz r12, slot(r12)) right before each bctrl, matching retail's epilogue.
    self->cfCam_storeUnk08(1);
    self->resetCamConsts();

    return self;
}
// cf::CfCam base ctor: stores the retail vtable manually, zeroes +0x04 and
// saves the caller argument at +0x0C (matches CfCamFollow's flat-layout view).
extern "C" void* __ct__cf_CfCam(void* self, void* arg) {
    cf::CfCam* cam = static_cast<cf::CfCam*>(self);
    cam->vtbl() = lbl_eu_805272E8;
    cam->field_0x04 = 0;
    cam->field_0x0C = arg;
    return self;
}
// cf::CfCam dtor: empty body - MWCC still emits the null-check + delete-flag
// machinery (cmpwi r3,0 / cmpwi r4,0; ble / bl __dl__FPv).
// noinline keeps the dtor a real symbol so CfCamFollow's dtor emits the
// retail `bl __dt__Q22cf5CfCamFv` instead of inlining the empty body.
cf::CfCam::~CfCam() {}
// cf::CfCamEvent dtor: empty body - MWCC emits the null-check, the base
// CfCamFollow dtor call (flag 0) and the delete-flag machinery.
// NOTE: retail __dt__Q22cf10CfCamEventFv cannot be defined here - CfCamEvent.hpp
// (read-only) does not declare ~CfCamEvent().
extern "C" void cfCam_nopCtorSlot(void* self) {}
// Copy ml::CVec3::zero into a caller-provided CVec3 (retail: lwzu+lwz/stw
// struct-copy triple from the static zero vector). noinline keeps the bl.
extern "C" void cfCam_zeroVec3(void* self) {
    *static_cast<ml::CVec3*>(self) = ml::CVec3::zero;
}
extern "C" void cfCam_zeroUnk04(cf::CfCamFollow* p) {
    p->field_0x04 = 0;
}
extern "C" void cfCam_storeUnk08(void* self, void* v) { *reinterpret_cast<void**>(reinterpret_cast<char*>(self) + 8) = v; }
extern "C" void cfCam_nopBef8(void* self) {}
void cfCam_storeZeroU32(void* self) { *(u32*)self = 0; }
extern "C" void cfCam_storeZeroU16(u16* p) { *p = 0; }
// Return a pointer to element `index` of a stride-12 (Vec3) array at `self`.
// noinline keeps the retail `bl cfCam_vec3AtIndex` at call sites.
extern "C" u8* cfCam_vec3AtIndex(u8* self, int index) {
    return self + index * 12;
}
// cf::CfCamFollow dtor: restores the follow-camera vtable, saves the last
// follow distance into the shared vec3 when a pad is still attached, clears
// the global active-camera pointer; base dtor + delete machinery follows.
cf::CfCamFollow::~CfCamFollow() {
    vtbl() = lbl_eu_80527260;
    if (cfCam_loadUnk08(this) == 1 && cfCam_testUnk04M(reinterpret_cast<int>(this), 0x4000) != 0) {
        cfCamFollowRelativePos[0] = unk1F8;
    }
    cfCamActiveInstance = 0;
}
u32 cfCam_loadUnk08(void* self) { return *reinterpret_cast<u32*>(reinterpret_cast<char*>(self) + 8); }
// Retail cfCam_testUnk04M: boolean-test the +4 flag word against a mask.
extern "C" int cfCam_testUnk04M(int self, int mask) {
    return (*reinterpret_cast<u32*>(self + 4) & static_cast<u32>(mask)) != 0 ? 1 : 0;
}
// resetCamConsts: reset the camera constants block - refreshes the shared
// direction vec3 (0x80570A20 -> 0x80570A2C), stores the tuning constants into
// the .sdata globals, claims the 0x4 / 0x8 / 0x2000000 flags, reinitializes the
// selection tables (cfCam_initCamConsts) and resets the object through vtable slot
// 0xC.
extern "C" void resetCamConsts(cf::CfCamFollow* self) {
    copyVec3Words(cfCamTuneScaledVec, &sCameraDefaults);
    cfCamVar_0p07f = 0.07f;
    cfCamVar_0p07f_alt2 = 0.07f;
    cfCamVar_0p3f = 0.3f;
    cfCamVar_0p3f_alt2 = 0.3f;
    cfCamVar_0p65f = 0.65f;
    cfCamVar_7p5f = 7.5f;
    cfCamVar_40p0f = 40.0f;
    cfCamTuneScratch5 = 0.0f;
    cfCamVar_0p5f = 0.5f;
    sCamGroundProbeOffsetY = 0.5f;
    cfCamVar_1p0f = 1.0f;
    cfCamVar_8p0f = 8.0f;
    cfCamVar_2p0f = 2.0f;
    cfCamVar_20p0f = 20.0f;
    cfCamVar_20p0f_alt2 = 20.0f;
    cfCamVar_0p25f = 0.25f;
    cfCamVar_24p0f = 24.0f;
    cfCamVar_0p5f_alt3 = 0.5f;
    cfCamVar_4 = 4;
    cfCamVar_0p3f_alt3 = 0.3f;
    cfCamVar_0p25f_alt2 = 0.25f;
    cfCamVar_12p0f = 12.0f;
    cfCamVar_18p0f = 18.0f;
    cfCamVar_30p0f = 30.0f;
    cfCamVar_20p0f_alt3 = 20.0f;
    cfCamVar_30p0f_alt2 = 30.0f;
    cfCamVar_45p0f = 45.0f;
    cfCamVar_0p13f = 0.13f;
    cfCamVar_30p0f_alt3 = 30.0f;
    cfCam_setClear04(self, 0x4, 1);
    cfCam_setClear04(self, 0x8, 1);
    cfCam_initCamConsts(cfCamVar_1, 0);
    cfCam_setClear04(self, 0x2000000, 1);
    self->resetCamEntry(0);
}
// cfCam_setFollowTg: stash the parent handle at +0x164, then - when a handle is
// present and the sibling check cfCam_bit1At0x64 accepts it - run the global
// 0x80661BA4 state routine.
extern "C" void cfCam_setFollowTg(cf::CfCamFollow* self, void* arg) {
    self->unk164 = static_cast<cf::CfObject*>(arg);
    if (arg != 0 && cfCam_bit1At0x64(arg) != 0) {
        cfCam_reloadDefaults(cfCamVar_1, 0);
    }
}
// Retail cfCam_bit1At0x64: return bit 1 of the word at +100.
int cfCam_bit1At0x64(void* self) {
    return (static_cast<cf::CfObject*>(self)->unk64 >> 1) & 1;
}
// Store the follow distance into both the shared global and the object field.
extern "C" void cfCam_setFollowD(cf::CfCamFollow* self, f32 value) {
    cfCamVar_40p0f = value;
    self->unk1E0 = value;
}
void cfCam_nopC1C8(cf::CfCamFollow* self) {
    cfCam_setClear1D4(self, 0x800, 0);
    cfCam_setClear1D4(self, 0x1000, 0);
    if (self->unk164 == 0) {
        return;
    }
    ml::CVec3 pos;
    ml::CVec3 prev;
    ml::CVec3 cur;
    ml::CVec3 delta;
    copyVec3f(&pos, self->unk164->CfObject_getPosVector());
    const float* mtx = reinterpret_cast<const float*>(self->unk164->CfObject_getSubPosWord());
    void* child = cfCam_loadUnkC4(self->unk164);
    int flag = 0;
    if (child != 0 && cfCam_testBit0530(child) != 0) {
        flag = 1;
    }
    cfCam_setClear1D4(self, 0x400, flag);
    if (child != 0) {
        int busy = 0;
        if (cfCam_testBitsC530(child) != 0 || cfCam_testBits30530(child) != 0) {
            busy = 1;
        }
        if (busy == 0 && cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0xC00000) == 0 &&
            cfCam_testBit0530(child) != 0) {
            cfCam_setClear1D4(self, 0x800000, 1);
            cfCam_setClear04(self, 0x2000, 1);
            self->unk252 = 15;
            ml::CVec3 trans1;
            ml::CVec3 trans2;
            copyVec3f(&prev, mtx != 0 ? (cfCam_mtxGetTrans(&trans1.x, mtx), &trans1)
                                      : &self->field_0x1A4);
            copyVec3Words(&self->field_0x1A4,
                          mtx != 0 ? (cfCam_mtxGetTrans(&trans2.x, mtx), &trans2) : &pos);
            self->field_0x1B0.x = self->field_0x1A4.x - pos.x;
            self->field_0x1B0.z = self->field_0x1A4.z - pos.z;
            self->field_0x1B0.y = self->field_0x1A4.y - pos.y;
            self->unk1EC = self->field_0x1B0.y;
        }
    }
    if (child != 0 && (cfCam_testBitsC530(child) != 0 || cfCam_testBits30530(child) != 0)) {
        ml::CVec3 trans3;
        copyVec3f(&cur, mtx != 0 ? (cfCam_mtxGetTrans(&trans3.x, mtx), &trans3)
                                 : &self->field_0x1A4);
        subVec3f(&delta.x, &cur.x, &self->field_0x1A4.x);
        if (cfCam_testBits30530(child) != 0) {
            ml::CVec3 sum1;
            ml::CVec3 diff1;
            self->field_0x1B0.x *= 0.8f;
            self->field_0x1B0.z *= 0.8f;
            self->field_0x1B0.y += 0.1f * (self->unk1EC - self->field_0x1B0.y);
            subVec3f(&diff1.x, &self->field_0x1A4.x, &self->field_0x1B0.x);
            cfCam_psAddVec3(reinterpret_cast<nw4r::math::VEC3*>(&sum1),
                            reinterpret_cast<const nw4r::math::VEC3*>(&diff1),
                            reinterpret_cast<const nw4r::math::VEC3*>(&delta));
            copyVec3Words(&self->field_0x1BC, &sum1);
        } else {
            ml::CVec3 sum2;
            ml::CVec3 diff2;
            subVec3f(&diff2.x, &self->field_0x1A4.x, &self->field_0x1B0.x);
            cfCam_psAddVec3(reinterpret_cast<nw4r::math::VEC3*>(&sum2),
                            reinterpret_cast<const nw4r::math::VEC3*>(&diff2),
                            reinterpret_cast<const nw4r::math::VEC3*>(&delta));
            copyVec3Words(&self->field_0x1BC, &sum2);
        }
        if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x2000) == 0 &&
            cfCam_testBitsC530(child) != 0) {
            cfCam_setClear04(self, 0x2000, 1);
            cfCam_setClear1D4(self, 0x400000, 1);
            self->unk252 = 15;
        } else if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x1000) == 0 &&
                   cfCam_testBits30530(child) != 0) {
            cfCam_setClear04(self, 0x1000, 1);
        }
        cfCam_setClear1D4(self, 0x2000, 1);
        cfCam_setClear1D4(self, 0x800, cfCam_testBitsC530(child));
        cfCam_setClear1D4(self, 0x1000, cfCam_testBits30530(child));
    } else {
        ml::CVec3 trans4;
        copyVec3Words(&self->field_0x1A4,
                      mtx != 0 ? (cfCam_mtxGetTrans(&trans4.x, mtx), &trans4) : &pos);
        copyVec3Words(&self->field_0x1BC, &pos);
        if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x400) != 0) {
            self->field_0x1B0.x = self->field_0x1A4.x - pos.x;
            self->field_0x1B0.z = self->field_0x1A4.z - pos.z;
            self->field_0x1B0.y = self->field_0x1A4.y - pos.y;
            cfCam_setClear1D4(self, 0x400000, 1);
        } else {
            ml::CVec3 diff3;
            subVec3f(&diff3.x, &self->field_0x1A4.x, &pos.x);
            copyVec3Words(&self->field_0x1B0, &diff3);
            self->unk1EC = self->field_0x1B0.y;
            cfCam_andcUnk1D4(self, 0x800000);
            cfCam_andcUnk1D4(self, 0x400000);
        }
        cfCam_andcUnk1D4(self, 0x2000);
    }
}
// Retail cfCam_setClear1D4: set/clear the 0x1D4 flag word by flag argument.
void cfCam_setClear1D4(cf::CfCamFollow* self, u32 mask, int flag) {
    u32* word = reinterpret_cast<u32*>(reinterpret_cast<char*>(self) + 0x1D4);
    if (flag != 0)
        *word |= mask;
    else
        *word &= ~mask;
}
u32 cf::CfObject::CfObject_getSubPosWord() { return 0; }
extern "C" void* cfCam_loadUnkC4(void* self) { return *reinterpret_cast<void**>(reinterpret_cast<char*>(self) + 196); }
extern "C" int cfCam_testBit0530(void* self) { return *reinterpret_cast<unsigned short*>(reinterpret_cast<char*>(self) + 1328) & 1; }
extern "C" int cfCam_testBitsC530(void* self) {
    unsigned short v = *reinterpret_cast<unsigned short*>(reinterpret_cast<char*>(self) + 1328);
    return (v & 0xC) != 0;
}
extern "C" int cfCam_testBits30530(void* self) {
    unsigned short v = *reinterpret_cast<unsigned short*>(reinterpret_cast<char*>(self) + 1328);
    return (v & 0x30) != 0;
}
// Retail cfCam_maskUnk1D4: test the 0x1D4 flag word against a mask.
extern "C" int cfCam_maskUnk1D4(int self, int mask) {
    return (*reinterpret_cast<u32*>(static_cast<char*>(reinterpret_cast<void*>(self)) + 0x1D4) & static_cast<u32>(mask)) != 0 ? 1 : 0;
}
// cfCam_mtxGetTrans: copy the translation column of a 3x4 matrix (row-major) into a vec3.
// Declare x/y/z first (FPR coloring x->f0, y->f1, z->f2), assign in reverse
// (loads descend), store forward (stores ascend) - MWCC_CASES §10158 shape.
extern "C" void cfCam_mtxGetTrans(float* dst, const float* src) {
    float x, y, z;
    z = src[11];
    y = src[7];
    x = src[3];
    dst[0] = x;
    dst[1] = y;
    dst[2] = z;
}
// Retail cfCam_andcUnk1D4: clear bits of the 0x1D4 flag word.
void cfCam_andcUnk1D4(cf::CfCamFollow* self, u32 mask) {
    *reinterpret_cast<u32*>(reinterpret_cast<char*>(self) + 0x1D4) &= ~mask;
}
// cfCam_getFollowSrc: follow-camera source-vector derivation. When the follow
// target handle at +0x164 is present (and passes the lookupWorkAtAddr /
// func_800BBC0C liveness probes) the vtable-slot-0xAC aim vector is copied
// into local_2c (overridden by self+0x1BC when the 0x2000 flag is set and
// cfCam_loadUnkC4 reports a child), then offset by cfCamTuneScaledVec. A probe
// point is built 0x806662F8 ahead and collision-tested (mask 0x4); on a hit
// a height clamp (lbl_eu_8066631C) lifts the camera and the 0x800 flag is
// set, else a second probe at +0x80666320 runs when the child exists. The
// 0x2 flag is set with the hit bit and the result vector is copied out.
void cfCam_getFollowSrc(ml::CVec3* out, cf::CfCamFollow* self) {
    if (self->unk164 != 0) {
        if (lookupWorkAtAddr(self->unk164) == 0) {
            self->unk164 = 0;
            copyVec3f(out, &self->field_0x10);
            return;
        }
        if (func_800BBC0C(self->unk164) == 0) {
            self->unk164 = 0;
            copyVec3f(out, &self->field_0x10);
            return;
        }
        ml::CVec3 local_2c;
    ml::CVec3 local_20;
    ml::CVec3 local_14;
    ml::CVec3 local_8;
    copyVec3f(&local_2c, self->unk164->CfObject_getPosVector());
    void* f = cfCam_loadUnkC4(self->unk164);
    if (f != 0 && cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x2000) != 0) {
        copyVec3Words(&local_2c, &self->field_0x1BC);
    }
    addVec3f(reinterpret_cast<float*>(&local_2c), cfCamTuneScaledVec);
    int flag = 0;
    noopAnimVec3(&local_20);
    noopAnimVec3(&local_14);
    copyVec3f(&local_8, &local_2c);
    local_8.y += 0.3f;
    if (ScnRes_SegQueryForward_E348(self->unk164->CfObject_getPosVector(), &local_8, 0,
                      0x40000, 0) != 0) {
        ScnRes_CopyEntryHead(&local_20, 0);
        f32 h = 0.52f + local_20.y;
        if (local_2c.y < h) {
            local_2c.y = h;
            if (cf::CfGameManager::getNullPtrC(8) != 0) {
                CmText_VariadicNoop(0x140, 0x70, lbl_eu_804FB4F0 + 0x15);
            }
            cfCam_setClear1D4(self, 0x8000000, 1);
            flag = 1;
        }
    } else if (f != 0) {
        if (cfCam_getBit1_4EC(f) != 0 || cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x40000) != 0) {
            copyVec3Words(&local_8, self->unk164->CfObject_getPosVector());
            local_8.y += 6.0f;
            if (ScnRes_SegQueryForward_E348(self->unk164->CfObject_getPosVector(), &local_8,
                              0, 0x40000, 0) != 0) {
                ScnRes_CopyEntryHead(&local_20, 0);
                f32 h = 0.52f + local_20.y;
                if (local_2c.y <= h) {
                    local_2c.y = h;
                    if (cf::CfGameManager::getNullPtrC(8) != 0) {
                        CmText_VariadicNoop(0x140, 0x70, lbl_eu_804FB4F0 + 0x21);
                    }
                    flag = 1;
                }
            }
        }
    }
        cfCam_setClear1D4(self, 0x20000, flag);
        copyVec3f(out, &local_2c);
    } else {
        copyVec3f(out, &self->field_0x10);
    }
}
// Bit 1 of the 0x4EC flag word (same raw-offset form as its getBit2x_4EC siblings).
extern "C" unsigned int cfCam_getBit1_4EC(const void* self) {
    return (*reinterpret_cast<const u32*>(reinterpret_cast<const char*>(self) + 0x4EC) >> 1) & 1;
}
// cfCam_updFollowPos: follow-cam position update. When the follow target handle
// (+0x164) reports 0 from its vtable slot 0x74, re-arm the 0x40 camera flag.
// cfCam_getFollowSrc derives a source vector, cfCam_offsetFromDir transforms it, the
// result is fanned out to the +0x28/+0x34/+0x1C vec3 slots (copyVec3Words
// returns its dst, feeding the next copy), and the +0x20 heading float
// accumulates the +0x1DC follow distance.
extern "C" void cfCam_updFollowPos(cf::CfCamFollow* self, void* arg2, float f1) {
    if (self->unk164 != 0) {
        if (self->unk164->CfObject_isMoveActiveNow() == 0) {
            cfCam_setClear04(self, 0x40, 1);
        }
    }
    ml::CVec3 local2;
    ml::CVec3 local1;
    cfCam_getFollowSrc(&local1, self);
    cfCam_offsetFromDir(&local2, self, &local1, static_cast<const f32*>(arg2), f1);
    copyVec3Words(&self->mTarget,
                  copyVec3Words(&self->field_0x34, copyVec3Words(&self->mEye, &local2)));
    self->mTarget.y += self->unk1DC;
}
bool cf::CfObject::CfObject_isMoveActiveNow() { return true; }
// cfCam_prepFollowVec: follow-cam vector prep. Reads the follow target handle at
// +0x164; when present, its vtable slot 0xCC supplies a float (else 0). arg4
// selects scaleByGlobal(cfCamVar_7p5f) vs the shared camera-relative vec3's
// x; writeVec3f packs (s, f, 0) into a temp vec3 passed to cfCam_offsetFromDir
// along with the first three args.
void cfCam_prepFollowVec(void* arg1, cf::CfCamFollow* self, void* arg3, int arg4) {
    // Both arms leave the scale in f1, then one fmr into the callee-saved
    // slot (retail: call/lfs → fmr f31,f1). Assigning inside each arm lets
    // MWCC fmr on the call path and lfs-f31 on the null path.
    f32 f1;
    if (self->unk164 != 0) {
        f1 = self->unk164->CfObject_getMoveHeadAngle();
    } else {
        f1 = 0.0f;
    }
    f32 f = f1;
    f32 s;
    if (arg4 != 0) {
        s = scaleByGlobal(cfCamVar_7p5f);
    } else {
        s = cfCamFollowRelativePos[0];
    }
    f32 local[3];
    writeVec3f(local, s, f, 0.0f);
    cfCam_offsetFromDir((ml::CVec3*)arg1, self, (ml::CVec3*)arg3, local, cfCamVar_8p0f);
}
// Store the shared follow-distance float into *out, then re-init the global
// camera-relative position vec3.
extern "C" void cfCam_pullFollowD(u8* unused, f32* out) {
    *out = cfCamFollowDistance;
    copyVec3Words(unused, cfCamFollowRelativePos);
}
// cfCam_storeFollowD: store the follow distance into both .sbss mirrors and the
// first component of the shared camera-relative position into both .bss vec3s.
extern "C" void cfCam_storeFollowD(const ml::CVec3* v, f32 f) {
    float x = v->x;
    cfCamFollowDistanceMirror = f;
    cfCamFollowDistance = f;
    cfCamFollowRelativePosMirror[0] = x;
    cfCamFollowRelativePos[0] = x;
}
extern "C" void cfCam_seedFollowD() {
    cfCamFollowDistanceMirror = cfCamVar_8p0f;
    cfCamFollowDistance = cfCamVar_8p0f;
    f32 s = scaleByGlobal(cfCamVar_7p5f);
    cfCamFollowRelativePosMirror[0] = s;
    cfCamFollowRelativePos[0] = s;
}
// cfCam_syncFollowD: copy the shared follow-distance float into the .sbss mirror,
// then re-init the first component of the global camera-relative vec3.
extern "C" void cfCam_syncFollowD() {
    cfCamFollowDistanceMirror = cfCamFollowDistance;
    cfCamFollowRelativePosMirror[0] = cfCamFollowRelativePos[0];
}
extern "C" void resetCamEntry(cf::CfCamFollow* self, int flag) {
    self->unk1F0 = 0.0f;
    self->unk1F4 = 0.0f;
    cfCam_zeroVec3(&self->field_0x1C8);
    self->unk254 = 0xF;
    self->unk248 = 0.0f;
    self->unk238 = 0.0f;
    self->unk256 = 0;
    self->unk220 = 0.0f;
    self->unk228 = 0.4f;
    self->unk258 = 0;
    cfCam_zeroVec3(&self->field_0x1B0);
    ml::CVec3 src;
    cfCam_getFollowSrc(&src, self);
    copyVec3Words(&self->field_0x1A4,
        copyVec3Words(&self->field_0x1BC,
            copyVec3Words(&self->field_0x40,
                copyVec3Words(&self->field_0x4C,
                    copyVec3Words(&self->field_0x64, copyVec3Words(&self->field_0x58, &src))))));
    self->cfCam_initFollowS(&self->field_0x1BC);
    if (flag != 0) {
        self->field_0x180.x = scaleByGlobal(cfCamVar_7p5f);
    } else {
        self->field_0x180.x = cfCamFollowRelativePos[0];
    }
    self->unk1F8 = self->field_0x180.x;
    ml::CVec3 pos;
    cfCam_prepFollowVec(&pos, self, &self->field_0x4C, flag);
    copyVec3Words(&self->mTarget, copyVec3Words(&self->field_0x34, copyVec3Words(&self->mEye, &pos)));
    self->mTarget.y += self->unk1DC;
    f32 dist;
    if (flag != 0) {
        dist = cfCamVar_8p0f;
    } else {
        dist = cfCamFollowDistance;
    }
    self->unk23C = self->unk244 = dist;
    self->unk1FC = self->unk23C;
    self->unk240 = 0.0f;
    self->unk218 = 0.0f;
    self->unk214 = 0;
    self->unk252 = 0;
    cfCam_zero1D4Word(self);
    cfCam_andcUnk04(self, 0x30F88020);
}
// Retail cfCam_zero1D4Word: zero the 0x1D4 flag word.
void cfCam_zero1D4Word(cf::CfCamFollow* self) {
    *reinterpret_cast<u32*>(reinterpret_cast<char*>(self) + 0x1D4) = 0;
}
// cfCam_frameUpdate: follow-camera per-frame update (retail 0x8006CE24). Picks a
// desired camera position based on the mode flags (cutscene source / stick
// aim / follow-target heading), then recomputes yaw/pitch state, blend speed
// and the decay/zoom flags from the resulting vectors.
extern "C" void cfCam_frameUpdate(cf::CfCamFollow* self, void* arg, int a, int b,
                              int c, int d, int e) {
    if (cfCam_getSignBit04(self) == 0) {
        return;
    }
    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x800) != 0) {
        return;
    }
    // Declared in descending stack-address order so MWCC's reverse-order slot
    // assignment yields the retail frame layout. nw4r VEC3 (plain POD, size
    // 12) keeps MWCC's slot packing identical to the retail frame.
    nw4r::math::VEC3 lBC;
    nw4r::math::VEC3 lB0;
    nw4r::math::VEC3 lA4;
    nw4r::math::VEC3 l98;
    nw4r::math::VEC3 l8C;
    nw4r::math::VEC3 l80;
    nw4r::math::VEC3 l74;
    nw4r::math::VEC3 l68;
    nw4r::math::VEC3 l5C;
    nw4r::math::VEC3 l50;
    nw4r::math::VEC3 l44;
    nw4r::math::VEC3 l38;
    nw4r::math::VEC3 l2C;
    nw4r::math::VEC3 l20;
    // All scalar temps share one contiguous 24-byte block (retail stack
    // 0x8..0x20): [0],[1] = cfCam_updateHead outs, [2],[3] = cfCam_updateYaw
    // outs, [4] = e-branch BAF0 temp, [5] = c-branch BAF0 temp.
    // tmp packs the follow-flag and scene-pose pointer into one aggregate
    // so MWCC reserves a single aligned home for both.
    f32 sc[6];
    struct {
        void* pose;
        int flag;
    } tmp;
    copyVec3f(reinterpret_cast<ml::CVec3*>(&lBC),
                  static_cast<const ml::CVec3*>(arg));
    subVec3f(&lB0.x, &self->mEye.x,
                  &lBC.x);
    f32 scale = cfCamVar_8p0f;
    noopAnimVec3(&lA4.x);
    tmp.flag = 0;
    if (e != 0) {
        // Scripted/cutscene camera: derive the position from the blended
        // heading pair snapshot and override the zoom scale with unk1FC.
        scale = self->unk1FC;
        writeVec3f(&l98.x, self->unk1F8, self->field_0x180.y, 0.0f);
        c = 1;
        cfCam_offsetFromDir((ml::CVec3*)&l5C, self, (ml::CVec3*)arg, (const f32*)&l98, scale);
        copyVec3Words(&lA4, &l5C);
        lA4.x = self->mEye.x;
        lA4.z = self->mEye.z;
    } else if (a != 0 && d != 0) {
        // Stick-aim + follow-target: full heading update path.
        cfCam_prepFollowVec(&l50, self, arg, 1);
        copyVec3Words(&lA4, &l50);
        if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x4000) != 0) {
            if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x2000) != 0) {
                cfCam_updateHead(static_cast<void*>(self),
                              static_cast<const void*>(arg), &sc[0], &sc[1],
                              1, cfCamVar_8p0f);
                self->unk1F0 = sc[0];
                self->unk1F4 = wrapAnglePi(sc[1]);
                writeVec3f(&l8C.x, sc[0], sc[1], 0.0f);
                cfCam_offsetFromDir((ml::CVec3*)&l44, self, (ml::CVec3*)arg, (const f32*)&l8C, self->unk23C);
                copyVec3Words(&lA4, &l44);
            } else {
                cfCam_updateYaw(static_cast<void*>(self),
                              static_cast<const void*>(arg), &sc[2], &sc[3], 1);
                self->unk1F0 = sc[2];
                self->unk1F4 = wrapAnglePi(sc[3]);
                writeVec3f(&l80.x, sc[2], sc[3], 0.0f);
                cfCam_offsetFromDir((ml::CVec3*)&l38, self, (ml::CVec3*)arg, (const f32*)&l80, self->unk23C);
                copyVec3Words(&lA4, &l38);
            }
        }
    } else if (a != 0) {
        cfCam_prepFollowVec(&l2C, self, arg, 1);
        copyVec3Words(&lA4, &l2C);
        lA4.x = self->mEye.x;
        lA4.z = self->mEye.z;
        tmp.flag = 1;
    } else if (d != 0) {
        // Follow-target only: aim vector comes from the target's vtable
        // slot 0xCC scale accessor; fall back to zero when absent.
        writeVec3f(
            &l74.x, self->field_0x180.x,
            self->unk164 != 0
                ? self->unk164->CfObject_getMoveHeadAngle()
                : 0.0f,
            0.0f);
        cfCam_offsetFromDir((ml::CVec3*)&l20, self, (ml::CVec3*)arg, (const f32*)&l74, self->unk244);
        copyVec3Words(&lA4, &l20);
    }
    subVec3f(&l68.x, &lA4.x, &lBC.x);
    self->mRotA.x =
        cfCam_pitchFromVec((const ml::CVec3*)(&lB0));
    self->mRotA.y =
        cfCam_yawFromVec((const ml::CVec3*)&lB0);
    self->mRotA.z = 0.0f;
    self->mRotB.x =
        cfCam_pitchFromVec((const ml::CVec3*)(&l68));
    self->mRotB.y =
        cfCam_yawFromVec((const ml::CVec3*)&l68);
    self->mRotB.z = 0.0f;
    // Scene pose lookup feeds the default follow distance.
    tmp.pose = Scn_FindCamItem(cfCam_loadPlus4(self->unk160), 0);
    if (tmp.pose != 0) {
        self->unk210 = cfCam_getFloat1E0F(tmp.pose);
    } else {
        self->unk210 = cfCamVar_40p0f;
    }
    VecMath_NormalizeInPlace(reinterpret_cast<ml::CVec3*>(&lB0));
    VecMath_NormalizeInPlace(reinterpret_cast<ml::CVec3*>(&l68));
    f32 dot = dotVec3f(&lB0.x, &l68.x);
    f32 t = cfCam_acosF32(
        static_cast<double>((1.0f + dot) * 0.5f));
    t = cfCam_mulSda2Const(t);
    if (t != t) {
        t = 0.0f; // NaN guard
    }
    f32 blend =
        cfCamVar_12p0f + t * (cfCamVar_18p0f - cfCamVar_12p0f) / 90.0f;
    if (blend < 1.0f) {
        blend = cfCamVar_12p0f * 0.5f;
    }
    if (tmp.flag != 0) {
        blend = 4.0f;
    } else if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x4000) != 0) {
        blend = 4.0f + t * 12.0f / 90.0f;
        if (blend < 1.0f) {
            blend = 4.0f;
        }
    } else if (e != 0) {
        sc[4] = self->unk1F8 - self->field_0x180.x;
        t = cfCam_absFloat(&sc[4]);
        f32 ratio = t / scaleByGlobal(4.0f);
        blend = 4.0f;
        if (ratio >= blend && ratio <= 2e+01f) {
            blend = ratio;
        }
    }
    self->unk204 = 1.0f / blend;
    if (t > ml::epsilon) {
        self->unk204 = 0.5f;
    }
    if (b != 0) {
        if (cfCam_absFloat(&self->unk21C) > ml::epsilon) {
            cfCam_setClear04(self, 0x1000, 1);
        }
    }
    self->unk218 = 0.0f;
    if (c != 0) {
        self->unk208 = self->unk23C;
        self->unk20C = scale;
        sc[5] = self->unk23C - scale;
        if (cfCam_absFloat(&sc[5]) > ml::epsilon) {
            cfCam_setClear04(self, 0x400, 1);
            self->unk218 = self->unk23C - scale;
        }
    }
    self->unk200 = 0.0f;
    self->unk238 = 0.0f;
    cfCam_setBit9_04(self);
}
int cfCam_getSignBit04(void* self) {
    return (*reinterpret_cast<unsigned int*>(reinterpret_cast<char*>(self) + 4) >> 31) & 1;
}
// cfCam_pitchFromVec: spherical azimuth - atan2(y, sqrt(x^2+z^2)) scaled by the
// same fixed FIdx factor as cfCam_yawFromVec. MWCC computes the fmadds addend
// (z*z) first, so the sum is written x*x + z*z to get the retail load order
// (z at +8 before x at +0).
float cfCam_pitchFromVec(const ml::CVec3* v) {
    return nw4r::math::Atan2FIdx(v->y, (float)sqrt((double)(v->x * v->x + v->z * v->z))) *
           0.024543693f;
}
// cfCam_yawFromVec: yaw from the x/z components of a vector, scaled by a fixed
// lookup-index factor (nw4r Atan2FIdx returns FIdx units). z is read first so
// MWCC colors it to f2 and loads it before f1 (retail load order).
extern "C" float cfCam_yawFromVec(const ml::CVec3* v) {
    float z = v->z;
    float x = v->x;
    return nw4r::math::Atan2FIdx(x, z) * 0.024543693f;
}
// More tiny accessors (retail thunks).
extern "C" void* cfCam_loadPlus4(void* self) { return *reinterpret_cast<void**>(reinterpret_cast<char*>(self) + 4); }
extern "C" f32 cfCam_getFloat1E0F(void* self) { return *reinterpret_cast<f32*>(reinterpret_cast<char*>(self) + 480); }
// Retail cfCam_mulSda2Const: multiply by the .sda2 constant at ml::rad2deg.
f32 cfCam_mulSda2Const(f32 x) { return x * ml::rad2deg; }
// cfCam_acosF32: acos wrapper; retail converts the double result back to f32.
extern "C" float cfCam_acosF32(float x) {
    return (float)acos(x);
}
// Retail cfCam_setBit9_04: set bit 0x200 in the +4 word.
extern "C" void cfCam_setBit9_04(void* self) {
    *reinterpret_cast<u32*>(reinterpret_cast<char*>(self) + 4) |= 0x200;
}
// cfCam_recomputeEyeTarget: follow-camera state recompute from a new eye/target pair.
// Builds two direction vectors (target-eye through the normalized mid vector
// and the follow-cam source), stores the yaw/pitch/magnitude fields, then
// derives the angular speed (unk204) and resets the 0x800 flag.
extern "C" void cfCam_recomputeEyeTarget(cf::CfCamFollow* self, void* argA, void* argB, void* argC,
                   int modeA, int modeB, float dist) {
    if (cfCam_getSignBit04(self) == 0) {
        return;
    }
    // Declared so MWCC's reverse-order stack slot assignment yields the
    // retail layout l8 < l14 < l20 < l2c < l38 < l44.
    ml::CVec3 l44;
    ml::CVec3 l38;
    ml::CVec3 l2c;
    ml::CVec3 l20;
    ml::CVec3 l14;
    ml::CVec3 l8;
    subVec3f(&l44.x, reinterpret_cast<const f32*>(argA),
                  reinterpret_cast<const f32*>(argB));
    cfCamFollowRelativePos[0] = self->field_0x180.x;
    cfCam_getFollowSrc(&l38, self);
    const f32* mid;
    if (argC != 0) {
        // (CfCamFollow* self keeps the in-TU def's signature.)
        cfCam_prepFollowVec(static_cast<void*>(&l14.x), self,
                      static_cast<void*>(&l38.x), 0);
        mid = &l14.x;
    } else {
        cfCam_buildOffset(&l8, self, &l38,
                      &self->field_0x180.x,
                      self->unk244);
        mid = &l8.x;
    }
    copyVec3f(&l2c, reinterpret_cast<const ml::CVec3*>(mid));
    subVec3f(&l20.x, &l2c.x, &l38.x);
    copyVec3Words(&self->field_0x198, argB);
    if (modeA == 0) {
        copyVec3Words(&l44, &l20);
        copyVec3Words(&self->field_0x198, &l38);
    }
    // Store each result immediately: retail keeps no float live across these
    // calls except dist (f31), so batching temporaries would force extra
    // callee-saved fpr saves.
    self->mRotA.x = cfCam_pitchFromVec((const ml::CVec3*)(&l44));
    self->mRotA.y = cfCam_yawFromVec((&l44));
    self->mRotA.z = 0.0f;
    self->mRotB.x = cfCam_pitchFromVec((const ml::CVec3*)(&l20));
    self->mRotB.y = cfCam_yawFromVec((&l20));
    self->mRotB.z = 0.0f;
    self->unk208 = cfCam_vecLength(static_cast<const void*>(&l44));
    self->unk20C = cfCam_vecLength(static_cast<const void*>(&l20));
    self->unk210 = dist;
    VecMath_NormalizeInPlace(&l44);
    VecMath_NormalizeInPlace(&l20);
    f32 dot = dotVec3f(&l44.x, &l20.x);
    f32 t = cfCam_acosF32(static_cast<double>((1.0f + dot) * 0.5f));
    t = cfCam_mulSda2Const(t);
    if (t != t) {
        t = 0.0f; // NaN guard
    }
    f32 blend =
        cfCamVar_12p0f + t * (cfCamVar_18p0f - cfCamVar_12p0f) / 90.0f;
    if (blend < 1.0f) {
        blend = cfCamVar_12p0f;
    }
    f32 denom = blend;
    if (modeB != 0) {
        denom = static_cast<f32>(modeB); // s32->f32 idiom emits retail xoris path
    }
    if (modeA == 0) {
        denom = 1.0f;
    }
    self->unk204 = 1.0f / denom;
    if (modeA == 0) {
        self->unk204 = 1.0f;
    } else if (t <= ml::epsilon) {
        self->unk204 = 0.5f;
    }
    self->unk200 = 0.0f;
    self->unk238 = 0.0f;
    cfCam_setClear04(self, 0x800, 1);
}
// cfCam_multMtxVec: transform src by mtx into a stack temp, then copy the result
// out component-wise (lfs/stfs triple, f0 reused).
extern "C" void cfCam_multMtxVec(void* dst, const Mtx mtx, const void* src) {
    Vec tmp;
    PSMTXMultVec(mtx, (const Vec*)src, &tmp);
    ((Vec*)dst)->x = tmp.x;
    ((Vec*)dst)->y = tmp.y;
    ((Vec*)dst)->z = tmp.z;
}
extern "C" void* cfCam_getPlus9C(void* self) { return static_cast<char*>(self) + 156; }
// cfCam_padAbsent: remote-pad availability query; forwards the controller id to
// the pad-state check and returns whether it reported "not present" (== 0).
extern "C" bool cfCam_padAbsent(int controllerId) {
    return cfCam_testUnk04M(controllerId, 3) == 0;
}
// Retail cfCam_testPad100: tail-call the pad gate with mask 0x100.
extern "C" int cfCam_testPad100(void* self) { return cfCam_testUnk04M(reinterpret_cast<int>(self), 0x100); }
// cfCam_resetHist: reset the follow-cam slots - zero the +0x250 halfword, copy
// src into all 16 stride-12 vec3 slots at +0x70 (element base via
// cfCam_vec3AtIndex, which is only declared here so the loop keeps its bl), and
// set the +0x22C/+0x230 distances to 1.0.
extern "C" void cfCam_resetHist(cf::CfCamFollow* self, u8* src) {
    self->unk250 = 0;
    for (unsigned int i = 0; i < 16; i++) {
        copyVec3Words(cfCam_vec3AtIndex(self->unk70, i), src);
    }
    self->unk22C = 1.0f;
    self->unk230 = 1.0f;
}
// cfCam_initFollowS: init the follow-cam defaults (cfCam_resetHist), then fan the
// source vec3 out to the +0x40 / +0x4C / +0x58 slots. cfCam_resetHist itself is
// declared extern (no in-TU body) so MWCC keeps the bl instead of inlining.
extern "C" void cfCam_initFollowS(cf::CfCamFollow* self, ml::CVec3* src) {
    cfCam_resetHist(self, (u8*)src);
    copyVec3Words(&self->field_0x4C, src);
    copyVec3Words(&self->field_0x40, src);
    copyVec3Words(&self->field_0x58, src);
}
// cfCam_syncSelFlags: follow-cam flag sync from the Class_80296898 selection
// bytes. Bytes 0/1 toggle the 0x8/0x4 flags; byte 6 clears the 0x40000 flag
// and zeroes the +0x21C/+0x220 distances. When the 0x80663DE0 gate is clear,
// refresh the shared tables (cfCam_loadTuneTbl) and - if selection byte 5 differs
// from the 0x80661BA4 state - run the state routine with flag 1.
void cfCam_syncSelFlags(cf::CfCamFollow* self) {
    const u8* inst = reinterpret_cast<const u8*>(Class_80296898::getInstance());
    cfCam_setClear04(self, 8, inst[0] != 0);
    cfCam_setClear04(self, 4, inst[1] != 0);
    cfCam_setClear04(self, 0x40000, inst[6] == 0);
    if (inst[6] == 0) {
        self->unk21C = 0.0f;
        self->unk220 = 0.0f;
    }
    if (cfCamInitGate == 0) {
        cfCam_loadTuneTbl();
        cfCam_refreshBA8();
        if ((unsigned int)inst[5] != (unsigned int)cfCamVar_1) {
            cfCam_reloadDefaults(inst[5], 1);
        }
    }
}
// cfCam_syncCamFlags: follow-camera flag sync from the target object at `arg`.
// func_800BBC0C(arg) yields the object; when cfCam_loadUnkC4 reports a child,
// a battery of func_8006DC*/probe results is fanned into the 0x8 / 0x1 / 0x2
// / 0x4 / 0x80 / 0x40 / 0x200 / 0x20 / 0x8000 / 0x10000 flag bits. The
// +0x18C vec3 magnitude below lbl_eu_8066629C decays +0x238 (toward 0) or
// resets it to 5.0f; the +0x80000 flag tracks +0x238 > 0. The
// cfCam_getFloat4FC/DC84/DC8C probes decide the 0x40000 flag and the
// cfCam_getBit13_4EC probe feeds the 0x100000 bit.
extern "C" void cfCam_syncCamFlags(cf::CfCamFollow* self, void* arg) {
    // CfT_PlayRateGet is declared with its real float return in CfTFile.hpp.
    void* obj = func_800BBC0C(arg);
    int flag;
    int magFlag;
    void* x;
    void* a = MapFx_ResolveOwner(obj);
    if (a != 0) {
        flag = cfCam_queryVoxArts(static_cast<cf::CVoiceRec*>(a), 4);
    } else {
        flag = 0;
    }
    cfCam_setClear1D4(self, 0x10, flag);
    if (obj != 0 && cfCam_loadUnkC4(obj) != 0) {
        x = cfCam_loadUnkC4(obj);
        if (cfCam_getBit26_4EC(x) != 0) {
            if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 1) == 0) {
                self->unk224 = 1e+01f;
            }
        }
        cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x10000);
        cfCam_setClear1D4(self, 8, cfCam_getBit24_4EC(x));
        cfCam_setClear1D4(self, 1, cfCam_getBit26_4EC(x));
        cfCam_setClear1D4(self, 2, cfCam_testMask4EC(x, 0x40000));
        cfCam_setClear1D4(self, 4, cfCam_testMask4EC(x, 0x20000));
        cfCam_setClear1D4(self, 0x80, testAnimMoveBit(x));
        cfCam_setClear1D4(self, 0x40, cfCam_getBit1_4EC(x));
        cfCam_setClear1D4(self, 0x200, cfCam_getBit25_4EC(x));
        cfCam_setClear1D4(self, 0x20, cfCam_getBit23_4EC(x));
        cfCam_setClear1D4(self, 0x8000, cfCam_testMask4EC(x, 0x400000));
        cfCam_setClear1D4(self, 0x10000, cfCam_testMask4EC(x, 0x40000000));
        magFlag = cfCam_vecLength(&self->field_0x18C) < 0.01f;
        cfCam_setClear1D4(self, 0x100, magFlag);
        if (magFlag != 0) {
            self->unk238 -= CfT_PlayRateGet();
            if (self->unk238 <= 0.0f) {
                self->unk238 = 0.0f;
            }
        } else {
            self->unk238 = 5.0f;
        }
        cfCam_setClear1D4(self, 0x80000, self->unk238 > 0.0f);
        int f2 = 0;
        f32 c = cfCam_getFloat4FC(x);
        if (cfCam_absFloat(&c) > ml::epsilon) {
            f32 b = cfCam_getFloat4F8(x);
            if (cfCam_absFloat(&b) > ml::epsilon) {
                f2 = 1;
            }
        }
        int f3 = 0;
        if (f2 != 0) {
            f32 d8c = cfCam_getFloat508(x);
            if (cfCam_getFloat4F8(x) - d8c >= -0.6f) {
                f3 = 1;
            }
        }
        cfCam_setClear1D4(self, 0x40000, f3);
        cfCam_setClear1D4(self, 0x100000, cfCam_getBit13_4EC(x));
    }
}
// cfCam_queryVoxArts: query the +0x4 sub-object's slot-0x30 state word (owner view:
// CVoiceSub30/CVoiceRec in kyoshin/help/CHelp_Talk.hpp - same shape as
// CHelp_Talk::isTalkHelpReady) and feed it to the testActorStatus arts-state
// gate. noinline keeps the retail `bl cfCam_queryVoxArts` at call sites.
extern "C" int cfCam_queryVoxArts(cf::CVoiceRec* self, int flags) {
    u32 val = *self->field_04->vf30();
    return testActorStatus(self, &val, flags);
}
// func_8006DC* probe series: flag bits of the word at +0x4EC / floats at +0x4F8..+0x508.
extern "C" int cfCam_getBit26_4EC(void* self) { return (*reinterpret_cast<u32*>(reinterpret_cast<char*>(self) + 1260) >> 26) & 1; }
extern "C" int cfCam_getBit24_4EC(void* self) { return (*reinterpret_cast<u32*>(reinterpret_cast<char*>(self) + 1260) >> 24) & 1; }
// Retail cfCam_testMask4EC: boolean-test the +0x4EC flag word against a mask.
extern "C" int cfCam_testMask4EC(void* x, u32 mask) {
    return (*reinterpret_cast<u32*>(reinterpret_cast<char*>(x) + 1260) & mask) != 0 ? 1 : 0;
}
extern "C" int cfCam_getBit25_4EC(void* self) { return (*reinterpret_cast<u32*>(reinterpret_cast<char*>(self) + 1260) >> 25) & 1; }
extern "C" int cfCam_getBit23_4EC(void* self) { return (*reinterpret_cast<u32*>(reinterpret_cast<char*>(self) + 1260) >> 23) & 1; }
extern "C" f32 cfCam_getFloat4FC(void* self) { return *reinterpret_cast<f32*>(reinterpret_cast<char*>(self) + 1276); }
extern "C" f32 cfCam_getFloat4F8(void* self) { return *reinterpret_cast<f32*>(reinterpret_cast<char*>(self) + 1272); }
extern "C" f32 cfCam_getFloat508(void* self) { return *reinterpret_cast<f32*>(reinterpret_cast<char*>(self) + 1288); }
extern "C" int cfCam_getBit13_4EC(void* self) { return (*reinterpret_cast<u32*>(reinterpret_cast<char*>(self) + 1260) >> 13) & 1; }
// cfCam_artsGateClr: follow-target arts-state gate. Resolves the actor state via
// MapFx_ResolveOwner, requires the CfGameManager gate, and returns true only when
// NONE of the 3/4/1 state flags and ALL... i.e. the 8 flag probe reports clear.
extern "C" int cfCam_artsGateClr(void* obj) {
    cf::CVoiceRec* a = static_cast<cf::CVoiceRec*>(MapFx_ResolveOwner(obj));
    if (a == 0) {
        return 0;
    }
    if (cf::CfGameManager::isTimerActive() == 0) {
        return 0;
    }
    if (cfCam_queryVoxArts(a, 3) != 0) {
        return 0;
    }
    if (cfCam_queryVoxArts(a, 4) != 0) {
        return 0;
    }
    if (cfCam_queryVoxArts(a, 1) != 0) {
        return 0;
    }
    return cfCam_queryVoxArts(a, 8) == 0;
}
// cfCam_updateFollowCam: follow-cam per-frame update driver. Resolves the follow
// target handle (+0x164) into its manager block (base = target - 0x3E9C) when
// the gate probes pass, then runs the actor-param heading selection and
// refreshes the +0x1C8 camera vector toward the selected angle. Finally
// applies the 0x40-flag magnitude decay/clear and clears the 0x1000 flag.
void cfCam_updateFollowCam(cf::CfCamFollow* self, void* arg) {
    (void)arg;
    u8* base = 0;
    // Retail re-reads the +0x164 handle from memory at each probe.
    if (self->unk164 != 0) {
        if (cfCam_bit1At0x64(self->unk164) || cfCam_getBit2_64(self->unk164)) {
            // field re-read after the probes; gate keeps the raw pointer
                base = reinterpret_cast<u8*>(self->unk164);
            if (base != 0) {
                base -= 0x3E9C;
            }
        }
    }
    cfCam_setClear1D4(self, 0x20000000, 0);
    const u8* inst = reinterpret_cast<const u8*>(Class_80296898::getInstance());
    if (inst[7] != 0) {
        // game-manager probe via vtable slot 0x60; its result is the
        // follow-target handle fed to the arts-state gate
        if (cfCam_artsGateClr(self->cfCam_loadUnk164()) != 0 &&
            base != 0 &&
            testResInfoFlag(0x80000) == 0 &&
            cfCam_testUnk04M(reinterpret_cast<int>(self), 0x20000) == 0 &&
            Selector_GetInstance() != 0) {
            Selector_GetInstance();
int sel = findObjectById__Fi(cfCam_getInt90E4((int)Selector_GetInstance()));
            // angle lands in tmp2c.y (retail stores it at tmp+4)
            ml::CVec3 tmp2c;
            if (sel != 0) {
                int flag = 1;
                noopAnimVec3(&tmp2c);
                cfCam_zeroVec3(&tmp2c);
                void* actor = MapFx_ResolveOwner(reinterpret_cast<void*>(sel));
                if (actor != 0) {
                    switch (static_cast<cf::CActorParam*>(actor)->CActorParam::CActorParam_UnkVirtualFunc22()) {
                    case 3:
                        tmp2c.y = 0.25f;
                        flag = 0;
                        break;
                    case 4:
                    case 5:
                        tmp2c.y = 0.75f;
                        break;
                    case 6:
                        tmp2c.y = 1.0f;
                        break;
                    default:
                        flag = 0;
                        break;
                    }
                    if (cfCam_getBit27_64(static_cast<u8*>(actor) + 0x3E9C)) {
                        tmp2c.y += 0.5f;
                    }
                    cfCam_setClear1D4(self, 0x2000, flag);
                }
            }
            f32 sp8[3];
            f32 sp14[3];
            f32 sp20[3];
            subVec3f(sp8, &tmp2c.x,
                          &self->field_0x1C8.x);
            scaleVec3f(sp14, sp8, 0.3f);
            cfCam_psAddVec3(reinterpret_cast<nw4r::math::VEC3*>(sp20),
                          reinterpret_cast<const nw4r::math::VEC3*>(
                              &self->field_0x1C8),
                          reinterpret_cast<const nw4r::math::VEC3*>(sp14));
            copyVec3Words(&self->field_0x1C8, sp20);
        }
    }
    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x400000) == 0) {
        cfCam_psScaleVec(reinterpret_cast<nw4r::math::VEC3*>(&self->field_0x1C8), 0.8f);
        f32 lenSq = cfCam_vecLenSq(reinterpret_cast<nw4r::math::VEC3*>(&self->field_0x1C8));
        if (lenSq < 0.0001f) {
            cfCam_zeroVec3(&self->field_0x1C8);
        }
        cfCam_setClear1D4(self, 0x10000000, 0);
    }
}
// Bit 2 of the 0x64 flag word. (void* ABI to match CfCam.hpp's decl.)
extern "C" int cfCam_getBit2_64(void* obj) {
    const cf::CfObject* self = static_cast<const cf::CfObject*>(obj);
    return (self->unk64 >> 2) & 1;
}
int cfCam_getInt90E4(int self) { return *reinterpret_cast<int*>(self + 0x90E4); }
int cf::CActorParam::CActorParam_UnkVirtualFunc22() { return unk15E4; }
int cfCam_getBit27_64(void* self) { return (*reinterpret_cast<u32*>(reinterpret_cast<char*>(self) + 100) >> 27) & 1; }
extern "C" f32 cfCam_vecLenSq(const nw4r::math::VEC3* vector) {
    return nw4r::math::VEC3LenSq(vector);
}
// cfCam_updateHead: follow-camera heading/distance update. Two direction vectors
// are derived (arg2 - (self+0x28), arg2 - (self+0x10)); out1 gets the
// sin-dist product (atan2AnimFIdx of 8.0 * SinFIdx(cfCamTuneScratch0) with the
// distance float); out2 gets pi + yaw(tmp2) - or pi + yaw(tmp2) - yaw(tmp1)
// when flag == 0 - offset by cfCamTuneScratch1 and wrapped by wrapAnglePi.
extern "C" void cfCam_updateHead(void* self, const void* arg2, float* out1,
                   float* out2, int flag, float dist) {
    ml::CVec3 tmp1;
    ml::CVec3 tmp2;
    subVec3f(&tmp1.x, &((const ml::CVec3*)arg2)->x, &((cf::CfCamFollow*)self)->mEye.x);
    subVec3f(&tmp2.x, &((const ml::CVec3*)arg2)->x, &((cf::CfCamFollow*)self)->field_0x10.x);
    *out1 = atan2AnimFIdx(8.0f * sinAnimFIdx(cfCamTuneScratch0), dist);
    if (flag != 0) {
        *out2 = ml::pi + cfCam_yawFromVec((&tmp2));
    } else {
        f32 yaw1 = cfCam_yawFromVec((&tmp1));
        *out2 = ml::pi + (cfCam_yawFromVec((&tmp2)) - yaw1);
    }
    *out2 += cfCamTuneScratch1;
    *out2 = wrapAnglePi(*out2);
}
// cfCam_updateYaw: follow-camera heading update. Two direction vectors are
// derived (arg2 minus the +0x28 / +0x10 positions); out1 gets the +0x1F8
// distance; out2 gets pi plus the yaw of v1 (or pi + yaw(v1) - yaw(v2) when
// flag == 0), wrapped into [-pi, pi) by wrapAnglePi.
extern "C" void cfCam_updateYaw(void* self, const void* arg2, float* out1,
                   float* out2, int flag) {
    ml::CVec3 v2;
    ml::CVec3 v1;
    subVec3f(&v2.x, &((const ml::CVec3*)arg2)->x, &((cf::CfCamFollow*)self)->mEye.x);
    subVec3f(&v1.x, &((const ml::CVec3*)arg2)->x, &((cf::CfCamFollow*)self)->field_0x10.x);
    *out1 = ((cf::CfCamFollow*)self)->unk1F8;
    if (flag != 0) {
        *out2 = ml::pi + cfCam_yawFromVec((&v1));
    } else {
        *out2 = ml::pi + (cfCam_yawFromVec((&v1)) -
                                   cfCam_yawFromVec((&v2)));
    }
    *out2 = wrapAnglePi(*out2);
}
// cfCam_maintainFlg: follow-flag maintenance driven by the config singleton run
// byte (+7). While running: claims the 0x4000 flag when absent (clearing stale
// 0x800000 / 0x8000 bits and snapshotting +0x180/+0x23C into +0x1F8/+0x1FC on
// first entry), and syncs the 0x400000 bit against the 0x20000000 follow flag,
// storing the float arg into +0x1F0 while engaged. Returns whether the
// manager is running.
int cfCam_maintainFlg(cf::CfCamFollow* self, float val) {
    const unsigned char* inst =
        reinterpret_cast<const unsigned char*>(Class_80296898::getInstance());
    if (inst[7] != 0) {
        if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x4000) == 0) {
            cfCam_setClear04(self, 0x4000, 1);
            if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x800000) != 0) {
                cfCam_andcUnk04(self, 0x800000);
            }
            // result deliberately discarded in retail
            cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x200000);
            if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x8000) != 0) {
                cfCam_andcUnk04(self, 0x8000);
            }
            if (self->unk256 == 0) {
                self->unk1F8 = self->field_0x180.x;
                self->unk1FC = self->unk23C;
            }
            self->unk256 = 8;
        }
        if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x400000) == 0) {
            if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x20000000) != 0) {
                cfCam_setClear04(self, 0x400000, 1);
                self->unk1F0 = val;
                self->unk256 = 8;
            }
        } else if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x20000000) == 0) {
            cfCam_andcUnk04(self, 0x400000);
        }
    }
    return inst[7] != 0 ? 1 : 0;
}
// cfCam_copySavedState: copy a saved camera-state block (or id's object) into the
// active camera-state buffer. Gates on the manager and the active object,
// then fans the vec3 slots, the 9-word +0x114 block, the sub-object copies
// and the scalar tail across, finally setting the source's 0x200000 flag.
extern "C" void cfCam_copySavedState(int id) {
    u8* dst = reinterpret_cast<u8*>(id);
    if (id == 0) {
        dst = cfCamStateBackupBuffer;
    }
    CfCamEventManager* mgr = cfCam_getEventMgr();
    if (mgr == 0) {
        return;
    }
    u8* src = reinterpret_cast<u8*>(cfCam_getActiveObj(mgr));
    if (src == 0) {
        return;
    }
    copyVec3Words(dst + 0x00, src + 0x10);
    copyVec3Words(dst + 0x0C, src + 0x1C);
    copyVec3Words(dst + 0x18, src + 0x28);
    copyVec3Words(dst + 0x24, src + 0x34);
    copyVec3Words(dst + 0x30, src + 0x40);
    copyVec3Words(dst + 0x3C, src + 0x4C);
    copyVec3Words(dst + 0x48, src + 0x58);
    for (int i = 0; i < cfCam_histCount(src + 0x70); i++) {
        copyVec3Words(cfCam_vec3AtIndex(dst + 0x54, i), cfCam_vec3AtIndex(src + 0x70, i));
    }
    copyVec3Words(dst + 0x114, src + 0x168);
    copyVec3Words(dst + 0x120, src + 0x174);
    copyVec3Words(dst + 0x12C, src + 0x180);
    copyVec3Words(dst + 0x138, src + 0x18C);
    copyVec3Words(dst + 0x144, src + 0x198);
    copyVec3Words(dst + 0x150, src + 0x1A4);
    copyVec3Words(dst + 0x15C, src + 0x1B0);
    copyVec3Words(dst + 0x168, src + 0x1BC);
    copyVec3Words(dst + 0x174, src + 0x1C8);
    cfCam_copyWordA(dst + 0x180, src + 0x04);
    cfCam_copyWordB(dst + 0x184, src + 0x1D4);
    cfCam_copyHalf(dst + 0x188, src + 0x1D8);
    *reinterpret_cast<f32*>(dst + 0x18C) = *(const f32*)(src + 0x1DC);
    *reinterpret_cast<f32*>(dst + 0x190) = *(const f32*)(src + 0x1E0);
    *reinterpret_cast<f32*>(dst + 0x194) = *(const f32*)(src + 0x1E4);
    *reinterpret_cast<f32*>(dst + 0x198) = *(const f32*)(src + 0x1E8);
    *reinterpret_cast<f32*>(dst + 0x19C) = *(const f32*)(src + 0x1EC);
    *reinterpret_cast<f32*>(dst + 0x1A0) = *(const f32*)(src + 0x1F0);
    *reinterpret_cast<f32*>(dst + 0x1A4) = *(const f32*)(src + 0x1F4);
    *reinterpret_cast<f32*>(dst + 0x1A8) = *(const f32*)(src + 0x1F8);
    *reinterpret_cast<f32*>(dst + 0x1AC) = *(const f32*)(src + 0x1FC);
    *reinterpret_cast<f32*>(dst + 0x1B0) = *(const f32*)(src + 0x200);
    *reinterpret_cast<f32*>(dst + 0x1B4) = *(const f32*)(src + 0x204);
    *reinterpret_cast<f32*>(dst + 0x1B8) = *(const f32*)(src + 0x208);
    *reinterpret_cast<f32*>(dst + 0x1BC) = *(const f32*)(src + 0x20C);
    *reinterpret_cast<f32*>(dst + 0x1C0) = *(const f32*)(src + 0x210);
    *reinterpret_cast<u32*>(dst + 0x1C4) = *(const u32*)(src + 0x214);
    *reinterpret_cast<f32*>(dst + 0x1C8) = *(const f32*)(src + 0x218);
    *reinterpret_cast<f32*>(dst + 0x1CC) = *(const f32*)(src + 0x21C);
    *reinterpret_cast<f32*>(dst + 0x1D0) = *(const f32*)(src + 0x220);
    *reinterpret_cast<f32*>(dst + 0x1D4) = *(const f32*)(src + 0x224);
    *reinterpret_cast<f32*>(dst + 0x1D8) = *(const f32*)(src + 0x228);
    *reinterpret_cast<f32*>(dst + 0x1DC) = *(const f32*)(src + 0x22C);
    *reinterpret_cast<f32*>(dst + 0x1E0) = *(const f32*)(src + 0x230);
    *reinterpret_cast<f32*>(dst + 0x1E4) = *(const f32*)(src + 0x234);
    *reinterpret_cast<f32*>(dst + 0x1E8) = *(const f32*)(src + 0x238);
    *reinterpret_cast<f32*>(dst + 0x1EC) = *(const f32*)(src + 0x23C);
    *reinterpret_cast<f32*>(dst + 0x1F0) = *(const f32*)(src + 0x240);
    *reinterpret_cast<f32*>(dst + 0x1F4) = *(const f32*)(src + 0x244);
    *reinterpret_cast<f32*>(dst + 0x1F8) = *(const f32*)(src + 0x248);
    *reinterpret_cast<s16*>(dst + 0x1FC) = *(const s16*)(src + 0x250);
    *reinterpret_cast<u16*>(dst + 0x1FE) = *(const u16*)(src + 0x254);
    *reinterpret_cast<s16*>(dst + 0x200) = *(const s16*)(src + 0x256);
    *reinterpret_cast<s16*>(dst + 0x202) = *(const s16*)(src + 0x258);
    cfCam_setClear1D4(reinterpret_cast<cf::CfCamFollow*>(src), 0x200000, 1);
}
// More tiny accessors (retail thunks, second batch).
extern "C" CfCamEventManager* cfCam_getEventMgr() { return reinterpret_cast<CfCamEventManager*>(cfCamEventManagerPtr); }
// Retail cfCam_copyBlock16: copy a CCol4 (the scene fade colour).
// Retail cfCam_getActiveObj: tail-call the event-manager check with flag 0.
cf::CfObject* cfCam_getActiveObj(CfCamEventManager* mgr) {
    return reinterpret_cast<cf::CfObject*>(CamEvtFetchSlotPtr(mgr, 0));
}
void cfCam_copyWordA(void* dst, void* src) { *static_cast<u32*>(dst) = *static_cast<u32*>(src); }
int cfCam_histCount(void* self) { return 0x10; }
void cfCam_copyWordB(void* dst, void* src) { *static_cast<u32*>(dst) = *static_cast<u32*>(src); }
void cfCam_copyHalf(void* dst, void* src) { *static_cast<unsigned short*>(dst) = *static_cast<unsigned short*>(src); }
// cfCam_pushStateToActive: copy the follow-camera state from `self` (or the shared
// fallback buffer cfCamStateBackupBuffer when self == 0) into the active camera
// object. Gates: the camera manager must exist (cfCam_getEventMgr), the active
// object must come back non-null from cfCam_getActiveObj and carry the 0x20 flag.
// Copies the 16 stride-12 vec3 slots at +0x70, the +0x114..0x178 block, then
// the float/word/halfword tail through cfCam_copyWordA/C0/CC.
void cfCam_pushStateToActive(cf::CfCamFollow* self) {
    u8* src = reinterpret_cast<u8*>(self);
    if (self == 0) {
        src = cfCamStateBackupBuffer;
    }
    CfCamEventManager* mgr = cfCam_getEventMgr();
    if (mgr == 0) {
        return;
    }
    cf::CfCamFollow* dst = reinterpret_cast<cf::CfCamFollow*>(cfCam_getActiveObj(mgr));
    if (dst == 0) {
        return;
    }
    if (cfCam_maskUnk1D4(reinterpret_cast<int>(dst), 0x200000) == 0) {
        return;
    }
    copyVec3Words(&dst->field_0x10, src + 0x00);
    copyVec3Words(&dst->mTarget, src + 0x0C);
    copyVec3Words(&dst->mEye, src + 0x18);
    copyVec3Words(&dst->field_0x34, src + 0x24);
    copyVec3Words(&dst->field_0x40, src + 0x30);
    copyVec3Words(&dst->field_0x4C, src + 0x3C);
    copyVec3Words(&dst->field_0x58, src + 0x48);
    for (int i = 0; i < cfCam_histCount(src + 0x54); i++) {
        copyVec3Words(cfCam_vec3AtIndex(dst->unk70, i), cfCam_vec3AtIndex(src + 0x54, i));
    }
    copyVec3Words(&dst->mRotA, src + 0x114);
    copyVec3Words(&dst->mRotB, src + 0x120);
    copyVec3Words(&dst->field_0x180, src + 0x12C);
    copyVec3Words(&dst->field_0x18C, src + 0x138);
    copyVec3Words(&dst->field_0x198, src + 0x144);
    copyVec3Words(&dst->field_0x1A4, src + 0x150);
    copyVec3Words(&dst->field_0x1B0, src + 0x15C);
    copyVec3Words(&dst->field_0x1BC, src + 0x168);
    copyVec3Words(&dst->field_0x1C8, src + 0x174);
    cfCam_copyWordA(&dst->field_0x04, src + 0x180);
    cfCam_copyWordB(&dst->unk1D4, src + 0x184);
    cfCam_copyHalf(&dst->unk1D8, src + 0x188);
    dst->unk1DC = *(const f32*)(src + 0x18C);
    dst->unk1E0 = *(const f32*)(src + 0x190);
    dst->unk1E4 = *(const f32*)(src + 0x194);
    dst->unk1E8 = *(const f32*)(src + 0x198);
    dst->unk1EC = *(const f32*)(src + 0x19C);
    dst->unk1F0 = *(const f32*)(src + 0x1A0);
    dst->unk1F4 = *(const f32*)(src + 0x1A4);
    dst->unk1F8 = *(const f32*)(src + 0x1A8);
    dst->unk1FC = *(const f32*)(src + 0x1AC);
    dst->unk200 = *(const f32*)(src + 0x1B0);
    dst->unk204 = *(const f32*)(src + 0x1B4);
    dst->unk208 = *(const f32*)(src + 0x1B8);
    dst->unk20C = *(const f32*)(src + 0x1BC);
    dst->unk210 = *(const f32*)(src + 0x1C0);
    dst->unk214 = *(const u32*)(src + 0x1C4);
    dst->unk218 = *(const f32*)(src + 0x1C8);
    dst->unk21C = *(const f32*)(src + 0x1CC);
    dst->unk220 = *(const f32*)(src + 0x1D0);
    dst->unk224 = *(const f32*)(src + 0x1D4);
    dst->unk228 = *(const f32*)(src + 0x1D8);
    dst->unk22C = *(const f32*)(src + 0x1DC);
    dst->unk230 = *(const f32*)(src + 0x1E0);
    dst->unk234 = *(const f32*)(src + 0x1E4);
    dst->unk238 = *(const f32*)(src + 0x1E8);
    dst->unk23C = *(const f32*)(src + 0x1EC);
    dst->unk240 = *(const f32*)(src + 0x1F0);
    dst->unk244 = *(const f32*)(src + 0x1F4);
    dst->unk248 = *(const f32*)(src + 0x1F8);
    dst->unk250 = *(const s16*)(src + 0x1FC);
    dst->unk254 = *(const u16*)(src + 0x1FE);
    dst->unk256 = *(const s16*)(src + 0x200);
    dst->unk258 = *(const s16*)(src + 0x202);
    cfCam_andcUnk1D4(dst, 0x200000);
}
// frameDriver: follow-camera per-frame driver. Early-outs when the 0x400
// pad gate is set (refreshing the +0x1e0 blend), handles the D80-flag snap
// path, then runs the full update chain: flag sync, talk-source resolve,
// history/position blend (cfCam_blendCamHistory), target selection, heading updates
// and the shared-global mirror block.
extern "C" void frameDriver(cf::CfCamFollow* self, float argF) {
    // Locals in retail frame-slot order.
    f32 out8;                 // 0x08 cfCam_selectDistance outB
    f32 outC;                 // 0x0c cfCam_selectDistance outA
    f32 out10;                // 0x10 cfCam_updateHead/E0C8 out2
    f32 out14;                // 0x14 cfCam_updateHead/E0C8 out1
    f32 out18;                // 0x18 cfCam_selectCamTarget out2
    f32 out1C;                // 0x1c cfCam_selectCamTarget out1
    nw4r::math::VEC3 stack20; // 0x20
    ml::CVec3 stack2C;        // 0x2c
    ml::CVec3 stack38;        // 0x38
    f32 stack44[3];           // 0x44
    nw4r::math::VEC3 stack50; // 0x50 (early-out path)
    ml::CVec3 stack5C;        // 0x5c
    f32 stack68[3];           // 0x68
    ml::CVec3 stack74;        // 0x74
    ml::CVec3 stack80;        // 0x80

    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x400000) != 0) {
        if (CamEvtBusyChk() == 0) {
            cfCam_nopVirtFloat(self, self->unk1E0);
        }
        return;
    }
    // Note: retail compares the incoming float (f1) against 0.0 AFTER the two
    // gate calls without spilling it - keep this operand order when iterating.
    if (CfRes_getD80Flag() != 0 && Scn_GetFrameDelta(gmScene) != 0 && argF == 0.0f) {
        // Snap: blend straight from the +0x40 vector into the +0x34 slot.
        cfCam_psAddVec3(&stack50, reinterpret_cast<nw4r::math::VEC3*>(&self->field_0x40),
                      reinterpret_cast<nw4r::math::VEC3*>(&self->field_0x1C8));
        cfCam_applyRelPos(self, &self->field_0x34, &stack50, 1, cfCamVar_40p0f,
                      0.0f);
        return;
    }
    if (cfCam_getE28Bit24() != 0) {
        return;
    }
    cfCam_andcUnk1D4(self, 0x800);
    cfCam_syncSelFlags(self);
    cfCam_nopC1C8(self);
    if (self->unk164 != 0 && cfCam_bit1At0x64(self->unk164) == 0) {
        cfCam_getBit2_64(self->unk164);
    }

    noopAnimVec3(&stack80);
    cfCam_getFollowSrc(&stack74, self);
    // Both subtractions use the same operands (retail recomputes them).
    subVec3f(stack68, reinterpret_cast<const f32*>(&stack74.x),
                  &self->field_0x58.x);
    f32 f31 = self->unk22C;
    subVec3f(stack44, reinterpret_cast<const f32*>(&stack74.x),
                  &self->field_0x58.x);
    copyVec3Words(&self->field_0x18C, stack44);
    if (!self->field_0x18C.isErr()) {
        cfCam_zeroVec3(&self->field_0x18C);
    }

    void* talkSrc = func_800BBC0C(self->unk164);
    cfCam_syncCamFlags(self, talkSrc);
    int selFlag = 0;
    if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x10) != 0) {
        selFlag = stack68[2] < -0.17f;
    }
    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x800) != 0) {
        cfCam_updateFrame(self);
        return;
    }
    if (talkSrc != 0 && cfCam_loadUnkC4(talkSrc) != 0) {
        talkSrc = cfCam_loadUnkC4(talkSrc);
        if (testAnimMoveBit(talkSrc) != 0) {
            f31 = cfCam_absFloat((const f32*)(reinterpret_cast<u8*>(cfCam_getPlus3D8(talkSrc)) + 4));
        } else {
            f31 = self->unk22C;
        }
    }

    cfCam_blendCamHistory(self, f31, &stack80, &stack74,
                  cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x10));
    cfCam_selectCamTarget(self, &stack80, &out1C, &out18);
    self->unk244 = self->unk23C + self->unk240;
    cfCam_buildOffset(&stack38, self, &stack80,
                  &self->field_0x180.x, self->unk244);
    copyVec3Words(&self->mEye, &stack38);
    cfCam_syncFollowSnapshot(self, &stack80, &stack74);
    cfCam_updateFollowCam(self, &stack80);

    // GameManager probe through the main vtable slot 0x60 decides which of
    // the two update routes runs this frame.
    void* gmRet = self->cfCam_loadUnk164();
    int route = 0;
    if (cfCam_artsGateClr(gmRet) != 0 || cfCam_testUnk04M(reinterpret_cast<int>(self), 0x10) != 0 ||
        cfCam_testUnk04M(reinterpret_cast<int>(self), 0x400000) != 0 ||
        cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x20000000) != 0) {
        route = 1;
    }
    if (route == 0) {
        // Route A: zoom/aim reset driven by the game-manager state.
        int doReset = 1;
        if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x404000) != 0) {
            if (cfCam_artsGateClr(self->cfCam_loadUnk164()) != 0) {
                doReset = 0;
            }
        }
        if (doReset != 0) {
            if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x404000) == 0) {
                if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x800000) == 0 &&
                    cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x200000) != 0) {
                    cfCam_andcUnk1D4(self, 0x200000);
                }
                cfCam_setClear04(self, 0x800000, 1);
            }
            cfCam_andcUnk04(self, 0x404000);
        }
    } else {
        // Route B: stick-driven heading via DFE0/E0C8.
        if (cfCam_getBit9_04(self) == 0) {
            if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x2000) != 0) {
                cfCam_updateHead(self, &stack80, &out14, &out10, 0, self->unk23C);
            } else {
                cfCam_updateYaw(self, &stack80, &out14, &out10, 0);
            }
            cfCam_maintainFlg(self, out14);
            if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x10) != 0) {
                self->unk1F4 = out10;
            }
        }
    }

    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x10) == 0) {
        self->unk1F4 = 0.0f;
    }
    cfCam_advanceFollowCam(self, &stack80);
    cfCam_nop2194(self, &stack80);
    cf::CfGameManager::isGlobalCamFlagSet(0x200);
    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x1000000) != 0) {
        cfCam_isClassicPad(self, 0.0f);
        if (camPadLngHld11(self) != 0 &&
            cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x20) == 0) {
            // Decay +0x21c to zero while ramping +0x180, then clamp +0x180
            // into the range reported by cfCam_selectDistance.
            f32 scaled = scaleByGlobal(self->unk21C);
            self->unk21C = 0.0f;
            self->field_0x180.x = self->field_0x180.x + scaled;
            cfCam_selectDistance(self, &outC, &out8);
            f32 v = self->field_0x180.x;
            if (v >= outC) {
                if (v > out8) {
                    v = out8;
                }
            } else {
                v = outC;
            }
            self->field_0x180.x = v;
        }
    }
    cfCam_updateCamHeading(self, reinterpret_cast<const nw4r::math::VEC3*>(&stack80), out1C);
    cfCam_decayCamHeading(self, &stack80, out18);
    cfCam_rampFollowY(self, selFlag);

    copyVec3f(&stack5C, &self->mEye);
    cfCam_psAddVec3(reinterpret_cast<nw4r::math::VEC3*>(&stack2C.x),
                  reinterpret_cast<const nw4r::math::VEC3*>(&stack74.x),
                  reinterpret_cast<nw4r::math::VEC3*>(&self->field_0x1C8));
    cfCam_nop07C0(self, &stack5C, &stack2C);
    cfCam_psAddVec3(&stack20, reinterpret_cast<const nw4r::math::VEC3*>(&stack80.x),
                  reinterpret_cast<nw4r::math::VEC3*>(&self->field_0x1C8));
    cfCam_applyRelPos(self, &self->field_0x34, reinterpret_cast<void*>(&stack20), 1,
                  cfCamVar_40p0f, 0.0f);
    self->unk1E0 = cfCamVar_40p0f;
    cfCam_copyBlock48(reinterpret_cast<CfCamWordBlock48*>(self->unk130),
                  reinterpret_cast<CfCamWordBlock48*>(cfCam_getPlus9C(self->unk160)));
    copyVec3Words(&self->field_0x40, &stack80);
    copyVec3Words(&self->field_0x58, &stack74);

    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x404000) == 0) {
        // Mirror state into the shared globals for other cameras.
        f32 sel;
        if (self->unk256 == 0) {
            sel = self->unk1F8;
        } else {
            sel = self->field_0x180.x;
        }
        float* shared = cfCamFollowRelativePos;
        shared[0] = sel;
        cfCamFollowDistance = self->unk23C;
        shared[1] = self->field_0x180.y;
    }

    // Advance the history ring counter (saturating at 15, negative wraps to
    // 15) and store the blended position into the new slot.
    self->unk250 = self->unk250 + 1;
    int cnt;
    if (self->unk250 < 0) {
        cnt = 15;
    } else {
        int raw = self->unk250;
        cnt = (raw > 15) ? 15 : raw;
    }
    self->unk250 = cnt;
    u8* hist = cfCam_vec3AtIndex(self->unk70, cnt);
    copyVec3Words(hist, &stack74);
    self->unk22C = f31;
}
int cfCam_getE28Bit24() { return (gmPauseFlags >> 24) & 1; }
extern "C" void* cfCam_getPlus3D8(void* self) { return static_cast<char*>(self) + 984; }
extern "C" int cfCam_getBit9_04(void* self) { return (*reinterpret_cast<u32*>(reinterpret_cast<char*>(self) + 4) >> 9) & 1; }

// CfGameManager::isGlobalCamFlagSet: flag-bit probe.  Retail codegen is the branchless idiom
// r0 = flag; r3 = r0 & mask; r3 = -r3; r0 = r0 | r3; return r0 & 1.
bool cf::CfGameManager::isGlobalCamFlagSet(int mask) {
    unsigned int flag = gmGameFlags;
    unsigned int x = flag & (unsigned int)mask;
    return ((((unsigned int)-(int)x | x) >> 31) & 1) != 0;
}


// cfCam_copyBlock48: whole-block copy of the 48-byte (12-word) camera data block.
extern "C" void cfCam_copyBlock48(void* dst, const void* src) {
    *(CfCamWordBlock48*)dst = *(const CfCamWordBlock48*)src;
}
// cfCam_blendCamHistory: follow-camera per-frame position update. Blends the camera
// position (+0x4c vec) toward the target using the averaged history samples at
// +0x70, with per-axis smoothing gains derived from the +0x18c vector
// magnitude and the smoothed heading distance at +0x230.
void cfCam_blendCamHistory(cf::CfCamFollow* self, float argF, ml::CVec3* outPos,
                   ml::CVec3* target, int flag) {
    // Derived vec3 addresses (+0x4c / +0x34 / +0x58) are re-materialized at
    // each use - retail never keeps them in registers.

    // Locals declared in retail frame-slot order: address-taken scalars at
    // +0x08/+0x0c, then the 12-byte work arrays ascending to +0x64.
    f32 delta;   // 0x08 dot difference (address taken by cfCam_absFloat)
    f32 d;       // 0x0c heading-distance delta (address taken)
    f32 diff10[3]; // 0x10 target - vec58 diff
    f32 work[3];   // 0x1c blended-position scratch
    ml::CVec3 sum; // 0x28 history accumulator
    f32 dirC[3];   // 0x34 normalized cam-fwd vs history direction
    f32 histV[3];  // 0x40 history sample copy
    f32 dirB[3];   // 0x4c target direction
    f32 dirA[3];   // 0x58 camera direction
    f32 diff64[3]; // 0x64 target - campos diff (later holds x/z averages)

    // diff between target and the +0x58 vector, stored into +0x18c.
    subVec3f(diff10, reinterpret_cast<const f32*>(target), &self->field_0x58.x);
    copyVec3Words(&self->field_0x18C, diff10);
    if (!self->field_0x18C.isErr()) {
        cfCam_zeroVec3(&self->field_0x18C);
    }

    u32 mode = self->field_0x08;
    if (mode == 0 || (mode == 1 && cfCamVar_4 == 0)) {
        // Snap: copy the target out and straight into the camera position.
        copyVec3Words(&self->field_0x4C, copyVec3Words(outPos, target));
        cfCam_resetHist(self, (u8*)target);
        return;
    }
    if (mode != 1) {
        return;
    }

    subVec3f(diff64, reinterpret_cast<const f32*>(target), &self->field_0x4C.x);
    if (cfCam_vecLenSq(reinterpret_cast<nw4r::math::VEC3*>(diff64)) <
            cfCamVar_20p0f_alt2 * cfCamVar_20p0f_alt2 && flag == 0) {
        // Close enough with no flag: snap and reset the history ring.
        copyVec3Words(&self->field_0x4C, target);
        cfCam_resetHist(self, (u8*)target);
    } else {
        // Remote-pad active or gate set -> ramp the step counter up, else decay it.
        if (cfCam_padAbsent(reinterpret_cast<int>(self)) || cfCam_testPad100(self) ||
            cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x10)) {
            if ((int)self->unk214 < (int)cfCamVar_30p0f) {
                self->unk214 = self->unk214 + 1;
            }
        } else {
            if ((int)self->unk214 > 0) {
                self->unk214 = self->unk214 - 1;
            }
        }
        // (retail recomputes the counter and the cap constant at every use)

        f32 scaleDist = 1.0f; // 1.0f
        if (cfCamVar_1_alt2 != 0 && cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x80)) {
            // Horizontal aim check: compare the normalized camera->target
            // direction against both the camera forward (+0x34) and the last
            // history sample; when they diverge past the threshold, flatten
            // the whole history ring onto the target x/z.
            subVec3f(dirA, &self->field_0x4C.x, &self->field_0x34.x);
            subVec3f(dirB, reinterpret_cast<const f32*>(target), &self->field_0x34.x);
            dirA[1] = 0.0f;
            dirB[1] = 0.0f;
            VecMath_NormalizeInPlace(reinterpret_cast<ml::CVec3*>(dirA));
            VecMath_NormalizeInPlace(reinterpret_cast<ml::CVec3*>(dirB));
            f32* hist = reinterpret_cast<f32*>(
                cfCam_vec3AtIndex(self->unk70, self->unk250));
            copyVec3f(reinterpret_cast<ml::CVec3*>(histV),
                          reinterpret_cast<const ml::CVec3*>(hist));
            subVec3f(dirC, histV, &self->field_0x34.x);
            dirC[1] = 0.0f;
            VecMath_NormalizeInPlace(reinterpret_cast<ml::CVec3*>(dirC));
            f32 dotA = dotVec3f(dirA, dirB);
            f32 dotB = dotVec3f(dirA, dirC);
            delta = dotA - dotB;
            if (dotA > dotB && cfCam_absFloat(&delta) < 0.0001f) {
                for (unsigned int i = 0; i < 16; i++) {
                    f32 vx = target->x;
                    f32 vz = target->z;
                    f32* slotA = reinterpret_cast<f32*>(cfCam_vec3AtIndex(self->unk70, i));
                    slotA[0] = vx;
                    f32* slotB = reinterpret_cast<f32*>(cfCam_vec3AtIndex(self->unk70, i));
                    slotB[2] = vz;
                }
            }
        }

        // Average the newest `count` history samples around the current
        // camera position to get a blended follow offset.
        int count;
        if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x40)) {
            count = 2;
        } else {
            count = cfCamVar_4;
        }
        f32 mag18c = cfCam_vecLenSq(reinterpret_cast<nw4r::math::VEC3*>(&self->field_0x18C));
        noopAnimVec3(&sum);
        sum.x = target->x - self->field_0x4C.x;
        sum.y = 0.0f;
        sum.z = target->z - self->field_0x4C.z;
        for (int i = 0; i < count; i++) {
            int idx = self->unk250 - i;
            if (idx < 0) {
                idx += 16;
            }
            f32* slotA = reinterpret_cast<f32*>(cfCam_vec3AtIndex(self->unk70, idx));
            sum.x += slotA[0] - self->field_0x4C.x;
            f32* slotB = reinterpret_cast<f32*>(cfCam_vec3AtIndex(self->unk70, idx));
            sum.z += slotB[2] - self->field_0x4C.z;
        }
        float inv = 1.0f / (count + 1);
        // Averages overwrite the x/z slots of diff64 (y keeps target-cam).
        diff64[0] = sum.x * inv;
        diff64[2] = sum.z * inv;

        if (self->unk164 != 0 && mag18c < 0.001f && flag == 0) {
            scaleDist = scaleDist * cfCamVar_0p25f_alt2;
        } else {
            // Smoothly approach the requested heading-distance in +0x230.
            d = argF - self->unk230;
            if (cfCam_absFloat(&d) < 0.95f) {
                self->unk230 = 0.1f * d + self->unk230;
            } else {
                self->unk230 = 0.2f * d + self->unk230;
            }
            f32 gain = cfCamVar_0p3f_alt3;
            if (mag18c > 0.5f) {
                gain = 0.6f * (mag18c - 0.5f) + gain;
                if (gain > 1.0f) {
                    gain = 1.0f;
                }
            }
            scaleDist *= gain;
        }

        // Final blend weight: max of scaleDist and the floor constant,
        // overridden by flag probes on this camera.
        f32 w = 0.7f;
        if (scaleDist >= 0.7f) {
            w = scaleDist;
        }
        if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x800)) {
            w = 0.7f;
        }
        if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 8)) {
            w = 1.0f;
        }

        if ((int)self->unk214 > 0 && (int)self->unk214 < (int)cfCamVar_30p0f) {
            // Transition window: lerp from the raw target toward the blended
            // position over the remaining step count.
            float t = (float)((int)cfCamVar_30p0f - (int)self->unk214) / cfCamVar_30p0f;
            noopAnimVec3(work);
            work[0] = diff64[0] * scaleDist + self->field_0x4C.x;
            work[2] = diff64[2] * scaleDist + self->field_0x4C.z;
            work[1] = diff64[1] * w + self->field_0x4C.y;
            self->field_0x4C.x = target->x * (1.0f - t) + work[0] * t;
            self->field_0x4C.z = target->z * (1.0f - t) + work[2] * t;
            self->field_0x4C.y = diff64[1] * w + self->field_0x4C.y;
        } else if (cfCam_padAbsent(reinterpret_cast<int>(self)) || cfCam_testPad100(self) ||
                   cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x10)) {
            // Remote pad active: track the target directly on x/z.
            self->field_0x4C.x = target->x;
            self->field_0x4C.z = target->z;
            self->field_0x4C.y = diff64[1] * w + self->field_0x4C.y;
        } else {
            self->field_0x4C.x = diff64[0] * scaleDist + self->field_0x4C.x;
            self->field_0x4C.z = diff64[2] * scaleDist + self->field_0x4C.z;
            self->field_0x4C.y = diff64[1] * w + self->field_0x4C.y;
        }
    }

    // Hand the updated camera position back to the caller.
    copyVec3Words(outPos, &self->field_0x4C);
}
// cfCam_selectCamTarget: follow-camera per-frame target/heading selection. Zeroes the
// two output floats, then (unless both the 0x20000 flag probe and the
// CamEvtIsIntro gate reject) runs the +0x70 vtable sub-object path: clears
// the 0x10000 flag, reads the remote-pad availability (its result becomes the
// return value), and - when the cfCam_testPad100 gate is clear - picks out1 from
// the 0x1/0x4 flag + camera-register matrix (scaled by |sub+0x68| on a classic
// pad) and out2 from the 0x2/0x8 flag + move-register matrix (scaled by
// |sub+0x6C|). The flag-word OR of CfRes_getE24Bit22/cfCam_testGlobalE24/
// cfCam_getE28Bit24 drives a delayed reset path (0x254 countdown, isSceneActive /
// cfCam_tuneZoomDist) and finally zeroes both outputs when set.
int cfCam_selectCamTarget(cf::CfCamFollow* self, void* arg, float* out1, float* out2) {
    *out1 = 0.0f;
    *out2 = 0.0f;
    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x20000) == 0 &&
        CamEvtIsIntro() == 0) {
        return 0;
    }
    void* sub = self->cfCam_getActivePad();
    cfCam_andcUnk04(self, 0x10000);
    int result = 0;
    if (*(reinterpret_cast<const u8*>(sub) + 0xED) != 0) {
        result = cfCam_padAbsent(reinterpret_cast<int>(self));
        if (result != 0) {
            cfCam_setClear04(self, 0x10000, 1);
        } else {
            cfCam_andcUnk04(self, 0x10000);
        }
        if (cfCam_testPad100(self) == 0) {
            if (cfCam_testUnk04M(reinterpret_cast<int>(self), 1) == 0) {
                if (camPadIsHeld1(self) != 0) {
                    *out1 = cfCam_testUnk04M(reinterpret_cast<int>(self), 4) != 0
                                ? -1.0f
                                : 1.0f;
                } else if (camPadIsHeld0(self) != 0) {
                    *out1 = cfCam_testUnk04M(reinterpret_cast<int>(self), 4) != 0
                                ? 1.0f
                                : -1.0f;
                }
                if (cfCam_isClassicPad(self, 0.0f) != 0) {
                    *out1 *= cfCam_absFloat((const f32*)(reinterpret_cast<u8*>(sub) + 0x68));
                }
            }
            if (cfCam_testUnk04M(reinterpret_cast<int>(self), 2) == 0) {
                if (camPadIsHeld2(self) != 0) {
                    *out2 = cfCam_testUnk04M(reinterpret_cast<int>(self), 8) != 0
                                ? 1.0f
                                : -1.0f;
                } else if (camPadIsHeld3(self) != 0) {
                    *out2 = cfCam_testUnk04M(reinterpret_cast<int>(self), 8) != 0
                                ? -1.0f
                                : 1.0f;
                }
                if (cfCam_isClassicPad(self, 0.0f) != 0) {
                    *out2 *= cfCam_absFloat((const f32*)(reinterpret_cast<u8*>(sub) + 0x6C));
                }
            }
        }
    }
    int flags = CfRes_getE24Bit22() | (int)cfCam_testGlobalE24() |
                (int)cfCam_getE28Bit24();
    int uiBusy = 1;
    if (battleCommuIsActive() == 0 && GetZealObjPtr() == 0) {
        uiBusy = 0;
    }
    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x400) == 0 && flags == 0 &&
        uiBusy == 0) {
        if (camPadPress12(self) != 0 && cfCam_getBit9_04(self) == 0 &&
            cfCam_testUnk04M(reinterpret_cast<int>(self), 0x800) == 0) {
            self->unk254 = 15;
            self->unk248 = 0.0f;
            cfCam_setClear04(self, 0x8000, 1);
            self->cfCam_loadUnk164();
            int dca0 = cfCam_artsGateClr(arg);
            if (dca0 != 0) {
                if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x10) == 0) {
                    cfCam_setClear04(self, 0x10, 1);
                }
            }
            cfCam_frameUpdate(self, arg, 1, 1, 1, 1, 0);
            if (dca0 != 0 &&
                cfCam_testUnk04M(reinterpret_cast<int>(self), 0x10) != 0) {
                cfCam_andcUnk04(self, 0x10);
            }
        }
    }
    int flags2 = CfRes_getE24Bit22() | (int)cf::CfGameManager::isGlobalCamFlagSet(0xABA40000) |
                 (int)cfCam_getE28Bit24();
    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0xC10) == 0 && uiBusy == 0) {
        if (self->unk254 != 0) {
            self->unk254 -= 1;
        } else if (flags2 == 0) {
            if (cf::CfGameManager::isSceneActive() == 0) {
                cfCam_tuneZoomDist(self);
            }
        }
    }
    if (flags2 != 0) {
        *out2 = 0.0f;
        *out1 = 0.0f;
    }
    return result;
}
// cfCam_testGlobalE24: flag-bit probe on gmGameFlags with a fixed mask.
// Branchless idiom: r0 = flag; r3 = r0 & mask; r3 = -r3; r0 = r0 | r3; return r0 & 1.
extern "C" bool cfCam_testGlobalE24() {
    unsigned int flag = gmGameFlags;
    unsigned int x = flag & 0xAFA40000u;
    return ((((unsigned int)-(int)x | x) >> 31) & 1) != 0;
}
// cfCam_syncFollowSnapshot: follow-cam state snapshot/restore driver. With the 0x40
// flag: claim 0x20, clear 0x40, chain-copy the position vec3 slots from
// srcPos through +0x58/+0x64/+0x4C/+0x40 into arg, then feed the source's
// scale and the shared vec3 into the slot-0x18 virtual. The 0x2000 path
// clears the follow state; the 0x30000020 path re-runs the pad-action selection.
void cfCam_syncFollowSnapshot(cf::CfCamFollow* self, void* arg, void* srcPos) {
    int bit1000;
    int bit2000;
    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x40) != 0 &&
        self->unk164 != 0) {
        cfCam_setClear04(self, 0x20, 1);
        cfCam_andcUnk04(self, 0x40);
        void* p = copyVec3Words(&self->field_0x58, srcPos);
        p = copyVec3Words(&self->field_0x64, p);
        p = copyVec3Words(&self->field_0x4C, p);
        p = copyVec3Words(&self->field_0x40, p);
        copyVec3Words(arg, p);
        f32 scale = self->unk164->CfObject_getMoveHeadAngle();
        nw4r::math::VEC3 v;
        writeVec3f(&v, cfCamFollowRelativePos[0], scale, 0.0f);
        self->cfCam_updFollowPos(&v, cfCamVar_8p0f);
    }
    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x2000) != 0) {
        cfCam_setClear04(self, 0x20, 1);
        cfCam_andcUnk04(self, 0x2000);
        self->unk252 = 0;
    }
    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x20) != 0 &&
        cfCam_testUnk04M(reinterpret_cast<int>(self), 0x404000) == 0 &&
        (s16)self->unk256 > 0) {
        cfCam_andcUnk04(self, 0x20);
    }
    // 0x30000020 = follow-reset mask. Held in a local so MWCC hoists the
    // 0x30000000 high half into a register across both probes (retail
    // lis/addi pair) instead of rematerializing per use.
    int resetMask = 0x30000020;
    if (cfCam_testUnk04M(reinterpret_cast<int>(self), resetMask) != 0) {
        bit1000 = cfCam_testUnk04M(reinterpret_cast<int>(self), 0x10000000);
        bit2000 = cfCam_testUnk04M(reinterpret_cast<int>(self), 0x20000000);
        cfCam_andcUnk04(self, resetMask);
        self->unk248 = 0.0f;
        if (cfCam_getBit9_04(self) == 0 &&
            cfCam_testUnk04M(reinterpret_cast<int>(self), 0x800) == 0) {
            if (bit1000 != 0) {
                cfCam_frameUpdate(self, arg, 1, 1, 1, 1, 0);
            } else if (bit2000 != 0) {
                cfCam_frameUpdate(self, arg, 1, 0, 0, 0, 0);
            } else {
                cfCam_frameUpdate(self, arg, 0, 0, 0, 1, 0);
            }
        }
    }
}
// cfCam_clampHeading: clamp a heading angle toward the follow-cam's current facing.
// When the 0x400 flag is set and the +0x164 source object exists, the source's
// vtable slot 0xCC facing is wrapped into [-pi, pi) (wrapAnglePi); the
// +/-span window around it (span = lbl_eu_8066635C * pi/2 / lbl_eu_80666324)
// is snapped by ml::tau steps and finally clamped into [lo, hi].
// Constants are inlined (not named locals) so MWCC picks retail's FPR set.
// Returns whether the clamp changed *angle.
int cfCam_clampHeading(cf::CfCamFollow* self, float* angle) {
    int result = 0;
    if (cfCam_maskUnk1D4((int)self, 0x400) != 0 && self->unk164 != 0) {
        f32 w = wrapAnglePi(ml::pi +
                              self->unk164->CfObject_getMoveHeadAngle());
        f32 lo = w - 65.0f * ml::halfpi / 90.0f;
        f32 hi = w + 65.0f * ml::halfpi / 90.0f;
        if (*angle < lo - ml::halfpi) {
            *angle += ml::tau;
        } else if (*angle > hi + ml::halfpi) {
            *angle -= ml::tau;
        }
        if (*angle > hi) {
            *angle = hi;
            result = 1;
        } else if (*angle < lo) {
            *angle = lo;
            result = 1;
        }
    }
    return result;
}
// cfCam_updateCamHeading: follow-camera heading update from a stick input value.
// Nonzero input ramps unk1E4 by input*scale (clamped to +/-|input| when the
// classic-pad gate is set); zero input decays unk1E4 toward 0. When either
// decay float is still live, rotates the +0x28/+0x30 camera position around
// the target by the blended heading angle.
void cfCam_updateCamHeading(cf::CfCamFollow* self, const nw4r::math::VEC3* arg,
                   float input) {
    f32 lim;
    if (input != 0.0f) {
        f32 scale;
        if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x100) != 0) {
            scale = 1.3f * cfCamVar_0p3f;
        } else {
            scale = cfCamVar_0p3f;
        }
        // assigned here (not before the branch) so MWCC keeps the load inside
        // the branch like retail instead of hoisting it to the prologue
        // read input through its address so MWCC spills it to its stack slot
        lim = 1.0f;
        self->unk1E4 = input * scale + self->unk1E4;
        if (cfCam_isClassicPad(self, input)) {
            lim = cfCam_absFloat(&input);
        }
        // clamp unk1E4 into [-lim, lim]
        if (self->unk1E4 < -lim) {
            self->unk1E4 = -lim;
        } else if (self->unk1E4 > lim) {
            self->unk1E4 = lim;
        }
    } else {
        self->unk1E4 *= cfCamVar_0p65f;
        f32 mag = cfCam_absFloat(&self->unk1E4);
        if (mag <= ml::epsilon) {
            self->unk1E4 = 0.0f;
        }
    }
    if (cfCam_absFloat(&self->unk1F4) > ml::epsilon ||
        cfCam_absFloat(&self->unk1E4) > ml::epsilon) {
        f32 l10[3];
        subVec3f(l10, &self->mEye.x,
                      reinterpret_cast<const f32*>(arg));
        f32 mag0 = self->unk244;
        f32 camY = self->field_0x180.x;
        f32 yaw = cfCam_yawFromVec((const ml::CVec3*)l10);
        f32 angle = yaw;
        if (cfCam_absFloat(&self->unk1F4) > ml::epsilon) {
            f32 step = 0.2f * self->unk1F4;
            // limit is the scaled constant; step is clamped to +/-limit
            f32 limit = scaleByGlobal(cfCamVar_24p0f);
            if (self->unk1F4 >= 0.0f) {
                if (step > limit) {
                    step = limit;
                }
            } else {
                if (step < -limit) {
                    step = -limit;
                }
            }
            angle = yaw + step;
            self->unk1F4 -= step;
        } else {
            angle = self->unk1E4 * cfCamVar_0p07f + yaw;
            cfCam_clampHeading(self, &angle);
        }
        f32 wrappedCamY = wrapAnglePi(camY);
        angle = wrapAnglePi(angle);
        f32 mag = mag0 * cosAnimFIdx(wrappedCamY);
        f32 sn = sinAnimFIdx(angle);
        self->mEye.x = mag * sn + arg->x;
        self->mEye.z = mag * cosAnimFIdx(angle) + arg->z;
        self->field_0x180.y = angle;
    }
}
// cfCam_selectDistance: follow-distance output selector. Defaults two output floats,
// then overrides outA from the 0x1D4 flag word: masks 0x40 / 0x20000 / 0x40000
// all map to scaleByGlobal(-d); 0x400 maps to scaleByGlobal(-4e+01f).
// d is a named local so MWCC keeps 1e+01f in a saved FPR (f31)
// across the scaleByGlobal calls, like retail.
void cfCam_selectDistance(cf::CfCamFollow* self, float* outA, float* outB) {
    *outB = cfCamTuneScratch3;
    *outA = cfCamTuneScratch4;
    f32 d = 1e+01f;
    if (cfCam_maskUnk1D4((int)self, 0x40) != 0) {
        *outA = scaleByGlobal(-d);
    } else if (cfCam_maskUnk1D4((int)self, 0x20000) != 0) {
        *outA = scaleByGlobal(-d);
    } else if (cfCam_maskUnk1D4((int)self, 0x40000) != 0) {
        *outA = scaleByGlobal(-d);
    } else if (cfCam_maskUnk1D4((int)self, 0x400) != 0) {
        *outA = scaleByGlobal(-4e+01f);
    }
}
// cfCam_decayCamHeading: follow-heading update. Decays unk1E8 from the stick input,
// nudges unk21C toward 0, then blends field_0x180 (heading) toward the target
// with event/pad-flag overrides and writes the blended vec via cfCam_buildOffset.
void cfCam_decayCamHeading(cf::CfCamFollow* self, const ml::CVec3* dir, float input) {
    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x800000) != 0) {
        input = 0.0f;
    }
    if (input != 0.0f) {
        // decay rate, doubled under the 0x100 state flag
        f32 rate;
        if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x100) != 0) {
            rate = 1.3f * cfCamVar_0p3f_alt2;
        } else {
            rate = cfCamVar_0p3f_alt2;
        }
        self->unk1E8 -= input * rate;
        f32 clampLim = 1.0f;
        if (cfCam_isClassicPad(self, input)) {
            clampLim = cfCam_absFloat(&input);
        }
        // clamp the accumulated decay into [-clampLim, clampLim]
        f32 v = self->unk1E8;
        if (v < -clampLim) {
            v = -clampLim;
        } else if (v > clampLim) {
            v = clampLim;
        }
        self->unk1E8 = v;

        if (cfCam_absFloat(&self->unk1E8) > ml::epsilon) {
            f32 step = 1.0f;
            if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x10000) == 0 &&
                self->unk21C < 2e+01f) {
                step = 1.0f * 2.0f;
            }
            // pull unk21C back toward zero by `step`, clamping at 0
            f32 t = self->unk21C;
            if (t > 0.0f) {
                t -= step;
                self->unk21C = t;
                if (t < 0.0f) {
                    t = 0.0f;
                    self->unk21C = t;
                }
            } else if (!(t >= 0.0f)) {
                t += step;
                self->unk21C = t;
                if (t > 0.0f) {
                    t = 0.0f;
                    self->unk21C = t;
                }
            }
        }
    } else {
        self->unk1E8 *= cfCamVar_0p65f;
    }

    f32 minAng;
    f32 maxAng;
    cfCam_selectDistance(self, &maxAng, &minAng);
    if (self->field_0x180.x > maxAng) {
        self->field_0x180.x = maxAng;
    }
    if (self->field_0x180.x < minAng) {
        f32 raised = self->field_0x180.x + 0.01f;
        self->field_0x180.x = raised;
        if (raised > minAng) {
            self->field_0x180.x = minAng;
        }
        minAng = self->field_0x180.x; // retail stores the adjusted value back
    }

    f32 prevAng = self->field_0x180.x;
    int snap = 0;
    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x40000000) != 0 &&
        cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x200000) == 0) {
        snap = 1;
    }

    if (cfCam_absFloat(&self->unk1E8) > ml::epsilon) {
        f32 wrapped = wrapAnglePi(self->field_0x180.x);
        f32 delta = self->unk1E8 * cfCamVar_0p07f_alt2;
        if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x40000000) != 0 &&
            cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x400000) != 0) {
            delta = delta * 0.2f;
        }
        f32 turned = self->field_0x180.x + delta;
        if (turned < minAng) {
            turned = minAng;
        } else if (turned > maxAng) {
            turned = maxAng;
        }
        self->field_0x180.x = wrapAnglePi(turned);
        if (snap) {
            self->unk1F0 += self->field_0x180.x - prevAng;
        }
    } else {
        self->unk1E8 = 0.0f;
    }

    if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x20) == 0) {
        if (snap) {
            f32 d = self->unk1F0 - self->field_0x180.x;
            self->unk256 = 8;
            self->field_0x180.x = self->field_0x180.x + 0.3f * d;
        } else if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x40000000) != 0) {
            self->unk256 = 8;
        } else if ((s16)self->unk256 > 0) {
            s16 n = (s16)self->unk256 - 1;
            f32 d = self->unk1F8 - self->field_0x180.x;
            self->unk256 = n;
            self->field_0x180.x = self->field_0x180.x + 0.15f * d;
            if ((s16)n <= 0) {
                // countdown finished: snap to unk1F8 once both error terms are tiny
                f32 mag23C = self->unk23C - self->unk23C;
                snap = 1;
                if (cfCam_absFloat(&mag23C) > 0.1f) {
                    snap = 0;
                }
                f32 err = self->unk1F8 - self->field_0x180.x;
                if (cfCam_absFloat(&err) > 0.1f) {
                    snap = 0;
                }
                if (snap) {
                    self->field_0x180.x = self->unk1F8;
                    cfCam_andcUnk04(self, 0x800000);
                } else {
                    self->unk256 = self->unk256 + 1;
                }
            }
        }
    }

    f32 ang = self->field_0x180.x;
    if (ang > cfCamTuneScratch3) {
        ang = cfCamTuneScratch3;
    } else if (ang < minAng) {
        ang = minAng;
    }
    f32 heading = wrapAnglePi(ang);

    ml::CVec3 angles;
    ml::CVec3 out;
    copyVec3f(&angles, &self->field_0x180);
    angles.x = wrapAnglePi(heading + scaleByGlobal(self->unk21C));

    cfCam_buildOffset(&out, self, dir, reinterpret_cast<const f32*>(&angles), self->unk244);
    copyVec3Words(reinterpret_cast<u8*>(self) + 0x28, &out);
}
// cfCam_rampFollowY: follow-distance ramp. flag != 0 ramps unk1DC up by
// lbl_eu_80666368 toward the lbl_eu_806662F8 cap; flag == 0 decays toward 0
// (snap to 0 when |unk1DC| < epsilon, else step lbl_eu_8066636C toward zero,
// clamped at 0 - >= tests so MWCC emits the cror eq,gt,eq + bne shape).
void cfCam_rampFollowY(cf::CfCamFollow* self, int flag) {
    if (flag != 0) {
        f32 cap;
        f32 inc;
        f32 d;
        f32 sum;
        d = self->unk1DC;
        inc = 0.007f;
        cap = 0.3f;
        sum = d + inc;
        self->unk1DC = sum;
        if (sum > cap) {
            self->unk1DC = cap;
        }
    } else if (cfCam_absFloat(&self->unk1DC) < ml::epsilon) {
        self->unk1DC = 0.0f;
    } else {
        if (self->unk1DC >= 0.0f) {
            self->unk1DC -= 0.05f;
            if (self->unk1DC < 0.0f) {
                self->unk1DC = 0.0f;
            }
        } else {
            self->unk1DC += 0.05f;
            if (self->unk1DC >= 0.0f) {
                self->unk1DC = 0.0f;
            }
        }
    }
}
// cfCam_accumOffset: builds a scaled offset from (src - dst) and accumulates it
// back into dst via the PS add kernel; when flag is set, src[1] is copied
// straight into dst[1] afterwards.
void cfCam_accumOffset(f32* dst, const f32* src, int flag, f32 scale) {
    f32 tmp20[3];
    f32 tmp14[3];
    f32 tmp8[3];
    subVec3f(tmp14, src, dst);
    scaleVec3f(tmp20, tmp14, scale);
    cfCam_psAddVec3(reinterpret_cast<nw4r::math::VEC3*>(tmp8),
                  reinterpret_cast<const nw4r::math::VEC3*>(tmp20),
                  reinterpret_cast<const nw4r::math::VEC3*>(dst));
    copyVec3Words(dst, tmp8);
    if (flag != 0) {
        dst[1] = src[1];
    }
}
// cfCam_aimOnCollide: distance-gated aim adjustment. Computes arg3 - arg2; when its
// squared length is inside (c70, c74] a collision probe (ScnRes_SegQueryForward_E348, mask
// 0x4a03) runs, and on a hit arg3 is replaced: cfCam_seedProbeVec seeds two temp
// vectors, the normalized difference is scaled by 0.1 and accumulated into v1,
// then arg3 is overwritten with v1. Returns whether the probe hit.
int cfCam_aimOnCollide(cf::CfCamFollow* arg1, float* arg2, float* arg3) {
    ml::CVec3 tmp;
    int hit;
    subVec3f(&tmp.x, arg3, arg2);
    f32 lenSq = cfCam_vecLenSq(reinterpret_cast<nw4r::math::VEC3*>(&tmp));
    if (lenSq > 9.0f || lenSq < 1e-5f) {
        return 0;
    }
    hit = ScnRes_SegQueryForward_E348(arg3, arg2, 0x4a03, 0, 0) != 0;
    if (hit != 0) {
        ml::CVec3 v1;
        ml::CVec3 v2;
        ml::CVec3 v3;
        noopAnimVec3(&v1);
        noopAnimVec3(&v2);
        cfCam_seedProbeVec(&v1, &v2);
        normVec3(&tmp);
        scaleVec3f(&v3.x, &v2.x, 0.1f);
        addVec3f(&v1.x, &v3.x);
        copyVec3Words(arg3, &v1);
    }
    return hit;
}
void cfCam_seedProbeVec(ml::CVec3* a, ml::CVec3* b) {
    ScnRes_CopyEntryHead(a, 0);
    ScnRes_CopyEntryMid(b, 0);
}
// cfCam_nop07C0: per-frame follow-camera position update. Clamps the aim (b)
// against collision, applies the ground reset/correction to the eye (+0x34),
// then blends the +0x228 follow rate toward a mode-dependent target and
// accumulates +0x28 into +0x34 (cfCam_accumOffset).
void cfCam_nop07C0(cf::CfCamFollow* self, ml::CVec3* a, ml::CVec3* b) {
    ml::CVec3 aim;
    ml::CVec3 eye;
    ml::CVec3 diff;

    copyVec3f(&aim, b);
    cfCam_andcUnk1D4(self, 0x2000000);
    if (cfCam_maskUnk1D4((int)self, 1) == 0 && self->unk24C != 0 &&
        cfCam_maskUnk1D4((int)self, 2) == 0) {
        CamEvtLookupStateVal(self->unk24C);
        self->unk24C = 0;
    }
    int nearMode = 0;
    if (cfCam_loadUnk08(self) >= 0 && cfCam_loadUnk08(self) <= 1) {
        nearMode = 1;
    }
    int farMode = 0;
    if (cfCam_loadUnk08(self) >= 0x10 && cfCam_loadUnk08(self) <= 0x2B) {
        farMode = 1;
    }
    if (nearMode != 0 || farMode != 0) {
        cfCam_aimOnCollide(self, &self->field_0x64.x, &aim.x);
    }
    copyVec3f(&eye, &self->mEye);
    int moved = 0;
    int reset = cfCam_groundReset(self, &self->mEye, &self->field_0x34, &eye);
    if (reset != 0) {
        nw4r::math::VEC3 sum;
        nw4r::math::VEC3 scaled;
        ml::CVec3 delta;
        cfCamVar_0p4f = 0.5f;
        subVec3f(&delta.x, &eye.x, &self->field_0x34.x);
        scaleVec3f(&scaled.x, &delta.x, cfCamVar_0p4f);
        cfCam_psAddVec3(&sum, (nw4r::math::VEC3*)&self->field_0x34, &scaled);
        copyVec3Words(&eye, &sum);
        moved = 1;
    }
    if (cfCam_correctCamGround(self, &aim, a, &self->field_0x34, reset) != 0) {
        f32 rate;
        self->unk248 = 30.0f;
        rate = 0.4f;
        if (reset != 0) {
            ml::CVec3 toAim;
            ml::CVec3 eyeToAim;
            f32 aimLenSq;
            f32 eyeLenSq;
            subVec3f(&toAim.x, &a->x, &aim.x);
            aimLenSq = cfCam_vecLenSq(toAim);
            subVec3f(&eyeToAim.x, &eye.x, &aim.x);
            eyeLenSq = cfCam_vecLenSq(eyeToAim);
            if ((cfCam_maskUnk1D4((int)self, 0x40) != 0 ||
                 cfCam_maskUnk1D4((int)self, 0x4000) != 0) &&
                a->y < eye.y) {
                if (cf::CfGameManager::getNullPtrC(8) != 0) {
                    CmText_VariadicNoop(0x80, 0x104, lbl_eu_804FB4F0 + 0x2A, eyeLenSq, aimLenSq,
                                        a->y, eye.y);
                }
                a->y = eye.y;
            }
        }
        subVec3f(&diff.x, &a->x, &self->field_0x34.x);
        if (cfCam_isVecNear0(&diff) == 0) {
            f32 len = cfCam_vecLength(&diff);
            f32 excess = len - 16.0f;
            f32 target;
            if (excess > 0.0 && cfCam_maskUnk1D4((int)self, 0x2000000) == 0) {
                target = excess / 16.0f + rate;
                if (target >= 0.9f) {
                    target = 0.9f;
                }
                self->unk248 = 0.0f;
            } else if (cfCam_maskUnk1D4((int)self, 0x100) != 0) {
                if (len >= 5.0f) {
                    target = 0.4f;
                } else {
                    if ((cfCam_maskUnk1D4((int)self, 0x40) != 0 &&
                         cfCam_maskUnk1D4((int)self, 0x8000000) != 0) ||
                        cfCam_maskUnk1D4((int)self, 0x4000) != 0) {
                        target = 0.1f;
                    } else if (self->field_0x08 >= 0x10 && self->field_0x08 <= 0x2B) {
                        target = 0.3f;
                        self->unk228 += (target - self->unk228) * 0.3f;
                        self->unk248 = 0.0f;
                    } else {
                        target = 0.2f;
                    }
                    self->unk228 += (target - self->unk228) * 0.3f;
                }
            } else {
                cfCam_maskUnk1D4((int)self, 0x4000000);
                target = 0.4f;
                self->unk228 += (target - self->unk228) * 0.5f;
            }
            self->unk228 += (target - self->unk228) * 0.2f;
            if (cf::CfGameManager::getNullPtrC(8) != 0) {
                CmText_VariadicNoop(0x10, 0x198, lbl_eu_804FB4F0 + 0x51, self->unk228, len);
            }
            rate = self->unk228;
        }
        if (cfCam_maskUnk1D4((int)self, 8) != 0) {
            self->field_0x34.x += diff.x * rate;
            self->field_0x34.z += diff.z * rate;
            self->field_0x34.y = a->y;
        } else {
            nw4r::math::VEC3 sum;
            nw4r::math::VEC3 scaled;
            scaleVec3f(&scaled.x, &diff.x, rate);
            cfCam_psAddVec3(&sum, (nw4r::math::VEC3*)&self->field_0x34, &scaled);
            copyVec3Words(&self->field_0x34, &sum);
        }
        cfCamVar_0p4f = 0.4f;
        copyVec3Words(a, &self->field_0x34);
        moved = 1;
    } else if (reset != 0) {
        nw4r::math::VEC3 sum;
        nw4r::math::VEC3 scaled;
        ml::CVec3 delta;
        if (cf::CfGameManager::getNullPtrC(8) != 0) {
            CmText_VariadicNoop(0x10, 0x198, lbl_eu_804FB4F0 + 0x63, cfCamVar_0p4f,
                                eye.y - self->field_0x34.y);
        }
        subVec3f(&delta.x, &eye.x, &self->field_0x34.x);
        scaleVec3f(&scaled.x, &delta.x, cfCamVar_0p4f);
        cfCam_psAddVec3(&sum, (nw4r::math::VEC3*)&self->field_0x34, &scaled);
        copyVec3Words(&self->field_0x34, &sum);
        copyVec3Words(a, &self->field_0x34);
    }
    copyVec3Words(&self->field_0x64, &aim);
    if (moved == 0) {
        f32 target = 0.4f;
        f32 step = 0.05f;
        if (cfCam_maskUnk1D4((int)self, 0x100) == 0) {
            self->unk248 = 0.0f;
            step = 0.1f;
        }
        if (self->unk248 >= 30.0f) {
            self->unk228 = 0.1f;
        }
        if (cfCam_maskUnk1D4((int)self, 1) != 0) {
            f32 frameRate = CfT_PlayRateGet();
            if (self->unk224 > 0.0f) {
                self->unk224 -= CfT_PlayRateGet();
                self->unk228 = 0.0f;
                if (self->unk224 <= 0.0f) {
                    self->unk24C = CamEvtForwardShakeFlag((int)&sCamDefaultTable, 1);
                }
                return;
            }
            self->unk224 = 0.0f;
            target = 0.4f;
        } else if (self->unk24C != 0 && cfCam_maskUnk1D4((int)self, 2) != 0) {
            target = 0.4f;
        } else if (cfCam_maskUnk1D4((int)self, 0x10) != 0) {
            self->unk248 = 0.0f;
            target = 1.0f;
            step = 0.5f;
        }
        if (self->unk248 <= 0.0f) {
            self->unk248 = 0.0f;
            self->unk228 += (target - self->unk228) * step;
        } else {
            self->unk248 -= CfT_PlayRateGet();
        }
        cfCam_accumOffset(&self->field_0x34.x, &self->mEye.x, cfCam_maskUnk1D4((int)self, 8),
                          self->unk228);
        if (cf::CfGameManager::getNullPtrC(8) != 0) {
            CmText_VariadicNoop(0x10, 0x198, lbl_eu_804FB4F0 + 0x75, self->unk228, self->unk248);
        }
    }
}
// cfCam_tuneZoomDist: decay/accumulate the camera's +0x23C heading value. When the
// remote pad is absent (cfCam_testUnk04M 0x800000 == 0): the camera-control
// register (camPadBit4Reg) decays +0x23C by cfCamVar_0p13f clamped at
// lbl_eu_80666308; the movement register (camPadBit5Reg) then derives a
// normalized direction (self+0x34 minus self+0x4C), probes it against
// self+0x34 (ScnRes_SegQueryForward_E348, mask 0x4004a03) and - when clear - accumulates
// +0x23C by cfCamVar_0p13f clamped at lbl_eu_80666390. The +0x23C value is
// cached in a local so the clamp compares the register value (retail shape).
void cfCam_tuneZoomDist(cf::CfCamFollow* self) {
    if (cfCam_testUnk04M((int)self, 0x800000) != 0) {
        return;
    }
    if (camPadBit4Reg(self) != 0) {
        f32 v = self->unk23C;
        f32 r = v - cfCamVar_0p13f;
        self->unk23C = r;
        if (r < 2.0f) {
            self->unk23C = 2.0f;
        }
    }
    if (camPadBit5Reg(self) != 0) {
        ml::CVec3 tmp1;
        ml::CVec3 tmp3;
        ml::CVec3 tmp2;
        subVec3f(&tmp1.x, &self->field_0x34.x,
                      &self->field_0x4C.x);
        VecMath_NormalizeInPlace(&tmp1);
        scaleVec3f(&tmp2.x, &tmp1.x, 1.0f);
        cfCam_psAddVec3(reinterpret_cast<nw4r::math::VEC3*>(&tmp3),
                      reinterpret_cast<nw4r::math::VEC3*>(&self->field_0x34),
                      reinterpret_cast<nw4r::math::VEC3*>(&tmp2));
        int hit = ScnRes_SegQueryForward_E348(&tmp3, &self->field_0x34, 0x44a03, 0, 0) != 0;
        if (hit != 0) {
            return;
        }
        f32 v = self->unk23C;
        f32 r = v + cfCamVar_0p13f;
        self->unk23C = r;
        if (r > 15.0f) {
            self->unk23C = 15.0f;
        }
    }
}
// cfCam_updateFrame: follow-camera per-frame update (main body). Ramps +0x200 by
// +0x204 toward 1.0 (clearing the 0x800 flag at the cap), slerps between the
// +0x168/+0x174 rotation quats by +0x200, derives the follow-vector set
// (cfCam_getFollowSrc -> subtract/scale/add), drives the +0x244 heading through
// cfCam_dirToAngles / cfCam_selectDistance / cfCam_buildOffset, fans the +0x90 vector out to
// the +0x4C/+0x40/+0x58/+0x64 slots, and mirrors the +0x23C/+0x180/+0x184
// values into the shared 0x80663DE4 / 0x80570A38 globals.
void cfCam_updateFrame(cf::CfCamFollow* self) {
    self->unk200 += self->unk204;
    if (self->unk200 >= 1.0f) {
        self->unk200 = 1.0f;
        cfCam_andcUnk04(self, 0x800);
    }
    f32 t = self->unk200;

    // Written by cfCam_quatToMat33, read as a matrix by Env_MtxMulVec - retail
    // allocates the full CMat33 (36B), which sets the caller's frame size.
    ml::CMat33 stackD8;
    ml::CQuat stackC8;
    ml::CQuat stackB8;
    ml::CQuat stackA8;
    nopFunc(&stackD8);
    noopAnimQuat(&stackC8);
    noopAnimQuat(&stackB8);
    stackC8.setRotZXY(&self->mRotA);
    cfCam_normQuat(&stackC8);
    stackB8.setRotZXY(&self->mRotB);
    cfCam_normQuat(&stackB8);
    cfCam_quatSlerp(stackA8, stackC8, stackB8, t);
    cfCam_normQuat(&stackA8);
    cfCam_quatToMat33(&stackD8, &stackA8);

    ml::CVec3 stack9C;
    ml::CVec3 stack90;
    ml::CVec3 stack84;
    ml::CVec3 stack78;
    ml::CCol4 stack68;
    ml::CVec3 stack5C;
    ml::CVec3 stack50;
    ml::CVec3 stack44;
    ml::CVec3 stack38;
    ml::CVec3 stack2C;
    ml::CVec3 stack20;
    ml::CVec3 stack14;
    f32 outA;
    f32 outB;
    f32 stack8;

    f32 f31 = self->unk200 * (self->unk20C - self->unk208) + self->unk208;
    cfCam_getFollowSrc(&stack9C, self);
    subVec3f(&stack44.x, &stack9C.x, &self->field_0x198.x);
    scaleVec3f(&stack50.x, &stack44.x, self->unk200);
    cfCam_psAddVec3(reinterpret_cast<nw4r::math::VEC3*>(&stack90),
                  reinterpret_cast<nw4r::math::VEC3*>(&stack50),
                  reinterpret_cast<nw4r::math::VEC3*>(&self->field_0x198));
    self->cfCam_setFollowD(
        self->unk200 * (4e1f - self->unk210) + self->unk210);

    noopAnimVec3(&stack84);
    Env_MtxMulVec(&stack38, &stackD8,
                  writeVec3f(&stack2C, 0.0f, 0.0f, -f31));
    copyVec3Words(&stack84, &stack38);

    self->mEye.x = stack90.x - stack84.x;
    self->mEye.z = stack90.z - stack84.z;
    self->mEye.y = stack90.y + stack84.y;
    self->unk1F4 = 0.0f;
    self->unk1DC = 0.0f;
    cfCam_testUnk04M(reinterpret_cast<int>(self), 0x800);

    self->unk244 = self->unk23C + self->unk240;
    stack8 = self->mRotA.x - self->mRotB.x;
    int big = cfCam_absFloat(&stack8) > 0.01f;
    cfCam_dirToAngles(&stack90, &self->mEye,
                  &self->field_0x180.x, big, 0, self->unk244);

    copyVec3f(&stack78, &self->field_0x180);
    cfCam_selectDistance(self, &outA, &outB);
    f32 sum = stack78.x + scaleByGlobal(self->unk21C);
    stack78.x = sum;
    if (sum > cfCamTuneScratch3) {
        stack78.x = cfCamTuneScratch3;
    } else if (sum < outA) {
        stack78.x = outA;
    }
    stack78.x = wrapAnglePi(stack78.x);

    cfCam_buildOffset(&stack20, self, &stack90, reinterpret_cast<const f32*>(&stack78),
                  self->unk244);
    copyVec3Words(&self->mTarget, copyVec3Words(&self->mEye, &stack20));
    cfCam_resetHist(self, (u8*)&stack90);
    copyVec3Words(&self->field_0x4C, &stack90);
    copyVec3Words(&self->field_0x40, &stack90);
    copyVec3Words(&self->field_0x58, &stack90);
    copyVec3Words(&self->field_0x64, &stack90);
    self->unk228 = 0.1f;
    int hasUnk80 = 0;
    if (CfRes_getD80Flag() != 0) {
        cfCam_copyBlock16(&stack68, Scn_QueryUnk80State());
        if (stack68.a >= 0.9f) {
            hasUnk80 = 1;
        }
    }
    if (hasUnk80 == 0) {
        copyVec3f(&stack5C, &self->mEye);
        cfCam_nop07C0(self, &stack5C, &stack90);
    } else {
        copyVec3Words(&self->field_0x34, &self->mEye);
    }
    cfCam_psAddVec3(reinterpret_cast<nw4r::math::VEC3*>(&stack14),
                  reinterpret_cast<nw4r::math::VEC3*>(&stack90),
                  reinterpret_cast<nw4r::math::VEC3*>(&self->field_0x1C8));
    cfCam_applyRelPos(self, &self->field_0x34, &stack14, 0, cfCamVar_40p0f,
                  0.0f);
    cfCamFollowDistance = self->unk23C;
    cfCamFollowRelativePos[0] = self->field_0x180.x;
    cfCamFollowRelativePos[1] = self->field_0x180.y;
}
// cfCam_normQuat
// noinline: retail callers keep the `bl cfCam_normQuat` instead of an inlined
// PSQUATNormalize.
extern "C" Quaternion* cfCam_normQuat(void* q) {
    PSQUATNormalize((Quaternion*)q, (Quaternion*)q);
    return (Quaternion*)q;
}
// Tiny helpers MWCC inlines into cfCam_quatSlerp; their by-value Quaternion
// returns keep retail's aggregate-return temporaries (word copy + memberwise
// reload) alive at each call site.
static inline Quaternion ScaledQuat(const Quaternion* src, float scale) {
    Quaternion ret;
    PSQUATScale(src, &ret, scale);
    // Copy-ctor wrap defeats NRVO so the by-value return temp survives.
    return Quaternion(ret);
}
static Quaternion AddedQuat(const Quaternion* lhs, const Quaternion* rhs) {
    Quaternion sum;
    PSQUATAdd(lhs, rhs, &sum);
    return Quaternion(sum);
}
// cfCam_quatSlerp: quaternion slerp - out = a * sin((1-t)θ)/sin(θ) + q1 *
// sin(tθ)/sin(θ) where θ = acos(clamp(dot(a, b))) and q1 = -b when the dot
// product is negative. θ near zero (|θ| < epsilon) copies q1 straight out.
// The dot is clamped to [-1, 1] with an nw4r Warning on an out-of-range
// input, mirroring the retail assert block.
extern "C" void cfCam_quatSlerp(Quaternion* out, const Quaternion* a, const Quaternion* b, float t) {
    float dot = PSQUATDotProduct(a, b);
    Quaternion q1;
    Quaternion neg;
    if (dot < 0.0f) {
        // Shortest-path: flip one quaternion and the angle when dot < 0.
        neg.x = -b->x;
        neg.y = -b->y;
        neg.z = -b->z;
        neg.w = -b->w;
        dot = -dot;
        q1 = neg;
    } else {
        q1 = *b;
    }
    if (dot >= 1.0f) {
        dot = 1.0f;
    }
    int valid = 0;
    if (dot <= 1.0f && dot >= -1.0f) {
        valid = 1;
    }
    if (valid == 0) {
        nw4r::db::Warning(lbl_eu_805262F0, 0xef, lbl_eu_805262C8);
    }
    float theta = (float)acos(dot);
    if (fabsf(theta) < ml::epsilon) {
        // theta ~ 0: quaternions are (anti-)parallel, just copy.
        *out = q1;
    } else {
        float sinTheta = nw4r::math::SinFIdx(40.743664f * theta);
        float invSin = 1.0f / sinTheta;
        float w1 = invSin * nw4r::math::SinFIdx(40.743664f * ((1.0f - t) * theta));
        float w2 = invSin * nw4r::math::SinFIdx(40.743664f * (t * theta));
        Quaternion c1 = ScaledQuat(&q1, w2);
        Quaternion c2 = ScaledQuat(a, w1);
        *out = AddedQuat(&c2, &c1);
    }
}
// cfCam_quatToMat33: quaternion -> 3x3 rotation matrix.
extern "C" void cfCam_quatToMat33(ml::CMat33* out, const ml::CQuat* q) {
    f32 x2 = q->x + q->x;
    f32 y2 = q->y + q->y;
    f32 z2 = q->z + q->z;
    f32 xx = q->x * x2;
    f32 xy = q->x * y2;
    f32 xz = q->x * z2;
    f32 yy = q->y * y2;
    f32 yz = q->y * z2;
    f32 zz = q->z * z2;
    f32 wx = q->w * x2;
    f32 wy = q->w * y2;
    f32 wz = q->w * z2;
    out->m[0][0] = 1.0f - (yy + zz);
    out->m[0][1] = xy - wz;
    out->m[0][2] = xz + wy;
    out->m[1][0] = xy + wz;
    out->m[1][1] = 1.0f - (xx + zz);
    out->m[1][2] = yz - wx;
    out->m[2][0] = xz - wy;
    out->m[2][1] = yz + wx;
    out->m[2][2] = 1.0f - (xx + yy);
}
void cfCam_copyBlock16(ml::CCol4* dst, const ml::CCol4* src) {
    *dst = *src;
}
// cfCam_advanceFollowCam: follow-camera per-frame update. The cfCam_getBit9_04 gate ramps
// +0x200 by +0x204 and - once it hits 1.0 - clears the 0x8000 pad flag
// (cfCam_andcUnk04). The 0x400 pad flag drives +0x23C toward the
// (1.0 - +0x200) * +0x218 + +0x20C blend, reset to +0x20C at the cap. The
// cfCam_getBit12_04 gate decays +0x21C (multipliers chosen by the 0x1000 flag
// and the |+0x21C| magnitude) and snaps it to 0 when small. With the gate
// again, the +0x168/+0x174 rotation vectors build two quats (setRotZXY +
// normalize), slerped by +0x200 (cfCam_quatSlerp) and applied to +0x70 via
// cfCam_quatToMat33; the +0x23C + +0x240 offset is then written into +0x28,
// +0x244 and +0x1F4, and the result is pushed through cfCam_dirToAngles /
// cfCam_buildOffset before the vtable-slot-0x3C blend update.
void cfCam_advanceFollowCam(cf::CfCamFollow* self, ml::CVec3* arg2) {
    if (cfCam_getBit9_04(self) != 0) {
        self->unk200 += self->unk204;
        if (self->unk200 >= 1.0f) {
            self->unk200 = 1.0f;
            if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x8000) != 0) {
                cfCam_andcUnk04(self, 0x8000);
            }
        }
    }
    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x400) != 0) {
        self->unk23C = (1.0f - self->unk200) * self->unk218 + self->unk20C;
        if (self->unk200 >= 1.0f) {
            cfCam_andcUnk04(self, 0x400);
            self->unk23C = self->unk20C;
        }
    }
    if (cfCam_getBit12_04(self) != 0) {
        if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x1000) != 0) {
            self->unk21C *= 0.8f;
        } else if (cfCam_absFloat(&self->unk21C) > 0.05f) {
            self->unk21C *= 0.75f;
        } else {
            self->unk21C *= 0.4f;
        }
        if (cfCam_absFloat(&self->unk21C) < ml::epsilon) {
            self->unk21C = 0.0f;
            cfCam_andcUnk04(self, 0x1000);
        }
    }
    if (cfCam_getBit9_04(self) != 0) {
        if (self->unk200 >= 1.0f) {
            cfCam_clearBits1200(self);
        }
        ml::CMat33 stack70; // written by cfCam_quatToMat33, read as a matrix by Env_MtxMulVec
        ml::CQuat stack60;
        ml::CQuat stack50;
        ml::CQuat stack40;
        ml::CVec3 stack30;
        ml::CVec3 stack24;
        ml::CVec3 stack18;
        ml::CVec3 stackC;
        // Only the x lane is live when cfCam_absFloat reads this temp; retail
        // allocates a single float at sp+0x8 (the dead y/z lanes alias the
        // already-consumed stackC above it).
        f32 stack8;
        f32 t = self->unk200;
        f32 f30 = self->unk23C + self->unk240;
        nopFunc(&stack70);
        noopAnimQuat(&stack60);
        noopAnimQuat(&stack50);
        stack60.setRotZXY(&self->mRotA);
        cfCam_normQuat(&stack60);
        stack50.setRotZXY(&self->mRotB);
        cfCam_normQuat(&stack50);
        cfCam_quatSlerp(stack40, stack60, stack50, t);
        cfCam_normQuat(&stack40);
        cfCam_quatToMat33(&stack70, &stack40);
        noopAnimVec3(&stack30);
        Env_MtxMulVec(&stack24, &stack70,
                      writeVec3f(&stack18, 0.0f, 0.0f, -f30));
        copyVec3Words(&stack30, &stack24);
        self->mEye.x = arg2->x - stack30.x;
        self->mEye.z = arg2->z - stack30.z;
        self->mEye.y = arg2->y + stack30.y;
        self->unk1F4 = 0.0f;
        self->unk244 = f30;
        stack8 = self->mRotA.x - self->mRotB.x;
        int flag = cfCam_absFloat(&stack8) > 0.01f;
        // Retail loads self->unk244 into f1 for the trailing (unused) float
        // param of cfCam_dirToAngles, then reloads it for cfCam_buildOffset after the
        // call clobbers f1 - the double lfs at sp+... in retail comes from this.
        cfCam_dirToAngles(arg2, &self->mEye,
                      &self->field_0x180.x, flag, 0,
                      self->unk244);
        cfCam_buildOffset(&stackC, self, arg2, &self->field_0x180.x,
                      self->unk244);
        copyVec3Words(&self->mEye, &stackC);
        f32 v = self->unk200 * (40.0f - self->unk210) + self->unk210;
        self->cfCam_setFollowD(v);
    }
}
// Retail cfCam_getBit12_04: flag bit of the +4 word.
extern "C" int cfCam_getBit12_04(void* self) {
    return (*reinterpret_cast<u32*>(reinterpret_cast<char*>(self) + 4) >> 12) & 1;
}
// Retail cfCam_clearBits1200: clear the 0x1200-bit pair in the +4 word.
extern "C" void cfCam_clearBits1200(void* self) {
    *reinterpret_cast<u32*>(reinterpret_cast<char*>(self) + 4) &= 0xFFFFEDFFu;
}
// cfCam_applyRelPos: camera-relative position update. Copies src into the +0x1C
// vec3, accumulates the +0x1DC follow distance into its y (offset 0x20),
// mirrors the +0x180/+0x184 floats into the shared cfCamFollowRelativePos vec3, then
// - when the sibling gate cfCam_getSignBit04 passes - applies f2 through
// ScnCamPointAt on the follow target handle (+0x164) and stores f1 into the
// target's +0x1E0 via cfCam_set1E0Check.
// noinline: retail cfCam_updateFrame keeps a `bl cfCam_applyRelPos` instead of the
// inlined body (which would also drag its tail globals into the caller).
void cfCam_applyRelPos(cf::CfCamFollow* self, void* src, void* arg, int c, float f1,
                                        float f2) {
    copyVec3Words(&self->mTarget, src);
    self->mTarget.y += self->unk1DC;
    cfCamFollowRelativePos[0] = self->field_0x180.x;
    cfCamFollowRelativePos[1] = self->field_0x180.y;
    if (cfCam_getSignBit04(self) != 0) {
        ScnCamPointAt(self->unk160, f2, &self->mTarget, arg);
        cfCam_set1E0Check(static_cast<cf::CfCamFollow*>(self->unk160), f1);
    }
}
bool cfCam_set1E0Check(cf::CfCamFollow* self, float val) {
    self->unk1E0 = val;
    return ScnCamDepthUp((CScnItemCamera*)self);
}
extern "C" void cfCam_nopVirt24() {}
// Retail cfCam_nopVirtFloat: empty body.
extern "C" void cfCam_nopVirtFloat(void* self, float f) { (void)self; (void)f; }
// cfCam_probeCamPos: camera-position update. Probes arg1 against arg2
// (ScnRes_SegQueryForward_E348, mask arg3); on a hit the shared 0x80570A50 / 0x80570A5C
// vec3s are seeded by cfCam_seedProbeVec. Then the per-frame object
// (cfCam_getActiveCam) is enumerated with ColiQuerySegment(obj, arg1, arg2, 5, 0);
// when it returns non-null, v1/v2 snapshot the object's position/camera
// slots (cfCam_getPlus60 / cfCam_getPlus6C) and - if the probe hit and the new
// distance (cfCam_distSqVec3 squared length) is closer than the stored one -
// the shared vec3s are updated. Returns whether the probe hit or the
// enumeration produced a result.
int cfCam_probeCamPos(ml::CVec3* arg1, ml::CVec3* arg2, int arg3) {
    int ret = ScnRes_SegQueryForward_E348(arg1, arg2, arg3, 0, 0);
    int probe = (int)(((unsigned int)(-(int)ret) | (unsigned int)ret) >> 31);
    if (probe != 0) {
        cfCam_seedProbeVec(reinterpret_cast<ml::CVec3*>(cfCamProbeVec),
                      reinterpret_cast<ml::CVec3*>(cfCamProbeWeights));
    }
    cf::CfCamFollow* obj = cfCam_getActiveCam();
    int r = ColiQuerySegment(obj, arg1, arg2, 5, 0);
    if (r != 0) {
        ml::CVec3 v1;
        ml::CVec3 v2;
        noopAnimVec3(&v1);
        noopAnimVec3(&v2);
        copyVec3Words(&v1, cfCam_getPlus60(cfCam_getActiveCam()));
        copyVec3Words(&v2, cfCam_getPlus6C(cfCam_getActiveCam()));
        if (probe != 0) {
            f32 f = cfCam_distSqVec3(reinterpret_cast<const nw4r::math::VEC3*>(arg1),
                                  reinterpret_cast<const nw4r::math::VEC3*>(cfCamProbeVec));
            if (cfCam_distSqVec3(reinterpret_cast<const nw4r::math::VEC3*>(arg1),
                              reinterpret_cast<const nw4r::math::VEC3*>(&v1)) < f) {
                copyVec3Words(cfCamProbeVec, &v1);
                copyVec3Words(cfCamProbeWeights, &v2);
            }
        } else {
            copyVec3Words(cfCamProbeVec, &v1);
            copyVec3Words(cfCamProbeWeights, &v2);
        }
    }
    int result = 0;
    if (probe != 0 || r != 0) {
        result = 1;
    }
    return result;
}
cf::CfCamFollow* cfCam_getActiveCam() { return (cf::CfCamFollow*)sEneColiProbe; }
ml::CVec3* cfCam_getPlus60(cf::CfCamFollow* self) { return reinterpret_cast<ml::CVec3*>(reinterpret_cast<char*>(self) + 96); }
extern "C" f32* cfCam_getPlus6C(cf::CfCamFollow* self) { return &self->field_0x64.z; }
extern "C" int cfCam_probeKeepClosest(ml::CVec3* out, u32 probeArg, f32 lift, f32 rayArg) {
    bool probe = ScnRes_VertRayForward_E398(out, probeArg, 0, 0, lift, rayArg) != 0;
    if (probe != 0) {
        cfCam_seedProbeVec(reinterpret_cast<ml::CVec3*>(cfCamProbeVec),
                      reinterpret_cast<ml::CVec3*>(cfCamProbeWeights));
    }
    ml::CVec3 tmp;
    copyVec3f(&tmp, out);
    tmp.y += lift;
    cf::CfCamFollow* cam = cfCam_getActiveCam();
    int hit = ColiQuerySegment(cam, out, &tmp, 5, 0);
    if (hit != 0) {
        ml::CVec3 posA;
        ml::CVec3 posB;
        noopAnimVec3(&posA);
        noopAnimVec3(&posB);
        copyVec3Words(&posA, cfCam_getPlus60(cfCam_getActiveCam()));
        copyVec3Words(&posB, cfCam_getPlus6C(cfCam_getActiveCam()));
        if (probe != 0) {
            // keep the shared globals only when the new camera is closer
            f32 best = cfCam_distSqVec3(reinterpret_cast<const nw4r::math::VEC3*>(out),
                                     reinterpret_cast<const nw4r::math::VEC3*>(cfCamProbeVec));
            f32 d = cfCam_distSqVec3(reinterpret_cast<const nw4r::math::VEC3*>(out),
                                  reinterpret_cast<const nw4r::math::VEC3*>(&posA));
            if (d < best) {
                copyVec3Words(cfCamProbeVec, &posA);
                copyVec3Words(cfCamProbeWeights, &posB);
            }
        } else {
            copyVec3Words(cfCamProbeVec, &posA);
            copyVec3Words(cfCamProbeWeights, &posB);
        }
    }
    return probe != 0 || hit != 0 ? 1 : 0;
}
// cfCam_copyProbeHit: copy the two shared camera-relative position globals
// (cfCamProbeVec / cfCamProbeWeights) into the caller's vectors.
void cfCam_copyProbeHit(ml::CVec3* a, ml::CVec3* b) {
    copyVec3Words(a, cfCamProbeVec);
    copyVec3Words(b, cfCamProbeWeights);
}
// cfCam_canAimFree: usable when neither the 0x40000 pad-state bit nor the
// 0x10000000 follow-cam flag bit is set.
extern "C" int cfCam_canAimFree(cf::CfCamFollow* self) {
    int result = 0;
    if (cfCam_testUnk04M((int)self, 0x40000) == 0 && cfCam_maskUnk1D4((int)self, 0x10000000) == 0) {
        result = 1;
    }
    return result;
}
// cfCam_scaleClamp: scale-and-clamp of *out driven by a*c. Small steps just
// apply the lbl_eu_806662F8 gain; larger steps pick a division ratio from
// distance bands, then blend *out toward that ratio while keeping its sign
// relative to b and clamping magnitude to |b|.
// `a` arrives as a double and is narrowed (frsp) before the single-precision
// multiply. Residual: retail places b's spill slot at sp+0xC and t at sp+0x8
// (ours swaps them).
void cfCam_scaleClamp(f32* out, double a, f32 b, f32 c) {
    f32 ratio;
    if (c > 2.0f) {
        c = 2.0f;
    }
    f32 t = a;
    t *= c;
    if (cfCam_absFloat(&t) <= 0.1f) {
        *out = 0.3f * t;
    } else {
        f32 g = 0.3f;
        f32 mag = cfCam_absFloat(&t);
        int overCap = mag >= 18.0f;
        if (overCap) {
            g = 0.7f;
            ratio = t / 15.0f;
        } else if (mag >= 1e+01f) {
            g = 0.5f;
            ratio = t / 2e+01f;
        } else if (mag >= 5.0f) {
            g = 0.5f;
            ratio = t / 3e+01f;
        } else {
            ratio = t / 40.0f;
        }
        f32 magRatio = cfCam_absFloat(&ratio);
        f32 magOut = cfCam_absFloat(out);
        if (b * *out < 0.0f) {
            ratio = t / 3e+01f;
            magRatio = cfCam_absFloat(&ratio);
            *out = -*out;
            if (g < 0.5f) {
                g = 0.5f;
            }
        }
        if (magOut < 0.01f) {
            *out = ratio;
        } else if (magRatio > magOut) {
            *out += g * (ratio - *out);
        }
    }
    if (b * *out < 0.0f) {
        *out = -*out;
    }
    if (cfCam_absFloat(out) > cfCam_absFloat(&b)) {
        *out = b;
    }
}
// cfCam_nop2194: follow-camera distance / pitch tracking. Pulls the eye (+0x28)
// toward the follow distance, tracks the target velocity (+0x18C) into the
// +0x240 lag, probes the ground slope ahead of the target actor (cfCamProbeVec
// samples) and cliff edges in front of it, then steers the pitch offset +0x21C
// (rate +0x220/+0x234) from the slope. Returns whether the eye distance error
// exceeded the tolerance.
bool cfCam_nop2194(cf::CfCamFollow* self, void* arg) {
    ml::CVec3* target = static_cast<ml::CVec3*>(arg);
    ml::CVec3 dir;
    ml::CVec3 rel;
    ml::CVec3 vel;
    ml::CVec3 probe;
    ml::CVec3 slope;
    ml::CVec3 base;
    ml::CVec3 fwd;
    ml::CVec3 unused;
    ml::CVec3 hitPos;
    ml::CVec3 hitAux;
    ml::CVec3 from;
    ml::CVec3 up;
    ml::CVec3 toEye;
    int fallMode;
    int probeMode;
    bool far;
    void* owner;
    int missCount;
    int dropCount;
    int lowIdx;
    int low2Idx;
    int aiming;
    f32 speed;
    f32 blend;
    f32 slopeRate;
    noopAnimVec3(&dir);
    subVec3f(&toEye.x, &self->mEye.x, &target->x);
    copyVec3Words(&dir, &toEye);
    dir.y = 0.0f;
    f32 dist = VecMath_NormalizeRetMag(&dir);
    if (cfCam_maskUnk1D4((int)self, 0x200000) != 0) {
        return false;
    }
    f32 horiz = self->unk244 * cosAnimFIdx(self->field_0x180.x);
    f32 distErr = dist - horiz;
    far = cfCam_absFloat(&distErr) > 0.01f;
    cfCam_andcUnk1D4(self, 0x4000000);
    if (cf::CfGameManager::isGlobalCamFlagSet(0x200)) {
        return far;
    }

    int manual = 0;
    if (cfCam_padAbsent((int)self) || cfCam_testPad100(self) ||
        cfCam_maskUnk1D4((int)self, 0x100000) != 0) {
        manual = 1;
    }
    if (manual != 0) {
        if (self->unk164 != 0) {
            ml::CVec3 offset;
            self->mEye.x += self->field_0x18C.x;
            self->mEye.z += self->field_0x18C.z;
            cfCam_buildOffset(&offset, self, target, &self->field_0x180.x, self->unk244);
            copyVec3Words(&self->mEye, &offset);
        }
    } else {
        if (far) {
            f32 step;
            if (cfCam_absFloat(&distErr) > 0.05f) {
                step = distErr;
            } else {
                step = 0.5f * distErr;
            }
            self->mEye.x -= dir.x * step;
            self->mEye.z -= dir.z * step;
        }
        if (cfCam_maskUnk1D4((int)self, 0x400) != 0 && cfCam_maskUnk1D4((int)self, 0x800) == 0) {
            subVec3f(&rel.x, &self->mEye.x, &target->x);
            f32 radius = self->unk244;
            f32 pitch = self->field_0x180.x;
            f32 yaw = cfCam_yawFromVec(&rel);
            if (cfCam_clampHeading(self, &yaw) != 0) {
                pitch = wrapAnglePi(pitch);
                yaw = wrapAnglePi(yaw);
                f32 horiz = radius * cosAnimFIdx(pitch);
                self->mEye.x = horiz * sinAnimFIdx(yaw) + target->x;
                self->mEye.z = horiz * cosAnimFIdx(yaw) + target->z;
                self->field_0x180.y = yaw;
            }
        }
    }

    if (self->unk164 != 0) {
        copyVec3f(&vel, &self->field_0x18C);
        VecMath_NormalizeRetMag(&vel);
        copyVec3Words(&vel, &self->field_0x18C);
        vel.y = 0.0f;
        f32 hspeed = VecMath_NormalizeRetMag(&vel);
        f32 facing = dotVec3f(&vel.x, &dir.x);

        void* child = cfCam_loadUnkC4(self->unk164);
        fallMode = 0;
        int falling = 0;
        if (child != 0 && cfCam_getBit19_0C(child) != 0 && self->field_0x18C.y < 0.0f) {
            falling = 1;
        }
        if (falling != 0 && cf::CfGameManager::isSceneReadyForInput() != 0) {
            fallMode = 1;
        }

        blend = 0.09f;
        if (hspeed > 0.06f) {
            if (cfCam_absFloat(&facing) > 0.1f) {
                if (hspeed > 0.1f) {
                    self->unk240 += 0.05f;
                } else {
                    self->unk240 += 0.01f;
                }
                if (self->unk240 > cfCamVar_0p5f_alt3) {
                    self->unk240 = cfCamVar_0p5f_alt3;
                }
            }
        } else if (hspeed < 0.01f) {
            self->unk240 -= 0.1f * self->unk240;
            if (cfCam_absFloat(&self->unk240) < 0.01f) {
                self->unk240 = 0.0f;
            }
        }

        copyVec3Words(&vel, &self->field_0x18C);
        speed = VecMath_NormalizeRetMag(&vel);
        owner = MapFx_ResolveOwner(self->unk164);
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(owner);
        int canProbe = 0;
        probeMode = 0;
        if (owner != 0 && fallMode == 0 &&
            cfCam_queryVoxArts(static_cast<cf::CVoiceRec*>(owner), 4) == 0 &&
            cfCam_canAimFree(self) != 0 && cfCam_maskUnk1D4((int)self, 8) == 0 &&
            cfCam_maskUnk1D4((int)self, 0x400) == 0 &&
            cfCam_testUnk04M((int)self, 0x1000000) == 0) {
            canProbe = 1;
        }
        if (canProbe != 0 && cf::CfGameManager::isSceneReadyForInput() != 0) {
            probeMode = 1;
        }
        bool timer = cf::CfGameManager::isTimerActive();
        if (cfCam_padAbsent((int)self)) {
            cfCam_setClear04(self, 0x100000, 1);
        } else if (speed >= 0.01f) {
            cfCam_andcUnk04(self, 0x100000);
        }

        f32 slopeY = vel.y;
        missCount = 0;
        dropCount = 0;
        slopeRate = self->unk230;
        if (cfCam_maskUnk1D4((int)self, 0x40) == 0 && cfCam_maskUnk1D4((int)self, 0x80) != 0 &&
            cf::CfGameManager::getEffectFlagState() != 0 && cfCam_maskUnk1D4((int)self, 1) == 0 &&
            speed > 0.01f) {
            f32 low = 1.0f;
            f32 low2 = low;
            lowIdx = 0;
            low2Idx = 0;
            ml::CVec3 lift;
            ml::CVec3 pts[4];
            cfCam_psAddVec3(probe, (nw4r::math::VEC3*)actor->CfObject_getPosVector(),
                            (nw4r::math::VEC3*)writeVec3f(&lift, 0.0f, 1.1f, 0.0f));
            noopAnimVec3(&pts[0]);
            noopAnimVec3(&pts[1]);
            noopAnimVec3(&pts[2]);
            noopAnimVec3(&pts[3]);
            int count = 0;
            ml::CVec3* pt = pts;
            for (int i = 0; i < 4; i++) {
                probe.x += 0.8f * vel.x;
                probe.z += 0.8f * vel.z;
                if (cfCam_probeKeepClosest(&probe, 0x44A05, -5.0f, 0.0f) == 0) {
                    break;
                }
                copyVec3Words(pt, cfCamProbeVec);
                f32 w = cfCamProbeWeights[1];
                if (w <= low) {
                    low2 = low;
                    low2Idx = lowIdx;
                    low = w;
                    lowIdx = i;
                } else if (w < low2) {
                    low2 = w;
                    low2Idx = i;
                }
                probe.y = 1.1f + cfCamProbeVec[1];
                count++;
                pt++;
            }
            if (count >= 2) {
                subVec3f(&slope.x, &pts[count - 1].x, &pts[0].x);
                if (lowIdx > low2Idx) {
                    ml::CVec3 d;
                    subVec3f(&d.x, &pts[lowIdx].x, &pts[low2Idx].x);
                    copyVec3Words(&slope, &d);
                } else if (lowIdx == 0 && low2Idx == 0) {
                    ml::CVec3 d;
                    subVec3f(&d.x, &pts[1].x, &pts[0].x);
                    copyVec3Words(&slope, &d);
                }
                VecMath_NormalizeRetMag(&slope);
                f32 w = 0.7f * low + 0.3f * low2;
                if (w < 0.96f) {
                    slopeRate = 0.8f * w + 0.2f * self->unk230;
                } else {
                    slopeRate = 0.4f * w + 0.6f * self->unk230;
                }
                slopeY = slope.y;
            }
        }

        if (cfCam_maskUnk1D4((int)self, 0x40) == 0 && probeMode != 0 && !timer &&
            cfCam_testUnk04M((int)self, 0x100000) == 0 &&
            cf::CfGameManager::getEffectFlagState() != 0 && cfCam_getE24Bit6() == 0 &&
            !cf::CfGameManager::isSceneActive() && cfCam_maskUnk1D4((int)self, 1) == 0 &&
            speed > 0.01f) {
            copyVec3f(&base, actor->CfObject_getPosVector());
            if (cfCam_maskUnk1D4((int)self, 0x40000) != 0) {
                base.y += 1.8f;
            } else {
                base.y += 1.1f;
            }
            subVec3f(&fwd.x, &base.x, &self->field_0x34.x);
            if (cfCam_isVecNear0(&fwd) != 0) {
                f32 heading = actor->cf::CfObject::CfObject_getMoveHeadAngle();
                fwd.x = sinAnimFIdx(heading);
                fwd.z = cosAnimFIdx(heading);
            } else {
                fwd.y = 0.0f;
                VecMath_NormalizeInPlace(&fwd);
            }
            noopAnimVec3(&unused);
            noopAnimVec3(&hitPos);
            noopAnimVec3(&hitAux);
            noopAnimVec3(&from);
            ml::CVec3 start;
            ml::CVec3 back;
            scaleVec3f(&back.x, &fwd.x, 7.0f);
            cfCam_psAddVec3(start, *actor->CfObject_getPosVector(), back);
            copyVec3Words(&from, &start);
            bool blocked = false;
            f32 h = 0.4f;
            for (int i = 0; i < 8; i++) {
                ml::CVec3 b;
                ml::CVec3 a;
                writeVec3f(&up, 0.0f, h, 0.0f);
                cfCam_psAddVec3(a, from, up);
                cfCam_psAddVec3(b, *actor->CfObject_getPosVector(), up);
                blocked |= cfCam_probeCamPos(&b, &a, 0x44A05);
                h += 0.1f;
            }
            if (!blocked) {
                f32 dropLimit = lbl_eu_8066AF20;
                for (int i = 0; i < 8; i++) {
                    copyVec3Words(&from, &base);
                    ml::CVec3 step;
                    scaleVec3f(&step.x, &fwd.x, 1.0f);
                    addVec3f(&base.x, &step.x);
                    ml::CVec3 ahead;
                    cfCam_psAddVec3(ahead, base, fwd);
                    if (cfCam_probeCamPos(&ahead, &from, 0x4A05) != 0) {
                        break;
                    }
                    if (cfCam_probeKeepClosest(&base, 0x4A05, -5.0f, 0.0f) == 0) {
                        missCount++;
                        if (missCount >= 2) {
                            break;
                        }
                        continue;
                    }
                    cfCam_copyProbeHit(&hitPos, &hitAux);
                    if (hitAux.y < dropLimit) {
                        ml::CVec3 edge;
                        ml::CVec3 far10;
                        scaleVec3f(&far10.x, &fwd.x, 10.0f);
                        cfCam_psAddVec3(edge, base, far10);
                        if (cfCam_probeCamPos(&edge, &from, 0x4A05) != 0) {
                            break;
                        }
                    }
                    if (hitAux.y < dropLimit) {
                        dropCount++;
                    } else {
                        missCount = 0;
                        dropCount = 0;
                        hitPos.y += 1.1f;
                        base.y = hitPos.y;
                    }
                }
                if (dotVec3f(&fwd.x, &vel.x) < 0.0f) {
                    missCount = 0;
                }
            }
        }

        if (cfCam_maskUnk1D4((int)self, 0x40000) != 0) {
            missCount = 0;
        }
        aiming = cfCam_maskUnk1D4((int)self, 0x400);
        f32 pitchOfs = cfCam_mulSda2Const(self->field_0x180.x) - cfCamVar_7p5f;
        f32 pitch = pitchOfs + self->unk21C;
        cfCam_setClear1D4(self, 0x4000000, facing > 0.0f);
        f32 scale = 1.0f;
        if (self->unk164 != 0 && self->unk164->CfObject_getCurrentTarget() != 0) {
            f32 v = cfCam_getFloat14(self->unk164->CfObject_getCurrentTarget());
            scale = v;
            if (v > 3.0f) {
                scale = 3.0f;
            } else if (v < 0.1f) {
                scale = 0.1f;
            }
        }
        if (missCount < 2) {
            self->unk258 = 0;
        }

        if (probeMode != 0 && (missCount >= 2 || dropCount >= 4)) {
            if (cf::CfGameManager::getNullPtrC(8) != 0) {
                CmText_VariadicNoop(0xC0, 0x70, lbl_eu_804FB4F0 + 0x85,
                                    missCount > dropCount ? missCount : dropCount);
            }
            if (missCount >= 2) {
                self->unk258 += 2;
            } else {
                self->unk258 += 1;
            }
            s16 n = self->unk258;
            s16 c;
            if (n < 0) {
                c = 0;
            } else {
                c = 0x1000;
                if (n <= 0x1000) {
                    c = n;
                }
            }
            self->unk258 = c;
            if (self->unk258 >= 2) {
                cfCam_setClear04(self, 0x10000, 1);
                if (pitch < 35.0f) {
                    self->unk21C += 1.0f;
                }
            }
        } else if (speed > 0.01f && (probeMode != 0 || aiming != 0)) {
            f32 decay = 0.25f;
            if (cfCam_testUnk04M((int)self, 0x10000) != 0) {
                decay *= 8.0f;
            }
            if (aiming != 0) {
                blend = 0.8f;
            } else {
                blend = cfCam_sineBlend((void*)1, slopeRate);
            }
            if (!(cfCam_maskUnk1D4((int)self, 0x200) != 0 && speed < 0.25f)) {
                if (cfCam_absFloat(&slopeY) < 0.06f && aiming == 0) {
                    if (self->unk234 <= 0.01f) {
                        self->unk234 = cfCam_absFloat(&self->unk21C) / 30.0f;
                    } else {
                        f32 r = cfCam_absFloat(&self->unk21C) / 30.0f;
                        if (r > self->unk234) {
                            self->unk234 = r;
                        }
                    }
                    if (0.0f == self->unk21C) {
                        self->unk21C = 0.0f;
                    } else if (self->unk21C > 0.0f) {
                        self->unk21C -= self->unk234 * scale;
                        if (self->unk21C < 0.0f) {
                            self->unk21C = 0.0f;
                            self->unk234 = 0.0f;
                        }
                    } else if (self->unk21C < 0.0f) {
                        self->unk21C += self->unk234 * scale;
                        if (self->unk21C > 0.0f) {
                            self->unk21C = 0.0f;
                            self->unk234 = 0.0f;
                        }
                    }
                    if (cfCam_testUnk04M((int)self, 0x10000) != 0 &&
                        cfCam_absFloat(&self->unk21C) <= ml::epsilon) {
                        cfCam_andcUnk04(self, 0x10000);
                    }
                } else {
                    f32 gain = 2.0f / cfCamVar_30p0f_alt3;
                    if (aiming != 0) {
                        if (cfCam_absFloat(&self->field_0x18C.y) > cfCam_absFloat(&self->field_0x18C.x) &&
                            cfCam_absFloat(&self->field_0x18C.y) > cfCam_absFloat(&self->field_0x18C.z)) {
                            slopeY = 10.0f * self->field_0x18C.y;
                            if (slopeY > 0.3f) {
                                slopeY = 0.3f;
                            } else if (slopeY < -0.3f) {
                                slopeY = -0.3f;
                            } else if (cfCam_absFloat(&self->field_0x18C.y) < 0.005f) {
                                slopeY = 0.0f;
                            }
                        } else {
                            slopeY = 0.0f;
                        }
                    } else if (facing > 0.0f) {
                        slopeY = -slopeY;
                    }
                    int settling = 0;
                    if (cfCam_testUnk04M((int)self, 0x10000) != 0 && self->unk21C > cfCamVar_30p0f_alt2) {
                        settling = 1;
                    }
                    int canMove = 1;
                    if (!(blend >= 0.05f) && cfCam_testUnk04M((int)self, 0x10000) == 0) {
                        canMove = 0;
                    }
                    if (settling != 0) {
                        if (self->unk21C > 0.0f) {
                            self->unk21C -= decay;
                            if (self->unk21C <= cfCamVar_30p0f_alt2) {
                                cfCam_andcUnk04(self, 0x10000);
                            }
                        }
                    } else if (slopeY > 0.0f) {
                        f32 limit = cfCamVar_20p0f_alt3 * blend;
                        cfCam_scaleClamp(&self->unk220, -limit - pitch,
                                         scale * (cfCamVar_20p0f_alt3 * (-slopeY * gain)), scale);
                        f32 d = self->unk220;
                        if (pitch > -limit && canMove != 0) {
                            pitch += d;
                            self->unk21C += d;
                            if (pitch < -limit) {
                                self->unk21C = -limit - pitchOfs;
                                cfCam_andcUnk04(self, 0x10000);
                            }
                        } else if (pitch < -limit && canMove != 0 && pitchOfs > -limit) {
                            pitch -= d;
                            self->unk21C -= d;
                            if (pitch > -limit) {
                                self->unk21C = -limit - pitchOfs;
                                cfCam_andcUnk04(self, 0x10000);
                            }
                        }
                    } else if (slopeY < 0.0f) {
                        f32 limit = 1.2f * (cfCamVar_30p0f_alt2 * blend);
                        cfCam_scaleClamp(&self->unk220, limit - pitch,
                                         scale * (cfCamVar_30p0f_alt2 * (-slopeY * gain)), scale);
                        f32 d = self->unk220;
                        if (pitch < limit && canMove != 0) {
                            pitch += d;
                            self->unk21C += d;
                            if (pitch > limit) {
                                self->unk21C = limit - pitchOfs;
                            }
                        } else if (pitch > limit && canMove != 0 && pitchOfs < limit) {
                            pitch -= d;
                            self->unk21C -= d;
                            if (pitch < limit) {
                                self->unk21C = limit - pitchOfs;
                                cfCam_andcUnk04(self, 0x10000);
                            }
                        }
                    } else if (0.0f == self->unk21C) {
                        self->unk21C = 0.0f;
                    } else if (self->unk21C > 0.0f) {
                        self->unk21C -= 0.5f;
                        if (self->unk21C < 0.0f) {
                            self->unk21C = 0.0f;
                            self->unk234 = 0.0f;
                        }
                    } else if (self->unk21C < 0.0f) {
                        self->unk21C += 0.5f;
                        if (self->unk21C > 0.0f) {
                            self->unk21C = 0.0f;
                            self->unk234 = 0.0f;
                        }
                    }
                }
            }
        } else if (fallMode != 0) {
            if (cfCam_canAimFree(self) != 0) {
                if (ScnRes_VertRayForward_E398(self->unk164->CfObject_getPosVector(), 0x44A03, 0, 0,
                                               -2.0f, 0.0f) > 0) {
                    blend = 0.02f;
                }
                f32 maxPitch = cfCamVar_45p0f;
                f32 d = blend * (-vel.y * maxPitch);
                pitch += d;
                self->unk21C += d;
                if (pitch > maxPitch) {
                    self->unk21C = maxPitch - pitchOfs;
                }
            }
            cfCam_setClear04(self, 0x10000, 1);
        }
    }
    return far;
}
extern "C" int cfCam_getBit19_0C(void* self) {
    return (*reinterpret_cast<u32*>(reinterpret_cast<char*>(self) + 12) >> 19) & 1;
}
extern "C" int cfCam_getE24Bit6() {
    return (gmGameFlags >> 6) & 1;
}
// cf::CfObject base virtuals (retail: li r3,0; blr / li r3,1; blr)
void* cf::CfObject::CfObject_getCurrentTarget() { return 0; }
extern "C" f32 cfCam_getFloat14(void* self) { return *reinterpret_cast<f32*>(reinterpret_cast<char*>(self) + 20); }
// cfCam_buildOffset: follow-camera offset vector builder. With the 0x200 script
// gate set (nonzero), out just copies the +0x34 position. Otherwise dir is blended
// toward self+0x28 by a yaw-scaled normalized XZ direction, lifted by the
// pitch sine term clamped by the sign-gated constants.
void cfCam_buildOffset(ml::CVec3* out, cf::CfCamFollow* self,
                                        const ml::CVec3* dir, const f32* angles,
                                        float f) {
    if (cf::CfGameManager::isGlobalCamFlagSet(0x200) != 0) {
        copyVec3f(out, &self->field_0x34);
        return;
    }
    f32 lift = f * sinAnimFIdx(angles[0]);
    f32 push = f * cosAnimFIdx(angles[0]);
    if (cfCamTuneInitFlag != 0) {
        if (angles[0] < 0.0f) {
            lift = 0.8f * sinAnimFIdx(angles[0]);
        } else {
            lift *= 1.25f;
        }
    } else {
        if (angles[0] < 0.0f) {
            lift *= cfCamVar_1p25f;
        } else {
            lift *= 1.25f;
        }
    }
    ml::CVec3 blend;
    subVec3f(&blend.x, &self->mEye.x,
                  reinterpret_cast<const f32*>(dir));
    blend.y = 0.0f;
    VecMath_NormalizeInPlace(&blend);
    ml::CVec3 res;
    noopAnimVec3(&res);
    res.x = blend.x * push + dir->x;
    res.z = blend.z * push + dir->z;
    res.y = dir->y + lift;
    copyVec3f(out, &res);
}
// cfCam_groundReset: collision-adjusted camera reset helper. Probes arg3 against
// a copy of itself lowered by sCamGroundProbeOffsetY (ScnRes_SegQueryForward_E348, mask
// 0x40000). On a hit: v1/v2 are seeded by cfCam_seedProbeVec, arg4 takes v1 and
// its y bumps by sCamGroundProbeOffsetY, the 0x80570A74 / 0x80570A80 globals are
// refreshed, and when the CfGameManager state gate (8) is set the 0x90/0x120
// message at lbl_eu_804FB4F0+0x92 is emitted. Otherwise arg4 just copies
// arg2. The 0x4000 flag is set on arg1 via cfCam_setClear1D4 with the hit bit.
int cfCam_groundReset(cf::CfCamFollow* arg1, ml::CVec3* arg2, ml::CVec3* arg3,
                  ml::CVec3* arg4) {
    int result = 0;
    ml::CVec3 tmp;
    copyVec3f(&tmp, arg2);
    tmp.y = tmp.y - sCamGroundProbeOffsetY;
    if (ScnRes_SegQueryForward_E348(arg3, &tmp, 0, 0x40000, 0) != 0) {
        ml::CVec3 v1;
        ml::CVec3 v2;
        noopAnimVec3(&v1);
        noopAnimVec3(&v2);
        cfCam_seedProbeVec(&v1, &v2);
        copyVec3Words(arg4, &v1);
        arg4->y = arg4->y + sCamGroundProbeOffsetY;
        copyVec3Words(cfCamDebugVecA, arg4);
        copyVec3Words(cfCamDebugVecB, &v2);
        result = 1;
        if (cf::CfGameManager::getNullPtrC(8) != 0) {
            CmText_VariadicNoop(0x90, 0x120, lbl_eu_804FB4F0 + 0x92);
        }
    } else {
        copyVec3Words(arg4, arg2);
    }
    cfCam_setClear1D4(arg1, 0x4000, result);
    return result;
}
// cfCam_correctCamGround: follow-camera ground correction. Probes arg2 against the
// copied target (ScnRes_SegQueryForward_E348, mask 0x4a03); on a hit it scans the probe
// result list (ScnRes_GetEntryPtr_E50C/520), picks blended positions, and rewrites the
// out vector via copyVec3Words. Later blocks handle the 0x40-flag snap and
// the final downward ground clamp (ScnRes_VertRayForward_E398).
extern "C" int cfCam_correctCamGround(cf::CfCamFollow* self, ml::CVec3* arg2, ml::CVec3* out,
                                      ml::CVec3* pos, int reset) {
    ml::CVec3 copyE0;   // 0xE0: verbatim copy of out
    ml::CVec3 vD4;      // 0xD4: seeded by cfCam_seedProbeVec / follow-source pos
    ml::CVec3 vC8;      // 0xC8: seeded by cfCam_seedProbeVec / follow-source aim
    ml::CVec3 vBC;      // 0xBC: working blend result fed to ColiQuerySegment
    ml::CVec3 dirB0;    // 0xB0
    ml::CVec3 snapA4;   // 0xA4: 0x40-flag snap source
    ml::CVec3 snap98;   // 0x98: 0x40-flag snap ground point
    ml::CVec3 clamp8C;  // 0x8C
    ml::CVec3 clamp80;  // 0x80: final downward-clamp ground point
    ml::CVec3 diff74;   // 0x74
    ml::CVec3 diff68;   // 0x68
    ml::CVec3 tmp5C;    // 0x5C
    ml::CVec3 tmp50;    // 0x50
    ml::CVec3 tmp44;    // 0x44
    ml::CVec3 tmp38;    // 0x38
    ml::CVec3 tmp2C;    // 0x2C
    ml::CVec3 tmp20;    // 0x20
    ml::CVec3 tmp14;    // 0x14
    ml::CVec3 tmp8;     // 0x08

    cfCam_andcUnk04(self, 0x80000);
    copyVec3f(&copyE0, out);
    noopAnimVec3(&vD4);
    noopAnimVec3(&vC8);
    copyVec3f(&vBC, out);
    f32 dy = out->y - arg2->y;
    int gt = dy > 0.0f ? 1 : 0;
    // (retail neg/or/srwi idiom)
    int probe = ScnRes_SegQueryForward_E348(arg2, &copyE0, 0x4a03, 0, 0);
    int hit = (int)(((unsigned int)(-(int)probe) | (unsigned int)probe) >> 31);
    int useBlend = 1;
    int allowSnap = 0;
    int result = 0;

    if (hit != 0) {
        cfCam_seedProbeVec(&vD4, &vC8);
        ScnRes_SegQueryForward_E348(arg2, &copyE0, 0x4a03, 0, 1);
        int count = ScnRes_GetEntryCount_E4AC();
        int rowId = 0x80;
        for (int i = 0; i < count; i++) {
            ml::CVec3* pos = ScnRes_GetEntryPtr_E50C(i);
            ml::CVec3* info = ScnRes_GetEntryHead2_E520(i);
            if (gt != 0 && info->y < -0.9f) {
                useBlend = 0;
            }
            subVec3f(&diff74.x, &pos->x, &arg2->x);
            f32 distA = cfCam_vecLength(&diff74);
            subVec3f(&diff68.x, &pos->x, &copyE0.x);
            f32 distB = cfCam_vecLength(&diff68);
            if (cf::CfGameManager::getNullPtrC(8) != 0) {
                CmText_VariadicNoop(0x30, rowId, lbl_eu_804FB4F0 + 0x98, pos->x,
                              pos->y, pos->z, info->x, info->y, info->z, distA,
                              distB);
            }
            rowId += 0x10;
        }
    }

    if (hit != 0 && cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x4040) != 0) {
        if (ScnRes_SegQueryForward_E348(arg2, &copyE0, 0x404a03, 0, 0) == 0
            && self->field_0x180.x >= 0.0f) {
            void* actor = func_800BBC0C(self->unk164);
            if (actor != 0 && cfCam_loadUnkC4(self->unk164) != 0) {
                cfCam_loadUnkC4(self->unk164);
                cfCam_getFloat4F8(actor);
            }
            if (out->y > vD4.y + cfCamVar_0p5f) {
                hit = 0;
            } else if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x10002)
                       == 0) {
                hit = 0;
            }
        }
    }

    if (hit != 0) {
        scaleVec3f(&tmp50.x, &vC8.x, cfCamVar_0p5f);
        cfCam_psAddVec3(reinterpret_cast<nw4r::math::VEC3*>(&tmp5C),
                      reinterpret_cast<const nw4r::math::VEC3*>(&vD4),
                      reinterpret_cast<const nw4r::math::VEC3*>(&tmp50));
        copyVec3Words(&vBC, &tmp5C);
    }

    cf::CfCamFollow* cam = cfCam_getActiveCam();
    int enumRet = ColiQuerySegment(cam, arg2, &vBC, 5, 0);
    f32 scale = cfCamVar_0p5f;
    if (hit != 0 || enumRet != 0) {
        if (enumRet != 0) {
            copyVec3Words(&vD4, cfCam_getPlus60(cfCam_getActiveCam()));
            copyVec3Words(&vC8, cfCam_getPlus6C(cfCam_getActiveCam()));
            useBlend = 1;
        }
        if (useBlend != 0) {
            scaleVec3f(&tmp38.x, &vC8.x, cfCamVar_0p5f);
            cfCam_psAddVec3(reinterpret_cast<nw4r::math::VEC3*>(&tmp44),
                          reinterpret_cast<const nw4r::math::VEC3*>(&vD4),
                          reinterpret_cast<const nw4r::math::VEC3*>(&tmp38));
            copyVec3Words(out, &tmp44);
        } else {
            // No usable blend source: fall back to the normalized
            // arg2 - copy direction scaled by cfCamVar_0p5f.
            subVec3f(&dirB0.x, &arg2->x, &copyE0.x);
            VecMath_NormalizeInPlace(&dirB0);
            scaleVec3f(&tmp20.x, &dirB0.x, cfCamVar_0p5f);
            cfCam_psAddVec3(reinterpret_cast<nw4r::math::VEC3*>(&tmp2C),
                          reinterpret_cast<const nw4r::math::VEC3*>(&vD4),
                          reinterpret_cast<const nw4r::math::VEC3*>(&tmp20));
            copyVec3Words(out, &tmp2C);
        }
        result = 1;
        cfCam_setClear04(self, 8, 1);
        if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x100) != 0
            && cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x4000) != 0) {
            allowSnap = 1;
        }
    }

    if (hit != 0 || allowSnap != 0) {
        if (ScnRes_RegPassSelect_E2E8((const f32*)out, 0x404a03, 0, 1) != 0) {
            noopAnimVec3(&snapA4);
            noopAnimVec3(&snap98);
            ScnRes_CopyEntryHead(&snapA4, 0);
            ScnRes_CopyEntryMid(&snap98, 0);
            int ok = 1;
            if (cfCam_maskUnk1D4(reinterpret_cast<int>(self), 0x40) == 0) {
                if (gt != 0) {
                    if (snap98.y < -0.999f) {
                        ok = 0;
                    }
                } else if (ScnRes_GetEntryCount_E4AC() >= 2
                           && cfCam_absFloat((const f32*)&snap98) < 0.999f) {
                    ok = 0;
                }
            }
            if (ok != 0) {
                scaleVec3f(&tmp8.x, &snap98.x, scale);
                cfCam_psAddVec3(reinterpret_cast<nw4r::math::VEC3*>(&tmp14),
                              reinterpret_cast<const nw4r::math::VEC3*>(&snapA4),
                              reinterpret_cast<const nw4r::math::VEC3*>(&tmp8));
                copyVec3Words(out, &tmp14);
                result = 1;
                if (cf::CfGameManager::getNullPtrC(8) != 0) {
                    CmText_VariadicNoop(0x10, 0x170, lbl_eu_804FB4F0 + 0xc6,
                                  snap98.x, snap98.y, snap98.z);
                }
            }
        }
    }

    // Final downward ground clamp: lower the out height when the probe
    // reports ground above it.
    f32 lift = cfCamVar_0p5f - 0.005f;
    if (ScnRes_VertRayForward_E398(out, 0x404a03, 0, 0, -lift, lbl_eu_8066AF20) != 0) {
        noopAnimVec3(&clamp8C);
        noopAnimVec3(&clamp80);
        ScnRes_CopyEntryHead(&clamp8C, 0);
        ScnRes_CopyEntryMid(&clamp80, 0);
        if (clamp80.y > 0.8f && clamp80.z + lift > out->y) {
            out->y = clamp80.z + lift;
        }
    }
    return result;
}
extern "C" void cfCam_copyToPlus10(void* dst, const void* src) {
    copyVec3Words(static_cast<char*>(dst) + 16, const_cast<void*>(src));
}
// cfCam_offsetFromDir: build the follow-camera offset vector from a direction
// vec3 `d` and a distance `f`. The result temp starts zeroed, then:
//   tmp[0] = (f*cos(d[0])) * -sin(d[4]);  tmp[2] = (f*cos(d[0])) * -cos(d[4])
//   tmp[1] = f*sin(d[0]), clamped by sign: >= 0 scaled by 0x806662CC;
//   negative values scale by 0x80661B38, or by 0x80666318*sin(d[0]) when the
//   0x80663DE1 gate is set. `c` + tmp is summed into `a` (cfCam_psAddVec3).
extern "C" void cfCam_offsetFromDir(ml::CVec3* a, cf::CfCamFollow* b, ml::CVec3* c, const f32* d, float f) {
    f32 tmp[3];
    noopAnimVec3(tmp);
    f32 s = f * cosAnimFIdx(d[0]);
    tmp[0] = s * -sinAnimFIdx(d[1]);
    tmp[2] = s * -cosAnimFIdx(d[1]);
    tmp[1] = f * sinAnimFIdx(d[0]);
    if (tmp[1] >= 0.0f) {
        tmp[1] *= 1.25f;
    } else if (cfCamTuneInitFlag != 0) {
        tmp[1] = sinAnimFIdx(d[0]) * 0.8f;
    } else {
        tmp[1] *= cfCamVar_1p25f;
    }
    cfCam_psAddVec3(reinterpret_cast<nw4r::math::VEC3*>(a),
                  reinterpret_cast<const nw4r::math::VEC3*>(c),
                  reinterpret_cast<const nw4r::math::VEC3*>(tmp));
}
// propagateFollowParam (vtable slot 0x68): with a source object, resolve its
// aim point (cfCam_pickFollowAim, same src/pos/sel arguments passed straight
// through - retail leaves r4-r6 untouched) into the +0x28 vec3 and mirror it
// into +0x34. copyVec3Words returns its dst, feeding the second copy.
extern "C" void propagateFollowParam(cf::CfCamFollow* self, cf::CfObject* src, ml::CVec3* pos, int sel) {
    if (src != 0) {
        ml::CVec3 aim;
        cfCam_pickFollowAim(&aim, src, pos, sel);
        copyVec3Words(&self->field_0x34, copyVec3Words(&self->mEye, &aim));
    }
}
// cfCam_copyCamState: dynamic_cast the source object to the camera-state type and,
// on success, copy its state block (positions + the 0x1E0 float) into the
// follow camera. The final copy reuses the +0x40 vector as the source for
// self's +0x10 slot.
extern "C" void cfCam_copyCamState(cf::CfCamFollow* self, cf::CfObject* src) {
    cf::CfCamFollow* state = static_cast<cf::CfCamFollow*>(
        __dynamic_cast(src, 0, &__RTTI__Q22cf11CfCamFollow, &lbl_eu_80661B30, 0));
    if (state != NULL) {
        cf::CfCamFollow* dst = self;
        copyVec3Words(&dst->field_0x34, &state->field_0x34);
        copyVec3Words(&dst->mEye, &state->mEye);
        copyVec3Words(&dst->field_0x58, &state->field_0x58);
        copyVec3Words(&dst->field_0x40, &state->field_0x40);
        dst->unk1E0 = state->unk1E0;
        copyVec3Words(&dst->field_0x10, &state->field_0x40);
    }
}
// cfCam_dirToAngles: direction/angle follow adjustment. tmp = arg2 - arg1 (XZ
// plane work), len = XZ length (cfCam_xzLength), out[1] = yaw(tmp). Then
// atan2AnimFIdx fills out[0] = sin-scale with the scale/span chosen by the
// 0x80663DE1 gate, flag2 and flag3:
//   gate && flag2: tmp[1] >= 0 -> scale 0x80666318, span len; else scale
//   0x80663DD0, span 1.0
//   !gate && flag2: flag3 == 0 additionally scales tmp[1] by 0x80666318,
//   span is always len
void cfCam_dirToAngles(const ml::CVec3* arg1, const ml::CVec3* arg2, f32* out, int flag2, int flag3,
                   f32 heading) {
    // heading is an unused 6th parameter: retail callers load self->unk244 into
    // f1 before calling, but the body never reads it.
    (void)heading;
    f32 tmp[3];
    subVec3f(tmp, reinterpret_cast<const f32*>(arg2), reinterpret_cast<const f32*>(arg1));
    f32 len = cfCam_xzLength((const ml::CVec3*)tmp);
    out[1] = cfCam_yawFromVec((const ml::CVec3*)tmp);
    if (cfCamTuneInitFlag != 0) {
        if (flag2 != 0) {
            if (tmp[1] >= 0.0f) {
                tmp[1] *= 0.8f;
                out[0] = atan2AnimFIdx(tmp[1], len);
            } else {
                tmp[1] *= cfCamTuneScratch2;
                out[0] = atan2AnimFIdx(tmp[1], 1.0f);
            }
        }
    } else if (flag2 != 0) {
        if (flag3 != 0) {
            out[0] = atan2AnimFIdx(tmp[1], len);
        } else {
            tmp[1] *= 0.8f;
            out[0] = atan2AnimFIdx(tmp[1], len);
        }
    }
}
// cfCam_xzLength: XZ-plane length sqrt (len2 = x*x + z*z) with the nw4r FSqrt
// assert path (Warning on negative/NaN squared length) and 0 for non-positive
// len2. Written x*x + z*z so MWCC computes the fmadds addend (z*z) first and
// loads z (+8) before x (+0), matching retail.
extern "C" float cfCam_xzLength(const ml::CVec3* v) {
    float len2 = v->x * v->x + v->z * v->z;
    if (!(len2 >= 0.0f)) {
        nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
    }
    return len2 <= 0.0f ? 0.0f : len2 * nw4r::math::FrSqrt(len2);
}
// cfCam_applyBasis: build a follow-parameter vec3 - init a stack temp, scale it
// by the float arg via Env_BuildRotY, derive the follow offset with
// Env_MtxMulVec, then hand the result to cfCam_psAddVec3 (PS kernel in the .inl).
// noinline keeps the retail `bl cfCam_applyBasis` inside cfCam_pickFollowAim.
extern "C" void cfCam_applyBasis(void* a, void* b, void* c, float f) {
    nw4r::math::VEC3 tmp2;
    nw4r::math::MTX33 tmp1; // larger stack slot - retail reserves extra frame space here
    nopFunc(&tmp1);
    Env_BuildRotY(&tmp1, f);
    Env_MtxMulVec(&tmp2, &tmp1, (nw4r::math::VEC3*)c);
    cfCam_psAddVec3((nw4r::math::VEC3*)a, (const nw4r::math::VEC3*)b, &tmp2);
}
// Joint-name table (indexed by -sel in cfCam_pickFollowAim); the string
// literals land in .sdata2, the pointer table in .data.
const char* cfCamJointNamePtrTable[7] = {
    "", "JUhead", "JUhd_L", "JUhd_R", "JLhip", "JLft_L", "JLft_R",
};
// cfCam_pickFollowAim: pick a follow aim vector. src == 0 copies pos verbatim.
// Otherwise the source's aim body (slot 0xAC) seeds the working vector and
// sel picks a replacement: >0 uses the indexed position sample
// (CfObject_getPosSample, slot 0x12C); <0 indexes the cfCamJointNamePtrTable
// joint-name table into the named node matrix slot (CfObject_findNodeMatrix,
// slot 0x120); sel == 0 probes pos (cfCam_isVecNear0) and falls back to the
// sub-object position word (CfObject_getSubPosWord, slot 0x128). The chosen
// vector feeds the scaled camera basis transform (cfCam_applyBasis) using the
// slot-0xCC scale factor.
extern "C" void cfCam_pickFollowAim(ml::CVec3* out, cf::CfObject* src, ml::CVec3* pos, int sel) {
    if (src == 0) {
        copyVec3f(out, pos);
        return;
    }
    nw4r::math::MTX33 pad; // retail reserves this unused stack space
    nopFunc(&pad);
    ml::CVec3 cur;
    copyVec3f(&cur, src->CfObject_getPosVector());
    if (sel > 0) {
        ml::CVec3 v;
        cfCam_extractTrans(&v.x, reinterpret_cast<const float*>(src->CfObject_getPosSample(sel)));
        copyVec3Words(&cur, &v);
    } else if (sel < 0) {
        ml::CVec3 v;
        cfCam_extractTrans(&v.x, reinterpret_cast<const float*>(
                                 src->CfObject_findNodeMatrix(cfCamJointNamePtrTable[-sel])));
        copyVec3Words(&cur, &v);
    } else {
        if (cfCam_isVecNear0(reinterpret_cast<void*>(pos)) != 0) {
            const void* p = reinterpret_cast<const void*>(src->CfObject_getSubPosWord());
            if (p != 0) {
                ml::CVec3 v;
                cfCam_extractTrans(&v.x, static_cast<const float*>(p));
                copyVec3Words(&cur, &v);
            }
        }
    }
    cfCam_applyBasis(reinterpret_cast<nw4r::math::VEC3*>(out),
                  reinterpret_cast<nw4r::math::VEC3*>(&cur),
                  reinterpret_cast<nw4r::math::VEC3*>(pos), src->CfObject_getMoveHeadAngle());
}
void* cf::CfObject::CfObject_getPosSample(int) const { return 0; }

// cfCam_extractTrans: copy the translation column of a 3x4 matrix (row-major) into a vec3.
// Declare x/y/z first (FPR coloring x->f0, y->f1, z->f2), assign in reverse
// (loads descend), store forward (stores ascend) - MWCC_CASES §10158 shape.
// noinline keeps the retail `bl cfCam_extractTrans` inside cfCam_pickFollowAim.
extern "C" void cfCam_extractTrans(float* dst, const float* src) {
    float x, y, z;
    z = src[11];
    y = src[7];
    x = src[3];
    dst[0] = x;
    dst[1] = y;
    dst[2] = z;
}
void* cf::CfObject::CfObject_findNodeMatrix(const char*) const { return 0; }
// cfCam_xformAimPairInv: transform two aim vectors by the inverse camera matrix of a
// camera-position source. Builds an MTX34 on the stack, scales it by the
// source's vtable-slot-0xCC factor (cfCam_makeYRotMtx), stamps the slot-0xAC aim
// vector into the translation column (cfCam_setTransCol), inverts in place
// (cfCam_invertRigid), then maps dst1/dst2 through it via cfCam_multMtxVec + copy
// back. The source pointer is a cf::CfObject (slots 0xCC/0xAC).
void cfCam_xformAimPairInv(cf::CfObject* src, ml::CVec3* dst1, ml::CVec3* dst2) {
    if (src == 0) {
        return;
    }
    nw4r::math::MTX34 mtx;
    cfCam_nopCtorSlot(&mtx);
    cfCam_makeYRotMtx(mtx.a, src->CfObject_getMoveHeadAngle());
    cfCam_setTransCol(mtx.a, reinterpret_cast<const float*>(src->CfObject_getPosVector()));
    cfCam_invertRigid(&mtx);
    ml::CVec3 tmp1;
    cfCam_multMtxVec(&tmp1, mtx.mtx, dst1);
    copyVec3Words(dst1, &tmp1);
    ml::CVec3 tmp2;
    cfCam_multMtxVec(&tmp2, mtx.mtx, dst2);
    copyVec3Words(dst2, &tmp2);
}
// cfCam_makeYRotMtx: build a Y-rotation 3x4 matrix scaled by the angle argument.
// The lbl_eu_806662E4 factor converts the angle to the fixed-point index
// expected by the nw4r SinFIdx/CosFIdx kernels; translation column stays zero.
// Returns mtx like the other nw4r-style matrix builders.
float* cfCam_makeYRotMtx(float* mtx, float scale) {
    // Constant columns first: lets MWCC issue the SDA loads with the prologue
    // cluster and sink the stores after the trig calls like retail.
    float sinV = nw4r::math::SinFIdx(40.743664f * scale);
    float cosV = nw4r::math::CosFIdx(40.743664f * scale);
    mtx[0] = cosV;
    mtx[1] = 0.0f;
    mtx[2] = sinV;
    mtx[3] = 0.0f;
    mtx[4] = 0.0f;
    mtx[5] = 1.0f;
    mtx[6] = 0.0f;
    mtx[7] = 0.0f;
    mtx[8] = -sinV;
    mtx[9] = 0.0f;
    mtx[10] = cosV;
    mtx[11] = 0.0f;
    return mtx;
}
// Retail cfCam_setTransCol: fan a vec3 out to +0xC/+0x1C/+0x2C.
extern "C" void cfCam_setTransCol(float* mtx, const float* v) {
    mtx[3] = v[0];
    mtx[7] = v[1];
    mtx[11] = v[2];
}
// cfCam_invertRigid: in-place inverse of a rigid 3x4 transform: transpose the
// rotation and replace the translation with R^T * -t.
extern "C" void cfCam_invertRigid(nw4r::math::MTX34* m) {
    nw4r::math::VEC3 t(-m->_03, -m->_13, -m->_23);
    f32 tmp;
    tmp = m->_01; m->_01 = m->_10; m->_10 = tmp;
    tmp = m->_02; m->_02 = m->_20; m->_20 = tmp;
    tmp = m->_12; m->_12 = m->_21; m->_21 = tmp;
    m->_03 = m->_00 * t.x + m->_01 * t.y + m->_02 * t.z;
    m->_13 = m->_10 * t.x + m->_11 * t.y + m->_12 * t.z;
    m->_23 = m->_20 * t.x + m->_21 * t.y + m->_22 * t.z;
}
// cfCam_posFromLookat: compute the base camera position for a direction camera.
// Builds a direction frame from `dir` (cfCam_buildDirFrame), clamps the speed
// parameter against the .sdata threshold (floor: cfCamVar_8p0f), packs a
// (0, 0, speed) offset via writeVec3f, transforms it into world space
// (Env_MtxMulVec) and adds it to the lookat point (cfCam_psAddVec3).
extern "C" void cfCam_posFromLookat(ml::CVec3* out, ml::CVec3* lookat, const ml::CVec3* dir, f32 speed) {
    ml::CMat33 dirFrame;
    ml::CVec3 scaled;
    ml::CVec3 offset;

    nopFunc(&dirFrame);
    cfCam_buildDirFrame(&dirFrame, dir);

    // Clamp speed to its configured minimum.
    if (speed < cfCamVar_2p0f) {
        speed = cfCamVar_8p0f;
    }

    void* packed = writeVec3f(&offset, 0.0f, 0.0f, speed);
    Env_MtxMulVec(&scaled, &dirFrame, packed);
    cfCam_psAddVec3(reinterpret_cast<nw4r::math::VEC3*>(out),
                  reinterpret_cast<const nw4r::math::VEC3*>(lookat),
                  reinterpret_cast<const nw4r::math::VEC3*>(&scaled));
}
// cfCam_buildDirFrame: direction frame builder. Builds the base block
// [c,-s,A / s,c,A / A,A,B] from sin/cos of (K * dir->z), then twice
// left-multiplies the running block by an angle matrix whose junk row/column
// entries come from the .sdata constants (X-step then Y-step). Each step is
// evaluated bottom row first, matching retail's product ordering.
// noinline keeps the retail `bl cfCam_buildDirFrame` inside cfCam_posFromLookat; C linkage
// emits the flat retail symbol name.
extern "C" void cfCam_buildDirFrame(ml::CMat33* out, const ml::CVec3* dir) {
    f32 s1 = nw4r::math::SinFIdx(40.743664f * dir->z);
    f32 c1 = nw4r::math::CosFIdx(40.743664f * dir->z);
    out->m[0][0] = c1;
    out->m[0][1] = -s1;
    out->m[0][2] = 0.0f;
    out->m[1][0] = s1;
    out->m[1][1] = c1;
    out->m[1][2] = 0.0f;
    out->m[2][0] = 0.0f;
    out->m[2][1] = 0.0f;
    out->m[2][2] = 1.0f;

    // Step 1 (dir->x): LHS rows (B,A,A / A,c2,-s2 / A,s2,c2).
    f32 s2 = nw4r::math::SinFIdx(40.743664f * dir->x);
    f32 c2 = nw4r::math::CosFIdx(40.743664f * dir->x);
    ml::CMat33 n;
    n.m[2][0] = 0.0f * out->m[0][0] + s2 * out->m[1][0]
        + c2 * out->m[2][0];
    n.m[2][1] = 0.0f * out->m[0][1] + s2 * out->m[1][1]
        + c2 * out->m[2][1];
    n.m[2][2] = 0.0f * out->m[0][2] + s2 * out->m[1][2]
        + c2 * out->m[2][2];
    n.m[1][0] = 0.0f * out->m[0][0] + c2 * out->m[1][0]
        - s2 * out->m[2][0];
    n.m[1][1] = 0.0f * out->m[0][1] + c2 * out->m[1][1]
        - s2 * out->m[2][1];
    n.m[1][2] = 0.0f * out->m[0][2] + c2 * out->m[1][2]
        - s2 * out->m[2][2];
    n.m[0][0] = 1.0f * out->m[0][0] + 0.0f * out->m[1][0]
        + 0.0f * out->m[2][0];
    n.m[0][1] = 1.0f * out->m[0][1] + 0.0f * out->m[1][1]
        + 0.0f * out->m[2][1];
    n.m[0][2] = 1.0f * out->m[0][2] + 0.0f * out->m[1][2]
        + 0.0f * out->m[2][2];
    *out = n;

    // Step 2 (dir->y): LHS rows (c3,A,s3 / A,B,A / -s3,A,c3).
    f32 s3 = nw4r::math::SinFIdx(40.743664f * dir->y);
    f32 c3 = nw4r::math::CosFIdx(40.743664f * dir->y);
    ml::CMat33 n2;
    n2.m[2][0] = -s3 * out->m[0][0] + 0.0f * out->m[1][0]
        + c3 * out->m[2][0];
    n2.m[2][1] = -s3 * out->m[0][1] + 0.0f * out->m[1][1]
        + c3 * out->m[2][1];
    n2.m[2][2] = -s3 * out->m[0][2] + 0.0f * out->m[1][2]
        + c3 * out->m[2][2];
    n2.m[1][0] = 0.0f * out->m[0][0] + 1.0f * out->m[1][0]
        + 0.0f * out->m[2][0];
    n2.m[1][1] = 0.0f * out->m[0][1] + 1.0f * out->m[1][1]
        + 0.0f * out->m[2][1];
    n2.m[1][2] = 0.0f * out->m[0][2] + 1.0f * out->m[1][2]
        + 0.0f * out->m[2][2];
    n2.m[0][0] = c3 * out->m[0][0] + 0.0f * out->m[1][0]
        + s3 * out->m[2][0];
    n2.m[0][1] = c3 * out->m[0][1] + 0.0f * out->m[1][1]
        + s3 * out->m[2][1];
    n2.m[0][2] = c3 * out->m[0][2] + 0.0f * out->m[1][2]
        + s3 * out->m[2][2];
    *out = n2;
}
// cfCam_posMinusOff: like cfCam_posFromLookat, but subtracts the transformed offset
// from `pos` (out = pos - R*offset) instead of adding it to a lookat point.
extern "C" void cfCam_posMinusOff(ml::CVec3* out, ml::CVec3* pos, const ml::CVec3* dir, f32 speed) {
    ml::CMat33 dirFrame;
    ml::CVec3 scaled;
    ml::CVec3 offset;

    nopFunc(&dirFrame);
    cfCam_buildDirFrame(&dirFrame, dir);

    // Clamp speed to its configured minimum.
    if (speed < cfCamVar_2p0f) {
        speed = cfCamVar_8p0f;
    }

    void* packed = writeVec3f(&offset, 0.0f, 0.0f, speed);
    Env_MtxMulVec(&scaled, &dirFrame, packed);
    subVec3f(&out->x, &pos->x, &scaled.x);
}
// cfCam_vecToAngles: direction vector from `from` to `to` (tmp = to - from); the
// tmp length is returned, and the caller's vec gets a pitch/yaw pair via the
// sin-wrapper atan2AnimFIdx (out[1] negated).
extern "C" float cfCam_vecToAngles(const ml::CVec3* from, const ml::CVec3* to, float* out) {
    ml::CVec3 tmp;
    subVec3f(&tmp.x, &to->x, &from->x);
    float dist = cfCam_vecLength(&tmp);
    float r = VecMath_SafeSqrtF(tmp.x * tmp.x + tmp.z * tmp.z);
    out[0] = atan2AnimFIdx(tmp.y, r);
    out[1] = -atan2AnimFIdx(tmp.x, -tmp.z);
    return dist;
}
// cfCam_getActivePad: pick the active pad source - the remote GC pad when the
// 0x8000000 availability bit is set, otherwise the CfGameManager pad.
extern "C" CPad* cfCam_getActivePad(int controllerId) {
    if (cfCam_testUnk04M(controllerId, 0x8000000) != 0) {
        return CDeviceRemotePad::getMainGCPad();
    }
    return cf::CfGameManager::getCurrentPad();
}
// cfCam_isClassicPad: whether the current pad is a classic controller (type 4).
// The self/input params are unused by the body but are part of the retail
// calling convention (call sites set up r3/f1 before the bl).
bool cfCam_isClassicPad(void* self, float input) {
    (void)self;
    (void)input;
    return cf::CfGameManager::getCurrentPad()->mPadType == PAD_TYPE_CLASSIC;
}
// runCamAction: run camera action `id` (0..5) on the follow camera. First
// probes the 0x8000000 remote-pad availability bit: when set,
// each action dispatches cfCam_testWordMask with a <<16-shifted action mask;
// otherwise the plain 1<<id mask. Every action also fires the slot-0x70
// virtual (CfCamFollow::cfCam_getActivePad); its returned object is forwarded to
// cfCam_testWordMask. Unknown ids yield 0.
int runCamAction(cf::CfCamFollow* self, int id) {
    if (cfCam_testUnk04M(reinterpret_cast<int>(self), 0x8000000) != 0) {
        switch (id) {
        case 0:
            return cfCam_testWordMask(self->cfCam_getActivePad(), 0x20000);
        case 1:
            return cfCam_testWordMask(self->cfCam_getActivePad(), 0x40000);
        case 2:
            return cfCam_testWordMask(self->cfCam_getActivePad(), 0x80000);
        case 3:
            return cfCam_testWordMask(self->cfCam_getActivePad(), 0x100000);
        case 4:
            return cfCam_testWordMask(self->cfCam_getActivePad(), 0x10);
        case 5:
            return cfCam_testWordMask(self->cfCam_getActivePad(), 0x20);
        }
    } else {
        switch (id) {
        case 0:
            return cfCam_testWordMask(self->cfCam_getActivePad(), 0x1);
        case 1:
            return cfCam_testWordMask(self->cfCam_getActivePad(), 0x2);
        case 2:
            return cfCam_testWordMask(self->cfCam_getActivePad(), 0x4);
        case 3:
            return cfCam_testWordMask(self->cfCam_getActivePad(), 0x8);
        case 4:
            return cfCam_testWordMask(self->cfCam_getActivePad(), 0x10);
        case 5:
            return cfCam_testWordMask(self->cfCam_getActivePad(), 0x20);
        }
    }
    return 0;
}
// Retail cfCam_testWordMask: test the word at +0 against a mask.
int cfCam_testWordMask(void* obj, u32 mask) {
    return (*reinterpret_cast<u32*>(obj) & mask) != 0 ? 1 : 0;
}
// cfCam_newFollowCam: allocate a 0x25c-byte CfCamFollow block on the mtl heap and
// construct it with (self, arg2).
extern "C" void cfCam_newFollowCam(void* self, void* arg2) {
    u32 heap = CfRes_getHeapHandle();
    cf::CfCamFollow* cam = (cf::CfCamFollow*)mtl::MemManager::allocate(0x25c, heap);
    if (cam != 0) {
        __ct__cf_CfCamFollow(cam, self, arg2);
    }
}
extern "C" unsigned int cfCam_returnZero() { return 0; }
extern "C" void* cfCam_nestedPlus118(void* self) {
    return reinterpret_cast<char*>(*reinterpret_cast<void**>(reinterpret_cast<char*>(self) + 12)) + 280;
}
extern "C" f32 cfCam_get1E0Again(void* self) { return *reinterpret_cast<f32*>(reinterpret_cast<char*>(self) + 480); }
extern "C" void cfCam_copyToPlus28(void* self, const void* src) {
    const u32* s = static_cast<const u32*>(src);
    u32* d = reinterpret_cast<u32*>(&static_cast<cf::CfCamFollow*>(self)->mEye);
    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
}
// sinit_80074D7C: static-initializer for the camera default tables. Fills
// nine direction/default vec3 slots at 0x80570A20 (several derived from the
// .sdata2 tuning constants: a degree-to-radian product family and one ratio),
// zeroes the trailing state words, and seeds the per-camera-id defaults
// (stride-0x34 CamDefEntry records) at 0x80527160. The local vec3 scratch
// slots are copied into the default table entry-by-entry, mirroring retail's
// dead stack temporaries.
extern "C" void sinit_80074D7C() {
    f32 one = 0.0f;
    f32 cD0 = 1.0f;
    f32 den = cfCamVar_1p25f;
    f32 ratio = cD0 / den;

    ml::CVec3 t[6];

    f32 b60 = cfCamVar_8p0f;
    f32 c39C = 1.1f;
    f32 radScale = ml::deg2rad;
    f32 prod40C = -4.5f * radScale;
    f32 prodBC = 2e+01f * radScale;
    f32 prod410 = 7e+01f * radScale;
    f32 prodB4C = cfCamVar_7p5f * radScale;
    f32 prod414 = -8e+01f * radScale;

    sCameraDefaults.dir[0].x = one;
    sCameraDefaults.dir[0].y = c39C;
    sCameraDefaults.dir[0].z = one;
    cfCamTuneScratch0 = prod40C;
    cfCamTuneScratch1 = prodBC;
    cfCamTuneScratch2 = ratio;
    cfCamTuneScratch3 = prod410;
    cfCamTuneScratch4 = prod414;
    sCameraDefaults.dir[1].x = one;
    sCameraDefaults.dir[1].y = c39C;
    sCameraDefaults.dir[1].z = one;
    cfCamFollowDistance = b60;
    sCameraDefaults.dir[2].x = prodB4C;
    sCameraDefaults.dir[2].y = one;
    sCameraDefaults.dir[2].z = one;
    cfCamFollowDistanceMirror = b60;
    sCameraDefaults.dir[3].x = prodB4C;
    sCameraDefaults.dir[3].y = one;
    sCameraDefaults.dir[3].z = one;
    sCameraDefaults.dir[4].x = one;
    sCameraDefaults.dir[4].y = one;
    sCameraDefaults.dir[4].z = one;
    sCameraDefaults.dir[5].x = one;
    sCameraDefaults.dir[5].y = cD0;
    sCameraDefaults.dir[5].z = one;
    sCameraDefaults.dir[6].x = one;
    sCameraDefaults.dir[6].y = one;
    sCameraDefaults.dir[6].z = one;
    sCameraDefaults.dir[7].x = one;
    sCameraDefaults.dir[7].y = one;
    sCameraDefaults.dir[7].z = one;

    sCameraDefaults.dir[8].x = one;
    sCameraDefaults.dir[8].y = one;
    sCameraDefaults.dir[8].z = one;
    u32* tail = reinterpret_cast<u32*>(&sCameraDefaults.rest[0x114]);
    tail[0] = 0;
    tail[1] = 0;
    *reinterpret_cast<u16*>(tail + 2) = 0;

    f32 c29C = 0.01f;
    f32 c36C = 0.05f;
    f32 c3C8 = 0.02f;
    f32 c2A0 = 0.1f;
    f32 c304 = 0.5f;

    t[5].x = prodB4C;
    t[5].y = prodB4C;
    t[5].z = one;
    sCamDefaultTable.entries[0].unk04.x = prodB4C;
    sCamDefaultTable.entries[0].unk04.y = prodB4C;
    sCamDefaultTable.entries[0].unk04.z = one;
    t[4].x = c36C;
    t[4].y = c36C;
    t[4].z = one;
    sCamDefaultTable.entries[0].unk10.x = c36C;
    sCamDefaultTable.entries[0].unk10.y = c36C;
    sCamDefaultTable.entries[0].unk10.z = one;
    t[3].x = c3C8;
    t[3].y = c2A0;
    t[3].z = one;
    sCamDefaultTable.entries[1].unk04.x = c3C8;
    sCamDefaultTable.entries[1].unk04.y = c2A0;
    sCamDefaultTable.entries[1].unk04.z = one;
    t[2].x = one;
    t[2].y = cD0;
    t[2].z = one;
    sCamDefaultTable.entries[1].unk10.x = one;
    sCamDefaultTable.entries[1].unk10.y = cD0;
    sCamDefaultTable.entries[1].unk10.z = one;
    t[1].x = c29C;
    t[1].y = c36C;
    t[1].z = one;
    sCamDefaultTable.entries[2].unk04.x = c29C;
    sCamDefaultTable.entries[2].unk04.y = c36C;
    sCamDefaultTable.entries[2].unk04.z = one;
    t[0].x = one;
    t[0].y = c304;
    t[0].z = one;
    sCamDefaultTable.entries[2].unk10.x = one;
    sCamDefaultTable.entries[2].unk10.y = c304;
    sCamDefaultTable.entries[2].unk10.z = one;
}
