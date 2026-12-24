// Auto-scaffolded catalog TU for kyoshin/cf/IResInfo
// Replace stubs with high-level C/C++ during decomp.

#include <string.h>
#include <new>
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CfRes.hpp"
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
}

// ============================================================
// External function declarations
// ============================================================
extern "C" {





    u8* CfRes_lookupNameTable(u32*, int, u32*);
    u32 Tok_GetPrefix(const char* str);

    void walkReslistBE8vt(void*);




}
u32 CfRes_getAllocHandle(void);
s32 gflagGateMask8();
u8* CfRes_findKypEntryB(ResInfoEntry*, u32*);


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

// cancelPendingRead: cancel the entry's pending device-file handle (if any),
// clear its state fields, then reset the cached resource base.
void IResInfo::cancelPendingRead(ResInfoEntry* entry) {
    if (entry->field_0x28 != 0) {
        CDeviceFile::cancel(entry->field_0x28);
        entry->field_0x04 = 0;
        entry->data = 0;
        entry->field_0x28 = 0;
        entry->field_0x00 = 0;
        entry->field_0x24 = 0;
        entry->field_0x20 = 0;
    }
    entry->field_0x14 = 0;
}

void* IResInfo::getLazyField20(ResInfoEntry* entry) { return KyoshinHeap::getIdBuffer(); }
void* IResInfo::getLazyField10(ResInfoEntry* entry) { return KyoshinHeap::getMapBuffer(); }

// ============================================================
// IResInfoMap
// ============================================================
void* IResInfoMap::getResourceBase(ResInfoEntry* entry, int arg) { return KyoshinHeap::getMapBuffer(); }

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
void* IResInfoPreloadMap::getResourceBase(ResInfoEntry* entry, int arg) { return KyoshinHeap::getPreloadBuffer(); }

void IResInfoPreloadMap::onRelease(ResInfoEntry* entry) {}

void IResInfoPreloadMap::onLoaded(ResInfoEntry* entry) {}

// ============================================================
// IResInfoID / IResInfoLOD
// ============================================================
void* IResInfoID::getResourceBase(ResInfoEntry* entry, int arg) { return KyoshinHeap::getIdBuffer(); }

void* IResInfoLOD::getResourceBase(ResInfoEntry* entry, int arg) { return KyoshinHeap::getLodBuffer(); }

// ============================================================
// IResInfoEffect
// ============================================================
void* IResInfoEffect::getResourceBase(ResInfoEntry* entry, int arg) { return KyoshinHeap::getEffectBuffer(); }

void IResInfoEffect::onRelease(ResInfoEntry* entry) {}

