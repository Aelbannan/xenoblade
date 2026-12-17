// Auto-scaffolded catalog TU for kyoshin/cf/IResInfo
// Replace stubs with high-level C/C++ during decomp.

#include <string.h>
#include <new>
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/CfSoundMan.hpp"

// ============================================================
// External globals
// ============================================================
extern "C" {
    extern u32 gmPauseFlags;
    extern u32 gEffectSystem[];
}

// ============================================================
// External function declarations
// ============================================================
extern "C" {





    u8* CfRes_lookupNameTable(u32*, int, u32*);
    u32 Tok_GetPrefix(const char* str);

    void walkReslistBE8vt(void*);
    void triggerObjsByType(void);
    void EffSched_LookupA(void*, void*);
    void EffSched_LookupB(void*, void*);



    void CfRes_orBits_649B4(void*, int);



}
u32 CfRes_getAllocHandle(void);
s32 gflagGateMask8();
u8* CfRes_findKypEntryB(ResInfoEntry*, u32*);

// Main per-entry update tick (defined below).
extern "C" bool CfRes_updateEntry(ResInfoEntry* self, bool paramLoad, bool paramFade, bool paramCancel);

// Named wrappers (forward decls)
extern "C" bool testResInfoFlag(u32 flags);
bool testWordFlag(const u32* p, u32 mask);

// ============================================================
// cf::IResInfo base: the out-of-line virtuals (key function isReading)
// ============================================================
namespace cf {

int IResInfo::isReading(ResInfoEntry* entry) {
    return entry->field_0x28 != 0 ? 1 : 0;
}

int IResInfo::isInUse(ResInfoEntry* entry) {
    int ret = 0;
    if (entry->field_0x04) {
        if (entry->field_0x28 == 0) {
            ret = 1;
        }
    }
    return ret;
}

int IResInfo::cmpField4Eq(ResInfoEntry* entry, u32 val) {
    u32 field = entry->field_0x04;
    if (field != 0 && field == val) return 1;
    return 0;
}

} // namespace cf

// CfRes_cancelPendingRead: cancel the parent entry's pending device-file handle (if
// any), clear its state fields, then reset the load-progress field. The
// `child` resource object is passed through by callers but not used here.
void CfRes_cancelPendingRead(CfResCleanupEntry* child, CfResCleanupEntry* parent) {
    if (parent->field_28 != 0) {
        CDeviceFile::cancel(parent->field_28);
        parent->field_04 = 0;
        parent->field_08 = 0;
        parent->field_28 = 0;
        parent->field_00 = 0;
        parent->field_24 = 0;
        parent->field_20 = 0;
    }
    parent->field_14 = 0;
}

extern "C" void* CfRes_getLazyField20() { return KyoshinHeap_GetField20(); }
extern "C" void* CfRes_getLazyField10() { return KyoshinHeap_GetField10(); }

namespace cf {

// ============================================================
// IResInfoMap
// ============================================================
void* IResInfoMap::getResourceBase(ResInfoEntry* entry, int arg) { return KyoshinHeap_GetField10(); }

// Bit-4/bit-3/bit-6 mask gates on the +0 flags word, then the +4 word must
// be non-zero and the +0x28 word zero.
int IResInfoMap::isInUse(ResInfoEntry* entry) {
    u32 flags = entry->field_0x00;
    if (flags & 0x10)
        return 0;
    if (flags & 0x8)
        return 0;
    if (flags & 0x40)
        return 0;
    // Retail hoists the zero result into r3 before the compares (beqlr/bnelr
    // tail returns), which is the shape MWCC emits for a result variable that
    // starts at 0 and is conditionally set to 1.
    int result = 0;
    if (entry->field_0x04 != 0 && entry->field_0x28 == 0)
        result = 1;
    return result;
}

int IResInfoMap::isAvailable(ResInfoEntry* entry) { return isInUse(entry); }

// ============================================================
// IResInfoPreloadMap
// ============================================================
void* IResInfoPreloadMap::getResourceBase(ResInfoEntry* entry, int arg) { return KyoshinHeap_GetActive54(); }

void IResInfoPreloadMap::onRelease(ResInfoEntry* entry) {}

void IResInfoPreloadMap::onLoaded(ResInfoEntry* entry) {}

// ============================================================
// IResInfoID / IResInfoLOD
// ============================================================
void* IResInfoID::getResourceBase(ResInfoEntry* entry, int arg) { return KyoshinHeap_GetField20(); }

void* IResInfoLOD::getResourceBase(ResInfoEntry* entry, int arg) { return KyoshinHeap_GetField18(); }

// ============================================================
// IResInfoEffect
// ============================================================
void* IResInfoEffect::getResourceBase(ResInfoEntry* entry, int arg) { return KyoshinHeap_GetFieldAC(); }

void IResInfoEffect::onRelease(ResInfoEntry* entry) {}

// Lazily resolve the resource base, cache it in field_0x10 and register it
// with the effect-singleton list (EffSched_LookupA).
void IResInfoEffect::onLoaded(ResInfoEntry* entry) {
    if (entry->field_0x10 == 0) {
        void* r = entry->field_0x2C->getResourceBase(entry, 0);
        if (r != 0) {
            u32* fc18 = gEffectSystem;
            if (fc18 != 0) {
                entry->field_0x10 = (u32)r;
                EffSched_LookupA(fc18, r);
            }
        }
    }
}

u32 IResInfoEffect::lookupNameSlot2(ResInfoEntry* entry) { return entry->field_0x18; }

// ============================================================
// IResInfoSe
// ============================================================
void* IResInfoSe::getResourceBase(ResInfoEntry* entry, int arg) {
    u8 val = entry->field_0x32;
    if (val == 10) {
        return KyoshinHeap_GetField38();
    }
    if (val == 7) {
        return KyoshinHeap_GetField3C();
    }
    return 0;
}

void IResInfoSe::onRelease(ResInfoEntry* entry) {
    u8 val = entry->field_0x32;
    if (val == 10) {
        CfSoundMan_CloseRecord(0);
        return;
    }
    if (val == 7) {
        CfSoundMan_CloseRecord(1);
    }
}

// Lazily resolve the resource base, cache it in field_0x14 and publish it to
// the sound manager (subtype 10 -> slot 0, subtype 7 -> slot 1).
void IResInfoSe::onLoaded(ResInfoEntry* entry) {
    if (*(u32*)entry->field_0x14 == 0) {
        void* result = entry->field_0x2C->getResourceBase(entry, 0);
        if (result != 0) {
            u8 type = entry->field_0x32;
            *(u32*)entry->field_0x14 = (u32)result;
            if (type == 10) {
                CfSoundMan_BindRecordBuffer(0, (u32)result, entry->field_0x18, 0x106000);
                CfSoundMan_OpenRecordPlayer(0, 7, 0, 0);
            } else if (type == 7) {
                CfSoundMan_BindRecordBuffer(1, (u32)result, entry->field_0x18, 0x1A0000);
                CfSoundMan_OpenRecordPlayer(1, 8, 0, 0);
            }
        }
    }
}

// ============================================================
// IResInfoTBox / IResInfoObj
// ============================================================
void* IResInfoTBox::getResourceBase(ResInfoEntry* entry, int arg) { return KyoshinHeap_GetField50(); }

void* IResInfoObj::getResourceBase(ResInfoEntry* entry, int arg) { return KyoshinHeap_GetField34(); }

void IResInfoObj::onRelease(ResInfoEntry* entry) {}

} // namespace cf

