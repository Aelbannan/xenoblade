#include <string.h>
#include <new>
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"

// cf::IResInfo base: the out-of-line virtuals (key function isReading)
namespace cf {

int IResInfo::isReading(ResInfoEntry* entry) {
    return entry->mFile != nullptr ? 1 : 0;
}

int IResInfo::isLoaded(ResInfoEntry* entry) {
    int ret = 0;
    if (entry->mResId) {
        if (entry->mFile == nullptr) {
            ret = 1;
        }
    }
    return ret;
}

int IResInfo::isResource(ResInfoEntry* entry, u32 val) {
    u32 field = entry->mResId;
    if (field != 0 && field == val) return 1;
    return 0;
}

void IResInfo::cancelPendingRead(ResInfoEntry* entry) {
    if (entry->mFile != nullptr) {
        CDeviceFile::cancel(entry->mFile);
        entry->mResId = 0;
        entry->mData = nullptr;
        entry->mFile = nullptr;
        entry->mFlags = 0;
        entry->mEventId = 0;
        entry->field_0x20 = 0;
    }
    entry->mSoundData = nullptr;
}

void* IResInfo::getIdBuffer(ResInfoEntry* entry) { return KyoshinHeap::getIdBuffer(); }
void* IResInfo::getMapBuffer(ResInfoEntry* entry) { return KyoshinHeap::getMapBuffer(); }

// IResInfoMap
void* IResInfoMap::getResourceBase(ResInfoEntry* entry, int pcNo) { return KyoshinHeap::getMapBuffer(); }

int IResInfoMap::isLoaded(ResInfoEntry* entry) {
    u32 flags = entry->mFlags;
    if (flags & ResInfoEntry::RES_COPYING)
        return 0;
    if (flags & 0x8)
        return 0;
    if (flags & ResInfoEntry::RES_CANCELLED)
        return 0;
    int result = 0;
    if (entry->mResId != 0 && entry->mFile == nullptr)
        result = 1;
    return result;
}

int IResInfoMap::isAvailable(ResInfoEntry* entry) { return isLoaded(entry); }

// IResInfoPreloadMap
void* IResInfoPreloadMap::getResourceBase(ResInfoEntry* entry, int pcNo) { return KyoshinHeap::getPreloadBuffer(); }

void IResInfoPreloadMap::onRelease(ResInfoEntry* entry) {}

void IResInfoPreloadMap::onLoaded(ResInfoEntry* entry) {}

// IResInfoID / IResInfoLOD
void* IResInfoID::getResourceBase(ResInfoEntry* entry, int pcNo) { return KyoshinHeap::getIdBuffer(); }

void* IResInfoLOD::getResourceBase(ResInfoEntry* entry, int pcNo) { return KyoshinHeap::getLodBuffer(); }

// IResInfoEffect
void* IResInfoEffect::getResourceBase(ResInfoEntry* entry, int pcNo) { return KyoshinHeap::getEffectBuffer(); }

void IResInfoEffect::onRelease(ResInfoEntry* entry) {}

// Registers the effect file.
void IResInfoEffect::onLoaded(ResInfoEntry* entry) {
    if (entry->mEffectData == nullptr) {
        SchedResData* r = static_cast<SchedResData*>(entry->mInfo->getResourceBase(entry, 0));
        if (r != nullptr) {
            EffectRoot* effectSystem = &gEffectSystem;
            if (effectSystem != nullptr) {
                entry->mEffectData = r;
                effectSystem->loadRes(r);
            }
        }
    }
}

u32 IResInfoEffect::getEffectSize(ResInfoEntry* entry) { return entry->mDataSize; }

// IResInfoSe
void* IResInfoSe::getResourceBase(ResInfoEntry* entry, int pcNo) {
    u8 val = entry->mSubtype;
    if (val == 10) {
        return KyoshinHeap::getSeBuffer0();
    }
    if (val == 7) {
        return KyoshinHeap::getSeBuffer1();
    }
    return nullptr;
}

void IResInfoSe::onRelease(ResInfoEntry* entry) {
    u8 val = entry->mSubtype;
    if (val == 10) {
        CfSoundMan::closeRecord(0);
        return;
    }
    if (val == 7) {
        CfSoundMan::closeRecord(1);
    }
}

// Gives the sound file to the sound manager: subtype 10 is the common one, 7 the map's.
void IResInfoSe::onLoaded(ResInfoEntry* entry) {
    if (entry->mSoundData == nullptr) {
        void* result = entry->mInfo->getResourceBase(entry, 0);
        if (result != nullptr) {
            u8 type = entry->mSubtype;
            entry->mSoundData = result;
            if (type == 10) {
                CfSoundMan::bindRecordBuffer(0, result, entry->mDataSize, 0x106000);
                CfSoundMan::openRecordPlayer(0, 7, nullptr, 0);
            } else if (type == 7) {
                CfSoundMan::bindRecordBuffer(1, result, entry->mDataSize, 0x1A0000);
                CfSoundMan::openRecordPlayer(1, 8, nullptr, 0);
            }
        }
    }
}

// IResInfoTBox / IResInfoObj
void* IResInfoTBox::getResourceBase(ResInfoEntry* entry, int pcNo) { return KyoshinHeap::getTBoxBuffer(); }

void* IResInfoObj::getResourceBase(ResInfoEntry* entry, int pcNo) { return KyoshinHeap::getObjBuffer(); }

void IResInfoObj::onRelease(ResInfoEntry* entry) {}

} // namespace cf

