#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include <monolib/device/CDeviceVI.hpp>

#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include <nw4r/math/math_triangular.h>
#include <nw4r/math/math_arithmetic.h>
#include <nw4r/db/db_assert.h>

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/CEquipChange.hpp"

// Retail .rodata tables owned by this TU. Declared in retail address order so
// MWCC emits the same bytes at 0x80501978..0x80501A38.
static const f32 sArtsFacingRates[6] = { 6.5f, 8.0f, 10.0f, 12.5f, 15.0f, 0.0f };
static const f32 sArtsClampedRates[6] = { 3.0f, 4.0f, 5.5f, 7.0f, 8.5f, 10.0f };
static const f32 sArtsScaledSpeeds[6] = { 1.0f, 1.2f, 1.5f, 1.8f, 2.1f, 2.4f };
static const f32 sArtsGaugeRates[6] = { 0.0f, 0.0f, 3.0f, 5.0f, 10.0f, 15.0f };
static const u64 sArtsSelectFlags[12] = {
    0x0000000000000000ULL, 0x0000010000000020ULL,
    0x0000000000000000ULL, 0x0000002000000100ULL,
    0, 0, 0, 0, 0, 0, 0,
    0x0000002000000100ULL
};

// Free-function imports previously supplied by the trimmed chain headers
// (CChainTimer.hpp / CfObjectImplEne.hpp / CBattleManager.hpp). extern "C"
// keeps the call-site relocs at the retail unmangled names.
extern "C" int checkArtsFull(void* param, void* actor, int flags);

extern "C" void* MapFx_ResolveOwner(void* src);

// float constants (retail .sdata2 pool) used by the effect-dispatch paths
extern const float lbl_eu_80667464;
extern const float lbl_eu_80667468;
extern const float lbl_eu_8066746C;

// Retail TU layout: this file also holds the CArtsSet/CAttackSet code (its
// text comes first). The retail sinit is __sinit_\CArtsParam_cpp, the
// float tables above precede every typestr in .rodata, and the vtables run
// CAttackSet, CArtsSet, _sArtsSet, CArtsParam, CAttackParam (reverse
// declaration order of one TU).

namespace cf {

    _sArtsSet::_sArtsSet() {
        reset();
    }

    void _sArtsSet::reset() {
        unk0 = 0;
        std::memset(unk4, 0, 0x30);
    }

    // Retrieve a 16-bit arts-slot entry at row*0x10 + col*0x2 bytes in.
    // `this`(r3) accumulates both strides, matching the retail rlwinm/mr pair.
    // Accumulate the row*0x10 and col*0x2 strides into a running byte pointer
    // (mirrors getArtsSlotByFlatIdx), so MWCC keeps `this`(r3) as the accumulator and
    // reuses each source register for its own shift.
    void CArtsSet::setArtsSlotRC(unsigned short value, unsigned short row, unsigned short index) {
        // Match-pinned (u8*)this strides (row*0x10 + col*2 + 4).
        u8* p = (u8*)this;
        p += row * 0x10;
        p += index * 0x2;
        *(u16*)(p + 0x4) = value;
    }

    int CArtsSet::getArtsSlotRC(short index, short subindex) {
        u8* p = (u8*)this;
        p += index * 0x10;
        p += subindex * 0x2;
        return *(u16*)(p + 0x4);
    }

    // Decompose the flat index into row/col and store into the slot entry.
    void CArtsSet::setArtsSlotByIdx(unsigned short value, int index) {
        u8* p = (u8*)this;
        p += (index / 8) * 0x10;
        p += (index % 8) * 0x2;
        *(u16*)(p + 0x4) = value;
    }
}

extern "C" int getArtsSlotByFlatIdx(const cf::CArtsSet* set, int index) {
    int row = index / 8;
    int col = index % 8;
    const char* p = reinterpret_cast<const char*>(set);
    p += row * 0x10;
    p += col * 2;
    return *reinterpret_cast<const unsigned short*>(p + 4);
}

namespace cf {
    // Slot lookup keyed by the current slot count stored in the first word
    // (mArtsSlotData[0]): the requested slot sits at byte +4 (2 u16 entries
    // past the count word) on the row*0x10 + index*2 grid - the same strides
    // as getArtsSlotRC. Out-of-range index reads past the declared grid,
    // which is intentional (retail performs the same raw memory access).
    unsigned short CArtsSet::getArtsSlotAtCnt(unsigned int index) {
        unsigned short count = mArtsSlotData[0];
        // Match-pinned: count*0x10 + index*2 at +4 (same grid as getArtsSlotRC).
        u8* p = (u8*)this;
        p += count * 0x10;
        p += index * 0x2;
        return *(u16*)(p + 0x4);
    }