namespace cf {

// Event-object resources: resolve the event's entry once, cache it in
// field_0x10 (registered with the effect list), then raise game flag 0x1000.
void IResInfoObj::onLoaded(ResInfoEntry* entry) {
    if (entry->field_0x10 == 0) {
        u16 a, b;
        cf::CfGameManager::getEventHalfwordPair(&a, &b);
        u32 result = (u32)CfRes_findEntryById(entry, (b << 10) | ((a << 20) | 0x60000000));
        if (result != 0) {
            u32* fc18 = gEffectSystem;
            if (fc18 != 0) {
                entry->field_0x10 = result;
                EffSched_LookupA(fc18, (void*)result);
            }
        }
    }
    gmGameFlags |= 0x1000;
}

// ============================================================
// IResInfoMapBdat
// ============================================================
void* IResInfoMapBdat::getResourceBase(ResInfoEntry* entry, int arg) {
    return KyoshinHeap_GetField40();
}

void IResInfoMapBdat::onRelease(ResInfoEntry* entry) {
}

void IResInfoMapBdat::onLoaded(ResInfoEntry* entry) {
    void* result = entry->field_0x2C->getResourceBase(entry, 0);
    CBdat::setBdatEntry(1, result);
    gmPauseFlags |= 0x2000;
}

// ============================================================
// IResInfoPc
// ============================================================
// Dispatches on the entry type: types 0-4 sum an audio-manager slot value
// with a subtype-indexed offset, type 5 reads the bank base, and types 6-10
// map the entry index (guarded < 3) through per-type accessors.
void* IResInfoPc::getResourceBase(ResInfoEntry* entry, int arg) {
    int ret = 0;
    u8 type = entry->field_0x33;
    u8 subtype = entry->field_0x32;
    s16 v34 = entry->field_0x34;

    switch (type) {
    case 0: ret = KyoshinHeap_GetBaseTblRaw(subtype) + KyoshinHeap_GetPtrTblB(arg, 0); break;
    case 1: ret = KyoshinHeap_GetBaseTblRaw(subtype) + KyoshinHeap_GetPtrTblB(arg, 1); break;
    case 2: ret = KyoshinHeap_GetBaseTblRaw(subtype) + KyoshinHeap_GetPtrTblB(arg, 2); break;
    case 3: ret = KyoshinHeap_GetBaseTblRaw(subtype) + KyoshinHeap_GetPtrTblB(arg, 3); break;
    case 4: ret = KyoshinHeap_GetBaseTblRaw(subtype) + KyoshinHeap_GetPtrTblB(arg, 4); break;
    case 5: ret = KyoshinHeap_GetBaseTblPlus96k(subtype); break;
    case 6: if (v34 < 3) ret = KyoshinHeap_GetBlk90Plus32k(v34); break;
    case 7: if (v34 < 3) ret = KyoshinHeap_GetBlk90Raw(v34); break;
    case 8: if (v34 < 3) ret = KyoshinHeap_GetBlk90PlusFA(v34); break;
    case 9: if (v34 < 3) ret = KyoshinHeap_GetBlk94(v34); break;
    case 10: if (v34 < 3) ret = KyoshinHeap_GetBlk98(v34); break;
    }
    return (void*)ret;
}

int IResInfoPc::lookupNameSlot2cached(ResInfoEntry* entry) {
    int ret = 0;
    u8 t = entry->field_0x33;
    s16 v = entry->field_0x34;
    if (t == 10 && v < 3) ret = KyoshinHeap_GetBlk98(v);
    return ret;
}

u32 IResInfoPc::lookupNameSlot2(ResInfoEntry* entry) {
    u8 t = entry->field_0x33;
    u32 ret = 0;
    s16 v = entry->field_0x34;
    if (t == 10 && v < 3) ret = entry->field_0x18;
    return ret;
}

u32 IResInfoPc::lookupNameSlot1b(ResInfoEntry* entry) {
    u8 t = entry->field_0x33;
    u32 ret = 0;
    s16 v = entry->field_0x34;
    if (t == 0 && v < 3) ret = entry->field_0x18;
    return ret;
}

// Range check: builds a per-type limit mask, then returns value > mask
// (unsigned). The retail xor/cntlzw/slw/srwi tail is MWCC's branchless
// expansion of that unsigned comparison. Types 7..10 have a zero limit, so
// they fall through to the same false result; keeping them as labeled cases
// plus a real `default: return false` preserves the dense 0..10 switch range
// MWCC needs to emit the retail jump table (Wii/1.1 lowers cheaper switches
// to a compare chain).
bool IResInfoPc::checkLimit(ResInfoEntry* entry, u32 value, u32 param) {
    u32 slot = (param >> 20) & 0x7F;
    u32 mask = 0;
    u8 type = entry->field_0x33;
    switch (type) {
    case 0: mask = KyoshinHeap_GetPtrTblA(slot, type - 1); break;
    case 1: mask = 0x10000; break;
    case 2: mask = 0x32000; break;
    case 3: mask = 0xC8000; break;
    case 4: mask = 0xC800; break;
    case 5: mask = 0x62800; break;
    case 6: mask = 0x99000; break;
    default: return false;
    case 7: case 8: case 9: case 10: break;
    }
    if (mask == 0) return false;
    return value > mask;
}

void IResInfoPc::onRelease(ResInfoEntry* entry) {
    u8 t = entry->field_0x33;
    int v = entry->field_0x34;
    if (t == 9 && v >= 0) CfSoundMan_CloseRecord(v + 2);
}

// Type 10 caches the resource base in field_0x10; type 9 publishes it to the
// sound manager. Computing slot (= idx+2) before the virtual call lets MWCC
// reuse the idx register (r5) for the call's 0 argument, matching retail
// allocation.
void IResInfoPc::onLoaded(ResInfoEntry* entry) {
    u8 type = entry->field_0x33;
    s16 idx = entry->field_0x34;
    if (type == 10) {
        if (entry->field_0x10 == 0) {
            void* r = entry->field_0x2C->getResourceBase(entry, 0);
            if (r != 0 && gEffectSystem != 0) {
                entry->field_0x10 = (u32)r;
                EffSched_LookupA(gEffectSystem, r);
            }
        }
    } else if (type == 9 && idx >= 0) {
        int slot = idx + 2;
        void* r = entry->field_0x2C->getResourceBase(entry, 0);
        CfSoundMan_BindRecordBuffer(slot, (u32)r, entry->field_0x18, 0x62800);
        CfSoundMan_OpenRecordPlayer(slot, 3, 0, 0);
    }
}

// ============================================================
// IResInfoEneNpc: name-table lookups over the entry's data block
// ============================================================
void* IResInfoEneNpc::getResourceBase(ResInfoEntry* entry, int arg) {
    return (entry != 0) ? entry->data : 0;
}

u8* IResInfoEneNpc::lookupNameSlot0(ResInfoEntry* entry) {
    u32 result = 0;
    if (entry != 0 && entry->data != 0) {
        return CfRes_lookupNameTable(entry->data, 0, &result);
    }
    return 0;
}

u8* IResInfoEneNpc::lookupNameSlot1(ResInfoEntry* entry) {
    u32 result = 0;
    if (entry != 0 && entry->data != 0) {
        return CfRes_lookupNameTable(entry->data, 1, &result);
    }
    return 0;
}

u32 IResInfoEneNpc::lookupNameSlot1b(ResInfoEntry* entry) {
    u32 result = 0;
    if (entry != 0) {
        u32* r = entry->data;
        if (r != 0) {
            CfRes_lookupNameTable(r, 1, &result);
        }
    }
    return result;
}

u8* IResInfoEneNpc::lookupNameSlot4(ResInfoEntry* entry) {
    u32 result = 0;
    if (entry != 0 && entry->data != 0) {
        return CfRes_lookupNameTable(entry->data, 4, &result);
    }
    return 0;
}

int IResInfoEneNpc::lookupNameSlot2cached(ResInfoEntry* entry) {
    u32 result = 0;
    if (entry != 0 && entry->data != 0) {
        CfRes_lookupNameTable(entry->data, 2, &result);
    }
    return entry->field_0x10;
}

u32 IResInfoEneNpc::lookupNameSlot2(ResInfoEntry* entry) {
    u32 result = 0;
    if (entry != 0) {
        u32* r = entry->data;
        if (r != 0) {
            CfRes_lookupNameTable(r, 2, &result);
        }
    }
    return result;
}

u8* IResInfoEneNpc::lookupNameSlot3(ResInfoEntry* entry) {
    u32 result = 0;
    if (entry != 0 && entry->data != 0) {
        return CfRes_lookupNameTable(entry->data, 3, &result);
    }
    return 0;
}

void IResInfoEneNpc::abortRead(ResInfoEntry* entry) {
    CFileHandle* handle = entry->field_0x28;
    if (handle != 0) {
        CDeviceFile::cancel(handle);
        entry->field_0x04 = 0;
        entry->data = 0;
        entry->field_0x28 = 0;
        entry->field_0x00 = 0;
        entry->field_0x24 = 0;
        entry->field_0x20 = 0;
    }
}

void IResInfoEneNpc::onRelease(ResInfoEntry* entry) {
    u8 b = entry->field_0x32;
    if (b < 8) CfSoundMan_CloseRecord(b + 5);
}

// Resolves the base via CfRes_findKypEntryA, caches it in field_0x10
// (registered in the FC18 list), then publishes the entry to the sound
// manager (subtype -> slot idx+5) and raises bit 11 (0x800).
void IResInfoEneNpc::onLoaded(ResInfoEntry* entry) {
    u8* r = CfRes_findKypEntryA(entry);
    if (entry->field_0x10 == 0 && r != 0 && gEffectSystem != 0) {
        entry->field_0x10 = (u32)r;
        EffSched_LookupA(gEffectSystem, r);
    }
    u32 out;
    u8* data = CfRes_findKypEntryB(entry, &out);
    if (!(entry->field_0x00 & 0x800) && data != 0 && entry->field_0x32 < 8) {
        int idx = entry->field_0x32 + 5;
        CfSoundMan_CloseRecord(idx);
        CfSoundMan_BindRecordBuffer(idx, (u32)data, out, out);
        void* base = entry->field_0x2C->getResourceBase(entry, 0);
        CfSoundMan_OpenRecordPlayer(idx, 5, (int)((char*)base + entry->field_0x18),
                      entry->field_0x1C - entry->field_0x18);
        entry->field_0x00 |= 0x800;
    }
}

} // namespace cf