namespace cf {

// The effect file of the map objects.
void IResInfoObj::onLoaded(ResInfoEntry* entry) {
    if (entry->mEffectData == nullptr) {
        u16 a, b;
        cf::CfGameManager::getMapAndArea(&a, &b);
        SchedResData* result = static_cast<SchedResData*>(entry->findEntryById((b << 10) | ((a << 20) | 0x60000000)));
        if (result != nullptr) {
            EffectRoot* effectSystem = &gEffectSystem;
            if (effectSystem != nullptr) {
                entry->mEffectData = result;
                effectSystem->loadRes(result);
            }
        }
    }
    gmGameFlags |= GAME_FLAG_MAP_OBJ_LOADED;
}

// IResInfoMapBdat
void* IResInfoMapBdat::getResourceBase(ResInfoEntry* entry, int pcNo) {
    return KyoshinHeap::getMapBdatBuffer();
}

void IResInfoMapBdat::onRelease(ResInfoEntry* entry) {
}

void IResInfoMapBdat::onLoaded(ResInfoEntry* entry) {
    void* result = entry->mInfo->getResourceBase(entry, 0);
    CBdat::setBdatEntry(1, result);
    gmPauseFlags |= PAUSE_FLAG_MAP_BDAT_LOADED;
}

// Places in the shared buffer: types 1-5 (body parts) at the offset of part type - 1 in the
// slot of the character, type 6 at 96 KB in, the others at one place per type.
void* IResInfoPc::getResourceBase(ResInfoEntry* entry, int slot) {
    u8* ret = nullptr;
    u8 type = entry->mType;
    u8 subtype = entry->mSubtype;
    s16 entryIndex = entry->mIndex;

    switch (type) {
    case ResInfoTable::PC_FILE_MODEL_1: ret = KyoshinHeap::getPcBuffer(subtype) + KyoshinHeap::getPcPartOffset(slot, 0); break;
    case ResInfoTable::PC_FILE_MODEL_2: ret = KyoshinHeap::getPcBuffer(subtype) + KyoshinHeap::getPcPartOffset(slot, 1); break;
    case ResInfoTable::PC_FILE_MODEL_3: ret = KyoshinHeap::getPcBuffer(subtype) + KyoshinHeap::getPcPartOffset(slot, 2); break;
    case ResInfoTable::PC_FILE_MODEL_4: ret = KyoshinHeap::getPcBuffer(subtype) + KyoshinHeap::getPcPartOffset(slot, 3); break;
    case ResInfoTable::PC_FILE_MODEL_5: ret = KyoshinHeap::getPcBuffer(subtype) + KyoshinHeap::getPcPartOffset(slot, 4); break;
    case ResInfoTable::PC_FILE_WEAPON: ret = KyoshinHeap::getPcBufferPart6(subtype); break;
    case ResInfoTable::PC_FILE_MOTION: if (entryIndex < 3) ret = KyoshinHeap::getPcSharedPart0(entryIndex); break;
    case ResInfoTable::PC_FILE_BATTLE_MOTION: if (entryIndex < 3) ret = KyoshinHeap::getPcSharedPart8(entryIndex); break;
    case ResInfoTable::PC_FILE_WEAPON_MOTION: if (entryIndex < 3) ret = KyoshinHeap::getPcSharedPart7(entryIndex); break;
    case ResInfoTable::PC_FILE_SOUND: if (entryIndex < 3) ret = KyoshinHeap::getPcSoundBuffer(entryIndex); break;
    case ResInfoTable::PC_FILE_EFFECT: if (entryIndex < 3) ret = KyoshinHeap::getPcEffectBuffer(entryIndex); break;
    }
    return ret;
}

SchedResData* IResInfoPc::getEffectData(ResInfoEntry* entry) {
    SchedResData* ret = nullptr;
    u8 t = entry->mType;
    s16 v = entry->mIndex;
    if (t == ResInfoTable::PC_FILE_EFFECT && v < 3) ret = reinterpret_cast<SchedResData*>(KyoshinHeap::getPcEffectBuffer(v));
    return ret;
}

u32 IResInfoPc::getEffectSize(ResInfoEntry* entry) {
    u8 t = entry->mType;
    u32 ret = 0;
    s16 v = entry->mIndex;
    if (t == ResInfoTable::PC_FILE_EFFECT && v < 3) ret = entry->mDataSize;
    return ret;
}

u32 IResInfoPc::getMotionSize(ResInfoEntry* entry) {
    u8 t = entry->mType;
    u32 ret = 0;
    s16 v = entry->mIndex;
    if (t == ResInfoTable::PC_FILE_MOTION && v < 3) ret = entry->mDataSize;
    return ret;
}

// Whether a file is larger than the place it gets. Types 1-5 have the limit of part type - 1;
// type 9's 0x62800 is the size onLoaded passes to CfSoundMan::bindRecordBuffer.
bool IResInfoPc::isTooLarge(ResInfoEntry* entry, u32 value, u32 packed) {
    u32 slot = (packed >> 20) & 0x7F;
    u32 mask = 0;
    u8 type = entry->mType;
    switch (type) {
    case ResInfoTable::PC_FILE_MODEL_1:
    case ResInfoTable::PC_FILE_MODEL_2:
    case ResInfoTable::PC_FILE_MODEL_3:
    case ResInfoTable::PC_FILE_MODEL_4:
    case ResInfoTable::PC_FILE_MODEL_5: mask = KyoshinHeap::getPcPartSize(slot, type - ResInfoTable::PC_FILE_MODEL_1); break;
    case ResInfoTable::PC_FILE_WEAPON: mask = 0x10000; break;
    case ResInfoTable::PC_FILE_BATTLE_MOTION: mask = 0x32000; break;
    case ResInfoTable::PC_FILE_MOTION: mask = 0xC8000; break;
    case ResInfoTable::PC_FILE_WEAPON_MOTION: mask = 0xC800; break;
    case ResInfoTable::PC_FILE_SOUND: mask = 0x62800; break;
    case ResInfoTable::PC_FILE_EFFECT: mask = 0x99000; break;
    }
    if (mask != 0) return value > mask;
    return false;
}

void IResInfoPc::onRelease(ResInfoEntry* entry) {
    u8 t = entry->mType;
    int v = entry->mIndex;
    if (t == ResInfoTable::PC_FILE_SOUND && v >= 0) CfSoundMan::closeRecord(v + 2);
}

// Type 10 is an effect file, type 9 a sound file. The slot is computed in front of the call.
void IResInfoPc::onLoaded(ResInfoEntry* entry) {
    u8 type = entry->mType;
    s16 idx = entry->mIndex;
    if (type == ResInfoTable::PC_FILE_EFFECT) {
        if (entry->mEffectData == nullptr) {
            SchedResData* r = static_cast<SchedResData*>(entry->mInfo->getResourceBase(entry, 0));
            if (r != nullptr && &gEffectSystem != nullptr) {
                entry->mEffectData = r;
                gEffectSystem.loadRes(r);
            }
        }
    } else if (type == ResInfoTable::PC_FILE_SOUND && idx >= 0) {
        int slot = idx + 2;
        void* r = entry->mInfo->getResourceBase(entry, 0);
        CfSoundMan::bindRecordBuffer(slot, r, entry->mDataSize, 0x62800);
        CfSoundMan::openRecordPlayer(slot, 3, nullptr, 0);
    }
}

// IResInfoEneNpc: name-table lookups over the entry's data block
void* IResInfoEneNpc::getResourceBase(ResInfoEntry* entry, int pcNo) {
    return (entry != nullptr) ? entry->mData : nullptr;
}

nw4r::g3d::ResFileData* IResInfoEneNpc::getModelData(ResInfoEntry* entry) {
    u32 result = 0;
    if (entry != nullptr && entry->mData != nullptr) {
        return static_cast<nw4r::g3d::ResFileData*>(findArchiveFile(entry->mData, 0, &result));
    }
    return nullptr;
}

ActParamStream* IResInfoEneNpc::getMotionData(ResInfoEntry* entry) {
    u32 result = 0;
    if (entry != nullptr && entry->mData != nullptr) {
        return static_cast<ActParamStream*>(findArchiveFile(entry->mData, 1, &result));
    }
    return nullptr;
}

u32 IResInfoEneNpc::getMotionSize(ResInfoEntry* entry) {
    u32 result = 0;
    if (entry != nullptr) {
        u32* r = entry->mData;
        if (r != nullptr) {
            findArchiveFile(r, 1, &result);
        }
    }
    return result;
}

u8* IResInfoEneNpc::getSoundData(ResInfoEntry* entry) {
    u32 result = 0;
    if (entry != nullptr && entry->mData != nullptr) {
        return static_cast<u8*>(findArchiveFile(entry->mData, 4, &result));
    }
    return nullptr;
}

SchedResData* IResInfoEneNpc::getEffectData(ResInfoEntry* entry) {
    u32 result = 0;
    if (entry != nullptr && entry->mData != nullptr) {
        findArchiveFile(entry->mData, 2, &result);
    }
    return entry->mEffectData;
}

u32 IResInfoEneNpc::getEffectSize(ResInfoEntry* entry) {
    u32 result = 0;
    if (entry != nullptr) {
        u32* r = entry->mData;
        if (r != nullptr) {
            findArchiveFile(r, 2, &result);
        }
    }
    return result;
}

CColiProcTarget* IResInfoEneNpc::getCollisionData(ResInfoEntry* entry) {
    u32 result = 0;
    if (entry != nullptr && entry->mData != nullptr) {
        return static_cast<CColiProcTarget*>(findArchiveFile(entry->mData, 3, &result));
    }
    return nullptr;
}

void IResInfoEneNpc::abortRead(ResInfoEntry* entry) {
    CFileHandle* handle = entry->mFile;
    if (handle != nullptr) {
        CDeviceFile::cancel(handle);
        entry->mResId = 0;
        entry->mData = nullptr;
        entry->mFile = nullptr;
        entry->mFlags = 0;
        entry->mEventId = 0;
        entry->field_0x20 = 0;
    }
}

void IResInfoEneNpc::onRelease(ResInfoEntry* entry) {
    u8 b = entry->mSubtype;
    if (b < 8) CfSoundMan::closeRecord(b + 5);
}

// Registers the effect and sound files of the archive.
void IResInfoEneNpc::onLoaded(ResInfoEntry* entry) {
    SchedResData* r = entry->findArchiveEffect();
    if (entry->mEffectData == nullptr && r != nullptr && &gEffectSystem != nullptr) {
        entry->mEffectData = r;
        gEffectSystem.loadRes(r);
    }
    u32 out;
    u8* data = entry->findArchiveSound(&out);
    if (!(entry->mFlags & ResInfoEntry::RES_SOUND_BOUND) && data != nullptr && entry->mSubtype < 8) {
        int idx = entry->mSubtype + 5;
        CfSoundMan::closeRecord(idx);
        CfSoundMan::bindRecordBuffer(idx, data, out, out);
        void* base = entry->mInfo->getResourceBase(entry, 0);
        CfSoundMan::openRecordPlayer(idx, 5, static_cast<u8*>(base) + entry->mDataSize,
                      entry->mBufferSize - entry->mDataSize);
        entry->mFlags |= ResInfoEntry::RES_SOUND_BOUND;
    }
}

} // namespace cf