    void CArtsSet::reset() {
        // Public _sArtsSet base: same typed clears as _sArtsSet_UnkVirtualFunc1.
        unk0 = 0;
        std::memset(unk4, 0, 0x30);

        // Function-scope rowBase/p/row declaration order drives the Chaitin
        // homes to r31/r30/r29, matching the retail init loop.
        CArtsParam* rowBase;
        CArtsParam* p;
        int row;

        rowBase = &mArtsParams[0];
        for (row = 0; row < 3; row++) {
            p = rowBase;
            for (int col = 0; col < 8; col++) {
                p->clearArtsRecord();
                p++;
            }
            rowBase += 8;  // 8 * 0x8c = 0x460 bytes per row
        }
    }

    CArtsParam* CArtsSet::getArtsParamRC(int index460, int index8c) {
        // Explicit strides: `&mArtsParams[index460 * 8 + index8c]` folds the
        // x8 into the 0x8c mulli (rlwinm + mulli); the explicit 0x460/0x8c
        // strides emit the retail pair of mullis.
        u8* p = (u8*)this;
        p += index460 * 0x460;
        p += index8c * 0x8c;
        return reinterpret_cast<CArtsParam*>(p + 0x38);
    }
}

// C-ABI accessor (retail symbol is unmangled): returns the arts-param record
// at the row stamped in the first word (count*0x460) plus the given index
// stride (index*0x8c), 0x38 bytes past the CArtsSet base.
extern "C" cf::CArtsParam* getArtsParamAtCnt(cf::CArtsSet* set, unsigned int index) {
    unsigned short count = set->mArtsSlotData[0];
    return reinterpret_cast<cf::CArtsParam*>(
        reinterpret_cast<unsigned char*>(set) + 0x38 + count * 0x460 + index * 0x8c);
}

// name-guess: retail lbl_eu_80573D88 (.bss, constructed by this TU's
// __sinit): the record lookupArtsParamById returns when no id matches.
cf::CArtsParam lbl_eu_80573D88;

extern "C" cf::CArtsParam* lookupArtsParamById(cf::CArtsSet* self, int id) {
    unsigned char* outer = reinterpret_cast<unsigned char*>(self);
    unsigned char* inner;
    int row = 0;
    do {
        inner = outer;
        for (int col = 0; col < 8; col++) {
            // The CArtsParam record starts 0x38 bytes in; unk77/unk20 land
            // on the retail 0xaf/0x58 loads after offset folding.
            cf::CArtsParam* rec = reinterpret_cast<cf::CArtsParam*>(inner + 0x38);
            if (id == rec->unk77 &&
                rec->unk20 != 0) {
                unsigned char* rp = reinterpret_cast<unsigned char*>(self);
                rp += row * 0x460;
                rp += col * 0x8c;
                return reinterpret_cast<cf::CArtsParam*>(rp + 0x38);
            }
            inner += 0x8c;
        }
        row++;
        outer += 0x460;
    } while (row < 3);
    return &lbl_eu_80573D88;
}

namespace cf {
    // Return the CArtsParam at row*0x460 + col*0x8c bytes into mArtsParams
    // (0x38 from the CArtsSet base); array indexing keeps the two mulli
    // strides separate and reuses the source registers like the retail build.
    // Accumulate the index1*0x460 and index2*0x8c strides into this(r3), so the
    // two mullis land in the source registers (r4/r0) like the retail build.
    CArtsParam* CArtsSet::getArtsParamRC2(int index1, int index2) {
        u8* p = (u8*)this;
        p += index1 * 0x460;
        p += index2 * 0x8c;
        return reinterpret_cast<CArtsParam*>(p + 0x38);
    }

    // Decompose the flat index into row/col and return the CArtsParam entry.
    CArtsParam* CArtsSet::getArtsParamByIdx(int index) {
        u8* p = (u8*)this;
        p += (index / 8) * 0x460;
        p += (index % 8) * 0x8c;
        return reinterpret_cast<CArtsParam*>(p + 0x38);
    }
}

void cf::CAttackSet::resetAttackSetArts() {
    std::memset(this, 0, 0xc);
    cf::CAttackParam* arr = mAttackParams;
    for (int i = 0; i < 6; i++) {
        arr[i].clearArtsRecord();
    }
}