// ============================================================
// CfRes_releaseCachedBase (0x74)
// ============================================================
extern "C" void CfRes_releaseCachedBase(ResInfoEntry* entry, bool cleanup) {
    u32* fc18 = gEffectSystem;
    if (fc18 != 0) {
        if (entry->field_0x10 != 0) {
            walkReslistBE8vt((u32*)entry->field_0x10);
            if (cleanup) {
                EffSched_LookupB(fc18, (u32*)entry->field_0x10);
                entry->field_0x10 = 0;
            }
        }
    }
}

// ============================================================
// CfRes_attachEntryData (0x84)
// ============================================================
extern "C" void CfRes_attachEntryData(ResInfoEntry* entry, u32* data, u32 size) {
    if (entry->field_0x2C->getFlags() & 0x18E) {
        CfRes_updateEntry(entry, 0, 0, 0);
        entry->data = data;
        entry->field_0x1C = size;
        entry->field_0x00 |= 0x80;
    }
}

// ============================================================
// CfRes_findKypEntryA (0xB4) - find entry by name
// ============================================================
u8* CfRes_findKypEntryA(ResInfoEntry* entry) {
    u8* base;
    u8* p;
    u8* result = 0;
    base = (u8*)entry->field_0x2C->getResourceBase(entry, 0);
    if (base != 0) {
        if (strcmp("KYP", (const char*)base) == 0) {
            // TU-local view of the resource blob header: entry count at
            // +0x08, entry words at +0x10 (16 bytes each; word 0 is the
            // base-relative offset, word 2 (+8) the tag).
            struct KypHdrA {
                u8 _pad08[0x08];
                u32 count;        // +0x08
                u8 _pad0C[0x04];
                u32 entryWords[]; // +0x10
            };
            KypHdrA* kb = (KypHdrA*)base;
            u32* eb = kb->entryWords;
            p = (u8*)eb;
            for (u32 i = 0; i < kb->count; p += 16, i++) {
                // Entry stride is 16 bytes: word 0 is the offset, word 2 (+8) a tag
                // whose value 0xC..0x11 marks a match (unsigned compare after -0xC).
                int val = Tok_GetPrefix((const char*)(p + 8)) - 0xC;
                if ((u32)val <= 5) {
                    result = base + eb[i * 4];
                    break;
                }
            }
        }
    }
    return result;
}

// ============================================================
// CfRes_findKypEntryB (0xD0) - find entry by name, return index
// ============================================================
u8* CfRes_findKypEntryB(ResInfoEntry* entry, u32* outIdx) {
    *outIdx = 0;
    u8* base;
    u8* p;
    u8* result = 0;
    base = (u8*)entry->field_0x2C->getResourceBase(entry, 0);
    if (base != 0 && strcmp("KYP", (const char*)base) == 0) {
        // TU-local view of the resource blob header: entry count at +0x08,
        // entry words at +0x10 (16 bytes each; word 0 is the base-relative
        // offset, word 1 the index, word 2 (+8) the tag).
        struct KypHdrB {
            u8 _pad08[0x08];
            u32 count;        // +0x08
            u8 _pad0C[0x04];
            u32 entryWords[]; // +0x10
        };
        KypHdrB* kb = (KypHdrB*)base;
        u32* eb = kb->entryWords;
        p = (u8*)eb;
        for (u32 i = 0; i < kb->count; p += 0x10, i++) {
            // Entry stride is 16 bytes; word 2 (+8) is a tag whose value
            // 0x12..0x16 marks a match (unsigned compare after -0x12).
            if ((u32)(Tok_GetPrefix((const char*)(p + 8)) - 0x12) <= 4) {
                u32 off = eb[i * 4];
                *outIdx = eb[i * 4 + 1];
                result = base + off;
                break;
            }
        }
    }
    return result;
}