// ResInfoEntry::releaseCachedBase (0x74)
void ResInfoEntry::releaseCachedBase(bool cleanup) {
    EffectRoot* effectSystem = &gEffectSystem;
    if (effectSystem != nullptr) {
        if (mEffectData != nullptr) {
            detachEffectResource(mEffectData);
            if (cleanup) {
                effectSystem->releaseRes(mEffectData);
                mEffectData = nullptr;
            }
        }
    }
}

// Moves the entry on: starts a read, takes over a finished one, frees data nobody wants any
// longer. The parameters say which of the three may happen; without load and cancel both are allowed.
bool ResInfoEntry::update( bool paramLoad, bool paramFade, bool paramCancel) {
    if (paramLoad == false && paramCancel == false) {
        paramLoad = true;
        paramFade = true;
    }

    // Bit set while a system-wide clear is active (raises the unload floor).
    bool hasClear = false;
    if (gflagGateMask8()) {
        if (gmPauseFlags & PAUSE_FLAG_WAIT_POP) {
            hasClear = true;
        }
    }

    bool didWork = false;

    u32* data = this->mData;
    u32 gbit6 = (gmPauseFlags >> 6) & 1;
    if (data != nullptr && (this->mFlags & ResInfoEntry::RES_HAS_BUFFER)) {
        u32 flags = this->mInfo->getFlags();
        if (flags & 0x10000) {
            // Streaming path: probe first, optionally cancel pending IO.
            if (this->mInfo->isReading(this) != 0) {
                if (paramCancel) {
                    CDeviceFile::cancel(this->mFile);
                    this->mFile = nullptr;
                } else {
                    return false;
                }
            }
            CDeviceVI::waitForDrawDone();
            if (KyoshinHeap::containsRes(this->mData)) {
                KyoshinHeap::freeRes(this->mData);
            } else {
                if (KyoshinHeap::containsPreload(this->mData)) {
                    KyoshinHeap::freePreload(this->mData, 1);
                } else if (this->mData != nullptr) {
                    mtl::MemManager::deallocate(this->mData);
                    this->mData = nullptr;
                }
            }
            didWork = true;
        } else {
            if (this->mInfo->isReading(this) != 0) {
                CDeviceFile::cancel(this->mFile);
                this->mFile = nullptr;
                if (KyoshinHeap::containsRes(this->mData)) {
                    KyoshinHeap::freeRes(this->mData);
                } else {
                    if (KyoshinHeap::containsPreload(this->mData)) {
                        KyoshinHeap::freePreload(this->mData, 1);
                    } else if (this->mData != nullptr) {
                        mtl::MemManager::deallocate(this->mData);
                        this->mData = nullptr;
                    }
                }
                didWork = true;
            }
            if (paramLoad) {
                // Fade start: pick an initial counter value from the global
                // mode bits and the entry flags.
                int st = KyoshinHeap::getFreeResUnits();
                int mode = 1;
                u32 gameFlags = static_cast<const u32&>(gmGameFlags);
                if ((((gmGameFlags & GAME_FLAG_REALTIME_EVENT) | (gmGameFlags & GAME_FLAG_EVENT_SEQUENCE)) == 0) &&
                    ((gameFlags & GAME_FLAG_EVENT_STARTED) == 0)) {
                    mode = 0;
                }
                if (this->mFadingData == nullptr) {
                    this->mFadingData = this->mData;
                    if (mode != 0) {
                        if (&gEffectSystem != nullptr && this->mEffectData != nullptr) {
                            detachEffectResource(this->mEffectData);
                        }
                        this->mFadeCount = 2;
                    } else if (this->mFlags & ResInfoEntry::RES_PRELOADED) {
                        this->mFadeCount = 5;
                    } else if (hasClear) {
                        this->mFadeCount = 3;
                    } else if (paramFade) {
                        this->mFadeCount = 0xf;
                    } else {
                        this->mFadeCount = 0x96;
                    }
                } else {
                    // Fade running: clamp the counter by priority, then step.
                    if (hasClear && this->mFadeCount > 3) {
                        this->mFadeCount = 3;
                    } else if (gbit6 != 0 && this->mFadeCount > 5) {
                        this->mFadeCount = 5;
                    }
                    if (st == 0 && this->mFadeCount > 3) {
                        this->mFadeCount = 3;
                    } else if ((u32)st < 1 && this->mFadeCount > 0xf) {
                        this->mFadeCount = 0xf;
                    } else if ((u32)st < 2 && this->mFadeCount > 0x1e) {
                        this->mFadeCount = 0x1e;
                    }
                    if (--this->mFadeCount == 2) {
                        // Fade threshold reached: unregister from the shared
                        // list and notify the audio grid for ids 0x59..0x60.
                        if (&gEffectSystem != nullptr && this->mEffectData != nullptr) {
                            detachEffectResource(this->mEffectData);
                        }
                        u32 id = this->mEntryNo;
                        u32 n = id + 0x10000;
                        if ((u16)(n - 0x59) <= 7) {
                            releaseResBySerial(id);
                        }
                        if (this->mFlags & ResInfoEntry::RES_SOUND_BOUND) {
                            cf::CfSoundMan::stopSlotByMode(this->mSubtype + 5, -1, 0);
                        }
                    } else if (this->mFadeCount <= 0) {
                        // Fade finished: release the sound voice and buffer.
                        CDeviceVI::waitForDrawDone();
                        if (this->mFlags & ResInfoEntry::RES_SOUND_BOUND) {
                            cf::CfSoundMan::closeRecord(this->mSubtype + 5);
                            this->mFlags &= ~ResInfoEntry::RES_SOUND_BOUND;
                        }
                        KyoshinHeap::freeRes(this->mFadingData);
                        didWork = true;
                    }
                }
            } else {
                CDeviceVI::waitForDrawDone();
                if (this->mFlags & ResInfoEntry::RES_SOUND_BOUND) {
                    cf::CfSoundMan::closeRecord(this->mSubtype + 5);
                    this->mFlags &= ~ResInfoEntry::RES_SOUND_BOUND;
                }
                KyoshinHeap::freeRes(this->mData);
                didWork = true;
            }
        }
        if (didWork) {
            // Reset the entry to its empty state.
            gmPauseFlags &= ~PAUSE_FLAG_LOW_MEMORY;
            if (&gEffectSystem != nullptr && this->mEffectData != nullptr) {
                detachEffectResource(this->mEffectData);
                gEffectSystem.releaseRes(this->mEffectData);
                this->mEffectData = nullptr;
            }
            u32 id = this->mEntryNo;
            u32 n = id + 0x10000;
            if ((u16)(n - 0x59) <= 7) {
                releaseResBySerial(id);
            }
            this->mData = nullptr;
            this->mBufferSize = 0;
            this->mFadingData = nullptr;
            this->mFadeCount = 0;
            this->mFlags = 0;
            this->mUseCount = 0;
            this->mPlacedCount = 0;
            this->mResId = 0;
        }
    } else if (this->mEffectData != nullptr) {
        if (&gEffectSystem != nullptr && this->mEffectData != nullptr) {
            detachEffectResource(this->mEffectData);
            gEffectSystem.releaseRes(this->mEffectData);
            this->mEffectData = nullptr;
        }
    }
    return didWork;
}