// C-ABI accessor (retail symbol is unmangled): returns the attack-param
// record at base + index*0x88 + 0x10.
extern "C" cf::CAttackParam* getAtkParam(cf::CAttackSet* set, int index) {
    return reinterpret_cast<cf::CAttackParam*>(
        reinterpret_cast<char*>(set) + index * 0x88 + 0x10);
}


namespace cf {
    CAttackParam::CAttackParam(){
        unk0 = 0;
        unk20 = 0;
        unk78 = 0;
        clearArtsRecord();
    }

    // Out-of-line (retail keeps this a standalone 0xE8 function that callers
    // reach with a direct bl; the in-class inline body made MWCC auto-inline
    // it into CArtsParam::clearArtsRecord instead).
    #pragma auto_inline off
void CAttackParam::clearArtsRecord(){
        unk0 = 0;
        unk20 = 0;
        unk24 = 0;
        unk28 = 0;
        unk2A = 1;
        unk2B = 0;
        unk2C = 0;
        unk30 = 0;
        unk34 = 0;
        unk36 = 0;
        unk3C = 0;
        unk3E = 0;
        unk40 = 0;
        unk42 = 0;
        unk43 = 0;
        unk44 = 0;
        unk46 = 0;
        unk48 = 0;
        unk4A = 0;
        unk4C = 0;
        unk50 = 0;
        unk54 = 0;
        unk58 = 0;
        unk5A = 0;
        unk5C = 0;
        unk5E = 0;
        unk60 = 0;
        unk64 = 0;
        unk66 = 0;
        unk67 = 0;
        unk68 = 0;
        unk6A = 0;
        unk72 = 0;
        unk74 = 0;
        unk77 = 0;
        unk7C = 0;
        unk80 = 0;

        std::memset(unk38, 0, sizeof(unk38));
        std::memset(unk6C, 0, sizeof(unk6C));
    }
    #pragma auto_inline on
}


int getArtsTier(int x) {
    // Returns 2 when (unsigned)(x-4) <= 5, else 1.
    // Retail shape: subi/cmplwi/ble with two separate li/blr blocks; a
    // dense-case switch is the only form that survives MWCC's branchless
    // range-check fold.
    // Wall: retail keeps two li/blr blocks after subi/cmplwi/ble; every
    // high-level form either folds branchless or fuses into a conditional
    // return. This variant is the closest (6 insn diff).
    int ret = 1;
    if ((unsigned)(x - 4) <= 5) {
        ret = 2;
    }
    return ret;
}
extern "C" float getArtsFacing(const u8* this_) { unsigned short raw = reinterpret_cast<const cf::CAttackParam*>(this_)->unk5A; int value = raw; if (value < 0) value = 0; else if (value > 4) value = 4; return sArtsFacingRates[value]; }

// getArtsClampedRate: clamp the u16 at +0x5a to [0,5] (retail keeps the dead
// signed <0 test: lhz + cmpi/bge), then index the arts table.
extern "C" float getArtsClampedRate(const u8* self) {
    int value = *(const u16*)(self + 0x5a);
    if (value < 0) {
        value = 0;
    } else if (value > 5) {
        value = 5;
    }
    return sArtsClampedRates[value];
}

// getArtsScaledSpeed: per-frame-scaled entry of the arts-speed table @0x805019A8.
// The scale chain is applied before the index clamp so MWCC keeps the
// constant loads/multiplies ahead of the branch (matching retail order).
float getArtsScaledSpeed(const u8* self) {
    int idx = *(const unsigned short*)(self + 0x5a);
    float scale = CDeviceVI::getSecPerFrame() * lbl_eu_80667468;
    scale *= lbl_eu_8066746C;
    scale = lbl_eu_80667464 * scale;
    if (idx < 0) {
        idx = 0;
    } else if (idx > 5) {
        idx = 5;
    }
    return sArtsScaledSpeeds[idx] * scale;
}

extern "C" float getArtsGaugeRate(const u8* self) {
    int index = reinterpret_cast<const cf::CAttackParam*>(self)->unk5A;
    if (index < 0)
        index = 0;
    else if (index > 5)
        index = 5;
    return sArtsGaugeRates[index];
}
int isArtsSpecialKind(const u8* self) { const unsigned short value = reinterpret_cast<const cf::CAttackParam*>(self)->unk5C; return value == 3 || value == 4 || value == 11; }
bool hasArtsGauge(u8* self) {
    return reinterpret_cast<cf::CAttackParam*>(self)->unk5C == 11;
}