// ============================================================
// CfRes_findEntryById (0x120) - find entry by ID
// ============================================================
// Resolves the resource base through the object's lookup and returns the
// entry whose 8-byte name tag (at base+0x10 + i*0x10 + 8) matches the packed
// token formatted by Tok_FormatStr. Categories 14/15 short-circuit on the
// vtable+0x40 probe instead of the name table.
u8* CfRes_findEntryById(ResInfoEntry* entry, u32 id) {
    u8* base;
    char* p;
    u32 cnt;
    u8* result;
    u32* eb;
    u32 cat;
    result = 0;
    base = (u8*)entry->field_0x2C->getResourceBase(entry, 0);
    cat = id >> 27;
    if (cat >= 0x0E && cat <= 0x0F) {
        if (entry->field_0x2C->isInUse(entry) != 0) return base;
        return 0;
    }
    if (base != 0 && strcmp("KYP", (const char*)base) == 0) {
        ml::FixStr<64> buf(true);
        // TU-local view of the resource blob header: entry count at +0x08,
        // entry words at +0x10 (16 bytes each; word 0 is the base-relative
        // offset, word 2 (+8) the name tag).
        struct KypBase {
            u8 _pad08[0x08];
            u32 count;      // +0x08
            u8 _pad0C[0x04];
            u32 entryWords[]; // +0x10
        };
        KypBase* kb = (KypBase*)base;
        eb = kb->entryWords;
        Tok_FormatStr(buf, id, 0, 0);
        cnt = kb->count;
        p = (char*)eb;
        for (u32 i = 0; i < cnt; p += 0x10, i++) {
            if (strncmp(buf.mString, p + 8, 8) == 0) {
                u32 off = eb[i * 4];
                result = base + off;
                break;
            }
        }
    }
    return result;
}

// ============================================================
// CfRes_updateEntry (0x4D4) - main update
// ============================================================
// Per-record state machine tick. Drives the fade counter at +0x36 through
// its load/unload thresholds, cancels in-flight device I/O when the lookup
// object reports it, and releases the record's data buffer once the fade
// finishes. paramLoad/paramFade/paramCancel select which caller policy
// applies; when both load and cancel are false they default to true.
bool CfRes_updateEntry(ResInfoEntry* self, bool paramLoad, bool paramFade, bool paramCancel) {
    if (paramLoad == false && paramCancel == false) {
        paramLoad = true;
        paramFade = true;
    }

    // Bit set while a system-wide clear is active (raises the unload floor).
    bool hasClear = false;
    if (gflagGateMask8()) {
        if (gmPauseFlags & 0x10) {
            hasClear = true;
        }
    }

    bool didWork = false;

    u32* data = self->data;
    u32 gbit6 = (gmPauseFlags >> 6) & 1;
    if (data != 0) {
        if (self->field_0x00 & 0x80) {
            u32 flags = self->field_0x2C->getFlags();
            if (flags & 0x10000) {
                // Streaming path: probe first, optionally cancel pending IO.
                if (self->field_0x2C->isReading(self) != 0) {
                    if (paramCancel) {
                        CDeviceFile::cancel(self->field_0x28);
                        self->field_0x28 = 0;
                    } else {
                        return false;
                    }
                }
                CDeviceVI::waitForDrawDone();
                if (KyoshinHeap_Contains38(self->data)) {
                    KyoshinHeap_Free38(self->data);
                } else {
                    if (KyoshinHeap_Contains78(self->data)) {
                        KyoshinHeap_Free78(self->data, 1);
                    } else if (self->data != 0) {
                        mtl::MemManager::deallocate(self->data);
                        self->data = 0;
                    }
                }
                didWork = true;
            } else {
                if (self->field_0x2C->isReading(self) != 0) {
                    CDeviceFile::cancel(self->field_0x28);
                    self->field_0x28 = 0;
                    if (KyoshinHeap_Contains38(self->data)) {
                        KyoshinHeap_Free38(self->data);
                    } else {
                        if (KyoshinHeap_Contains78(self->data)) {
                            KyoshinHeap_Free78(self->data, 1);
                        } else if (self->data != 0) {
                            mtl::MemManager::deallocate(self->data);
                            self->data = 0;
                        }
                    }
                    didWork = true;
                }
                if (paramLoad) {
                    // Fade start: pick an initial counter value from the global
                    // mode bits and the entry flags.
                    int st = KyoshinHeap_GetCount38();
                    // Global mode word is read twice (retail keeps two loads).
                    u32 f24a = *(volatile u32*)&gmGameFlags;
                    int mode = 1;
                    u32 f24b = *(volatile u32*)&gmGameFlags;
                    if ((((f24a & 0x2000000) | (f24a & 0x400)) == 0) && ((f24b & 0x40000) == 0)) {
                        mode = 0;
                    }
                    if (self->field_0x0C == 0) {
                        self->field_0x0C = (u32)self->data;
                        if (mode != 0) {
                            if (gEffectSystem != 0 && self->field_0x10 != 0) {
                                walkReslistBE8vt((void*)self->field_0x10);
                            }
                            self->field_0x36 = 2;
                        } else if (self->field_0x00 & 0x200) {
                            self->field_0x36 = 5;
                        } else if (hasClear) {
                            self->field_0x36 = 3;
                        } else if (paramFade) {
                            self->field_0x36 = 0xf;
                        } else {
                            self->field_0x36 = 0x96;
                        }
                    } else {
                        // Fade running: clamp the counter by priority, then step.
                        if (hasClear) {
                            if (self->field_0x36 > 3) {
                                self->field_0x36 = 3;
                            }
                        } else if (gbit6 != 0) {
                            if (self->field_0x36 > 5) {
                                self->field_0x36 = 5;
                            }
                        }
                        if (st == 0) {
                            if (self->field_0x36 > 3) {
                                self->field_0x36 = 3;
                            }
                        } else if ((u32)st < 1) {
                            if (self->field_0x36 > 0xf) {
                                self->field_0x36 = 0xf;
                            }
                        } else if ((u32)st < 2) {
                            if (self->field_0x36 > 0x1e) {
                                self->field_0x36 = 0x1e;
                            }
                        }
                        s16 v = self->field_0x36 - 1;
                        self->field_0x36 = v;
                        if (v == 2) {
                            // Fade threshold reached: unregister from the shared
                            // list and notify the audio grid for ids 0x59..0x60.
                            if (gEffectSystem != 0 && self->field_0x10 != 0) {
                                walkReslistBE8vt((void*)self->field_0x10);
                            }
                            // Keep the raw id live in r3: retail computes
                            // id+0x10000 into a second register.
                            u32 id = self->field_0x30;
                            u32 n = id + 0x10000;
                            if ((u16)(n - 0x59) <= 7) {
                                triggerObjsByType();
                            }
                            if (self->field_0x00 & 0x800) {
                                CfSoundMan_StopSlotByMode(self->field_0x32 + 5, -1, 0);
                            }
                        } else if (v <= 0) {
                            // Fade finished: release the sound voice and buffer.
                            CDeviceVI::waitForDrawDone();
                            if (self->field_0x00 & 0x800) {
                                CfSoundMan_CloseRecord(self->field_0x32 + 5);
                                self->field_0x00 &= ~0x800;
                            }
                            KyoshinHeap_Free38((void*)self->field_0x0C);
                            didWork = true;
                        }
                    }
                } else {
                    CDeviceVI::waitForDrawDone();
                    if (self->field_0x00 & 0x800) {
                        CfSoundMan_CloseRecord(self->field_0x32 + 5);
                        self->field_0x00 &= ~0x800;
                    }
                    KyoshinHeap_Free38((void*)self->data);
                    didWork = true;
                }
            }
        }
    } else {
        // No data attached: just drop any cached resource registration.
        if (self->field_0x10 != 0 && gEffectSystem != 0) {
            walkReslistBE8vt((void*)self->field_0x10);
            EffSched_LookupB(gEffectSystem, (void*)self->field_0x10);
            self->field_0x10 = 0;
        }
    }

    if (didWork) {
        // Work was done this tick: clear the global reload bit and fully
        // reset the record back to its empty state.
        gmPauseFlags &= ~0x40;
        if (gEffectSystem != 0 && self->field_0x10 != 0) {
            walkReslistBE8vt((void*)self->field_0x10);
            EffSched_LookupB(gEffectSystem, (void*)self->field_0x10);
            self->field_0x10 = 0;
        }
        u32 id = self->field_0x30;
        u32 n = id + 0x10000;
        if ((u16)(n - 0x59) <= 7) {
            triggerObjsByType();
        }
        self->data = 0;
        self->field_0x1C = 0;
        self->field_0x0C = 0;
        self->field_0x36 = 0;
        self->field_0x00 = 0;
        self->field_0x38 = 0;
        self->field_0x3A = 0;
        self->field_0x04 = 0;
    }
    return didWork;
}