bool isPauseFlagSet(u32 flags) {
    return gmPauseFlags.test(flags);
}

// ResInfoEntry::attachData (0x84)
void ResInfoEntry::attachData(u32* data, u32 size) {
    if (mInfo->getFlags() & 0x18E) {
        update(0, 0, 0);
        mData = data;
        mBufferSize = size;
        mFlags |= ResInfoEntry::RES_HAS_BUFFER;
    }
}

// ResInfoEntry::findArchiveEffect (0xB4) - find entry by name
SchedResData* ResInfoEntry::findArchiveEffect() {
    void* base;
    CfResArchiveFile* file;
    SchedResData* result = nullptr;
    base = mInfo->getResourceBase(this, 0);
    if (base != nullptr) {
        CfResArchive* table = static_cast<CfResArchive*>(base);
        if (strcmp("KYP", table->mKey) == 0) {
            CfResArchiveFile* entries = table->entries;
            file = entries;
            for (u32 i = 0; i < table->mCount; file++, i++) {
                u32 kind = getTokenPrefix(file->name);
                if (kind >= 0xC && kind <= 0x11) {
                    result = reinterpret_cast<SchedResData*>(static_cast<u8*>(base) + entries[i].mOffset);
                    break;
                }
            }
        }
    }
    return result;
}