// ---------------------------------------------------------------------------
// canAIUseArts - arts usability gate.
// Runs the full arts check (checkArtsFull) and rejects the arts unless the
// caller explicitly allowed every modifier flag the check may have set.
// ---------------------------------------------------------------------------
extern "C" int canAIUseArts(void* param, void* actor, int flags) {
    int result = checkArtsFull(param, actor, flags);
    if (result & 1) return 0;
    if (!(flags & 0x200) && (result & 0x80)) return 0;
    if (!(flags & 0x20) && (result & 0x20)) return 0;
    if (!(flags & 0x2) && (result & 0x2)) return 0;
    if (!(flags & 0x4) && (result & 0x4)) return 0;
    if (!(flags & 0x8) && (result & 0x8)) return 0;
    if (!(flags & 0x10) && (result & 0x10)) return 0;
    return 1;
}

// ---------------------------------------------------------------------------
// Data imports for checkArtsFull (global scope: MWCC does not mangle these).
// ---------------------------------------------------------------------------
extern const char lbl_eu_80526324[];
extern const char lbl_eu_80526300[];      // warning message
// The 2^52 / 2^31 int->float magic doubles are no longer referenced here;
// their retail storage is part of the shared compiler pool.
extern u16 gmGlobalFlag42;               // current area id
// The other pool floats (0.5/15/25/2/100/1/pi*128^-1/10/0.2) and
// ml::pi / ml::tau / ml::deg2rad are declared by headers already in the
// include chain (CfObjectModel.hpp / CfCamEvent_1.hpp etc.).

// C-linkage-less imports (retail symbols are unmangled but no header declares
// them with C linkage; declared here with C++ linkage for compilation - reloc
// names at these call sites drift until the headers are updated).
extern int getEffectBankByte();
extern int IdTable_GetSum(void* self, int id, void* out);
extern "C" cf::CBattleStateEntry* lookupBattleStatusEntry(void* self, unsigned int id);
extern void* appendObjectById(void* list, int index);
extern int getAnimEff(void* obj);
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
extern void rebuildByDistanceCone(void* list, void* vec, f32 a, f32 b, f32 c, int d);
extern void rebuildByDualCone(void* list, void* vec, f32 a, f32 b, f32 c, f32 d, f32 e, int f);
extern void* __ct__800FB044(void* list, f32 a, void* vec, int d);
extern void* __ct__800FAE3C(void* list, void* vec, int d);
extern void* __ct__800FBA18(void* list, f32 a, f32 b, f32 c, int d);
extern int ColiQuerySpecDispatch(void* self, void* src, int a, int b);