// ============================================================
// CfRes_findGridEntry (0xD0) - search entry
// ============================================================
void* CfRes_findGridEntry(void* container, u32 id, u32* outIdx, u32* outVal, int start, int end) {
    *outIdx = 0;
    *outVal = -1;
    if (id != 0) {
        ResGridEntry* p;
        ResGridEntry* startEntry = ((ResGridEntry*)container + start);
        p = startEntry;
        for (int i = start; i < end; p++, i++) {
            if (id == p->id) {
                *outIdx = i;
                *outVal = (((ResGridEntry*)container + i)->value);
                (((ResGridEntry*)container + i)->field_0x10 = 0);
                (((ResGridEntry*)container + i)->field_0x3A = 0);
                return &(((ResGridEntry*)container + i)->field_0x04);
            }
        }
        p = startEntry;
        for (int i = start; i < end; p++, i++) {
            if (p->id == 0) {
                *outIdx = i;
                *outVal = (((ResGridEntry*)container + i)->value);
                (((ResGridEntry*)container + i)->field_0x10 = 0);
                (((ResGridEntry*)container + i)->field_0x3A = 0);
                return &(((ResGridEntry*)container + i)->field_0x04);
            }
        }
    }
    return 0;
}

// ============================================================
// CfRes_findLowEntryOrMark (0x58)
// ============================================================
extern "C" u8* CfRes_findLowEntryOrMark(u8* container, u32 id, u32* outIdx, u32* outVal) {
    u8* r = (u8*)CfRes_findGridEntry(container, id, outIdx, outVal, 0x59, 0x61);
    if (r == 0) CfRes_orBits_649B4(container, 2);
    return r;
}

// ============================================================
// CfRes_findMidEntry (0x54) - search entries at 0x2D0
// ============================================================
u8* CfRes_findMidEntry(u8* container, u32 id, u32* outIdx) {
    *outIdx = 0;
    if (id != 0) {
        // 0x4D entries at container+0x2D0 (logical indices 0xC..0x58). Keep a
        // separate pointer IV so the id load uses +8(r6) (retail shape).
        ResEntry* entries = (ResEntry*)((ResInfoWork*)container)->entries;
        ResEntry* grid = (ResEntry*)container;
        for (int i = 0xC; i < 0x4D + 0xC; entries++, i++) {
            if (id == entries->id) {
                *outIdx = i;
                return grid[i].data;
            }
        }
    }
    return 0;
}

// ============================================================
// CfRes_findHighEntryById (0x64) - search entries at 0x16BC
// ============================================================
extern "C" u8* CfRes_findHighEntryById(u8* container, u32 id, u32* outIdx, u32* outVal) {
    *outIdx = 0;
    *outVal = -1;
    if (id != 0) {
        // 0x20-entry table at container+0x16BC (logical indices 0x61..0x80).
        // Pointer IV walks the table; the found path re-derives container+i*0x3C
        // from the index (retail shape: mulli + add).
        ResEntry* entries = (ResEntry*)&((ResInfoContainer*)container)->grid[8];
        ResEntry* grid = (ResEntry*)container;
        for (int i = 0x61; i < 0x81; entries++, i++) {
            if (id == entries->id) {
                *outIdx = i;
                *outVal = grid[i].value;
                return grid[i].data;
            }
        }
    }
    return 0;
}

// ============================================================
// CfRes_updateGrids (0x244) - update/resolve
// ============================================================
// Frame tick for the 0x59..0x80 resource grids. Depending on global flags it
// either resets the 0x1ED0 counter (param ? 3.0 : 120.0) or decrements it
// toward 0; then walks both grids, unloading/resetting entries whose state
// flags say they are done, and clearing the resolution probe for the rest.
// Retail reads the global flag word twice (bit 0x20 gate, then the rest);
// two plainly named reads keep those loads separate in the source.
bool CfRes_updateGrids(ResInfoContainer* self, bool param) {
    // Declaration order mirrors retail callee-saved coloring:
    // cond=r31, flag25=r30, res=r29, target=r28, base=r27, any=r26.
    u32 fGate = gmGameFlags;
    u32 flags = gmGameFlags;

    bool cond;
    bool flag25;
    float minVal;
    void* res;
    ResInfoEntry* target;
    ResGridEntry* base;
    bool any = false;
    int i;

    cond = true;
    if (((fGate & 0x20) == 0)
     && (((flags & 0x2000000) | (flags & 0x400)) == 0)) {
        cond = false;
    }
    flag25 = (flags & 0x40000) != 0;

    if (cf::CfGameManager::processEventQueueB()) return false;
    if (flag25) return false;

    minVal = 0.0f;
    if (cond || flag25) {
        // Shared-store form: MWCC emits one stfs for both arms (retail).
        self->field_0x1ED0 = param ? 3.0f : 120.0f;
    } else {
        // flag25 is provably 0 here (early-returned above); the redundant
        // test mirrors the retail `beq cr1` reusing the earlier compare flag.
        float limit = 0.0f;
        self->field_0x1ED0 -= 1.0f;
        if (self->field_0x1ED0 < limit) {
            self->field_0x1ED0 = limit;
        }
    }

    minVal = 0.0f;
    base = self->grid;                                  // 0x14DC
    target = (ResInfoEntry*)&self->grid[0].field_0x04;  // 0x14E0
    for (i = 0x59; i < 0x81; i++, base++, target++) {
        res = base->lookup->getResourceBase(target, 0);
        if (res != 0 && KyoshinHeap_Contains38(res)) {
            bool unload;
            if (i >= 0x61) {
                unload = (self->field_0x1ED0 <= minVal)
                      && (((ResGridEntryEx*)base)->field_0x3C == 0);
            } else if (param) {
                unload = ((ResGridEntryEx*)base)->field_0x3E == 0;
            } else {
                unload = ((ResGridEntryEx*)base)->field_0x3C == 0;
            }
            if (unload) {
                if (cond) {
                    if ((base->field_0x04 & 0x200) != 0
                     && base->handle == (CFileHandle*)gmQueuedEventCount) {
                        continue;
                    }
                }
                if (flag25) {
                    if ((base->field_0x04 & 0x400) != 0
                     && base->handle == (CFileHandle*)gmQueuedEventCount) {
                        continue;
                    }
                }
                if (res != 0) {
                    if (CfRes_updateEntry((ResInfoEntry*)target, true, param, false)) {
                        any = true;
                    }
                }
            } else {
                if (base->lookup->isInUse(target) != 0) {
                    if (base->field_0x10 != 0) {
                        base->field_0x10 = 0;
                    }
                }
            }
        }
    }
    if (any) {
        CDeviceVI::waitForDrawDone();
    }
    return any;
}