// ResInfoEntry::findArchiveSound (0xD0) - find entry by name, return index
u8* ResInfoEntry::findArchiveSound(u32* outSize) {
    *outSize = 0;
    void* base;
    CfResArchiveFile* file;
    u8* result = nullptr;
    base = mInfo->getResourceBase(this, 0);
    if (base != nullptr && strcmp("KYP", static_cast<const char*>(base)) == 0) {
        CfResArchive* table = static_cast<CfResArchive*>(base);
        CfResArchiveFile* entries = table->entries;
        file = entries;
        for (u32 i = 0; i < table->mCount; file++, i++) {
            u32 kind = getTokenPrefix(file->name);
            if (kind >= 0x12 && kind <= 0x16) {
                u32 offset = entries[i].mOffset;
                *outSize = entries[i].mSize;
                result = static_cast<u8*>(base) + offset;
                break;
            }
        }
    }
    return result;
}

// ResInfoEntry::findEntryById (0x120) - find entry by ID
// The archive entry with the name of packed token `id`. Kinds 14 and 15 are
// not archives: the whole resource is returned.
void* ResInfoEntry::findEntryById(u32 id) {
    void* base;
    CfResArchiveFile* file;
    u32 count;
    u8* result = nullptr;
    base = mInfo->getResourceBase(this, 0);
    u32 cat = id >> 27;
    if (cat >= 0x0E && cat <= 0x0F) {
        if (mInfo->isLoaded(this) != 0) return base;
        return nullptr;
    }
    if (base != nullptr && strcmp("KYP", static_cast<const char*>(base)) == 0) {
        ml::FixStr<64> buf(true);
        CfResArchive* table = static_cast<CfResArchive*>(base);
        CfResArchiveFile* entries = table->entries;
        formatToken(buf, id, 0, 0);
        count = table->mCount;
        file = entries;
        for (u32 i = 0; i < count; file++, i++) {
            if (strncmp(buf.mString, file->name, 8) == 0) {
                result = static_cast<u8*>(base) + entries[i].mOffset;
                break;
            }
        }
    }
    return result;
}

