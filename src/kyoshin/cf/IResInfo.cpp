#include <string.h>
#include <new>
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"

// cf::IResInfo base: the out-of-line virtuals (key function isReading)
namespace cf {

bool IResInfo::isReading(ResInfoEntry* entry) {
    return entry->mFile != nullptr;
}

bool IResInfo::isLoaded(ResInfoEntry* entry) {
    bool ret = false;
    if (entry->mResId) {
        if (entry->mFile == nullptr) {
            ret = true;
        }
    }
    return ret;
}

bool IResInfo::isResource(ResInfoEntry* entry, u32 val) {
    u32 field = entry->mResId;
    if (field != 0 && field == val) return true;
    return false;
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
void* IResInfoMap::getResourceBase(ResInfoEntry* entry, int charaId) { return KyoshinHeap::getMapBuffer(); }

bool IResInfoMap::isLoaded(ResInfoEntry* entry) {
    u32 flags = entry->mFlags;
    if (flags & ResInfoEntry::RES_COPYING)
        return false;
    if (flags & 0x8)
        return false;
    if (flags & ResInfoEntry::RES_CANCELLED)
        return false;
    bool result = false;
    if (entry->mResId != 0 && entry->mFile == nullptr)
        result = true;
    return result;
}

bool IResInfoMap::isAvailable(ResInfoEntry* entry) { return isLoaded(entry); }

// IResInfoPreloadMap
void* IResInfoPreloadMap::getResourceBase(ResInfoEntry* entry, int charaId) { return KyoshinHeap::getPreloadBuffer(); }

void IResInfoPreloadMap::onRelease(ResInfoEntry* entry) {}

void IResInfoPreloadMap::onLoaded(ResInfoEntry* entry) {}

// IResInfoID / IResInfoLOD
void* IResInfoID::getResourceBase(ResInfoEntry* entry, int charaId) { return KyoshinHeap::getIdBuffer(); }

void* IResInfoLOD::getResourceBase(ResInfoEntry* entry, int charaId) { return KyoshinHeap::getLodBuffer(); }

// IResInfoEffect
void* IResInfoEffect::getResourceBase(ResInfoEntry* entry, int charaId) { return KyoshinHeap::getEffectBuffer(); }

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
void* IResInfoSe::getResourceBase(ResInfoEntry* entry, int charaId) {
    u8 entryNo = entry->mRow;
    if (entryNo == ResInfoTable::ENTRY_COMMON_SE) {
        return KyoshinHeap::getSeBuffer0();
    }
    if (entryNo == ResInfoTable::ENTRY_MAP_SE) {
        return KyoshinHeap::getSeBuffer1();
    }
    return nullptr;
}

void IResInfoSe::onRelease(ResInfoEntry* entry) {
    u8 entryNo = entry->mRow;
    if (entryNo == ResInfoTable::ENTRY_COMMON_SE) {
        CfSoundMan::closeRecord(CfSoundMan::RECORD_COMMON);
        return;
    }
    if (entryNo == ResInfoTable::ENTRY_MAP_SE) {
        CfSoundMan::closeRecord(CfSoundMan::RECORD_MAP);
    }
}

// Gives the sound file to the sound manager.
void IResInfoSe::onLoaded(ResInfoEntry* entry) {
    if (entry->mSoundData == nullptr) {
        void* data = entry->mInfo->getResourceBase(entry, 0);
        if (data != nullptr) {
            u8 entryNo = entry->mRow;
            entry->mSoundData = data;
            if (entryNo == ResInfoTable::ENTRY_COMMON_SE) {
                CfSoundMan::bindRecordBuffer(CfSoundMan::RECORD_COMMON, data, entry->mDataSize, 0x106000);
                CfSoundMan::openRecordPlayer(CfSoundMan::RECORD_COMMON, 7, nullptr, 0);
            } else if (entryNo == ResInfoTable::ENTRY_MAP_SE) {
                CfSoundMan::bindRecordBuffer(CfSoundMan::RECORD_MAP, data, entry->mDataSize, 0x1A0000);
                CfSoundMan::openRecordPlayer(CfSoundMan::RECORD_MAP, 8, nullptr, 0);
            }
        }
    }
}

// IResInfoTBox / IResInfoObj
void* IResInfoTBox::getResourceBase(ResInfoEntry* entry, int charaId) { return KyoshinHeap::getTBoxBuffer(); }

void* IResInfoObj::getResourceBase(ResInfoEntry* entry, int charaId) { return KyoshinHeap::getObjBuffer(); }

void IResInfoObj::onRelease(ResInfoEntry* entry) {}

} // namespace cf

namespace cf {

// The effect file of the map objects.
void IResInfoObj::onLoaded(ResInfoEntry* entry) {
    if (entry->mEffectData == nullptr) {
        u16 mapId, areaId;
        cf::CfGameManager::getMapAndArea(&mapId, &areaId);
        SchedResData* result = static_cast<SchedResData*>(
            entry->findEntryById((areaId << 10) | ((mapId << 20) | ((u32)RES_KIND_EFFECT_MAP << 27))));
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
void* IResInfoMapBdat::getResourceBase(ResInfoEntry* entry, int charaId) {
    return KyoshinHeap::getMapBdatBuffer();
}

void IResInfoMapBdat::onRelease(ResInfoEntry* entry) {
}

void IResInfoMapBdat::onLoaded(ResInfoEntry* entry) {
    void* result = entry->mInfo->getResourceBase(entry, 0);
    CBdat::setBdatEntry(1, result);
    gmPauseFlags |= PAUSE_FLAG_MAP_BDAT_LOADED;
}

// The body parts and the weapon have a place in the buffer of the row. The other files are large: there are only three
// buffers of each kind.
void* IResInfoPc::getResourceBase(ResInfoEntry* entry, int charaId) {
    u8* ret = nullptr;
    u8 type = entry->mType;
    u8 row = entry->mRow;
    s16 sharedSlot = entry->mSharedSlot;

    switch (type) {
    case ResInfoTable::PC_FILE_HEAD: ret = KyoshinHeap::getPcBuffer(row) + KyoshinHeap::getPcPartOffset(charaId, 0); break;
    case ResInfoTable::PC_FILE_BODY: ret = KyoshinHeap::getPcBuffer(row) + KyoshinHeap::getPcPartOffset(charaId, 1); break;
    case ResInfoTable::PC_FILE_ARM: ret = KyoshinHeap::getPcBuffer(row) + KyoshinHeap::getPcPartOffset(charaId, 2); break;
    case ResInfoTable::PC_FILE_WAIST: ret = KyoshinHeap::getPcBuffer(row) + KyoshinHeap::getPcPartOffset(charaId, 3); break;
    case ResInfoTable::PC_FILE_LEG: ret = KyoshinHeap::getPcBuffer(row) + KyoshinHeap::getPcPartOffset(charaId, 4); break;
    case ResInfoTable::PC_FILE_WEAPON: ret = KyoshinHeap::getPcBufferPart6(row); break;
    case ResInfoTable::PC_FILE_MOTION: if (sharedSlot < 3) ret = KyoshinHeap::getPcSharedPart0(sharedSlot); break;
    case ResInfoTable::PC_FILE_BATTLE_MOTION: if (sharedSlot < 3) ret = KyoshinHeap::getPcSharedPart8(sharedSlot); break;
    case ResInfoTable::PC_FILE_WEAPON_MOTION: if (sharedSlot < 3) ret = KyoshinHeap::getPcSharedPart7(sharedSlot); break;
    case ResInfoTable::PC_FILE_SOUND: if (sharedSlot < 3) ret = KyoshinHeap::getPcSoundBuffer(sharedSlot); break;
    case ResInfoTable::PC_FILE_EFFECT: if (sharedSlot < 3) ret = KyoshinHeap::getPcEffectBuffer(sharedSlot); break;
    }
    return ret;
}

SchedResData* IResInfoPc::getEffectData(ResInfoEntry* entry) {
    SchedResData* result = nullptr;
    u8 type = entry->mType;
    s16 sharedSlot = entry->mSharedSlot;
    if (type == ResInfoTable::PC_FILE_EFFECT && sharedSlot < 3) result = reinterpret_cast<SchedResData*>(KyoshinHeap::getPcEffectBuffer(sharedSlot));
    return result;
}

u32 IResInfoPc::getEffectSize(ResInfoEntry* entry) {
    u8 type = entry->mType;
    u32 result = 0;
    s16 sharedSlot = entry->mSharedSlot;
    if (type == ResInfoTable::PC_FILE_EFFECT && sharedSlot < 3) result = entry->mDataSize;
    return result;
}

u32 IResInfoPc::getMotionSize(ResInfoEntry* entry) {
    u8 type = entry->mType;
    u32 result = 0;
    s16 sharedSlot = entry->mSharedSlot;
    if (type == ResInfoTable::PC_FILE_MOTION && sharedSlot < 3) result = entry->mDataSize;
    return result;
}

// Whether a file is larger than the place it gets (the sizes are those of KyoshinHeap).
bool IResInfoPc::isTooLarge(ResInfoEntry* entry, u32 size, u32 packed) {
    u32 charaId = (packed >> 20) & 0x7F;
    u32 maxSize = 0;
    u8 type = entry->mType;
    switch (type) {
    case ResInfoTable::PC_FILE_HEAD:
    case ResInfoTable::PC_FILE_BODY:
    case ResInfoTable::PC_FILE_ARM:
    case ResInfoTable::PC_FILE_WAIST:
    case ResInfoTable::PC_FILE_LEG: maxSize = KyoshinHeap::getPcPartSize(charaId, type - ResInfoTable::PC_FILE_HEAD); break;
    case ResInfoTable::PC_FILE_WEAPON: maxSize = 0x10000; break;
    case ResInfoTable::PC_FILE_BATTLE_MOTION: maxSize = 0x32000; break;
    case ResInfoTable::PC_FILE_MOTION: maxSize = 0xC8000; break;
    case ResInfoTable::PC_FILE_WEAPON_MOTION: maxSize = 0xC800; break;
    case ResInfoTable::PC_FILE_SOUND: maxSize = 0x62800; break;
    case ResInfoTable::PC_FILE_EFFECT: maxSize = 0x99000; break;
    }
    if (maxSize != 0) return size > maxSize;
    return false;
}

void IResInfoPc::onRelease(ResInfoEntry* entry) {
    u8 type = entry->mType;
    int sharedSlot = entry->mSharedSlot;
    if (type == ResInfoTable::PC_FILE_SOUND && sharedSlot >= 0) CfSoundMan::closeRecord(CfSoundMan::RECORD_PC + sharedSlot);
}

// Registers the effect file, gives the sound file to the sound manager.
void IResInfoPc::onLoaded(ResInfoEntry* entry) {
    u8 type = entry->mType;
    s16 sharedSlot = entry->mSharedSlot;
    if (type == ResInfoTable::PC_FILE_EFFECT) {
        if (entry->mEffectData == nullptr) {
            SchedResData* r = static_cast<SchedResData*>(entry->mInfo->getResourceBase(entry, 0));
            if (r != nullptr && &gEffectSystem != nullptr) {
                entry->mEffectData = r;
                gEffectSystem.loadRes(r);
            }
        }
    } else if (type == ResInfoTable::PC_FILE_SOUND && sharedSlot >= 0) {
        int record = CfSoundMan::RECORD_PC + sharedSlot;
        void* r = entry->mInfo->getResourceBase(entry, 0);
        CfSoundMan::bindRecordBuffer(record, r, entry->mDataSize, 0x62800);
        CfSoundMan::openRecordPlayer(record, 3, nullptr, 0);
    }
}

// IResInfoEneNpc: the entry holds an archive, which has the files of all types
void* IResInfoEneNpc::getResourceBase(ResInfoEntry* entry, int charaId) {
    return (entry != nullptr) ? entry->mData : nullptr;
}

nw4r::g3d::ResFileData* IResInfoEneNpc::getModelData(ResInfoEntry* entry) {
    u32 size = 0;
    if (entry != nullptr && entry->mData != nullptr) {
        return static_cast<nw4r::g3d::ResFileData*>(findArchiveFile(entry->mData, ARCHIVE_FILE_MODEL, &size));
    }
    return nullptr;
}

ActParamStream* IResInfoEneNpc::getMotionData(ResInfoEntry* entry) {
    u32 size = 0;
    if (entry != nullptr && entry->mData != nullptr) {
        return static_cast<ActParamStream*>(findArchiveFile(entry->mData, ARCHIVE_FILE_MOTION, &size));
    }
    return nullptr;
}

u32 IResInfoEneNpc::getMotionSize(ResInfoEntry* entry) {
    u32 size = 0;
    if (entry != nullptr) {
        u32* archive = entry->mData;
        if (archive != nullptr) {
            findArchiveFile(archive, ARCHIVE_FILE_MOTION, &size);
        }
    }
    return size;
}

u8* IResInfoEneNpc::getSoundData(ResInfoEntry* entry) {
    u32 size = 0;
    if (entry != nullptr && entry->mData != nullptr) {
        return static_cast<u8*>(findArchiveFile(entry->mData, ARCHIVE_FILE_SOUND, &size));
    }
    return nullptr;
}

SchedResData* IResInfoEneNpc::getEffectData(ResInfoEntry* entry) {
    u32 size = 0;
    if (entry != nullptr && entry->mData != nullptr) {
        findArchiveFile(entry->mData, ARCHIVE_FILE_EFFECT, &size);
    }
    return entry->mEffectData;
}

u32 IResInfoEneNpc::getEffectSize(ResInfoEntry* entry) {
    u32 size = 0;
    if (entry != nullptr) {
        u32* archive = entry->mData;
        if (archive != nullptr) {
            findArchiveFile(archive, ARCHIVE_FILE_EFFECT, &size);
        }
    }
    return size;
}

CColiProcTarget* IResInfoEneNpc::getCollisionData(ResInfoEntry* entry) {
    u32 size = 0;
    if (entry != nullptr && entry->mData != nullptr) {
        return static_cast<CColiProcTarget*>(findArchiveFile(entry->mData, ARCHIVE_FILE_COLLISION, &size));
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
    u8 row = entry->mRow;
    if (row < CfSoundMan::RECORD_ENE_NPC_COUNT) CfSoundMan::closeRecord(CfSoundMan::RECORD_ENE_NPC + row);
}

// Registers the effect and sound files of the archive.
void IResInfoEneNpc::onLoaded(ResInfoEntry* entry) {
    SchedResData* effect = entry->findArchiveEffect();
    if (entry->mEffectData == nullptr && effect != nullptr && &gEffectSystem != nullptr) {
        entry->mEffectData = effect;
        gEffectSystem.loadRes(effect);
    }
    u32 size;
    u8* sound = entry->findArchiveSound(&size);
    if (!(entry->mFlags & ResInfoEntry::RES_SOUND_BOUND) && sound != nullptr && entry->mRow < CfSoundMan::RECORD_ENE_NPC_COUNT) {
        int record = CfSoundMan::RECORD_ENE_NPC + entry->mRow;
        CfSoundMan::closeRecord(record);
        CfSoundMan::bindRecordBuffer(record, sound, size, size);
        void* base = entry->mInfo->getResourceBase(entry, 0);
        CfSoundMan::openRecordPlayer(record, 5, static_cast<u8*>(base) + entry->mDataSize,
                      entry->mBufferSize - entry->mDataSize);
        entry->mFlags |= ResInfoEntry::RES_SOUND_BOUND;
    }
}

} // namespace cf

// Takes the effect file away from the effects that use it; `unregister` also from the effect system.
void ResInfoEntry::releaseEffectData(bool unregister) {
    EffectRoot* effectSystem = &gEffectSystem;
    if (effectSystem != nullptr) {
        if (mEffectData != nullptr) {
            detachEffectResource(mEffectData);
            if (unregister) {
                effectSystem->releaseRes(mEffectData);
                mEffectData = nullptr;
            }
        }
    }
}

// Frees the data of the entry. Delayed: the first call starts mFreeDelay, each further one counts it down (15 calls when
// `soon`, else 150, fewer when memory is short), so that the effects and sounds of the file can end. Without `delayed` it
// goes in this call, also with `now`, which cancels a running read of a preloaded file too. Neither: delayed and soon.
// Whether the entry is empty now. The preloaded files of events have no delay.
bool ResInfoEntry::freeData(bool delayed, bool soon, bool now) {
    if (delayed == false && now == false) {
        delayed = true;
        soon = true;
    }

    // A named enemy waits for the memory.
    bool isUrgent = false;
    if (isOnlyNamedShown()) {
        if (gmPauseFlags & PAUSE_FLAG_WAIT_POP) {
            isUrgent = true;
        }
    }

    bool isFreed = false;

    u32* data = this->mData;
    u32 lowMemory = gmPauseFlags.test(PAUSE_FLAG_LOW_MEMORY);
    if (data != nullptr && (this->mFlags & ResInfoEntry::RES_HAS_BUFFER)) {
        u32 kindFlags = this->mInfo->getKindFlags();
        if (kindFlags & cf::CfObject::KIND_EVENT) {
            if (this->mInfo->isReading(this)) {
                if (now) {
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
            isFreed = true;
        } else {
            if (this->mInfo->isReading(this)) {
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
                isFreed = true;
            }
            if (delayed) {
                int freeUnits = KyoshinHeap::getFreeResUnits();
                int inEvent = 1;
                u32 gameFlags = static_cast<const u32&>(gmGameFlags);
                if ((((gmGameFlags & GAME_FLAG_REALTIME_EVENT) | (gmGameFlags & GAME_FLAG_EVENT_SEQUENCE)) == 0) &&
                    ((gameFlags & GAME_FLAG_EVENT_STARTED) == 0)) {
                    inEvent = 0;
                }
                if (this->mDataToFree == nullptr) {
                    this->mDataToFree = this->mData;
                    if (inEvent != 0) {
                        if (&gEffectSystem != nullptr && this->mEffectData != nullptr) {
                            detachEffectResource(this->mEffectData);
                        }
                        this->mFreeDelay = 2;
                    } else if (this->mFlags & ResInfoEntry::RES_PRELOADED) {
                        this->mFreeDelay = 5;
                    } else if (isUrgent) {
                        this->mFreeDelay = 3;
                    } else if (soon) {
                        this->mFreeDelay = 0xf;
                    } else {
                        this->mFreeDelay = 0x96;
                    }
                } else {
                    // The delay runs. Less of it when memory is short.
                    if (isUrgent && this->mFreeDelay > 3) {
                        this->mFreeDelay = 3;
                    } else if (lowMemory != 0 && this->mFreeDelay > 5) {
                        this->mFreeDelay = 5;
                    }
                    if (freeUnits == 0 && this->mFreeDelay > 3) {
                        this->mFreeDelay = 3;
                    } else if ((u32)freeUnits < 1 && this->mFreeDelay > 0xf) {
                        this->mFreeDelay = 0xf;
                    } else if ((u32)freeUnits < 2 && this->mFreeDelay > 0x1e) {
                        this->mFreeDelay = 0x1e;
                    }
                    if (--this->mFreeDelay == 2) {
                        // The last calls: no object, effect or sound uses the file any longer.
                        if (&gEffectSystem != nullptr && this->mEffectData != nullptr) {
                            detachEffectResource(this->mEffectData);
                        }
                        u32 entryNo = this->mEntryNo;
                        u32 wrappedNo = entryNo + 0x10000;
                        if ((u16)(wrappedNo - ResInfoTable::ENTRY_FIELD) <= 7) {
                            releaseResOfEntry(entryNo);
                        }
                        if (this->mFlags & ResInfoEntry::RES_SOUND_BOUND) {
                            cf::CfSoundMan::stopSound(cf::CfSoundMan::RECORD_ENE_NPC + this->mRow, -1, 0);
                        }
                    } else if (this->mFreeDelay <= 0) {
                        CDeviceVI::waitForDrawDone();
                        if (this->mFlags & ResInfoEntry::RES_SOUND_BOUND) {
                            cf::CfSoundMan::closeRecord(cf::CfSoundMan::RECORD_ENE_NPC + this->mRow);
                            this->mFlags &= ~ResInfoEntry::RES_SOUND_BOUND;
                        }
                        KyoshinHeap::freeRes(this->mDataToFree);
                        isFreed = true;
                    }
                }
            } else {
                CDeviceVI::waitForDrawDone();
                if (this->mFlags & ResInfoEntry::RES_SOUND_BOUND) {
                    cf::CfSoundMan::closeRecord(cf::CfSoundMan::RECORD_ENE_NPC + this->mRow);
                    this->mFlags &= ~ResInfoEntry::RES_SOUND_BOUND;
                }
                KyoshinHeap::freeRes(this->mData);
                isFreed = true;
            }
        }
        if (isFreed) {
            // Reset the entry to its empty state.
            gmPauseFlags &= ~PAUSE_FLAG_LOW_MEMORY;
            if (&gEffectSystem != nullptr && this->mEffectData != nullptr) {
                detachEffectResource(this->mEffectData);
                gEffectSystem.releaseRes(this->mEffectData);
                this->mEffectData = nullptr;
            }
            u32 entryNo = this->mEntryNo;
            u32 wrappedNo = entryNo + 0x10000;
            if ((u16)(wrappedNo - ResInfoTable::ENTRY_FIELD) <= 7) {
                releaseResOfEntry(entryNo);
            }
            this->mData = nullptr;
            this->mBufferSize = 0;
            this->mDataToFree = nullptr;
            this->mFreeDelay = 0;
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
    return isFreed;
}

bool isPauseFlagSet(u32 flags) {
    return gmPauseFlags.test(flags);
}

// Gives the entry a buffer of its own; the one it has is freed first.
void ResInfoEntry::attachData(u32* data, u32 size) {
    if (mInfo->getKindFlags() & (cf::CfObject::KIND_PC | cf::CfObject::KIND_ENE | cf::CfObject::KIND_NPC | cf::CfObject::KIND_OBJ |
                                 cf::CfObject::KIND_TBOX)) {
        freeData(false, false, false);
        mData = data;
        mBufferSize = size;
        mFlags |= ResInfoEntry::RES_HAS_BUFFER;
    }
}

// The effect file of the archive, null when it has none.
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
                u32 kind = getTokenKind(file->name);
                if (kind >= RES_KIND_EFFECT_MAP && kind <= RES_KIND_EFFECT_NPC) {
                    result = reinterpret_cast<SchedResData*>(static_cast<u8*>(base) + entries[i].mOffset);
                    break;
                }
            }
        }
    }
    return result;
}

// The sound file of the archive and its size.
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
            u32 kind = getTokenKind(file->name);
            if (kind >= RES_KIND_SE_COMMON && kind <= RES_KIND_SOUND_NPC) {
                u32 offset = entries[i].mOffset;
                *outSize = entries[i].mSize;
                result = static_cast<u8*>(base) + offset;
                break;
            }
        }
    }
    return result;
}

// The file of the archive with the name of packed token `id`. Common effects and those of the party are
// no archives: the whole resource is returned.
void* ResInfoEntry::findEntryById(u32 id) {
    void* base;
    CfResArchiveFile* file;
    u32 count;
    u8* result = nullptr;
    base = mInfo->getResourceBase(this, 0);
    u32 kind = id >> 27;
    if (kind >= RES_KIND_EFFECT_COMMON && kind <= RES_KIND_EFFECT_PC) {
        if (mInfo->isLoaded(this)) return base;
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
    mSharedSlot(0),
    mUseCount(0),
    mPlacedCount(0) {
}

inline ResInfoEntryTable::ResInfoEntryTable() : flags(0) {
}

ResInfoTable::ResInfoTable() {
    mResList.reserve(cf::CfRes::getAllocHandle(), ENTRY_COUNT);
}

// The list is freed with destroyList: destroy() changes the code.
ResInfoTable::~ResInfoTable() {
    mResList.destroyList();
}

// Frees the list without destroying the table (~CfRes).
void ResInfoTable::destroyResList() {
    mResList.destroy();
}

// Clears all entries and says for each what kind of file it holds.
void ResInfoTable::initWork() {
    memset(entries, 0, sizeof(entries));
    flags |= TABLE_FREES_UNUSED;
    mUnloadTimer = 0.0f;

    // Reset the reslist ring (unlink every node, close the sentinel).
    mResList.clear();

    entries[ENTRY_MAP].mInfo = &mInfoMap;
    entries[ENTRY_MAP].mRow = ENTRY_MAP;
    entries[ENTRY_MAP].mType = 0;
    entries[ENTRY_MAP].mEntryNo = ENTRY_MAP;
    entries[ENTRY_PRELOAD_MAP].mInfo = &mInfoPreloadMap;
    entries[ENTRY_PRELOAD_MAP].mRow = ENTRY_PRELOAD_MAP;
    entries[ENTRY_PRELOAD_MAP].mType = 0;
    entries[ENTRY_PRELOAD_MAP].mEntryNo = ENTRY_PRELOAD_MAP;
    entries[ENTRY_MAP_ID].mInfo = &mInfoID;
    entries[ENTRY_MAP_ID].mRow = ENTRY_MAP_ID;
    entries[ENTRY_MAP_ID].mType = 0;
    entries[ENTRY_MAP_ID].mEntryNo = ENTRY_MAP_ID;
    entries[ENTRY_MAP_LOD].mInfo = &mInfoLOD;
    entries[ENTRY_MAP_LOD].mRow = ENTRY_MAP_LOD;
    entries[ENTRY_MAP_LOD].mType = 0;
    entries[ENTRY_MAP_LOD].mEntryNo = ENTRY_MAP_LOD;
    entries[ENTRY_MAP_OBJ].mInfo = &mInfoObj;
    entries[ENTRY_MAP_OBJ].mRow = ENTRY_MAP_OBJ;
    entries[ENTRY_MAP_OBJ].mType = 0;
    entries[ENTRY_MAP_OBJ].mEntryNo = ENTRY_MAP_OBJ;
    entries[ENTRY_MAP_BDAT].mInfo = &mInfoMapBdat;
    entries[ENTRY_MAP_BDAT].mRow = ENTRY_MAP_BDAT;
    entries[ENTRY_MAP_BDAT].mType = 0;
    entries[ENTRY_MAP_BDAT].mEntryNo = ENTRY_MAP_BDAT;
    entries[ENTRY_EFFECT].mInfo = &mInfoEffect;
    entries[ENTRY_EFFECT].mRow = ENTRY_EFFECT;
    entries[ENTRY_EFFECT].mType = 0;
    entries[ENTRY_EFFECT].mEntryNo = ENTRY_EFFECT;
    entries[ENTRY_COMMON_SE].mInfo = &mInfoSe;
    entries[ENTRY_COMMON_SE].mRow = ENTRY_COMMON_SE;
    entries[ENTRY_COMMON_SE].mType = 0;
    entries[ENTRY_COMMON_SE].mEntryNo = ENTRY_COMMON_SE;
    entries[ENTRY_MAP_SE].mInfo = &mInfoSe;
    entries[ENTRY_MAP_SE].mRow = ENTRY_MAP_SE;
    entries[ENTRY_MAP_SE].mType = 0;
    entries[ENTRY_MAP_SE].mEntryNo = ENTRY_MAP_SE;
    entries[ENTRY_TBOX].mInfo = &mInfoTBox;
    entries[ENTRY_TBOX].mRow = ENTRY_TBOX;
    entries[ENTRY_TBOX].mType = 0;
    entries[ENTRY_TBOX].mEntryNo = ENTRY_TBOX;
    for (int i = ENTRY_PC, n = 0; i < ENTRY_FIELD; ++i, ++n) {
        entries[i].mInfo = &mInfoPc;
        entries[i].mRow = n / PC_FILE_COUNT;
        entries[i].mType = n % PC_FILE_COUNT;
        entries[i].mEntryNo = i;
    }
    for (int i = ENTRY_FIELD, n = 0; i < ENTRY_PRELOAD; ++i, ++n) {
        entries[i].mInfo = &mInfoEneNpc;
        entries[i].mRow = n;
        entries[i].mType = 0;
        entries[i].mEntryNo = i;
    }
    for (int i = ENTRY_PRELOAD, n = 0; i < ENTRY_PRELOAD_END; ++i, ++n) {
        entries[i].mInfo = &mInfoEneNpcEvent;
        entries[i].mRow = n + (ENTRY_PRELOAD - ENTRY_FIELD);
        entries[i].mType = 0;
        entries[i].mEntryNo = i;
    }
}

void ResInfoTable::resetAllEntries() {
    // Cancel every pending device read and drop the cached base.
    for (int i = 0; i < ENTRY_COUNT; i++) {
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

// Before the objects count themselves again (CfResImpl::countEntryUsers).
void ResInfoTable::clearUseCounts() {
    for (int k = ENTRY_FIELD; k < ENTRY_PRELOAD; k++) {
        entries[k].mUseCount = 0;
        entries[k].mPlacedCount = 0;
    }
    for (int i = ENTRY_PRELOAD; i < ENTRY_PRELOAD_END; i++) {
        entries[i].getResource();
        entries[i].mUseCount = 0;
        entries[i].mPlacedCount = 0;
    }
}

// Frees the files loaded ahead for events; without `now` not those that are still being read.
void ResInfoTable::freePreloads(bool now) {
    for (int i = ENTRY_PRELOAD; i < ENTRY_PRELOAD_END; i++) {
        if (entries[i].getResource() != nullptr) {
            entries[i].freeData(false, false, now);
        }
    }
}

// The same without the motions of NPCs and weapons.
void ResInfoTable::freePreloadsButMotions(bool now) {
    if (KyoshinHeap::hasPreloadWhole()) return;
    for (int i = ENTRY_PRELOAD; i < ENTRY_PRELOAD_END; i++) {
        if (entries[i].getResource() != nullptr) {
            u32 kind = entries[i].mResId >> 27;
            bool skip = (kind == RES_KIND_MOTION_NPC) || (kind == RES_KIND_MOTION_WEAPON);
            if (skip) continue;
            entries[i].freeData(false, false, now);
        }
    }
}

// Only those that lie in one of the common heaps.
void ResInfoTable::freeHeapPreloads() {
    for (int i = ENTRY_PRELOAD; i < ENTRY_PRELOAD_END; i++) {
        if (entries[i].getResource() != nullptr) {
            if (entries[i].mFlags & ResInfoEntry::RES_MASK_HEAP_BUFFER) {
                entries[i].freeData(false, false, true);
            }
        }
    }
}

// Memory is short: frees all enemies, NPCs and preloaded files after a short delay, whether they are in use or not.
void ResInfoTable::freeAllSoon() {
    for (int i = ENTRY_FIELD; i < ENTRY_PRELOAD_END; i++) {
        void* data = entries[i].getResource();
        if (data != nullptr) {
            if (KyoshinHeap::containsRes(data)) {
                entries[i].freeData(true, true, false);
            }
        }
    }
}

// Frees the enemies and NPCs of the field that no placed object wants: `withPreloaded` also those that an event has loaded
// ahead. The motions of NPCs and weapons stay during an event.
void ResInfoTable::freeFieldFiles(bool withPreloaded) {
    CDeviceVI::waitForDrawDone();
    bool inEvent = (gmGameFlags & GAME_FLAG_EVENT_STARTED) | (gmGameFlags & GAME_FLAG_EVENT_SCRIPT);
    for (int i = ENTRY_FIELD; i < ENTRY_PRELOAD; i++) {
        void* data = entries[i].getResource();
        if (data != nullptr && KyoshinHeap::containsRes(data)) {
            if (entries[i].mPlacedCount == 0) {
                if (entries[i].mInfo->isLoaded(&entries[i])) {
                    u32 flags = entries[i].mFlags;
                    bool isPreloaded = (flags & ResInfoEntry::RES_PRELOADED) || (flags & ResInfoEntry::RES_EVENT_PRELOADED);
                    if (withPreloaded && isPreloaded) {
                        entries[i].freeData(false, false, true);
                    } else if (!isPreloaded) {
                        u32 kind = entries[i].mResId >> 27;
                        if (!(inEvent && (kind == RES_KIND_MOTION_NPC || kind == RES_KIND_MOTION_WEAPON))) {
                            entries[i].freeData(false, false, true);
                        }
                    }
                }
            }
        }
    }
}

// Frees the files that were loaded ahead for an event and that no placed object wants any longer. Waits for the GPU before
// the first one.
void ResInfoTable::freeEventPreloads() {
    bool waited = false;
    for (int i = ENTRY_FIELD; i < ENTRY_PRELOAD_END; i++) {
        void* data = entries[i].getResource();
        if (data != nullptr && KyoshinHeap::containsRes(data)) {
            if (entries[i].mPlacedCount == 0) {
                if (entries[i].mInfo->isLoaded(&entries[i])) {
                    bool isPreloaded = true;
                    u32 flags = entries[i].mFlags;
                    if ((flags & ResInfoEntry::RES_PRELOADED) == 0 &&
                        (flags & ResInfoEntry::RES_EVENT_PRELOADED) == 0) isPreloaded = false;
                    if (isPreloaded) {
                        if (!waited) CDeviceVI::waitForDrawDone();
                        waited = true;
                        entries[i].freeData(false, false, true);
                    }
                }
            }
        }
    }
}

#pragma dont_inline on  // noinline-ok: retail calls the inline flag helpers of this stretch out of line

// Called every frame: frees what is not in use, soon when memory is short.
void ResInfoTable::update() {
    bool lowMemory, waitPop;
    bool soon = checkMask(TABLE_NO_ROOM) != 0;
    waitPop = isPauseFlagSet(PAUSE_FLAG_WAIT_POP) != 0;
    lowMemory = isPauseFlagSet(PAUSE_FLAG_LOW_MEMORY) != 0;

    if (isOnlyNamedShown() || (waitPop && lowMemory)) {
        soon = true;
        orFlags(TABLE_FREES_UNUSED);
    }

    if (checkMask(TABLE_FREES_UNUSED)) {
        freeUnused(soon);
        clearMask(TABLE_NO_ROOM);
    }
}

ResInfoEntry* ResInfoTable::getEneNpcEntry(int row, int type) {
    return &entries[row + type + ENTRY_FIELD];
}

int ResInfoTable::getPcEntryIndex(int pc) { return pc * PC_FILE_COUNT + (ENTRY_PC + PC_FILE_HEAD); }

ResInfoEntry* ResInfoTable::getPcEntry(int pc, int type) {
    return &entries[type + pc * PC_FILE_COUNT + ENTRY_PC];
}


// The entry in [start, end) that holds the file, else a free one, null when there is none. The entry is wanted again: its
// data is not freed.
ResInfoEntry* ResInfoTable::findOrTakeEntry(u32 id, u32* outNo, u32* outRow, int start, int end) {
    *outNo = 0;
    *outRow = -1;
    if (id != 0) {
        for (int i = start; i < end; i++) {
            if (id == entries[i].mResId) {
                *outNo = i;
                *outRow = entries[i].mRow;
                entries[i].mDataToFree = nullptr;
                entries[i].mFreeDelay = 0;
                return &entries[i];
            }
        }
        for (int i = start; i < end; i++) {
            if (entries[i].mResId == 0) {
                *outNo = i;
                *outRow = entries[i].mRow;
                entries[i].mDataToFree = nullptr;
                entries[i].mFreeDelay = 0;
                return &entries[i];
            }
        }
    }
    return nullptr;
}

ResInfoEntry* ResInfoTable::findFieldEntry(u32 id, u32* outNo, u32* outRow) {
    ResInfoEntry* entry = findOrTakeEntry(id, outNo, outRow, ENTRY_FIELD, ENTRY_PRELOAD);
    if (entry == nullptr) orFlags(TABLE_NO_ROOM);
    return entry;
}

ResInfoEntry* ResInfoTable::findPreloadEntry(u32 id, u32* outNo, u32* outRow) {
    return findOrTakeEntry(id, outNo, outRow, ENTRY_PRELOAD, ENTRY_PRELOAD_END);
}

ResInfoEntry* ResInfoTable::findPcEntry(u32 id, u32* outNo) {
    *outNo = 0;
    if (id != 0) {
        for (int i = ENTRY_PC; i < 7 * PC_FILE_COUNT + ENTRY_PC; i++) {
            if (id == entries[i].mResId) {
                *outNo = i;
                return &entries[i];
            }
        }
    }
    return nullptr;
}

ResInfoEntry* ResInfoTable::findPreloadById(u32 id, u32* outNo, u32* outRow) {
    *outNo = 0;
    *outRow = -1;
    if (id != 0) {
        for (int i = ENTRY_PRELOAD; i < ENTRY_PRELOAD_END; i++) {
            if (id == entries[i].mResId) {
                *outNo = i;
                *outRow = entries[i].mRow;
                return &entries[i];
            }
        }
    }
    return nullptr;
}

// Looks for the file among the enemies and NPCs of the field and the preloaded files.
ResInfoEntry* ResInfoTable::findFieldOrPreload(u32 id, u32* outNo, u32* outRow) {
    *outNo = 0;
    *outRow = (u32)-1;
    if (id != 0) {
        for (u32 i = ENTRY_FIELD; i < ENTRY_PRELOAD_END; i++) {
            if (id == entries[i].mResId) {
                *outNo = i;
                *outRow = entries[i].mRow;
                return &entries[i];
            }
        }
    }
    return nullptr;
}

#pragma dont_inline reset  // noinline-ok: closes the block above

// Frees the enemies, NPCs and preloaded files that no object uses. `soon`: after a short delay, and those of the field
// already when only objects use them that are not placed. A file of an event stays until mUnloadTimer has run out. Whether
// any is gone.
bool ResInfoTable::freeUnused(bool soon) {
    bool any = false;
    bool eventAhead = gmTestGameFlags(GAME_FLAG_EVENT_PRELOADED) || gmTestGameFlags(GAME_MASK_REALTIME_EVENT);
    bool eventStarted = gmTestGameFlags(GAME_FLAG_EVENT_STARTED);

    if (cf::CfGameManager::isRealtimeEventActive()) return false;
    if (eventStarted) return false;

    if (eventAhead || eventStarted) {
        mUnloadTimer = soon ? 3.0f : 120.0f;
    } else {
        mUnloadTimer -= 1.0f;
        if (mUnloadTimer < 0.0f) {
            mUnloadTimer = 0.0f;
        }
    }

    for (int i = ENTRY_FIELD; i < ENTRY_PRELOAD_END; i++) {
        void* data = entries[i].getResource();
        if (data != nullptr && KyoshinHeap::containsRes(data)) {
            bool isUnused = false;
            if (i >= ENTRY_PRELOAD) {
                if (mUnloadTimer <= 0.0f) {
                    isUnused = entries[i].mUseCount == 0;
                }
            } else if (soon) {
                isUnused = entries[i].mPlacedCount == 0;
            } else {
                isUnused = entries[i].mUseCount == 0;
            }
            if (isUnused) {
                // Not what the next event has asked for.
                if (eventAhead && (entries[i].mFlags & ResInfoEntry::RES_PRELOADED)) {
                    u32 eventId = entries[i].mEventId;
                    if (eventId == gmPreloadedEvent) continue;
                }
                if (eventStarted && (entries[i].mFlags & ResInfoEntry::RES_EVENT_PRELOADED)) {
                    u32 eventId = entries[i].mEventId;
                    if (eventId == gmPreloadedEvent) continue;
                }
                if (data != nullptr && entries[i].freeData(true, soon, false)) {
                    any = true;
                }
            } else if (entries[i].mInfo->isLoaded(&entries[i])) {
                if (entries[i].mDataToFree != nullptr) {
                    entries[i].mDataToFree = nullptr;
                }
            }
        }
    }
    if (any) {
        CDeviceVI::waitForDrawDone();
    }
    return any;
}

// Searches the id in [start, end).
ResInfoEntry* ResInfoTable::findIdInRange(u32 id, int start, int end) {
    int i = findIdIndex(id, start, end);
    // -1 when it has not been found.
    int inRange = 0;
    if ((u32)i <= ENTRY_COUNT - 1) {
        inRange = 1;
    }
    if (inRange != 0) {
        return &entries[i];
    }
    return nullptr;
}