// Lazily resolve the resource base, cache it in field_0x10 and register it
// with the effect-singleton list (EffSched_LookupA).
void IResInfoEffect::onLoaded(ResInfoEntry* entry) {
    if (entry->field_0x10 == 0) {
        void* r = entry->field_0x2C->getResourceBase(entry, 0);
        if (r != 0) {
            EffectRoot* fc18 = &gEffectSystem;
            if (fc18 != 0) {
                entry->field_0x10 = r;
                fc18->EffSched_LookupA(r);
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
        return KyoshinHeap::getSeBuffer0();
    }
    if (val == 7) {
        return KyoshinHeap::getSeBuffer1();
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
    if (entry->field_0x14 == 0) {
        void* result = entry->field_0x2C->getResourceBase(entry, 0);
        if (result != 0) {
            u8 type = entry->field_0x32;
            entry->field_0x14 = result;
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
void* IResInfoTBox::getResourceBase(ResInfoEntry* entry, int arg) { return KyoshinHeap::getTBoxBuffer(); }

void* IResInfoObj::getResourceBase(ResInfoEntry* entry, int arg) { return KyoshinHeap::getObjBuffer(); }

void IResInfoObj::onRelease(ResInfoEntry* entry) {}

} // namespace cf

namespace cf {

// Event-object resources: resolve the event's entry once, cache it in
// field_0x10 (registered with the effect list), then raise game flag 0x1000.
void IResInfoObj::onLoaded(ResInfoEntry* entry) {
    if (entry->field_0x10 == 0) {
        u16 a, b;
        cf::CfGameManager::getEventHalfwordPair(&a, &b);
        u8* result = CfRes_findEntryById(entry, (b << 10) | ((a << 20) | 0x60000000));
        if (result != 0) {
            EffectRoot* fc18 = &gEffectSystem;
            if (fc18 != 0) {
                entry->field_0x10 = result;
                fc18->EffSched_LookupA(result);
            }
        }
    }
    gmGameFlags |= 0x1000;
}

// ============================================================
// IResInfoMapBdat
// ============================================================
void* IResInfoMapBdat::getResourceBase(ResInfoEntry* entry, int arg) {
    return KyoshinHeap::getMapBdatBuffer();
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
// Dispatches on the entry type: types 1-5 add slot arg's offset for part
// type - 1 to the subtype's table base, type 6 reads the subtype's base + 96k,
// and types 0 and 7-10 map the entry index (guarded < 3) through per-type accessors.
void* IResInfoPc::getResourceBase(ResInfoEntry* entry, int arg) {
    u8* ret = NULL;
    u8 type = entry->field_0x33;
    u8 subtype = entry->field_0x32;
    s16 v34 = entry->field_0x34;

    switch (type) {
    case 1: ret = KyoshinHeap::getPcBuffer(subtype) + KyoshinHeap::getPcPartOffset(arg, 0); break;
    case 2: ret = KyoshinHeap::getPcBuffer(subtype) + KyoshinHeap::getPcPartOffset(arg, 1); break;
    case 3: ret = KyoshinHeap::getPcBuffer(subtype) + KyoshinHeap::getPcPartOffset(arg, 2); break;
    case 4: ret = KyoshinHeap::getPcBuffer(subtype) + KyoshinHeap::getPcPartOffset(arg, 3); break;
    case 5: ret = KyoshinHeap::getPcBuffer(subtype) + KyoshinHeap::getPcPartOffset(arg, 4); break;
    case 6: ret = KyoshinHeap::getPcBufferPart6(subtype); break;
    case 0: if (v34 < 3) ret = KyoshinHeap::getPcSharedPart0(v34); break;
    case 8: if (v34 < 3) ret = KyoshinHeap::getPcSharedPart8(v34); break;
    case 7: if (v34 < 3) ret = KyoshinHeap::getPcSharedPart7(v34); break;
    case 9: if (v34 < 3) ret = KyoshinHeap::getPcSoundBuffer(v34); break;
    case 10: if (v34 < 3) ret = KyoshinHeap::getPcEffectBuffer(v34); break;
    }
    return ret;
}

int IResInfoPc::lookupNameSlot2cached(ResInfoEntry* entry) {
    int ret = 0;
    u8 t = entry->field_0x33;
    s16 v = entry->field_0x34;
    if (t == 10 && v < 3) ret = (int)KyoshinHeap::getPcEffectBuffer(v);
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

// Range check: looks up the entry type's size limit, then returns value > limit
// (unsigned). Types 1-5 take the limit of part type - 1 in the token's slot;
// the rest are fixed (type 9's 0x62800 is the size onLoaded passes to
// CfSoundMan_BindRecordBuffer).
bool IResInfoPc::checkLimit(ResInfoEntry* entry, u32 value, u32 param) {
    u32 slot = (param >> 20) & 0x7F;
    u32 mask = 0;
    u8 type = entry->field_0x33;
    switch (type) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5: mask = KyoshinHeap::getPcPartSize(slot, type - 1); break;
    case 6: mask = 0x10000; break;
    case 8: mask = 0x32000; break;
    case 0: mask = 0xC8000; break;
    case 7: mask = 0xC800; break;
    case 9: mask = 0x62800; break;
    case 10: mask = 0x99000; break;
    }
    if (mask != 0) return value > mask;
    return false;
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
            if (r != 0 && &gEffectSystem != nullptr) {
                entry->field_0x10 = r;
                gEffectSystem.EffSched_LookupA(r);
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
    return (int)entry->field_0x10;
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
    if (entry->field_0x10 == 0 && r != 0 && &gEffectSystem != nullptr) {
        entry->field_0x10 = r;
        gEffectSystem.EffSched_LookupA(r);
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
void CfRes_releaseCachedBase(ResInfoEntry* entry, bool cleanup) {
    EffectRoot* fc18 = &gEffectSystem;
    if (fc18 != 0) {
        if (entry->field_0x10 != 0) {
            walkReslistBE8vt(entry->field_0x10);
            if (cleanup) {
                fc18->EffSched_LookupB(entry->field_0x10);
                entry->field_0x10 = 0;
            }
        }
    }
}

// ============================================================
// ResInfoEntry::update (0x4D4) - main update
// ============================================================
// Per-record state machine tick. Drives the fade counter at +0x36 through
// its load/unload thresholds, cancels in-flight device I/O when the lookup
// object reports it, and releases the record's data buffer once the fade
// finishes. paramLoad/paramFade/paramCancel select which caller policy
// applies; when both load and cancel are false they default to true.
bool ResInfoEntry::update( bool paramLoad, bool paramFade, bool paramCancel) {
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

    u32* data = this->data;
    u32 gbit6 = (gmPauseFlags >> 6) & 1;
    if (data != 0 && (this->field_0x00 & 0x80)) {
        u32 flags = this->field_0x2C->getFlags();
        if (flags & 0x10000) {
            // Streaming path: probe first, optionally cancel pending IO.
            if (this->field_0x2C->isReading(this) != 0) {
                if (paramCancel) {
                    CDeviceFile::cancel(this->field_0x28);
                    this->field_0x28 = 0;
                } else {
                    return false;
                }
            }
            CDeviceVI::waitForDrawDone();
            if (KyoshinHeap::containsRes(this->data)) {
                KyoshinHeap::freeRes(this->data);
            } else {
                if (KyoshinHeap::containsPreload(this->data)) {
                    KyoshinHeap::freePreload(this->data, 1);
                } else if (this->data != 0) {
                    mtl::MemManager::deallocate(this->data);
                    this->data = 0;
                }
            }
            didWork = true;
        } else {
            if (this->field_0x2C->isReading(this) != 0) {
                CDeviceFile::cancel(this->field_0x28);
                this->field_0x28 = 0;
                if (KyoshinHeap::containsRes(this->data)) {
                    KyoshinHeap::freeRes(this->data);
                } else {
                    if (KyoshinHeap::containsPreload(this->data)) {
                        KyoshinHeap::freePreload(this->data, 1);
                    } else if (this->data != 0) {
                        mtl::MemManager::deallocate(this->data);
                        this->data = 0;
                    }
                }
                didWork = true;
            }
            if (paramLoad) {
                // Fade start: pick an initial counter value from the global
                // mode bits and the entry flags.
                int st = KyoshinHeap::getFreeResUnits();
                // Global mode word is read twice (retail keeps two loads).
                u32 f24a = gmGameFlags;
                int mode = 1;
                u32 f24b = static_cast<const u32&>(gmGameFlags);
                if ((((f24a & 0x2000000) | (f24a & 0x400)) == 0) && ((f24b & 0x40000) == 0)) {
                    mode = 0;
                }
                if (this->field_0x0C == 0) {
                    this->field_0x0C = this->data;
                    if (mode != 0) {
                        if (&gEffectSystem != nullptr && this->field_0x10 != 0) {
                            walkReslistBE8vt(this->field_0x10);
                        }
                        this->field_0x36 = 2;
                    } else if (this->field_0x00 & 0x200) {
                        this->field_0x36 = 5;
                    } else if (hasClear) {
                        this->field_0x36 = 3;
                    } else if (paramFade) {
                        this->field_0x36 = 0xf;
                    } else {
                        this->field_0x36 = 0x96;
                    }
                } else {
                    // Fade running: clamp the counter by priority, then step.
                    if (hasClear && this->field_0x36 > 3) {
                        this->field_0x36 = 3;
                    } else if (gbit6 != 0 && this->field_0x36 > 5) {
                        this->field_0x36 = 5;
                    }
                    if (st == 0 && this->field_0x36 > 3) {
                        this->field_0x36 = 3;
                    } else if ((u32)st < 1 && this->field_0x36 > 0xf) {
                        this->field_0x36 = 0xf;
                    } else if ((u32)st < 2 && this->field_0x36 > 0x1e) {
                        this->field_0x36 = 0x1e;
                    }
                    s16 v = this->field_0x36 - 1;
                    this->field_0x36 = v;
                    if (v == 2) {
                        // Fade threshold reached: unregister from the shared
                        // list and notify the audio grid for ids 0x59..0x60.
                        if (&gEffectSystem != nullptr && this->field_0x10 != 0) {
                            walkReslistBE8vt(this->field_0x10);
                        }
                        // Keep the raw id live in r3: retail computes
                        // id+0x10000 into a second register.
                        u32 id = this->field_0x30;
                        u32 n = id + 0x10000;
                        if ((u16)(n - 0x59) <= 7) {
                            triggerObjsByType(id);
                        }
                        if (this->field_0x00 & 0x800) {
                            CfSoundMan_StopSlotByMode(this->field_0x32 + 5, -1, 0);
                        }
                    } else if (v <= 0) {
                        // Fade finished: release the sound voice and buffer.
                        CDeviceVI::waitForDrawDone();
                        if (this->field_0x00 & 0x800) {
                            CfSoundMan_CloseRecord(this->field_0x32 + 5);
                            this->field_0x00 &= ~0x800;
                        }
                        KyoshinHeap::freeRes(this->field_0x0C);
                        didWork = true;
                    }
                }
            } else {
                CDeviceVI::waitForDrawDone();
                if (this->field_0x00 & 0x800) {
                    CfSoundMan_CloseRecord(this->field_0x32 + 5);
                    this->field_0x00 &= ~0x800;
                }
                KyoshinHeap::freeRes(this->data);
                didWork = true;
            }
        }
        if (didWork) {
            // Work was done this tick: clear the global reload bit and fully
            // reset the record back to its empty state.
            gmPauseFlags &= ~0x40;
            if (&gEffectSystem != nullptr && this->field_0x10 != 0) {
                walkReslistBE8vt(this->field_0x10);
                gEffectSystem.EffSched_LookupB(this->field_0x10);
                this->field_0x10 = 0;
            }
            u32 id = this->field_0x30;
            u32 n = id + 0x10000;
            if ((u16)(n - 0x59) <= 7) {
                triggerObjsByType(id);
            }
            this->data = 0;
            this->field_0x1C = 0;
            this->field_0x0C = 0;
            this->field_0x36 = 0;
            this->field_0x00 = 0;
            this->field_0x38 = 0;
            this->field_0x3A = 0;
            this->field_0x04 = 0;
        }
    } else if (this->field_0x10 != 0) {
        if (&gEffectSystem != nullptr && this->field_0x10 != 0) {
            walkReslistBE8vt(this->field_0x10);
            gEffectSystem.EffSched_LookupB(this->field_0x10);
            this->field_0x10 = 0;
        }
    }
    return didWork;
}

bool testResInfoFlag(u32 flags) {
    return gmPauseFlags.test(flags);
}

// ============================================================
// CfRes_attachEntryData (0x84)
// ============================================================
void CfRes_attachEntryData(ResInfoEntry* entry, u32* data, u32 size) {
    if (entry->field_0x2C->getFlags() & 0x18E) {
        entry->update(0, 0, 0);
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
// Constructor. The entry records clear themselves (the first one is peeled),
// the 13 embedded policy objects get their vptrs, and the body allocates the
// reload list's node pool (one node per record).
// ============================================================
inline ResInfoEntry::ResInfoEntry() :
    field_0x00(0),
    field_0x04(0),
    data(0),
    field_0x10(0),
    field_0x18(0),
    field_0x1C(0),
    field_0x24(0),
    field_0x28(0),
    field_0x34(0),
    field_0x38(0),
    field_0x3A(0) {
}

inline ResInfoEntryTable::ResInfoEntryTable() : flags(0) {
}

ResInfoTable::ResInfoTable() {
    mResList.reserve((mtl::ALLOC_HANDLE)CfRes_getAllocHandle(), 0x82);
}

// ============================================================
// Destructor: destroyList() on the node pool (called directly: going through
// destroy() adds an inline level and swaps clearList's node/cur registers),
// then the reslist<unsigned short>
// member's own (inline) teardown. The weak reslist/_reslist_base dtors and
// vtables this TU owns in retail are compiler-emitted from the ctor.
// ============================================================
ResInfoTable::~ResInfoTable() {
    mResList.destroyList();
}

// Tear down the embedded reslist node pool (the CfRes task's destructor
// path; the table itself is not destroyed here).
void ResInfoTable::destroyResList() {
    mResList.destroy();
}

// Clear the entry records, empty the reload list, then bind every record to
// its category's policy object with its (subtype, type) and logical id.
void ResInfoTable::initWork() {
    memset(entries, 0, sizeof(entries));
    flags |= 1;
    mUnloadTimer = 0.0f;

    // Reset the reslist ring (unlink every node, close the sentinel).
    mResList.clear();

    // Single category slots 2..11, each bound to its policy object.
    entries[2].field_0x2C = &mInfoMap;
    entries[2].field_0x32 = 2;
    entries[2].field_0x33 = 0;
    entries[2].field_0x30 = 2;
    entries[3].field_0x2C = &mInfoPreloadMap;
    entries[3].field_0x32 = 3;
    entries[3].field_0x33 = 0;
    entries[3].field_0x30 = 3;
    entries[4].field_0x2C = &mInfoID;
    entries[4].field_0x32 = 4;
    entries[4].field_0x33 = 0;
    entries[4].field_0x30 = 4;
    entries[5].field_0x2C = &mInfoLOD;
    entries[5].field_0x32 = 5;
    entries[5].field_0x33 = 0;
    entries[5].field_0x30 = 5;
    entries[6].field_0x2C = &mInfoObj;
    entries[6].field_0x32 = 6;
    entries[6].field_0x33 = 0;
    entries[6].field_0x30 = 6;
    entries[8].field_0x2C = &mInfoMapBdat;
    entries[8].field_0x32 = 8;
    entries[8].field_0x33 = 0;
    entries[8].field_0x30 = 8;
    entries[9].field_0x2C = &mInfoEffect;
    entries[9].field_0x32 = 9;
    entries[9].field_0x33 = 0;
    entries[9].field_0x30 = 9;
    entries[10].field_0x2C = &mInfoSe;
    entries[10].field_0x32 = 10;
    entries[10].field_0x33 = 0;
    entries[10].field_0x30 = 10;
    entries[7].field_0x2C = &mInfoSe;
    entries[7].field_0x32 = 7;
    entries[7].field_0x33 = 0;
    entries[7].field_0x30 = 7;
    entries[11].field_0x2C = &mInfoTBox;
    entries[11].field_0x32 = 11;
    entries[11].field_0x33 = 0;
    entries[11].field_0x30 = 11;
    for (int i = 0xC, n = 0; i < 0x59; ++i, ++n) {
        entries[i].field_0x2C = &mInfoPc;
        entries[i].field_0x32 = n / 11;
        entries[i].field_0x33 = n % 11;
        entries[i].field_0x30 = i;
    }
    for (int i = 0x59, n = 0; i < 0x61; ++i, ++n) {
        entries[i].field_0x2C = &mInfoEneNpc;
        entries[i].field_0x32 = n;
        entries[i].field_0x33 = 0;
        entries[i].field_0x30 = i;
    }
    for (int i = 0x61, n = 0; i < 0x81; ++i, ++n) {
        entries[i].field_0x2C = &mInfoEneNpcEvent;
        entries[i].field_0x32 = n + 8;
        entries[i].field_0x33 = 0;
        entries[i].field_0x30 = i;
    }
}

// ============================================================
// CfRes_resetAllEntries (0x7C) - reset entries
// ============================================================
void ResInfoTable::resetAllEntries() {
    // Cancel every pending device read and drop the cached base.
    for (int i = 0; i < 0x82; i++) {
        if (entries[i].field_0x28 != 0) {
            CDeviceFile::cancel(entries[i].field_0x28);
            entries[i].field_0x04 = 0;
            entries[i].data = 0;
            entries[i].field_0x28 = 0;
            entries[i].field_0x00 = 0;
            entries[i].field_0x24 = 0;
            entries[i].field_0x20 = 0;
        }
        entries[i].field_0x14 = 0;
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
void ResInfoTable::initHighGrid() {
    // Clear the low grid's state words, then walk the high grid resolving
    // each entry's resource base and clearing its state words.
    for (int k = 0x59; k < 0x61; k++) {
        entries[k].field_0x38 = 0;
        entries[k].field_0x3A = 0;
    }
    for (int i = 0x61; i < 0x81; i++) {
        entries[i].getResource();
        entries[i].field_0x38 = 0;
        entries[i].field_0x3A = 0;
    }
}

// CfRes_updateHighGrid (0x98) - load entries
// Walks the 0x16BC grid (indices 0x61..0x80): for each entry whose resource
// object resolves a base for the target record, run the main update.
void ResInfoTable::updateHighGrid(bool param) {
    for (int i = 0x61; i < 0x81; i++) {
        if (entries[i].getResource() != 0) {
            entries[i].update(0, 0, param);
        }
    }
}

// CfRes_updateHighGridFiltered (0xD0)
void ResInfoTable::updateHighGridFiltered(bool param) {
    if (KyoshinHeap::hasPreloadWhole()) return;
    for (int i = 0x61; i < 0x81; i++) {
        void* r = entries[i].getResource();
        if (r != 0) {
            u32 cat = entries[i].field_0x04 >> 27;
            bool skip = (cat == 8) || (cat == 11);
            if (skip) continue;
            entries[i].update(0, 0, param);
        }
    }
}

// CfRes_updateHighGridFlagged (0x98)
// Same grid walk; only entries whose data word carries the 0x30000 flag bits
// are updated.
void ResInfoTable::updateHighGridFlagged() {
    // Only entries whose flag word carries the 0x3000 bits are updated.
    for (int i = 0x61; i < 0x81; i++) {
        if (entries[i].getResource() != 0) {
            if (entries[i].field_0x00 & 0x3000) {
                entries[i].update(0, 0, true);
            }
        }
    }
}

// CfRes_reloadLoadedEntries (0x98)
// Walks the 0x14DC grid (indices 0x59..0x80); entries whose resolved base is
// a loaded MCA are force-reloaded.
void ResInfoTable::reloadLoadedEntries() {
    // Walks the 0x59..0x80 grid; entries whose resolved base is a loaded MCA
    // are force-reloaded.
    for (int i = 0x59; i < 0x81; i++) {
        void* r = entries[i].getResource();
        if (r != 0) {
            if (KyoshinHeap::containsRes(r)) {
                entries[i].update(1, 1, 0);
            }
        }
    }
}

// CfRes_updateLowGrid (0x144)
// Grid walk over 0x14DC (indices 0x59..0x60). With `param` the update runs
// for entries carrying the 0x200/0x400 bits; without it, entries lacking
// those bits are updated unless the global flagResult (0x40000/0x8000)
// excludes the entry's category (8/11).
void ResInfoTable::updateLowGrid(bool param) {
    CDeviceVI::waitForDrawDone();
    u32 flags24 = gmGameFlags;
    bool flagResult = (flags24 & 0x40000) | (flags24 & 0x8000);
    for (int i = 0x59; i < 0x61; i++) {
        void* r = entries[i].getResource();
        if (r != 0 && KyoshinHeap::containsRes(r)) {
            if (entries[i].field_0x3A == 0) {
                if (entries[i].field_0x2C->isInUse(&entries[i]) != 0) {
                    u32 fl = entries[i].field_0x00;
                    bool hasFlag2 = (fl & 0x200) || (fl & 0x400);
                    if (param && hasFlag2) {
                        entries[i].update(0, 0, 1);
                    } else if (!hasFlag2) {
                        u32 cat = entries[i].field_0x04 >> 27;
                        if (!(flagResult && (cat == 8 || cat == 11))) {
                            entries[i].update(0, 0, 1);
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
void ResInfoTable::updateFlaggedGrid() {
    bool waited = false;
    for (int i = 0x59; i < 0x81; i++) {
        void* r = entries[i].getResource();
        if (r != 0 && KyoshinHeap::containsRes(r)) {
            if (entries[i].field_0x3A == 0) {
                if (entries[i].field_0x2C->isInUse(&entries[i]) != 0) {
                    bool hasFlag2 = true;
                    u32 fl = entries[i].field_0x00;
                    if ((fl & 0x200) == 0 && (fl & 0x400) == 0) hasFlag2 = false;
                    if (hasFlag2) {
                        if (!waited) CDeviceVI::waitForDrawDone();
                        waited = true;
                        entries[i].update(0, 0, 1);
                    }
                }
            }
        }
    }
}

#pragma dont_inline on  // noinline-ok: retail calls the inline flag helpers of this stretch out of line

// ============================================================
// CfRes_tickIfFlagged (0xD4) - flag handling
// ============================================================
void ResInfoTable::tickIfFlagged() {
    bool f40, f10, flag2;
    flag2 = checkMask(2) != 0;
    f10 = testResInfoFlag(0x10) != 0;
    f40 = testResInfoFlag(0x40) != 0;

    if (gflagGateMask8() || (f10 && f40)) {
        flag2 = true;
        orFlags(1);
    }

    if (checkMask(1)) {
        updateGrids(flag2);
        clearMask(2);
    }
}

// ============================================================
// Flag tests and grid index helpers
// ============================================================

ResInfoEntry* ResInfoTable::getEntryPtr(int a, int b) {
    return &entries[a + b + 0x59];
}

int ResInfoTable::hashIndex11(int a) { return a * 11 + 13; }

ResInfoEntry* ResInfoTable::getEntryPtrGrid(int a, int b) {
    return &entries[b + a * 11 + 12];
}


// ============================================================
// CfRes_findGridEntry (0xD0) - search entry
// ============================================================
ResInfoEntry* ResInfoTable::findEntryInRange(u32 id, u32* outIdx, u32* outVal, int start, int end) {
    *outIdx = 0;
    *outVal = -1;
    if (id != 0) {
        for (int i = start; i < end; i++) {
            if (id == entries[i].field_0x04) {
                *outIdx = i;
                *outVal = entries[i].field_0x32;
                entries[i].field_0x0C = 0;
                entries[i].field_0x36 = 0;
                return &entries[i];
            }
        }
        for (int i = start; i < end; i++) {
            if (entries[i].field_0x04 == 0) {
                *outIdx = i;
                *outVal = entries[i].field_0x32;
                entries[i].field_0x0C = 0;
                entries[i].field_0x36 = 0;
                return &entries[i];
            }
        }
    }
    return 0;
}

// ============================================================
// CfRes_findLowEntryOrMark (0x58)
// ============================================================
ResInfoEntry* ResInfoTable::findLowEntryOrMark(u32 id, u32* outIdx, u32* outVal) {
    ResInfoEntry* r = findEntryInRange(id, outIdx, outVal, 0x59, 0x61);
    if (r == 0) orFlags(2);
    return r;
}

// ============================================================
// CfRes_findHighEntry (0xC) - wrapper
// ============================================================
ResInfoEntry* ResInfoTable::findHighEntry(u32 id, u32* outIdx, u32* outVal) {
    return findEntryInRange(id, outIdx, outVal, 0x61, 0x81);
}

// ============================================================
// CfRes_findMidEntry (0x54) - search entries at 0x2D0
// ============================================================
ResInfoEntry* ResInfoTable::findMidEntry(u32 id, u32* outIdx) {
    *outIdx = 0;
    if (id != 0) {
        for (int i = 0xC; i < 0x4D + 0xC; i++) {
            if (id == entries[i].field_0x04) {
                *outIdx = i;
                return &entries[i];
            }
        }
    }
    return 0;
}

// ============================================================
// CfRes_findHighEntryById (0x64) - search entries at 0x16BC
// ============================================================
ResInfoEntry* ResInfoTable::findHighEntryById(u32 id, u32* outIdx, u32* outVal) {
    *outIdx = 0;
    *outVal = -1;
    if (id != 0) {
        for (int i = 0x61; i < 0x81; i++) {
            if (id == entries[i].field_0x04) {
                *outIdx = i;
                *outVal = entries[i].field_0x32;
                return &entries[i];
            }
        }
    }
    return 0;
}

// Search the 40 reload slots (entries 0x59..0x80 of the instance table) for
// `id`; on a hit report the slot index and its +0x36 byte and return the
// slot's data. Misses leave index 0 / value -1 and return null. C linkage:
// the retail name is unmangled (callers declare it in their own headers).
ResInfoEntry* ResInfoTable::findResEntry(u32 id, u32* outIndex, u32* outValue) {
    *outIndex = 0;
    *outValue = (u32)-1;
    if (id != 0) {
        for (u32 i = 0x59; i < 0x59 + 0x28; i++) {
            if (id == entries[i].field_0x04) {
                *outIndex = i;
                *outValue = entries[i].field_0x32;
                return &entries[i];
            }
        }
    }
    return 0;
}

#pragma dont_inline reset  // noinline-ok: closes the block above

// ============================================================
// CfRes_updateGrids (0x244) - update/resolve
// ============================================================
// Frame tick for the 0x59..0x80 resource grids. Depending on global flags it
// either resets the 0x1ED0 counter (param ? 3.0 : 120.0) or decrements it
// toward 0; then walks both grids, unloading/resetting entries whose state
// flags say they are done, and clearing the resolution probe for the rest.
bool ResInfoTable::updateGrids(bool param) {
    void* res;
    bool any = false;
    bool cond = gmTestGameFlags(0x20) || gmTestGameFlags(0x2000400);
    bool flag25 = gmTestGameFlags(0x40000);

    if (cf::CfGameManager::processEventQueueB()) return false;
    if (flag25) return false;

    if (cond || flag25) {
        mUnloadTimer = param ? 3.0f : 120.0f;
    } else {
        mUnloadTimer -= 1.0f;
        if (mUnloadTimer < 0.0f) {
            mUnloadTimer = 0.0f;
        }
    }

    for (int i = 0x59; i < 0x81; i++) {
        res = entries[i].getResource();
        if (res != 0 && KyoshinHeap::containsRes(res)) {
            bool unload = false;
            if (i >= 0x61) {
                if (mUnloadTimer <= 0.0f) {
                    unload = entries[i].field_0x38 == 0;
                }
            } else if (param) {
                unload = entries[i].field_0x3A == 0;
            } else {
                unload = entries[i].field_0x38 == 0;
            }
            if (unload) {
                // Keep the entries the current event queue asked for.
                if (cond && (entries[i].field_0x00 & 0x200)) {
                    u32 count = entries[i].field_0x24;
                    if (count == gmQueuedEventCount) continue;
                }
                if (flag25 && (entries[i].field_0x00 & 0x400)) {
                    u32 count = entries[i].field_0x24;
                    if (count == gmQueuedEventCount) continue;
                }
                if (res != 0 && entries[i].update(true, param, false)) {
                    any = true;
                }
            } else if (entries[i].field_0x2C->isInUse(&entries[i]) != 0) {
                if (entries[i].field_0x0C != 0) {
                    entries[i].field_0x0C = 0;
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
ResInfoEntry* ResInfoTable::findIdInRange(u32 id, int start, int end) {
    int i = findIdIndex(id, start, end);
    // -1 (not found) fails the unsigned <= 0x81 test; a found index must be
    // within the grid to be addressable.
    int flag = 0;
    if ((u32)i <= 0x81) {
        flag = 1;
    }
    if (flag != 0) {
        return &entries[i];
    }
    return 0;
}