inline ResInfoEntry::ResInfoEntry() :
    mFlags(0),
    mResId(0),
    mData(nullptr),
    mEffectData(nullptr),
    mDataSize(0),
    mBufferSize(0),
    mEventId(0),
    mFile(nullptr),
    mIndex(0),
    mUseCount(0),
    mPlacedCount(0) {
}

inline ResInfoEntryTable::ResInfoEntryTable() : flags(0) {
}

ResInfoTable::ResInfoTable() {
    mResList.reserve(cf::CfRes::getAllocHandle(), 0x82);
}

// The list is freed with destroyList: destroy() changes the code.
ResInfoTable::~ResInfoTable() {
    mResList.destroyList();
}

// Frees the list without destroying the table (~CfRes).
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

    entries[2].mInfo = &mInfoMap;
    entries[2].mSubtype = 2;
    entries[2].mType = 0;
    entries[2].mEntryNo = 2;
    entries[3].mInfo = &mInfoPreloadMap;
    entries[3].mSubtype = 3;
    entries[3].mType = 0;
    entries[3].mEntryNo = 3;
    entries[4].mInfo = &mInfoID;
    entries[4].mSubtype = 4;
    entries[4].mType = 0;
    entries[4].mEntryNo = 4;
    entries[5].mInfo = &mInfoLOD;
    entries[5].mSubtype = 5;
    entries[5].mType = 0;
    entries[5].mEntryNo = 5;
    entries[6].mInfo = &mInfoObj;
    entries[6].mSubtype = 6;
    entries[6].mType = 0;
    entries[6].mEntryNo = 6;
    entries[8].mInfo = &mInfoMapBdat;
    entries[8].mSubtype = 8;
    entries[8].mType = 0;
    entries[8].mEntryNo = 8;
    entries[9].mInfo = &mInfoEffect;
    entries[9].mSubtype = 9;
    entries[9].mType = 0;
    entries[9].mEntryNo = 9;
    entries[10].mInfo = &mInfoSe;
    entries[10].mSubtype = 10;
    entries[10].mType = 0;
    entries[10].mEntryNo = 10;
    entries[7].mInfo = &mInfoSe;
    entries[7].mSubtype = 7;
    entries[7].mType = 0;
    entries[7].mEntryNo = 7;
    entries[11].mInfo = &mInfoTBox;
    entries[11].mSubtype = 11;
    entries[11].mType = 0;
    entries[11].mEntryNo = 11;
    for (int i = 0xC, n = 0; i < 0x59; ++i, ++n) {
        entries[i].mInfo = &mInfoPc;
        entries[i].mSubtype = n / 11;
        entries[i].mType = n % 11;
        entries[i].mEntryNo = i;
    }
    for (int i = 0x59, n = 0; i < 0x61; ++i, ++n) {
        entries[i].mInfo = &mInfoEneNpc;
        entries[i].mSubtype = n;
        entries[i].mType = 0;
        entries[i].mEntryNo = i;
    }
    for (int i = 0x61, n = 0; i < 0x81; ++i, ++n) {
        entries[i].mInfo = &mInfoEneNpcEvent;
        entries[i].mSubtype = n + 8;
        entries[i].mType = 0;
        entries[i].mEntryNo = i;
    }
}

// CfRes_resetAllEntries (0x7C) - reset entries
void ResInfoTable::resetAllEntries() {
    // Cancel every pending device read and drop the cached base.
    for (int i = 0; i < 0x82; i++) {
        if (entries[i].mFile != nullptr) {
            CDeviceFile::cancel(entries[i].mFile);
            entries[i].mResId = 0;
            entries[i].mData = nullptr;
            entries[i].mFile = nullptr;
            entries[i].mFlags = 0;
            entries[i].mEventId = 0;
            entries[i].field_0x20 = 0;
        }
        entries[i].mSoundData = nullptr;
    }
}