// ============================================================
// CfRes_findIdInRange (0x68) - search id in [start, end)
// ============================================================
void* CfRes_findIdInRange(u8* self, u32 id, int start, int end) {
    ResEntry* entry = (ResEntry*)((u8*)self + start * 0x3C);
    int i;
    // Counted for-loop with live-out index: MWCC emits subf/mtctr guard +
    // bdnz (retail). Pointer IV advances first in the header.
    for (i = start; i < end; entry++, i++) {
        if (id == entry->id) goto found;
    }
    i = -1;
found:
    // -1 (not found) fails the unsigned <= 0x81 test; a found index must be
    // within the grid to be addressable.
    int flag = 0;
    if ((u32)i <= 0x81) {
        flag = 1;
    }
    if (flag != 0) {
        return (u8*)self + i * 0x3C + 4;
    }
    return 0;
}

// ============================================================
// CfRes_findHighEntry (0xC) - wrapper
// ============================================================
extern "C" u8* CfRes_findHighEntry(u8* container, u32 id, u32* outIdx, u32* outVal) {
    return (u8*)CfRes_findGridEntry(container, id, outIdx, outVal, 0x61, 0x81);
}

// ============================================================
// CfRes_resetAllEntries (0x7C) - reset entries
// ============================================================
void CfRes_resetAllEntries(ResInfoEntry* entry) {
    ResInfoEntry* e = entry;
    for (int i = 0; i < 0x82; i++, e++) {
        if (e->field_0x2C != 0) {
            // Retail passes the record's 0x2C slot to CDeviceFile::cancel
            // (treats it as a file handle here).
            CDeviceFile::cancel((CFileHandle*)e->field_0x2C);
            e->data = 0;
            e->field_0x0C = 0;
            e->field_0x2C = 0;
            e->field_0x04 = 0;
            e->field_0x28 = 0;
            e->field_0x24 = 0;
        }
        e->field_0x18 = 0;
    }
}

// ============================================================
// CfRes_initHighGrid, 80067E78, 80067F10, 80067FE0, 80068078, 80068110, 80068254 - loop over entries
// ============================================================

// CfRes_initHighGrid (0xC4) - init entries
// Zeroes the overlapping s16 state words that trail every gridLow record
// (they physically overlay the following record's first bytes), then walks
// the 0x16BC grid resolving each entry's resource base and clearing its own
// trailing state words.
extern "C" void CfRes_initHighGrid(u8* container) {
    // Zero the trailing s16 state words of each gridLow record (they
    // physically overlay the following record's first bytes). Indexed
    // through the container grid so MWCC unrolls to r3-relative halfword
    // stores (retail).
    for (int k = 0; k < 8; k++) {
        ((ResGridEntryEx*)&((ResInfoContainer*)container)->grid[k])->field_0x3C = 0;
        ((ResGridEntryEx*)&((ResInfoContainer*)container)->grid[k])->field_0x3E = 0;
    }

    ResInfoEntry* target = (ResInfoEntry*)(container + 0x16C0);
    ResGridEntry* base = (ResGridEntry*)(container + 0x16BC);
    for (int i = 0x61; i < 0x81; i++) {
        base->lookup->getResourceBase(target, 0);
        ((ResGridEntryEx*)base)->field_0x3C = 0;
        ((ResGridEntryEx*)base)->field_0x3E = 0;
        base++;
        target++;
    }
}

// CfRes_updateHighGrid (0x98) - load entries
// Walks the 0x16BC grid (indices 0x61..0x80): for each entry whose resource
// object resolves a base for the target record, run the main update.
extern "C" void CfRes_updateHighGrid(u8* container, bool param) {
    ResInfoEntry* target = (ResInfoEntry*)(container + 0x16C0);
    ResGridEntry* base = (ResGridEntry*)(container + 0x16BC);
    for (int i = 0x61; i < 0x81; i++) {
        if (base->lookup->getResourceBase(target, 0) != 0) {
            CfRes_updateEntry((ResInfoEntry*)target, 0, 0, param);
        }
        target++;
        base++;
    }
}

// CfRes_updateHighGridFiltered (0xD0)
extern "C" void CfRes_updateHighGridFiltered(ResInfoContainer* container, bool param) {
    if (KyoshinHeap_HasActive54()) return;
    ResInfoEntry* target = (ResInfoEntry*)&container->grid[8].field_0x04;
    ResGridEntry* base = &container->grid[8];
    for (int i = 0x61; i < 0x81; i++, target++, base++) {
        u8* r = (u8*)base->lookup->getResourceBase(target, 0);
        if (r != 0) {
            u32 cat = base->id >> 27;
            bool skip = (cat == 8) || (cat == 11);
            if (skip) continue;
            CfRes_updateEntry((ResInfoEntry*)target, 0, 0, param);
        }
    }
}

// CfRes_updateHighGridFlagged (0x98)
// Same grid walk; only entries whose data word carries the 0x30000 flag bits
// are updated.
extern "C" void CfRes_updateHighGridFlagged(u8* container) {
    ResInfoEntry* target = (ResInfoEntry*)(container + 0x16C0);
    ResGridEntry* base = (ResGridEntry*)(container + 0x16BC);
    for (int i = 0x61; i < 0x81; i++) {
        if (base->lookup->getResourceBase(target, 0) != 0) {
            if (base->field_0x04 & 0x3000) {
                CfRes_updateEntry((ResInfoEntry*)target, 0, 0, true);
            }
        }
        target++;
        base++;
    }
}

// CfRes_reloadLoadedEntries (0x98)
// Walks the 0x14DC grid (indices 0x59..0x80); entries whose resolved base is
// a loaded MCA are force-reloaded.
extern "C" void CfRes_reloadLoadedEntries(u8* container) {
    // Walks the 0x14DC grid (indices 0x59..0x80); entries whose resolved
    // base is a loaded MCA are force-reloaded.
    ResInfoEntry* target = (ResInfoEntry*)(container + 0x14E0);
    ResGridEntry* base = (ResGridEntry*)(container + 0x14DC);
    for (int i = 0x59; i < 0x81; i++) {
        u8* r = (u8*)base->lookup->getResourceBase(target, 0);
        if (r != 0) {
            if (KyoshinHeap_Contains38(r)) {
                CfRes_updateEntry((ResInfoEntry*)target, 1, 1, 0);
            }
        }
        target++;
        base++;
    }
}

// CfRes_updateLowGrid (0x144)
// Grid walk over 0x14DC (indices 0x59..0x60). With `param` the update runs
// for entries carrying the 0x200/0x400 bits; without it, entries lacking
// those bits are updated unless the global flagResult (0x40000/0x8000)
// excludes the entry's category (8/11).
extern "C" void CfRes_updateLowGrid(u8* container, bool param) {
    CDeviceVI::waitForDrawDone();
    u32 flags24 = gmGameFlags;
    bool flagResult = (flags24 & 0x40000) | (flags24 & 0x8000);
    ResInfoEntry* target = (ResInfoEntry*)(container + 0x14E0);
    ResGridEntry* base = (ResGridEntry*)(container + 0x14DC);
    for (int i = 0x59; i < 0x61; i++, target++, base++) {
        u8* r = (u8*)base->lookup->getResourceBase(target, 0);
        if (r != 0 && KyoshinHeap_Contains38(r)) {
            if (((ResGridEntryEx*)base)->field_0x3E == 0) {
                if (base->lookup->isInUse(target) != 0) {
                    u32 fl = base->field_0x04;
                    bool hasFlag2 = (fl & 0x200) || (fl & 0x400);
                    if (param && hasFlag2) {
                        CfRes_updateEntry((ResInfoEntry*)target, 0, 0, 1);
                    } else if (!hasFlag2) {
                        u32 cat = base->id >> 27;
                        if (!(flagResult && (cat == 8 || cat == 11))) {
                            CfRes_updateEntry((ResInfoEntry*)target, 0, 0, 1);
                        }
                    }
                }
            }
        }
    }
}