// ---------------------------------------------------------------------------
// checkArtsFull - arts usability check. Accumulates a flag word describing
// which gates the arts fails (bit 1 = out of range, 2 = ?, 8 = ?, 0x10 = ?,
// 0x20 = no valid target, 0x40 = ?, 0x80 = ?, 0x100 = ?). Returns the raw
// flag word; callers (canAIUseArts / ArtsGateClear) interpret it.
// ---------------------------------------------------------------------------
int checkArtsFull(void* param, void* actor, int flags) {
    cf::CArtsParam* p = (cf::CArtsParam*)param;            // r24
    cf::CArtsParamActor* a = (cf::CArtsParamActor*)actor;  // r25
    cf::CArtsParamActor* obj = (cf::CArtsParamActor*)a->v38();                   // r30
    int result = 0;                                        // r31
    if (p->unk20 == 0) return 1;
    if (a == 0) return 0xfff;

    // Gate: arts-hold flag (0x40) - weapon/arts list checks.
    if (!(flags & 0x40)) {
        if (p->unk78 & 2) {
            if (((p->unk78 & 0x4000) != 0 || (p->unk78 & ~1u) != 0) ||
                ((cf::CBattleState*)((u8*)a + 8))->CBattleState_isStatusActive(0xc) == 0) {
                if (((cf::CBattleState*)((u8*)a + 8))->CBattleState_isStatusActive(9) != 0 || ((cf::CBattleState*)((u8*)a + 8))->CBattleState_isStatusActive(0xb) != 0) {
                    result |= 0x40;
                }
            } else {
                result |= 0x40;
            }
        }
    }

    // Gate: arts-hold flag (0x80) - attack type / voice-action checks.
    if (!(flags & 0x80)) {
        if (p->unk78 & 2) {
            if (((cf::CBattleState*)((u8*)a + 8))->CBattleState_isStatusActive(0xcb) == 0 &&
                ((cf::CBattleState*)((u8*)a + 8))->CBattleState_isStatusActive(0xf8) == 0 &&
                ((cf::CBattleState*)((u8*)a + 8))->CBattleState_isStatusActive(0xf) == 0 &&
                ((cf::CBattleState*)((u8*)a + 8))->CBattleState_isStatusActive(0x10) == 0) {
                u32 val = *(u32*)a->field_04->f30();
                if (testActorStatus(a, (int*)&val, 0x18) == 0 && a->v173() != 0) {
                    result |= 0x80;
                }
            } else {
                result |= 0x80;
            }
        }
    }

    // Gate: arts-hold flag (0x20) - target / battle-state checks.
    if (!(flags & 0x20)) {
        if (obj->field_3F00 & 2) {
            if (obj->field_3F28 == 7) {
                if ((p->unk78 & 1) && p->unk77 == 0x10) {
                    if (hasAnyActiveSlot() == 0) {
                        result |= 0x80;
                    } else {
                        int chain = findActiveEntryID(-1);
                        if (chain == -1) {
                            result |= 0x20;
                        } else {
                            for (int i = 1; i < 8; i++) {
                                u8* rec = (u8*)obj->v156() + 0x8f8 + i * 0x8c;
                                if (chain == *(u16*)(rec + 0x40)) {
                                    result |= checkArtsFull(rec, obj, -0x21);
                                    break;
                                }
                            }
                        }
                    }
                }
            } else {
                // Battle-manager / arts-select table path.
                cf::CBattleManager* bm = cf::CBattleManager::getInstance();
                if (*(u32*)&bm->unk20C8 == 0) {
                    if (p->unk5C != 2) {
                        f32 f30;
                        f32 f31 = p->unk60;
                        int splashKind = p->unk5E;
                        f32 f27 = 0.0f;
                        CfEnumListHolder holder;
                        f30 = (f32)p->unk64 * ml::deg2rad;
                        int idx = (obj->field_3F00 & 2) ? 0 : 4;
                        int tblWord = *(u32*)((const u8*)sArtsSelectFlags + 4 + p->unk5C * 8 + idx);
                        if (obj->v163() != 0) {
                            int sv;
                            if (IdTable_GetSum(obj->v163(), 0x77, &sv) != 0) {
                                if (p->unk78 & 2) {
                                    if (f31 <= 15.0f) {
                                        f31 += (f32)(s32)sv;
                                        if (f31 > 25.0f) f31 = 25.0f;
                                    }
                                }
                            }
                        }
                        if (!(p->unk78 & 2)) {
                            cf::CBattleStateEntry* entry = lookupBattleStatusEntry((u8*)obj + 8, 0x95);
                            if (entry != 0) {
                                splashKind = 1;
                                f30 = (f32)entry->unk10 * ml::deg2rad;
                            }
                        }
                        u32 sv2;
                        if (testActorStatus(obj, (int*)&sv2, 0x806) != 0) {
                            f31 *= 2.0f;
                        }
                        if (!(p->unk78 & 2)) {
                            f31 = obj->v110()[0];
                        }
                        f32 vec70[3];
                        CVoiceModelPos* vpos = obj->mSub.s73();
                        if (vpos != 0) {
                            vec70[0] = vpos->x;
                            vec70[1] = vpos->y;
                            vec70[2] = vpos->z;
                        } else {
                            vec70[0] = ((f32*)obj->mSub.s41())[0];
                            vec70[1] = ((f32*)obj->mSub.s41())[4];
                            vec70[2] = ((f32*)obj->mSub.s41())[8];
                        }
                        vec70[1] = vec70[1] - (vec70[1] - ((f32*)obj->mSub.s41())[4]) * 0.5f;
                        f27 = vec70[1] - ((f32*)obj->mSub.s41())[4];
                        if (f27 != 0.0f) {
                            f32 len2 = f27 * f27 + f31 * f31;
                            if (len2 <= 0.0f) {
                                nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
                            }
                            if (f27 * f27 + f31 * f31 <= 0.0f) {
                                f31 = 0.0f;
                            } else {
                                f31 = (f27 * f27 + f31 * f31) * nw4r::math::FrSqrt(f27 * f27 + f31 * f31);
                            }
                        }
                        cf::CBattleManager* bm2 = cf::CBattleManager::getInstance();
                        u8 chainByte = ((u8*)bm2)[0x1AA];
                        if (chainByte >= 1 && chainByte <= 0x18) {
                            vec70[0] = ((f32*)obj->mSub.s41())[0];
                            vec70[1] = ((f32*)obj->mSub.s41())[4];
                            vec70[2] = ((f32*)obj->mSub.s41())[8];
                        }
                        int dmgKind = 8;
                        if (!(obj->field_3F00 & 2)) dmgKind = 0;
                        if (obj->field_3F00 & 4) {
                            switch (obj->field_3F28) {
                            case 0x8b3: case 0x8b4: case 0x8a0: case 0x6c5:
                            case 0x5f2: case 0x607: case 0x60b: case 0x11c:
                            case 0x9c5:
                                dmgKind = 0;
                                break;
                            default:
                                break;
                            }
                        }
                        switch (splashKind) {
                        case 1: {
                            void* list = holder.get();
                            startEnumObjects(list, tblWord, 0x1000);
                            f32 f28 = obj->v364();
                            list = holder.get();
                            rebuildByDistanceCone(list, vec70, f31, f30, f28, dmgKind);
                            list = holder.get();
                            __ct__800FB044(list, f31, vec70, 0);
                            break;
                        }
                        case 2: {
                            void* list = holder.get();
                            startEnumObjects(list, tblWord, 0x1000);
                            list = holder.get();
                            __ct__800FB044(list, f31, vec70, 0);
                            f32 f28 = obj->v364() + ml::pi;
                            list = holder.get();
                            rebuildByDistanceCone(list, vec70, f31, f30, f28, dmgKind);
                            break;
                        }
                        case 3: {
                            void* list = holder.get();
                            startEnumObjects(list, tblWord, 0x1000);
                            f32 v1 = obj->v364();
                            f32 f28 = v1 + ml::pi * 0.5f;
                            f32 f29 = v1 - ml::pi * 0.5f;
                            list = holder.get();
                            rebuildByDualCone(list, vec70, f31, f30, f28, f30, f29, dmgKind);
                            list = holder.get();
                            __ct__800FB044(list, f31, vec70, 0);
                            break;
                        }
                        case 4: {
                            void* list = holder.get();
                            startEnumObjects(list, tblWord, 0x1000);
                            list = holder.get();
                            __ct__800FB044(list, f31, vec70, dmgKind);
                            break;
                        }
                        case 5: {
                            void* list = holder.get();
                            startEnumObjects(list, tblWord, 0x1000);
                            f32 f27b = (f32)p->unk64 / 100.0f;
                            f32 f28 = obj->v364();
                            list = holder.get();
                            __ct__800FBA18(list, f31, f27b, f28, dmgKind);
                            list = holder.get();
                            __ct__800FB044(list, f31, vec70, 0);
                            break;
                        }
                        case 6: {
                            if (p->unk5C == 3 || p->unk5C == 0xb) {
                                void* list = holder.get();
                                startEnumObjects(list, tblWord, 0x1000);
                            } else {
                                void* idObj = obj->mSub.s17();
                                void* list = holder.get();
                                appendObjectById(list, (int)idObj);
                            }
                            void* list = holder.get();
                            __ct__800FB044(list, f31, vec70, dmgKind);
                            break;
                        }
                        case 7: {
                            void* list = holder.get();
                            startEnumObjects(list, tblWord, 0x1000);
                            break;
                        }
                        default: {
                            if (p->unk5C == 3 || p->unk5C == 0xb) {
                                void* list = holder.get();
                                startEnumObjects(list, tblWord, 0x1000);
                            } else {
                                void* idObj = obj->mSub.s17();
                                void* list = holder.get();
                                appendObjectById(list, (int)idObj);
                            }
                            void* list = holder.get();
                            __ct__800FB044(list, f31, vec70, dmgKind);
                            break;
                        }
                        }
                        if (p->unk78 & 0x8000) {
                            // positional offset effect (paired-single math)
                            f32 base[3];
                            base[0] = 0.0f;
                            base[1] = 1.0f;
                            base[2] = 0.0f;
                            f32* off = (f32*)obj->mSub.s41();
                            f32 sum[3];
                            sum[0] = off[0] + base[0];
                            sum[1] = off[4] + base[4];
                            sum[2] = off[8] + base[8];
                            void* list = holder.get();
                            __ct__800FAE3C(list, sum, 0);
                        }
                        int validCount = 0;
                        int reject = 0;
                        int i = 0;
                        cf::CfObjEnumList* list = holder.get();
                        while (i < list->mPtrCount) {
                            cf::CfObjEnumList* list2 = holder.get();
                            void* target = getObjectAt(list2, i);
                            if (target != 0 && MapFx_ResolveOwner(target) != 0) {
                                if (!(p->unk78 & 2)) {
                                    f32 f27b = nw4r::math::Atan2FIdx(
                                        *(f32*)((u8*)target + 0x3e9c + 0x28 + 0x4) - ((f32*)obj->mSub.s41())[4],
                                        *(f32*)((u8*)target + 0x3e9c + 0x28) - ((f32*)obj->mSub.s41())[0]) * 0.024543693f;
                                    f27b -= obj->v363();
                                    while (ml::pi <= f27b) f27b -= ml::tau;
                                    while (f27b < -ml::pi) f27b += ml::tau;
                                    f32* tpos = (f32*)obj->mSub.s41();
                                    if (ColiQuerySpecDispatch((u8*)target + 0x44a8, tpos, 0, 1) == 0) {
                                        f32 lim = obj->v111()[0];
                                        if (-(lim * 0.5f) <= f27b && f27b <= lim * 0.5f) {
                                            // in range
                                        } else {
                                            reject = 1;
                                        }
                                    }
                                }
                                if (p->unk5C == 0xb) {
                                    if (target != obj && a->v173() == 0) validCount++;
                                } else if (p->unk5C == 3) {
                                    if (a->v173() == 0) {
                                        reject = 1;
                                        validCount++;
                                    }
                                } else {
                                    if (obj->mSub.s17() == *(void**)((u8*)target + 0x3f10)) reject = 1;
                                    validCount++;
                                }
                            }
                            i++;
                        }
                        if ((obj->field_3F00 & 4) && reject == 0 && p->unk5C != 0xb) {
                            result |= 0x20;
                        }
                        if (validCount == 0) result |= 0x20;
                    }
                }
            }
        }
    }

    // Gate: range flag (0x2) - arts range vs distance.
    if (!(flags & 0x2)) {
        if (p->unk80 > 0.0f) result |= 0x2;
    }
    // Gate: range flag (0x4).
    if (!(flags & 0x4)) {
        if (p->unk7C > 0.0f) result |= 0x80;
    }
    // Gate: range flag (0x8).
    if (!(flags & 0x8)) {
        if (((cf::CBattleState*)((u8*)a + 8))->CBattleState_isStatusActive(0x30) == 0 && 0.0f > a->v78()) {
            result |= 0x8;
        }
    }
    // Gate: range flag (0x10).
    if (!(flags & 0x10)) {
        if (((cf::CBattleState*)((u8*)a + 8))->CBattleState_isStatusActive(0x31) == 0) {
            int dmg = (int)(s16)p->unk34;
            if (dmg > 0 && (f32)dmg > a->v84()) {
                result |= 0x10;
            } else if (p->unk78 & 0x40) {
                if (a->v84() < 10.0f) result |= 0x10;
            }
        }
    }
    // Battle-object sub-state gate (0x100).
    if (obj->field_3F60 != 0 && getAnimEff(obj->field_3F60) != 0) {
        int st = getAnimEff(obj->field_3F60);
        if (p->unk78 & 2) {
            if (st >= 0x10 && st <= 0x1f && st - 0x10 == (int)p->unk76) {
                result |= 0x100;
            }
        } else if ((p->unk78 & 1) && st >= 7 && st <= 0xe && st - 7 == (int)p->unk76) {
            result |= 0x100;
        }
    }

    // Gate: arts-hold flag (0x200) - arts-id specific checks.
    if (!(flags & 0x200)) {
        if ((obj->field_3F00 & 2) && obj->field_3F28 == 1) {
            if (p->unk78 & 1) {
                if (p->unk48 == 0xea) {
                    if (a->v84() < 100.0f) result |= 0x80;
                    int kind = CtrlRemote_TouchBitByArg(0x20);
                    if (kind > 0x108 && kind < 0x116 && (gmGlobalFlag42 & 0x1F000) != 0) {
                        result |= 0x80;
                    }
                }
            } else if (p->unk78 & 2) {
                if (p->unk78 & 0x4000) {
                    int kind = CtrlRemote_TouchBitByArg(0x20);
                    if (kind > 0x108 && kind < 0x116 && (gmGlobalFlag42 & 0x1F000) != 0) {
                        result |= 0x80;
                    }
                } else {
                    if (p->unk48 == 0x10d && a->v72() < 2.0f) result |= 0x80;
                }
            }
        }
        if ((obj->field_3F00 & 2) && obj->field_3F28 == 2) {
            if (p->unk48 == 0xff && *(u32*)((u8*)obj + 0x1530) == 0) result |= 0x80;
            if (((cf::CBattleState*)((u8*)obj + 8))->CBattleState_isStatusActive(0xeb) != 0 && p->unk48 != 0xeb) result |= 0x80;
        }
        if ((obj->field_3F00 & 2) && obj->field_3F28 == 5) {
            int st = obj->field_3F60 ? *(u32*)((u8*)obj->field_3F60 + 0x374) : 0;
            if (st == 0xe) result |= 0x80;
            int st2 = obj->field_3F60 ? *(u32*)((u8*)obj->field_3F60 + 0x374) : 0;
            if (st2 == 0xd) result |= 0x80;
            if (a->v84() >= 100.0f) result |= 0x80;
        }
        if ((obj->field_3F00 & 2) && obj->field_3F28 == 6) {
            if (p->unk48 == 0xf8) {
                CfEnumListHolder holder2;
                cf::CfObjEnumList* list = holder2.get();
                startEnumObjects(list, 0x20, 0x800);
                list = holder2.get();
                if (list->mPtrCount <= 1) result |= 0x80;
            }
            if (p->unk48 == 0x119 && obj->v192() < 3) result |= 0x80;
        }
        if ((obj->field_3F00 & 2) && obj->field_3F28 == 7) {
            if (p->unk78 & 1) {
                u32 sv3;
                if (testActorStatus(obj, (int*)&sv3, 0xb) != 0) result |= 0x80;
                if (hasAnyActiveSlot() == 0) result |= 0x80;
            } else if (p->unk78 & 2) {
                if (p->unk3C == 4) {
                    if (getFirstFreeSlot() == -1) result |= 0x80;
                } else if (p->unk77 == 0xb) {
                    if (a->v74() <= 0.2f) result |= 0x80;
                } else if (p->unk77 >= 0xe && p->unk77 <= 0xf) {
                    if (((cf::CBattleState*)((u8*)obj + 8))->CBattleState_isStatusActive(0x10a) == 0) result |= 0x80;
                } else if (p->unk77 == 6) {
                    if (getEffectBankByte() == 0 || getFirstFreeSlot() == -1) {
                        result |= 0x80;
                    } else {
                        int chain2 = getEffectBankByte();
                        int found = 0;
                        u8* base2 = (u8*)obj->v156();
                        for (int row = 0; row < 2; row++) {
                            u8* rowp = base2 + row * 0x460;
                            for (int col = 0; col < 8; col++) {
                                u8* rec = rowp + 0x38 + col * 0x8c;
                                if (*(u16*)(rec + 0x3c) == 4 && *(u16*)(rec + 0x40) == (u16)chain2) {
                                    found = 1;
                                }
                            }
                        }
                        if (found == 0) result |= 0x80;
                    }
                }
            }
        }
        if ((obj->field_3F00 & 2) && obj->field_3F28 == 8) {
            if (p->unk77 == 0xf && obj->v192() != 4) result |= 0x80;
        }
    }

    return result;
}

// cf::CActorParam base virtual (retail: li r3,0; blr)
void* cf::CActorParam::CBattleState_callOwnerObject() { return 0; }

// ArtsGateClear - inverted-flags arts gate: mask to 0xFFF bits, invert, run
// the full arts check, and return 1 only when the check returned 0.
int ArtsGateClear(void* param, void* actor, int flags) {
    int result = checkArtsFull(param, actor, ~(flags & 0xFFF));
    return result == 0;
}


namespace cf {
    CArtsParam::CArtsParam(){
        clearArtsRecord();
    }

    void CArtsParam::clearArtsRecord(){
        CAttackParam::clearArtsRecord();
        unk88 = 0;
    }

    void CArtsParam::setArtsFlagByte(u8 val) {
        u8* o = (u8*)this->unk88;
        if (o) *o = val;
    }

    int CArtsParam::getArtsFlagByte(){
        // Retail returns *(u8*)unk88 when the slot is installed, else unk2A.
        if (unk88 != nullptr) {
            return *(u8*)unk88;
        }
        return unk2A;
    }
}