// CfRes_initHighGrid, 80067E78, 80067F10, 80067FE0, 80068078, 80068110, 80068254 - loop over entries

// Resets the counters of the low grid, and data and counters of the high grid.
void ResInfoTable::initHighGrid() {
    for (int k = 0x59; k < 0x61; k++) {
        entries[k].mUseCount = 0;
        entries[k].mPlacedCount = 0;
    }
    for (int i = 0x61; i < 0x81; i++) {
        entries[i].getResource();
        entries[i].mUseCount = 0;
        entries[i].mPlacedCount = 0;
    }
}

// Updates the entries 0x61 to 0x80.
void ResInfoTable::updateHighGrid(bool canCancel) {
    for (int i = 0x61; i < 0x81; i++) {
        if (entries[i].getResource() != nullptr) {
            entries[i].update(0, 0, canCancel);
        }
    }
}

// The same without those of the kinds 8 and 11.
void ResInfoTable::updateHighGridFiltered(bool canCancel) {
    if (KyoshinHeap::hasPreloadWhole()) return;
    for (int i = 0x61; i < 0x81; i++) {
        if (entries[i].getResource() != nullptr) {
            u32 cat = entries[i].mResId >> 27;
            bool skip = (cat == 8) || (cat == 11);
            if (skip) continue;
            entries[i].update(0, 0, canCancel);
        }
    }
}

// Updates the entries of the high grid with flag 0x1000 or 0x2000.
void ResInfoTable::updateHighGridFlagged() {
    for (int i = 0x61; i < 0x81; i++) {
        if (entries[i].getResource() != nullptr) {
            if (entries[i].mFlags & 0x3000) {
                entries[i].update(0, 0, true);
            }
        }
    }
}

// Loads the .mca files of the entries 0x59 to 0x80 again.
void ResInfoTable::reloadLoadedEntries() {
    for (int i = 0x59; i < 0x81; i++) {
        void* r = entries[i].getResource();
        if (r != nullptr) {
            if (KyoshinHeap::containsRes(r)) {
                entries[i].update(1, 1, 0);
            }
        }
    }
}

// Updates the entries 0x59 to 0x60: `withPreloaded` also those that an event loads ahead;
// the kinds 8 and 11 only when the game flags allow it.
void ResInfoTable::updateLowGrid(bool withPreloaded) {
    CDeviceVI::waitForDrawDone();
    bool flagResult = (gmGameFlags & GAME_FLAG_EVENT_STARTED) | (gmGameFlags & GAME_FLAG_EVENT_SCRIPT);
    for (int i = 0x59; i < 0x61; i++) {
        void* r = entries[i].getResource();
        if (r != nullptr && KyoshinHeap::containsRes(r)) {
            if (entries[i].mPlacedCount == 0) {
                if (entries[i].mInfo->isLoaded(&entries[i]) != 0) {
                    u32 fl = entries[i].mFlags;
                    bool isPreloaded = (fl & ResInfoEntry::RES_PRELOADED) || (fl & ResInfoEntry::RES_EVENT_PRELOADED);
                    if (withPreloaded && isPreloaded) {
                        entries[i].update(0, 0, 1);
                    } else if (!isPreloaded) {
                        u32 cat = entries[i].mResId >> 27;
                        if (!(flagResult && (cat == 8 || cat == 11))) {
                            entries[i].update(0, 0, 1);
                        }
                    }
                }
            }
        }
    }
}