// CfRes_updateFlaggedGrid (0x104)
// Grid walk over 0x14DC (indices 0x59..0x80): run the main update for each
// entry whose resolved base is a loaded MCA, not dirty (s16 at +0x3E), and
// resolvable via the vtable+0x40 probe, carrying the 0x200/0x400 bits.
// waitForDrawDone precedes the first update only.
extern "C" void CfRes_updateFlaggedGrid(u8* container) {
    ResInfoEntry* target = (ResInfoEntry*)(container + 0x14E0);
    ResGridEntry* base = (ResGridEntry*)(container + 0x14DC);
    bool waited = false;
    for (int i = 0x59; i < 0x81; i++, target++, base++) {
        u8* r = (u8*)base->lookup->getResourceBase(target, 0);
        if (r != 0 && KyoshinHeap_Contains38(r)) {
            if (((ResGridEntryEx*)base)->field_0x3E == 0) {
                if (base->lookup->isInUse(target) != 0) {
                    bool hasFlag2 = true;
                    u32 fl = base->field_0x04;
                    if ((fl & 0x200) == 0 && (fl & 0x400) == 0) hasFlag2 = false;
                    if (hasFlag2) {
                        if (!waited) CDeviceVI::waitForDrawDone();
                        waited = true;
                        CfRes_updateEntry((ResInfoEntry*)target, 0, 0, 1);
                    }
                }
            }
        }
    }
}

// ============================================================
// CfRes_tickIfFlagged (0xD4) - flag handling
// ============================================================
void CfRes_tickIfFlagged(void* container) {
    bool f40, f10, flag2;
    flag2 = testWordFlag((const u32*)container, 2) != 0;
    f10 = testResInfoFlag(0x10) != 0;
    f40 = testResInfoFlag(0x40) != 0;

    if (gflagGateMask8() || (f10 && f40)) {
        flag2 = true;
        CfRes_orBits_649B4(container, 1);
    }

    if (testWordFlag((const u32*)container, 1)) {
        CfRes_updateGrids((ResInfoContainer*)container, flag2);
        clearWordFlag((u32*)container, 2);
    }
}

// ============================================================
// Constructor. The ResInfoEntryTable base zeroes the header flag word and
// the 130-record entry table (0x3C stride starting at +0x04); record 0 is
// spelled out so its stores stay r3-relative (retail peels it), the rest
// runs as a pointer walk that MWCC unrolls x8. The 13 embedded policy
// objects (mInfoMap..mInfoTBox) then get their vptrs from implicit member
// construction, and the body resets the embedded reslist ring at 0x1EB4,
// allocates the node pool (130 x 0xC) and clears each node's next link.
// ============================================================
inline ResInfoEntryTable::ResInfoEntryTable() {
    flags = 0;
    entries[0].field_0x00 = 0;
    entries[0].field_0x04 = 0;
    entries[0].field_0x08 = 0;
    entries[0].field_0x10 = 0;
    entries[0].field_0x18 = 0;
    entries[0].field_0x1C = 0;
    entries[0].field_0x24 = 0;
    entries[0].field_0x28 = 0;
    entries[0].field_0x34 = 0;
    entries[0].field_0x38 = 0;
    entries[0].field_0x3A = 0;

    ResCtorEntry* entry = &entries[1];
    ResCtorEntry* end = &entries[0x82];
    while (entry < end) {
        entry->field_0x00 = 0;
        entry->field_0x04 = 0;
        entry->field_0x08 = 0;
        entry->field_0x10 = 0;
        entry->field_0x18 = 0;
        entry->field_0x1C = 0;
        entry->field_0x24 = 0;
        entry->field_0x28 = 0;
        entry->field_0x34 = 0;
        entry->field_0x38 = 0;
        entry->field_0x3A = 0;
        entry++;
    }
}

ResInfoTable::ResInfoTable() {
    mResList.reserve((mtl::ALLOC_HANDLE)CfRes_getAllocHandle(), 0x82);
}

// ============================================================
// Destructor: destroyList() on the node pool, then the reslist<unsigned short>
// member's own (inline) teardown. The weak reslist/_reslist_base dtors and
// vtables this TU owns in retail are compiler-emitted from the ctor.
// ============================================================
ResInfoTable::~ResInfoTable() {
    mResList.clear();
    if (mResList.unk1C == false && mResList.mList != NULL) {
        delete[] mResList.mList;
        mResList.mList = NULL;
    }
    mResList.mCapacity = 0;
}

extern "C" void __dt__80067670(u8* self) {
    ResInfoStorage* obj = (ResInfoStorage*)self;

    // clearList: walk the ring from the sentinel, zeroing each node's mNext
    // link (T is trivially destructible, so there is no per-item teardown),
    // then reset the sentinel to an empty ring.
    ResInfoListNode* cur = obj->mStartNodePtr->next;
    while (cur != obj->mStartNodePtr) {
        ResInfoListNode* node = cur;
        cur = cur->next;
        node->next = 0;
    }
    obj->mStartNodePtr->next = obj->mStartNodePtr;
    obj->mStartNodePtr->prev = obj->mStartNodePtr;

    // destroyList tail: free the slot array unless ownership was transferred.
    if (obj->mOwnsList == 0 && obj->mList != 0) {
        operator delete[](obj->mList);
        obj->mList = 0;
    }
    obj->mCapacity = 0;
}