// Updates the entries that were loaded ahead for an event (PRELOADED, EVENT_PRELOADED) and are not in
// use any longer. Waits for the GPU before the first one.
void ResInfoTable::updateFlaggedGrid() {
    bool waited = false;
    for (int i = 0x59; i < 0x81; i++) {
        void* r = entries[i].getResource();
        if (r != nullptr && KyoshinHeap::containsRes(r)) {
            if (entries[i].mPlacedCount == 0) {
                if (entries[i].mInfo->isLoaded(&entries[i]) != 0) {
                    bool isPreloaded = true;
                    u32 fl = entries[i].mFlags;
                    if ((fl & ResInfoEntry::RES_PRELOADED) == 0 &&
                        (fl & ResInfoEntry::RES_EVENT_PRELOADED) == 0) isPreloaded = false;
                    if (isPreloaded) {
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

// CfRes_tickIfFlagged (0xD4) - flag handling
void ResInfoTable::tickIfFlagged() {
    bool lowMemory, waitPop;
    bool unloadSoon = checkMask(2) != 0;
    waitPop = isPauseFlagSet(PAUSE_FLAG_WAIT_POP) != 0;
    lowMemory = isPauseFlagSet(PAUSE_FLAG_LOW_MEMORY) != 0;

    if (gflagGateMask8() || (waitPop && lowMemory)) {
        unloadSoon = true;
        orFlags(1);
    }

    if (checkMask(1)) {
        updateGrids(unloadSoon);
        clearMask(2);
    }
}

// Flag tests and grid index helpers

ResInfoEntry* ResInfoTable::getEneNpcEntry(int index, int type) {
    return &entries[index + type + 0x59];
}

int ResInfoTable::getPcEntryIndex(int pc) { return pc * 11 + 13; }

ResInfoEntry* ResInfoTable::getPcEntry(int pc, int type) {
    return &entries[type + pc * 11 + 12];
}


// CfRes_findGridEntry (0xD0) - search entry
ResInfoEntry* ResInfoTable::findEntryInRange(u32 id, u32* outIdx, u32* outVal, int start, int end) {
    *outIdx = 0;
    *outVal = -1;
    if (id != 0) {
        for (int i = start; i < end; i++) {
            if (id == entries[i].mResId) {
                *outIdx = i;
                *outVal = entries[i].mSubtype;
                entries[i].mFadingData = nullptr;
                entries[i].mFadeCount = 0;
                return &entries[i];
            }
        }
        for (int i = start; i < end; i++) {
            if (entries[i].mResId == 0) {
                *outIdx = i;
                *outVal = entries[i].mSubtype;
                entries[i].mFadingData = nullptr;
                entries[i].mFadeCount = 0;
                return &entries[i];
            }
        }
    }
    return nullptr;
}

// CfRes_findLowEntryOrMark (0x58)
ResInfoEntry* ResInfoTable::findLowEntryOrMark(u32 id, u32* outIdx, u32* outVal) {
    ResInfoEntry* r = findEntryInRange(id, outIdx, outVal, 0x59, 0x61);
    if (r == nullptr) orFlags(2);
    return r;
}

// CfRes_findHighEntry (0xC) - wrapper
ResInfoEntry* ResInfoTable::findHighEntry(u32 id, u32* outIdx, u32* outVal) {
    return findEntryInRange(id, outIdx, outVal, 0x61, 0x81);
}

ResInfoEntry* ResInfoTable::findMidEntry(u32 id, u32* outIdx) {
    *outIdx = 0;
    if (id != 0) {
        for (int i = 0xC; i < 0x4D + 0xC; i++) {
            if (id == entries[i].mResId) {
                *outIdx = i;
                return &entries[i];
            }
        }
    }
    return nullptr;
}

ResInfoEntry* ResInfoTable::findHighEntryById(u32 id, u32* outIdx, u32* outVal) {
    *outIdx = 0;
    *outVal = -1;
    if (id != 0) {
        for (int i = 0x61; i < 0x81; i++) {
            if (id == entries[i].mResId) {
                *outIdx = i;
                *outVal = entries[i].mSubtype;
                return &entries[i];
            }
        }
    }
    return nullptr;
}

// Looks `id` up in both grids; gives the index and the subtype too.
ResInfoEntry* ResInfoTable::findResEntry(u32 id, u32* outIndex, u32* outValue) {
    *outIndex = 0;
    *outValue = (u32)-1;
    if (id != 0) {
        for (u32 i = 0x59; i < 0x59 + 0x28; i++) {
            if (id == entries[i].mResId) {
                *outIndex = i;
                *outValue = entries[i].mSubtype;
                return &entries[i];
            }
        }
    }
    return nullptr;
}

#pragma dont_inline reset  // noinline-ok: closes the block above

// Updates the entries 0x59 to 0x80 and frees those that nobody uses any more.
bool ResInfoTable::updateGrids(bool unloadSoon) {
    bool any = false;
    bool cond = gmTestGameFlags(GAME_FLAG_EVENT_PRELOADED) || gmTestGameFlags(GAME_MASK_REALTIME_EVENT);
    bool eventStarted = gmTestGameFlags(GAME_FLAG_EVENT_STARTED);

    if (cf::CfGameManager::isRealtimeEventActive()) return false;
    if (eventStarted) return false;

    if (cond || eventStarted) {
        mUnloadTimer = unloadSoon ? 3.0f : 120.0f;
    } else {
        mUnloadTimer -= 1.0f;
        if (mUnloadTimer < 0.0f) {
            mUnloadTimer = 0.0f;
        }
    }

    for (int i = 0x59; i < 0x81; i++) {
        void* res = entries[i].getResource();
        if (res != nullptr && KyoshinHeap::containsRes(res)) {
            bool unload = false;
            if (i >= 0x61) {
                if (mUnloadTimer <= 0.0f) {
                    unload = entries[i].mUseCount == 0;
                }
            } else if (unloadSoon) {
                unload = entries[i].mPlacedCount == 0;
            } else {
                unload = entries[i].mUseCount == 0;
            }
            if (unload) {
                // Keep the entries the current event queue asked for.
                if (cond && (entries[i].mFlags & ResInfoEntry::RES_PRELOADED)) {
                    u32 count = entries[i].mEventId;
                    if (count == gmPreloadedEvent) continue;
                }
                if (eventStarted && (entries[i].mFlags & ResInfoEntry::RES_EVENT_PRELOADED)) {
                    u32 count = entries[i].mEventId;
                    if (count == gmPreloadedEvent) continue;
                }
                if (res != nullptr && entries[i].update(true, unloadSoon, false)) {
                    any = true;
                }
            } else if (entries[i].mInfo->isLoaded(&entries[i]) != 0) {
                if (entries[i].mFadingData != nullptr) {
                    entries[i].mFadingData = nullptr;
                }
            }
        }
    }
    if (any) {
        CDeviceVI::waitForDrawDone();
    }
    return any;
}

// CfRes_findIdInRange (0x68) - search id in [start, end)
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
    return nullptr;
}