// ============================================================
// CfRes_initWork (0x658) - initializer
// ============================================================
// Full initializer: bulk-clears everything after the flag word, sets bit 0,
// resets the fade counter, re-closes the embedded reslist ring at 0x1EB4,
// then fills the three 0x3C-stride record tables.
//
// Session notes (matching residual, best 362/1644B vs retail 1624B):
// - The 0x2D0 fill MUST be two ranges (n<0x48 counted + n<0x50 unrolled).
//   A single n<0x50 loop makes MWCC emit ctr=10 with NO 8-record tail block
//   (-364B); do-while forms suppress the unroll entirely (addic. shape).
// - The flags/counter/ring-clear region is schedule-sensitive: the explicit
//   `u32 flags = self->flags | 1; counter = ...; self->flags = flags;`
//   order reproduces retail's lfs/stfs placement; plain `|=` hoists the
//   head load too early.
// - Remaining residual: global GPR coloring cascade - our allocator splits
//   the zero constant across r9/r11/r27/r29/r31 where retail unifies it in
//   r0, and maps retail's per-category address regs one-to-many; plus ~5
//   insns of size drift around the unrolled 8-record tail. Removing the
//   cached `u32* slots` local (r31-relative addressing) frees one callee-
//   saved reg but shifts ALL colors (_savegpr_19) and scores worse (383).
//   Likely needs whole-function allocation alignment, not a local fix.
extern "C" void CfRes_initWork(ResInfoWork* self) {
    memset(&self->_04, 0, 0x1E78);
    u32 flags = self->flags | 1;
    self->counter = 0.0f;
    self->flags = flags;

    // Reset the embedded reslist ring: unlink every node, then close the
    // sentinel back on itself.
    ResInfoListNode* cur = self->mStartNodePtr->next;
    while (cur != self->mStartNodePtr) {
        ResInfoListNode* node = cur;
        cur = cur->next;
        node->next = NULL;
    }
    self->mStartNodePtr->next = self->mStartNodePtr;
    self->mStartNodePtr->prev = self->mStartNodePtr;

    // Scratch lookup slots baked into the record tables.
    u32* slots = self->slots;

    // Small type table at 0x78: sound categories 2..11, each bound to its
    // manager slot. Statement order follows the retail store sequence.
    ResInitEntry* pre = self->preTable;
    pre[0].field_0x30 = (ResInfoListNode*)&slots[0];
    pre[0].field_0x36 = 2;
    pre[0].field_0x37 = 0;
    pre[0].field_0x34 = 2;
    pre[1].field_0x30 = (ResInfoListNode*)&slots[1];
    pre[1].field_0x36 = 3;
    pre[1].field_0x37 = 0;
    pre[1].field_0x34 = 3;
    pre[2].field_0x30 = (ResInfoListNode*)&slots[2];
    pre[2].field_0x36 = 4;
    pre[2].field_0x37 = 0;
    pre[2].field_0x34 = 4;
    pre[3].field_0x30 = (ResInfoListNode*)&slots[3];
    pre[3].field_0x36 = 5;
    pre[3].field_0x37 = 0;
    pre[3].field_0x34 = 5;
    pre[4].field_0x30 = (ResInfoListNode*)&slots[4];
    pre[4].field_0x36 = 6;
    pre[4].field_0x37 = 0;
    pre[4].field_0x34 = 6;
    pre[6].field_0x30 = (ResInfoListNode*)&slots[5];
    pre[6].field_0x36 = 8;
    pre[6].field_0x37 = 0;
    pre[6].field_0x34 = 8;
    pre[7].field_0x30 = (ResInfoListNode*)&slots[10];
    pre[7].field_0x36 = 9;
    pre[7].field_0x37 = 0;
    pre[7].field_0x34 = 9;
    pre[8].field_0x30 = (ResInfoListNode*)&slots[11];
    pre[8].field_0x36 = 10;
    pre[8].field_0x37 = 0;
    pre[8].field_0x34 = 10;
    pre[5].field_0x30 = (ResInfoListNode*)&slots[11];
    pre[5].field_0x36 = 7;
    pre[5].field_0x37 = 0;
    pre[5].field_0x34 = 7;
    pre[9].field_0x30 = (ResInfoListNode*)&slots[12];
    pre[9].field_0x36 = 11;
    pre[9].field_0x37 = 0;
    pre[9].field_0x34 = 11;

    // 0x2D0 table: records forming an 11-wide grid (logical ids 0xC..0x5B).
    // field_0x36/0x37 decompose the linear index n into row/col. Written as
    // two ranges (0..0x47 counted, 0x48..0x4F fully unrolled by MWCC); the
    // last 3 records physically overlay gridLow[0..2], which the explicit
    // block below re-initializes (retail does the same double write).
    ResInitEntry* e = self->entries;
    int n = 0;
    for (; n < 0x48; n++, e++) {
        e->field_0x30 = (ResInfoListNode*)&slots[6];
        e->field_0x36 = n / 11;
        e->field_0x37 = n % 11;
        e->field_0x34 = (s16)(0xC + n);
    }
    for (; n < 0x50; n++, e++) {
        e->field_0x30 = (ResInfoListNode*)&slots[6];
        e->field_0x36 = n / 11;
        e->field_0x37 = n % 11;
        e->field_0x34 = (s16)(0xC + n);
    }

    // Low grid: ids 0x59..0x60.
    ResInitEntry* g = self->gridLow;
    g[0].field_0x30 = (ResInfoListNode*)&slots[8];
    g[0].field_0x36 = 0;
    g[0].field_0x37 = 0;
    g[0].field_0x34 = 0x59;
    g[1].field_0x30 = (ResInfoListNode*)&slots[8];
    g[1].field_0x36 = 0;
    g[1].field_0x37 = 0;
    g[1].field_0x34 = 0x5a;
    g[2].field_0x30 = (ResInfoListNode*)&slots[8];
    g[2].field_0x36 = 0;
    g[2].field_0x37 = 0;
    g[2].field_0x34 = 0x5b;
    g[3].field_0x30 = (ResInfoListNode*)&slots[8];
    g[3].field_0x36 = 0;
    g[3].field_0x37 = 0;
    g[3].field_0x34 = 0x5c;
    g[4].field_0x30 = (ResInfoListNode*)&slots[8];
    g[4].field_0x36 = 0;
    g[4].field_0x37 = 0;
    g[4].field_0x34 = 0x5d;
    g[5].field_0x30 = (ResInfoListNode*)&slots[8];
    g[5].field_0x36 = 0;
    g[5].field_0x37 = 0;
    g[5].field_0x34 = 0x5e;
    g[6].field_0x30 = (ResInfoListNode*)&slots[8];
    g[6].field_0x36 = 0;
    g[6].field_0x37 = 0;
    g[6].field_0x34 = 0x5f;
    g[7].field_0x30 = (ResInfoListNode*)&slots[8];
    g[7].field_0x36 = 0;
    g[7].field_0x37 = 0;
    g[7].field_0x34 = 0x60;

    // High grid: ids 0x61..0x80, lookup slot B; columns continue at 8.
    e = self->gridHigh;
    int col = 8;
    for (int n = 0x61; n < 0x81; n++, col++, e++) {
        e->field_0x30 = (ResInfoListNode*)&slots[9];
        e->field_0x36 = col;
        e->field_0x37 = 0;
        e->field_0x34 = n;
    }
}

// ============================================================
// Named wrappers for -2 targets
// ============================================================

bool testResInfoFlag(u32 flags) {
    return (gmPauseFlags & flags) != 0;
}

bool testWordFlag(const u32* p, u32 mask) {
    return (*p & mask) != 0;
}

void clearWordFlag(u32* words, u32 mask) {
    *words &= ~mask;
}

char* getEntryPtr(char* base, int a, int b) {
    return (char*)((ResEntry*)base)[a + b + 0x59].data;
}

int CfRes_hashIndex11(void* base, int a) { return a * 11 + 13; }

char* getEntryPtrGrid(char* base, int a, int b) {
    return (char*)((ResEntry*)base)[b + a * 11 + 12].data;
}


// Search the 40 reload slots (entries 0x59..0x80 of the instance table) for
// `id`; on a hit report the slot index and its +0x36 byte and return the
// slot's data. Misses leave index 0 / value -1 and return null. C linkage:
// the retail name is unmangled (callers declare it in their own headers).
extern "C" u8* findResEntry(ResEntry* entries, u32 id, u32* outIndex, u32* outValue) {
    *outIndex = 0;
    *outValue = (u32)-1;
    if (id != 0) {
        for (u32 i = 0x59; i < 0x59 + 0x28; i++) {
            if (id == entries[i].id) {
                *outIndex = i;
                *outValue = entries[i].value;
                return entries[i].data;
            }
        }
    }
    return 0;
}

