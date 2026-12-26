// Pre-include everything snd_SoundArchivePlayer.h needs so the instance-
// manager member type can be renamed for this TU only (see below).
#include <nw4r/types_nw4r.h>
#include <nw4r/ut.h>

#include <nw4r/snd/snd_DisposeCallback.h>
#include <nw4r/snd/snd_DisposeCallbackManager.h>
#include <nw4r/snd/snd_InstancePool.h>
#include <nw4r/snd/snd_MmlParser.h>
#include <nw4r/snd/snd_MmlSeqTrackAllocator.h>
#include <nw4r/snd/snd_MmlSeqTrack.h>
#include <nw4r/snd/snd_NoteOnCallback.h>
#include <nw4r/snd/snd_SeqSound.h>
#include <nw4r/snd/snd_SoundArchive.h>
#include <nw4r/snd/snd_SoundArchiveLoader.h>
#include <nw4r/snd/snd_SoundHandle.h>
#include <nw4r/snd/snd_BasicSound.h>
#include <nw4r/snd/snd_SoundActor.h>
#include <nw4r/snd/snd_SoundPlayer.h>
#include <nw4r/snd/snd_SoundInstanceManager.h>
#include <nw4r/snd/snd_SoundStartable.h>
#include <nw4r/snd/snd_StrmChannel.h>
#include <nw4r/snd/snd_StrmSound.h>
#include <nw4r/snd/snd_ExternalSoundPlayer.h>
#include <nw4r/snd/snd_SoundThread.h>
#include <nw4r/snd/snd_Util.h>
#include <nw4r/snd/snd_SeqFile.h>
#include <nw4r/snd/snd_Bank.h>
#include <nw4r/snd/snd_WaveFile.h>
#include <nw4r/snd/snd_WaveSound.h>
#include <nw4r/snd/snd_WsdPlayer.h>

#include <revolution/OS.h>

#include <nw4r/snd/snd_SoundArchivePlayer.h>

#include <nw4r/snd/snd_SoundSystem.h>

namespace nw4r {
namespace snd {

SoundArchivePlayer::SoundArchivePlayer()
    : mSoundArchive(NULL),
      mGroupTable(NULL),
      mFileTable(NULL),
      mFileManager(NULL),
      mSeqCallback(*this),
      mWsdCallback(*this),
      mSeqUserprocCallback(NULL),
      mSeqUserprocCallbackArg(NULL),
      mSoundPlayerCount(0),
      mSoundPlayers(NULL),
      mMmlSeqTrackAllocator(&mMmlParser),
      mSetupBufferAddress(NULL),
      mSetupBufferSize(0) {

    detail::DisposeCallbackManager::GetInstance().RegisterDisposeCallback(this);
}

SoundArchivePlayer::~SoundArchivePlayer() {
    detail::DisposeCallbackManager::GetInstance().UnregisterDisposeCallback(
        this);
}

bool SoundArchivePlayer::IsAvailable() const {
    if (mSoundArchive == NULL) {
        return false;
    }

    return mSoundArchive->IsAvailable();
}

bool SoundArchivePlayer::Setup(const SoundArchive* pArchive, void* pMramBuffer,
                               u32 mramBufferSize, void* pStrmBuffer,
                               u32 strmBufferSize) {
    if (!SoundSystem::IsInitializedSoundSystem()) {
        return false;
    }

    if (!SetupMram(pArchive, pMramBuffer, mramBufferSize)) {
        return false;
    }

    if (!SetupStrmBuffer(pArchive, pStrmBuffer, strmBufferSize)) {
        return false;
    }

    mSeqTrackAllocator = &mMmlSeqTrackAllocator;

    return true;
}

void SoundArchivePlayer::Shutdown() {
    mSoundArchive = NULL;
    mGroupTable = NULL;
    mFileTable = NULL;
    mFileManager = NULL;
    mSeqTrackAllocator = NULL;

    for (int i = 0; i < mSoundPlayerCount; i++) {
        mSoundPlayers[i].~SoundPlayer();
    }

    mSoundPlayerCount = 0;
    mSoundPlayers = NULL;

    mStrmBufferPool.Shutdown();

    if (mSetupBufferAddress != NULL) {
        mSeqSoundInstanceManager.Destroy(mSetupBufferAddress, mSetupBufferSize);
        mStrmSoundInstanceManager.Destroy(mSetupBufferAddress,
                                          mSetupBufferSize);
        mWaveSoundInstanceManager.Destroy(mSetupBufferAddress,
                                          mSetupBufferSize);
        mMmlSeqTrackAllocator.Destroy(mSetupBufferAddress, mSetupBufferSize);

        mSetupBufferAddress = NULL;
        mSetupBufferSize = 0;
    }
}

u32 SoundArchivePlayer::GetRequiredMemSize(const SoundArchive* pArchive) {
    u32 size = 0;

    u32 playerCount = pArchive->GetPlayerCount();
    size += ut::RoundUp(playerCount * sizeof(SoundPlayer), 4);

    for (u32 i = 0; i < playerCount; i++) {
        SoundArchive::PlayerInfo info;
        if (!pArchive->ReadPlayerInfo(i, &info)) {
            continue;
        }

        // Heap size is rounded first, then the running total is aligned
        // down to a 32-byte boundary once per playable sound.
        for (int j = 0; j < info.playableSoundCount; j++) {
            if (info.heapSize != 0) {
                size = ut::RoundUp(size + sizeof(detail::PlayerHeap), 32);
                size += ut::RoundUp(info.heapSize, 4);
            }
        }
    }

    // clang-format off
    size += ut::RoundUp(
        pArchive->GetGroupCount() * sizeof(Group) + (sizeof(GroupTable) - sizeof(Group)), 4);
    // clang-format on

    SoundArchive::SoundArchivePlayerInfo info;
    if (pArchive->ReadSoundArchivePlayerInfo(&info)) {
        size += ut::RoundUp(info.seqSoundCount * sizeof(detail::SeqSound), 4);
        size += ut::RoundUp(info.strmSoundCount * sizeof(detail::StrmSound), 4);
        size += ut::RoundUp(info.waveSoundCount * sizeof(detail::WaveSound), 4);
        size += ut::RoundUp(info.seqTrackCount * sizeof(detail::MmlSeqTrack), 4);
    }

    // clang-format off
    size += ut::RoundUp(
        pArchive->detail_GetFileCount() * sizeof(File) + (sizeof(FileTable) - sizeof(File)), 4);
    // clang-format on

    return size;
}

u32 SoundArchivePlayer::GetRequiredStrmBufferSize(
    const SoundArchive* pArchive) {
    int strmChannels = 0;

    SoundArchive::SoundArchivePlayerInfo info;
    if (pArchive->ReadSoundArchivePlayerInfo(&info)) {
        strmChannels = info.strmChannelCount;
    }

    // TODO(kiwi) How is this calculated?
    return strmChannels * 0xA000;
}

bool SoundArchivePlayer::SetupMram(const SoundArchive* pArchive, void* pBuffer,
                                   u32 bufferSize) {
    void* pPtr = pBuffer;
    void* pEnd = static_cast<u8*>(pBuffer) + bufferSize;

    if (!SetupSoundPlayer(pArchive, &pPtr, pEnd)) {
        return false;
    }

    if (!CreateGroupAddressTable(pArchive, &pPtr, pEnd)) {
        return false;
    }

    if (!CreateFileAddressTable(pArchive, &pPtr, pEnd)) {
        return false;
    }

    SoundArchive::SoundArchivePlayerInfo info;
    if (pArchive->ReadSoundArchivePlayerInfo(&info)) {
        if (!SetupSeqSound(pArchive, info.seqSoundCount, &pPtr, pEnd)) {
            return false;
        }

        if (!SetupStrmSound(pArchive, info.strmSoundCount, &pPtr, pEnd)) {
            return false;
        }

        if (!SetupWaveSound(pArchive, info.waveSoundCount, &pPtr, pEnd)) {
            return false;
        }

        if (!SetupSeqTrack(pArchive, info.seqTrackCount, &pPtr, pEnd)) {
            return false;
        }
    }

    mSoundArchive = pArchive;
    mSetupBufferAddress = pBuffer;
    mSetupBufferSize = bufferSize;

    return true;
}


// Checks the size against pEnd, then carves the heap off *ppBuffer.
#pragma push
#pragma auto_inline off  // noinline-ok: retail keeps bl CreatePlayerHeap in SetupSoundPlayer; -ipa off loses Update/detail_SetupSoundImpl, -inline noauto loses 3 more
detail::PlayerHeap* SoundArchivePlayer::CreatePlayerHeap(
    void** ppBuffer, void* pEnd, u32 bufferSize) {
    void* pHeapBuffer = *ppBuffer;

    void* pHeapEnd = ut::RoundUp(
        ut::AddOffsetToPtr(pHeapBuffer, sizeof(detail::PlayerHeap)), 4);

    if (ut::ComparePtr(pHeapEnd, pEnd) > 0) {
        return NULL;
    }

    *ppBuffer = pHeapEnd;

    detail::PlayerHeap* pHeap = new (pHeapBuffer) detail::PlayerHeap();

    void* pBody = ut::RoundUp(*ppBuffer, 32);
    *ppBuffer = pBody;

    void* pBodyEnd = ut::RoundUp(ut::AddOffsetToPtr(pBody, bufferSize), 4);

    if (ut::ComparePtr(pBodyEnd, pEnd) > 0) {
        return NULL;
    }

    *ppBuffer = pBodyEnd;

    if (!pHeap->Create(pBody, bufferSize)) {
        return NULL;
    }

    return pHeap;
}
#pragma pop

bool SoundArchivePlayer::SetupSoundPlayer(const SoundArchive* pArchive,
                                          void** ppBuffer, void* pEnd) {
    u32 playerCount = pArchive->GetPlayerCount();
    u32 requireSize = playerCount * sizeof(SoundPlayer);

    void* pPlayerEnd =
        ut::RoundUp(ut::AddOffsetToPtr(*ppBuffer, requireSize), 4);

    if (ut::ComparePtr(pPlayerEnd, pEnd) > 0) {
        return false;
    }

    u8* pPtr = static_cast<u8*>(*ppBuffer);
    *ppBuffer = pPlayerEnd;

    mSoundPlayers = reinterpret_cast<SoundPlayer*>(pPtr);
    mSoundPlayerCount = playerCount;

    for (u32 i = 0; i < playerCount; i++, pPtr += sizeof(SoundPlayer)) {
        SoundPlayer* pPlayer = new (pPtr) SoundPlayer();

        SoundArchive::PlayerInfo info;
        if (!pArchive->ReadPlayerInfo(i, &info)) {
            continue;
        }

        pPlayer->SetPlayableSoundCount(info.playableSoundCount);

        if (info.heapSize == 0) {
            continue;
        }

        // Heap space for each playable sound is carved off ppBuffer inside
        // CreatePlayerHeap (which owns the end-of-buffer check).
        for (int j = 0; j < info.playableSoundCount; j++) {
            detail::PlayerHeap* pHeap =
                CreatePlayerHeap(ppBuffer, pEnd, info.heapSize);

            if (pHeap == NULL) {
                return false;
            }

            pPlayer->detail_AppendPlayerHeap(pHeap);
        }

        pPlayer->detail_SetPlayableSoundLimit(info.playableSoundCount);
    }

    return true;
}

bool SoundArchivePlayer::CreateGroupAddressTable(const SoundArchive* pArchive,
                                                 void** ppBuffer, void* pEnd) {
    // clang-format off
    u32 requireSize = 
        pArchive->GetGroupCount() * sizeof(Group) + (sizeof(GroupTable) - sizeof(Group));
    // clang-format on

    void* pTableEnd =
        ut::RoundUp(ut::AddOffsetToPtr(*ppBuffer, requireSize), 4);

    if (ut::ComparePtr(pTableEnd, pEnd) > 0) {
        return false;
    }

    mGroupTable = static_cast<GroupTable*>(*ppBuffer);
    *ppBuffer = pTableEnd;

    mGroupTable->count = pArchive->GetGroupCount();

    for (int i = 0; i < mGroupTable->count; i++) {
        mGroupTable->items[i].address = NULL;
        mGroupTable->items[i].waveDataAddress = NULL;
    }

    return true;
}

bool SoundArchivePlayer::CreateFileAddressTable(const SoundArchive* pArchive,
                                                void** ppBuffer, void* pEnd) {
    // clang-format off
    u32 requireSize = 
        pArchive->detail_GetFileCount() * sizeof(File) + (sizeof(FileTable) - sizeof(File));
    // clang-format on

    void* pTableEnd =
        ut::RoundUp(ut::AddOffsetToPtr(*ppBuffer, requireSize), 4);

    if (ut::ComparePtr(pTableEnd, pEnd) > 0) {
        return false;
    }

    mFileTable = static_cast<FileTable*>(*ppBuffer);
    *ppBuffer = pTableEnd;

    mFileTable->count = pArchive->detail_GetFileCount();

    for (int i = 0; i < mFileTable->count; i++) {
        mFileTable->items[i].address = NULL;
        mFileTable->items[i].waveDataAddress = NULL;
    }

    return true;
}

bool SoundArchivePlayer::SetupSeqSound(const SoundArchive* pArchive, int sounds,
                                       void** ppBuffer, void* pEnd) {
#pragma unused(pArchive)

    u32 requireSize = sounds * sizeof(detail::SeqSound);

    void* pSoundEnd =
        ut::RoundUp(ut::AddOffsetToPtr(*ppBuffer, requireSize), 4);

    if (ut::ComparePtr(pSoundEnd, pEnd) > 0) {
        return false;
    }

    mSeqSoundInstanceManager.Create(*ppBuffer, requireSize);
    *ppBuffer = pSoundEnd;

    return true;
}

bool SoundArchivePlayer::SetupWaveSound(const SoundArchive* pArchive,
                                        int sounds, void** ppBuffer,
                                        void* pEnd) {
#pragma unused(pArchive)

    u32 requireSize = sounds * sizeof(detail::WaveSound);

    void* pSoundEnd =
        ut::RoundUp(ut::AddOffsetToPtr(*ppBuffer, requireSize), 4);

    if (ut::ComparePtr(pSoundEnd, pEnd) > 0) {
        return false;
    }

    mWaveSoundInstanceManager.Create(*ppBuffer, requireSize);
    *ppBuffer = pSoundEnd;

    return true;
}

bool SoundArchivePlayer::SetupStrmSound(const SoundArchive* pArchive,
                                        int sounds, void** ppBuffer,
                                        void* pEnd) {
#pragma unused(pArchive)

    u32 requireSize = sounds * sizeof(detail::StrmSound);

    void* pSoundEnd =
        ut::RoundUp(ut::AddOffsetToPtr(*ppBuffer, requireSize), 4);

    if (ut::ComparePtr(pSoundEnd, pEnd) > 0) {
        return false;
    }

    mStrmSoundInstanceManager.Create(*ppBuffer, requireSize);
    *ppBuffer = pSoundEnd;

    return true;
}

bool SoundArchivePlayer::SetupSeqTrack(const SoundArchive* pArchive, int tracks,
                                       void** ppBuffer, void* pEnd) {
#pragma unused(pArchive)

    u32 requireSize = tracks * sizeof(detail::MmlSeqTrack);

    void* pTrackEnd =
        ut::RoundUp(ut::AddOffsetToPtr(*ppBuffer, requireSize), 4);

    if (ut::ComparePtr(pTrackEnd, pEnd) > 0) {
        return false;
    }

    mMmlSeqTrackAllocator.Create(*ppBuffer, requireSize);
    *ppBuffer = pTrackEnd;

    return true;
}

bool SoundArchivePlayer::SetupStrmBuffer(const SoundArchive* pArchive,
                                         void* pBuffer, u32 bufferSize) {
    if (bufferSize < GetRequiredStrmBufferSize(pArchive)) {
        return false;
    }

    int strmChannels = 0;

    SoundArchive::SoundArchivePlayerInfo info;
    if (pArchive->ReadSoundArchivePlayerInfo(&info)) {
        strmChannels = info.strmChannelCount;
    }

    mStrmBufferPool.Setup(pBuffer, bufferSize, strmChannels);
    return true;
}

void SoundArchivePlayer::Update() {
    for (u32 i = 0; i < mSoundPlayerCount; i++) {
        GetSoundPlayer(i).Update();
    }

    mSeqSoundInstanceManager.SortPriorityList();
    mStrmSoundInstanceManager.SortPriorityList();
    mWaveSoundInstanceManager.SortPriorityList();
}

const SoundArchive& SoundArchivePlayer::GetSoundArchive() const {
    return *mSoundArchive;
}

SoundPlayer& SoundArchivePlayer::GetSoundPlayer(u32 idx) {
    return mSoundPlayers[idx];
}

const void* SoundArchivePlayer::detail_GetFileAddress(u32 id) const {
    if (mFileManager != NULL) {
        const void* pAddr = mFileManager->GetFileAddress(id);
        if (pAddr != NULL) {
            return pAddr;
        }
    }

    const void* pAddr = mSoundArchive->detail_GetFileAddress(id);
    if (pAddr != NULL) {
        return pAddr;
    }

    pAddr = GetFileAddress(id);
    if (pAddr != NULL) {
        return pAddr;
    }

    SoundArchive::FileInfo file;
    if (!mSoundArchive->detail_ReadFileInfo(id, &file)) {
        return NULL;
    }

    for (unsigned int i = 0; i < file.filePosCount; i++) {
        SoundArchive::FilePos pos;
        if (!mSoundArchive->detail_ReadFilePos(id, i, &pos)) {
            continue;
        }

        const void* pGroup = GetGroupAddress(pos.groupId);
        if (pGroup == NULL) {
            continue;
        }

        SoundArchive::GroupItemInfo item;
        if (mSoundArchive->detail_ReadGroupItemInfo(pos.groupId, pos.index,
                                                    &item)) {
            return static_cast<const u8*>(pGroup) + item.offset;
        }
    }

    return NULL;
}

const void* SoundArchivePlayer::detail_GetFileWaveDataAddress(u32 id) const {
    if (mFileManager != NULL) {
        const void* pAddr = mFileManager->GetFileWaveDataAddress(id);
        if (pAddr != NULL) {
            return pAddr;
        }
    }

    const void* pAddr = mSoundArchive->detail_GetWaveDataFileAddress(id);
    if (pAddr != NULL) {
        return pAddr;
    }

    pAddr = GetFileWaveDataAddress(id);
    if (pAddr != NULL) {
        return pAddr;
    }

    SoundArchive::FileInfo file;
    if (!mSoundArchive->detail_ReadFileInfo(id, &file)) {
        return NULL;
    }

    for (unsigned int i = 0; i < file.filePosCount; i++) {
        SoundArchive::FilePos pos;
        if (!mSoundArchive->detail_ReadFilePos(id, i, &pos)) {
            continue;
        }

        const void* pGroup = GetGroupWaveDataAddress(pos.groupId);
        if (pGroup == NULL) {
            continue;
        }

        SoundArchive::GroupItemInfo item;
        if (mSoundArchive->detail_ReadGroupItemInfo(pos.groupId, pos.index,
                                                    &item)) {
            return static_cast<const u8*>(pGroup) + item.waveDataOffset;
        }
    }

    return NULL;
}

const void* SoundArchivePlayer::GetGroupAddress(u32 id) const {
    if (mGroupTable == NULL) {
        return NULL;
    }

    if (id >= mGroupTable->count) {
        return NULL;
    }

    return mGroupTable->items[id].address;
}

void SoundArchivePlayer::SetGroupAddress(u32 id, const void* pAddr) {
    if (mGroupTable == NULL) {
        return;
    }

    // @bug Index not validated
    mGroupTable->items[id].address = pAddr;
}

const void* SoundArchivePlayer::GetGroupWaveDataAddress(u32 id) const {
    if (mGroupTable == NULL) {
        return NULL;
    }

    if (id >= mGroupTable->count) {
        return NULL;
    }

    return mGroupTable->items[id].waveDataAddress;
}

void SoundArchivePlayer::SetGroupWaveDataAddress(u32 id, const void* pAddr) {
    if (mGroupTable == NULL) {
        return;
    }

    // @bug Index not validated
    mGroupTable->items[id].waveDataAddress = pAddr;
}

const void* SoundArchivePlayer::GetFileAddress(u32 id) const {
    if (mFileTable == NULL) {
        return NULL;
    }

    if (id >= mFileTable->count) {
        return NULL;
    }

    return mFileTable->items[id].address;
}

const void* SoundArchivePlayer::GetFileWaveDataAddress(u32 id) const {
    if (mFileTable == NULL) {
        return NULL;
    }

    if (id >= mFileTable->count) {
        return NULL;
    }

    return mFileTable->items[id].waveDataAddress;
}

SoundStartable::StartResult SoundArchivePlayer::detail_SetupSound(
    SoundHandle* pHandle, u32 id, bool hold, const StartInfo* pStartInfo) {
    return detail_SetupSoundImpl(pHandle, id, NULL, NULL, hold, pStartInfo);
}

SoundStartable::StartResult SoundArchivePlayer::detail_SetupSoundImpl(
    SoundHandle* pHandle, u32 id, detail::BasicSound::AmbientInfo* pArgInfo,
    SoundActor* pActor, bool hold, const StartInfo* pStartInfo) {

    if (!IsAvailable()) {
        return SoundStartable::START_ERR_NOT_AVAILABLE;
    }

    if (pHandle->IsAttachedSound()) {
        pHandle->DetachSound();
    }

    SoundArchive::SoundInfo sndInfo;
    if (!mSoundArchive->ReadSoundInfo(id, &sndInfo)) {
        return SoundStartable::START_ERR_INVALID_SOUNDID;
    }

    SoundStartable::StartInfo::StartOffsetType startType =
        SoundStartable::StartInfo::START_OFFSET_TYPE_MILLISEC;
    int startOffset = 0;
    int playerPriority = sndInfo.playerPriority;
    u32 playerId = sndInfo.playerId;
    int actorPlayerId = sndInfo.actorPlayerId;
    const void* pSeqData = NULL;
    const char* pSeqLabel = NULL;

    if (pStartInfo != NULL) {
        if (pStartInfo->enableFlag & StartInfo::ENABLE_START_OFFSET) {
            startType = pStartInfo->startOffsetType;
            startOffset = pStartInfo->startOffset;
        }

        if (pStartInfo->enableFlag & StartInfo::ENABLE_PLAYER_PRIORITY) {
            playerPriority = pStartInfo->playerPriority;
        }

        if (pStartInfo->enableFlag & StartInfo::ENABLE_PLAYER_ID) {
            playerId = pStartInfo->playerId;
        }

        if (pStartInfo->enableFlag & StartInfo::ENABLE_ACTOR_PLAYER_ID) {
            actorPlayerId = pStartInfo->actorPlayerId;
        }

        if (pStartInfo->enableFlag & StartInfo::ENABLE_SEQ_SOUND_INFO) {
            pSeqData = pStartInfo->seqSoundInfo.seqDataAddress;
            pSeqLabel = pStartInfo->seqSoundInfo.startLocationLabel;
        }
    }

    int priority = hold ? playerPriority - 1 : playerPriority;

    int ambientPriority = 0;
    if (pArgInfo != NULL) {
        ambientPriority =
            detail::BasicSound::GetAmbientPriority(*pArgInfo, id);
    }

    int allocPriority = ut::Clamp(priority + ambientPriority, 0,
                                  detail::BasicSound::PRIORITY_MAX);

    detail::ExternalSoundPlayer* pExtPlayer = NULL;
    if (pActor != NULL) {
        pExtPlayer = pActor->detail_GetActorSoundPlayer(actorPlayerId);

        if (pExtPlayer == NULL) {
            return SoundStartable::START_ERR_INVALID_PARAMETER;
        }
    }

    detail::SoundThread::AutoLock lock;

    SoundPlayer& rPlayer = GetSoundPlayer(playerId);

    if (!rPlayer.detail_CanPlaySound(allocPriority)) {
        return SoundStartable::START_ERR_LOW_PRIORITY;
    }

    if (pExtPlayer != NULL && !pExtPlayer->detail_CanPlaySound(allocPriority)) {
        return SoundStartable::START_ERR_LOW_PRIORITY;
    }

    detail::BasicSound* pSound;
    detail::SeqSound* pSeqSound = NULL;
    detail::StrmSound* pStrmSound = NULL;
    detail::WaveSound* pWaveSound = NULL;

    switch (mSoundArchive->GetSoundType(id)) {
    case SOUND_TYPE_SEQ: {
        pSeqSound = AllocSound(&mSeqSoundInstanceManager, id, priority,
                               ambientPriority, pArgInfo);

        if (pSeqSound == NULL) {
            return SoundStartable::START_ERR_NOT_ENOUGH_INSTANCE;
        }

        pSound = pSeqSound;
        break;
    }

    case SOUND_TYPE_STRM: {
        pStrmSound = AllocSound(&mStrmSoundInstanceManager, id, priority,
                                ambientPriority, pArgInfo);

        if (pStrmSound == NULL) {
            return SoundStartable::START_ERR_NOT_ENOUGH_INSTANCE;
        }

        pSound = pStrmSound;
        break;
    }

    case SOUND_TYPE_WAVE: {
        pWaveSound = AllocSound(&mWaveSoundInstanceManager, id, priority,
                                ambientPriority, pArgInfo);

        if (pWaveSound == NULL) {
            return SoundStartable::START_ERR_NOT_ENOUGH_INSTANCE;
        }

        pSound = pWaveSound;
        break;
    }

    default: {
        return SoundStartable::START_ERR_INVALID_SOUNDID;
    }
    }

    if (!rPlayer.detail_AppendSound(pSound)) {
        pSound->Shutdown();
        return SoundStartable::START_ERR_UNKNOWN;
    }

    switch (mSoundArchive->GetSoundType(id)) {
    case SOUND_TYPE_SEQ: {
        rPlayer.detail_AllocPlayerHeap(pSeqSound);

        SoundArchive::SeqSoundInfo seqInfo;
        if (!mSoundArchive->ReadSeqSoundInfo(id, &seqInfo)) {
            pSeqSound->Shutdown();
            return SoundStartable::START_ERR_INVALID_SOUNDID;
        }

        SoundStartable::StartResult result =
            PrepareSeqImpl(
                pSeqSound, &sndInfo, &seqInfo, startType, startOffset,
                pSeqData, pSeqLabel);

        if (result != SoundStartable::START_SUCCESS) {
            pSeqSound->Shutdown();
            return result;
        }
        break;
    }

    case SOUND_TYPE_STRM: {
        SoundArchive::StrmSoundInfo strmInfo;
        if (!mSoundArchive->detail_ReadStrmSoundInfo(id, &strmInfo)) {
            pStrmSound->Shutdown();
            return SoundStartable::START_ERR_INVALID_SOUNDID;
        }

        SoundStartable::StartResult result =
            PrepareStrmImpl(
                pStrmSound, &sndInfo, &strmInfo, startType, startOffset);

        if (result != SoundStartable::START_SUCCESS) {
            pStrmSound->Shutdown();
            return result;
        }
        break;
    }

    case SOUND_TYPE_WAVE: {
        SoundArchive::WaveSoundInfo waveInfo;
        if (!mSoundArchive->detail_ReadWaveSoundInfo(id, &waveInfo)) {
            pWaveSound->Shutdown();
            return SoundStartable::START_ERR_INVALID_SOUNDID;
        }

        SoundStartable::StartResult result =
            PrepareWaveSoundImpl(
                pWaveSound, &sndInfo, &waveInfo, startType, startOffset);

        if (result != SoundStartable::START_SUCCESS) {
            pWaveSound->Shutdown();
            return result;
        }
        break;
    }

    default: {
        pSound->Shutdown();
        return SoundStartable::START_ERR_INVALID_SOUNDID;
    }
    }

    if (pExtPlayer != NULL && !pExtPlayer->AppendSound(pSound)) {
        pSound->Shutdown();
        return SoundStartable::START_ERR_UNKNOWN;
    }

    if (pActor != NULL) {
        pSound->AttachSoundActor(pActor);
    }

    if (hold) {
        pSound->SetPlayerPriority(playerPriority);
    }

    pHandle->detail_AttachSound(pSound);
    return SoundStartable::START_SUCCESS;
}

SoundStartable::StartResult SoundArchivePlayer::PrepareSeqImpl(
    detail::SeqSound* pSound,
    const SoundArchive::SoundInfo* pSndInfo,
    const SoundArchive::SeqSoundInfo* pSeqInfo,
    SoundStartable::StartInfo::StartOffsetType startType, int startOffset,
    const void* pSeqBin, const char* pLabelStr) {


    const detail::SeqFile::Header* pFileAddress = NULL;
    u32 seqDataOffset = 0;
    u32 allocTrack = pSeqInfo->allocTrack;
    ut::FileStream* pFileStream = NULL;

    if (pSeqBin != NULL) {
        pFileAddress = static_cast<const detail::SeqFile::Header*>(pSeqBin);
        seqDataOffset = 0;

        detail::SeqFileReader reader(pFileAddress);

        if (pLabelStr != NULL) {
            // Resolve the start position from a label inside the sequence
            // data.
            if (!reader.ReadOffsetByLabel(pLabelStr, &seqDataOffset)) {
                return SoundStartable::
                    START_ERR_INVALID_SEQ_START_LOCATION_LABEL;
            }
        }

        // Derive the track allocation mask from the resolved position.
        seqDataOffset =
            detail::MmlParser::ParseAllocTrack(
                reader.GetBaseAddress(), seqDataOffset, &allocTrack);
    }

    if (pFileAddress == NULL) {
        pFileAddress = static_cast<const detail::SeqFile::Header*>(
            detail_GetFileAddress(pSndInfo->fileId));
        seqDataOffset = pSeqInfo->dataOffset;

        if (pLabelStr != NULL) {
            detail::SeqFileReader reader(pFileAddress);

            if (!reader.ReadOffsetByLabel(pLabelStr, &seqDataOffset)) {
                return SoundStartable::
                    START_ERR_INVALID_SEQ_START_LOCATION_LABEL;
            }
        }
    }

    // Sequence data not memory-resident: stream it through the sound's own
    // file stream buffer backed by the player heap.
    if (pFileAddress == NULL) {
        detail::PlayerHeap* pHeap = pSound->GetPlayerHeap();
        if (pHeap == NULL) {
            return SoundStartable::START_ERR_NOT_DATA_LOADED;
        }

        pFileStream = mSoundArchive->detail_OpenFileStream(
            pSndInfo->fileId, pSound->GetFileStreamBuffer(),
            pSound->GetFileStreamBufferSize());

        if (pFileStream == NULL) {
            return SoundStartable::START_ERR_CANNOT_OPEN_FILE;
        }

        if (pHeap->GetFreeSize() < pFileStream->GetSize()) {
            pFileStream->Close();
            return SoundStartable::START_ERR_NOT_ENOUGH_PLAYER_HEAP;
        }
    }

    detail::SeqPlayer::SetupResult result =
        pSound->Setup(mSeqTrackAllocator, allocTrack, &mSeqCallback);

    // Retry while tracks cannot be allocated: drop the lowest-priority
    // sound until either we fit or this sound is itself the drop target.
    while (result != detail::SeqPlayer::SETUP_SUCCESS) {
        if (result == detail::SeqPlayer::SETUP_ERR_CANNOT_ALLOCATE_TRACK) {
            if (mSeqSoundInstanceManager.GetActiveCount() == 1) {
                if (pFileStream != NULL) {
                    pFileStream->Close();
                }
                return SoundStartable::START_ERR_NOT_ENOUGH_INSTANCE;
            }

            detail::SeqSound* pDropSound =
                mSeqSoundInstanceManager.GetLowestPrioritySound();

            if (pSound == pDropSound) {
                if (pFileStream != NULL) {
                    pFileStream->Close();
                }
                return SoundStartable::START_ERR_NOT_ENOUGH_INSTANCE;
            }

            pDropSound->Stop(0);
            result =
                pSound->Setup(mSeqTrackAllocator, allocTrack, &mSeqCallback);
        } else {
            return SoundStartable::START_ERR_UNKNOWN;
        }
    }

    pSound->SetInitialVolume(pSndInfo->volume / 127.0f);
    pSound->SetRemoteFilter(pSndInfo->remoteFilter);
    pSound->SetPanMode(pSndInfo->panMode);
    pSound->SetPanCurve(pSndInfo->panCurve);
    pSound->SetChannelPriority(pSeqInfo->channelPriority);
    pSound->SetReleasePriorityFix(pSeqInfo->releasePriorityFixFlag);
    pSound->SetSeqUserprocCallback(
        mSeqUserprocCallback, mSeqUserprocCallbackArg);

    detail::SeqPlayer::OffsetType seqOffsetType;

    switch (startType) {
    case SoundStartable::StartInfo::START_OFFSET_TYPE_MILLISEC: {
        seqOffsetType = detail::SeqPlayer::OFFSET_TYPE_MILLISEC;
        break;
    }

    case SoundStartable::StartInfo::START_OFFSET_TYPE_TICK: {
        seqOffsetType = detail::SeqPlayer::OFFSET_TYPE_TICK;
        break;
    }

    case SoundStartable::StartInfo::START_OFFSET_TYPE_SAMPLE: {
        seqOffsetType = detail::SeqPlayer::OFFSET_TYPE_TICK;
        startOffset = 0;
        break;
    }

    default: {
        seqOffsetType = detail::SeqPlayer::OFFSET_TYPE_TICK;
        startOffset = 0;
        break;
    }
    }

    if (pFileAddress != NULL) {
        detail::SeqFileReader reader(pFileAddress);
        pSound->Prepare(reader.GetBaseAddress(), seqDataOffset, seqOffsetType,
                        startOffset);
    } else {
        pSound->Prepare(pFileStream, seqDataOffset, seqOffsetType,
                        startOffset);
    }

    return SoundStartable::START_SUCCESS;
}

SoundStartable::StartResult SoundArchivePlayer::PrepareStrmImpl(
    detail::StrmSound* pSound,
    const SoundArchive::SoundInfo* pSndInfo,
    const SoundArchive::StrmSoundInfo* pStrmInfo,
    SoundStartable::StartInfo::StartOffsetType startType, int startOffset) {

    // Setup may fail while every stream slot is busy; stop one sound and
    // retry until it succeeds or the situation proves unrecoverable.
    int setupResult = pSound->Setup(
        &mStrmBufferPool,
        pStrmInfo->allocChannelCount,
        pStrmInfo->allocTrackFlag);

    while (setupResult != 0) {
        if (setupResult == 1) {
            // All instances busy: stop the lowest-priority sound and retry.
            if (mStrmSoundInstanceManager.GetActiveCount() == 1) {
                return SoundStartable::START_ERR_NOT_ENOUGH_INSTANCE;
            }

            detail::StrmSound* pLowest =
                mStrmSoundInstanceManager.GetLowestPrioritySound();
            if (pSound == pLowest) {
                return SoundStartable::START_ERR_NOT_ENOUGH_INSTANCE;
            }

            pLowest->Stop(0);

            setupResult = pSound->Setup(
                &mStrmBufferPool,
                pStrmInfo->allocChannelCount,
                pStrmInfo->allocTrackFlag);
        } else {
            return SoundStartable::START_ERR_UNKNOWN;
        }
    }

    detail::StrmPlayer::StartOffsetType strmOffsetType;

    switch (startType) {
    case SoundStartable::StartInfo::START_OFFSET_TYPE_MILLISEC: {
        strmOffsetType = detail::StrmPlayer::START_OFFSET_TYPE_MILLISEC;
        break;
    }

    case SoundStartable::StartInfo::START_OFFSET_TYPE_TICK: {
        strmOffsetType = detail::StrmPlayer::START_OFFSET_TYPE_SAMPLE;
        startOffset = 0;
        break;
    }

    case SoundStartable::StartInfo::START_OFFSET_TYPE_SAMPLE: {
        strmOffsetType = detail::StrmPlayer::START_OFFSET_TYPE_SAMPLE;
        break;
    }

    default: {
        strmOffsetType = detail::StrmPlayer::START_OFFSET_TYPE_SAMPLE;
        startOffset = 0;
        break;
    }
    }

    ut::FileStream* pFileStream = mSoundArchive->detail_OpenFileStream(
        pSndInfo->fileId, pSound->GetFileStreamBuffer(),
        pSound->GetFileStreamBufferSize());

    if (pFileStream == NULL) {
        return SoundStartable::START_ERR_CANNOT_OPEN_FILE;
    }

    if (!pSound->Prepare(strmOffsetType, startOffset, pFileStream)) {
        return SoundStartable::START_ERR_UNKNOWN;
    }

    pSound->SetInitialVolume(pSndInfo->volume / 127.0f);
    pSound->SetRemoteFilter(pSndInfo->remoteFilter);
    pSound->SetPanMode(pSndInfo->panMode);
    pSound->SetPanCurve(pSndInfo->panCurve);

    return SoundStartable::START_SUCCESS;
}

SoundStartable::StartResult SoundArchivePlayer::PrepareWaveSoundImpl(
    detail::WaveSound* pSound,
    const SoundArchive::SoundInfo* pSndInfo,
    const SoundArchive::WaveSoundInfo* pWsdInfo,
    SoundStartable::StartInfo::StartOffsetType startType, int startOffset) {

    const void* pWsdBin = detail_GetFileAddress(pSndInfo->fileId);
    if (pWsdBin == NULL) {
        return SoundStartable::START_ERR_NOT_DATA_LOADED;
    }

    detail::WsdPlayer::StartOffsetType wsdOffsetType;

    switch (startType) {
    case SoundStartable::StartInfo::START_OFFSET_TYPE_MILLISEC: {
        wsdOffsetType = detail::WsdPlayer::START_OFFSET_TYPE_MILLISEC;
        break;
    }

    case SoundStartable::StartInfo::START_OFFSET_TYPE_TICK: {
        wsdOffsetType = detail::WsdPlayer::START_OFFSET_TYPE_SAMPLE;
        startOffset = 0;
        break;
    }

    case SoundStartable::StartInfo::START_OFFSET_TYPE_SAMPLE: {
        wsdOffsetType = detail::WsdPlayer::START_OFFSET_TYPE_SAMPLE;
        break;
    }

    default: {
        wsdOffsetType = detail::WsdPlayer::START_OFFSET_TYPE_SAMPLE;
        startOffset = 0;
        break;
    }
    }

    if (!pSound->Prepare(pWsdBin, pWsdInfo->subNo, wsdOffsetType, startOffset,
                         &mWsdCallback, pSndInfo->fileId)) {
        return SoundStartable::START_ERR_UNKNOWN;
    }

    pSound->SetInitialVolume(pSndInfo->volume / 127.0f);
    pSound->SetRemoteFilter(pSndInfo->remoteFilter);
    pSound->SetPanMode(pSndInfo->panMode);
    pSound->SetPanCurve(pSndInfo->panCurve);
    pSound->SetChannelPriority(pWsdInfo->channelPriority);
    pSound->SetReleasePriorityFix(pWsdInfo->releasePriorityFixFlag);

    return SoundStartable::START_SUCCESS;
}

bool SoundArchivePlayer::LoadGroup(u32 id, SoundMemoryAllocatable* pAllocatable,
                                   u32 blockSize) {
    if (!IsAvailable()) {
        return false;
    }

    if (id >= mSoundArchive->GetGroupCount()) {
        return false;
    }

    if (GetGroupAddress(id) != NULL) {
        return true;
    }

    if (pAllocatable == NULL) {
        return false;
    }

    detail::SoundArchiveLoader loader(*mSoundArchive);

    void* pWaveBuffer;
    const void* pGroup =
        loader.LoadGroup(id, pAllocatable, &pWaveBuffer, blockSize);

    if (pGroup == NULL) {
        return NULL;
    }

    SetGroupAddress(id, pGroup);
    SetGroupWaveDataAddress(id, pWaveBuffer);

    return true;
}

bool SoundArchivePlayer::LoadGroup(const char* pLabel,
                                   SoundMemoryAllocatable* pAllocatable,
                                   u32 blockSize) {
    u32 id = mSoundArchive->ConvertLabelStringToGroupId(pLabel);
    if (id == SoundArchive::INVALID_ID) {
        return false;
    }

    return LoadGroup(id, pAllocatable, blockSize);
}

void SoundArchivePlayer::InvalidateData(const void* pStart, const void* pEnd) {
    if (mFileTable != NULL) {
        for (int i = 0;
             i < mFileTable->count; i++) {
            const void* pAddr =
                mFileTable->items[i].address;

            if (pStart <= pAddr && pAddr <= pEnd) {
                mFileTable->items[i].address =
                    NULL;
            }
        }
    }

    if (mGroupTable == NULL) {
        return;
    }

    for (int i = 0; i < mGroupTable->count; i++) {
        const void* pAddr = mGroupTable->items[i].address;

        if (pStart <= pAddr && pAddr <= pEnd) {
            mGroupTable->items[i].address = NULL;
        }
    }
}

void SoundArchivePlayer::InvalidateWaveData(const void* pStart,
                                            const void* pEnd) {
    if (mFileTable != NULL) {
        for (int i = 0;
             i < mFileTable->count; i++) {
            const void* pAddr =
                mFileTable
                    ->items[i].waveDataAddress;

            if (pStart <= pAddr && pAddr <= pEnd) {
                mFileTable
                    ->items[i].waveDataAddress = NULL;
            }
        }
    }

    if (mGroupTable == NULL) {
        return;
    }

    for (int i = 0; i < mGroupTable->count; i++) {
        const void* pAddr = mGroupTable->items[i].waveDataAddress;

        if (pStart <= pAddr && pAddr <= pEnd) {
            mGroupTable->items[i].waveDataAddress = NULL;
        }
    }
}

detail::Channel*
SoundArchivePlayer::SeqNoteOnCallback::NoteOn(detail::SeqPlayer* pSeqPlayer,
                                              int bankNo,
                                              const detail::NoteOnInfo& rInfo) {
#pragma unused(bankNo)

    if (!mSoundArchivePlayer.IsAvailable()) {
        return NULL;
    }

    const SoundArchive& rArchive = mSoundArchivePlayer.GetSoundArchive();
    u32 soundId = pSeqPlayer->GetId();

    SoundArchive::SeqSoundInfo seqInfo;
    if (!rArchive.ReadSeqSoundInfo(soundId, &seqInfo)) {
        return NULL;
    }

    SoundArchive::BankInfo bankInfo;
    if (!rArchive.ReadBankInfo(seqInfo.bankId, &bankInfo)) {
        return NULL;
    }

    const void* pBankBin =
        mSoundArchivePlayer.detail_GetFileAddress(bankInfo.fileId);

    if (pBankBin == NULL) {
        return NULL;
    }

    detail::Bank bank(pBankBin);

    const void* pWaveData =
        mSoundArchivePlayer.detail_GetFileWaveDataAddress(bankInfo.fileId);

    if (pWaveData == NULL) {
        return NULL;
    }

    bank.SetWaveDataAddress(pWaveData);
    return bank.NoteOn(rInfo);
}

bool SoundArchivePlayer::WsdCallback::GetWaveSoundData(
    detail::WaveSoundInfo* pSoundInfo, detail::WaveSoundNoteInfo* pNoteInfo,
    detail::WaveInfo* pWaveInfo, const void* pWsdData, int index, int noteIndex,
    u32 callbackArg) const {

    u32 fileId = callbackArg;

    if (!mSoundArchivePlayer.IsAvailable()) {
        return false;
    }

    const void* pWaveAddr =
        mSoundArchivePlayer.detail_GetFileWaveDataAddress(fileId);

    if (pWaveAddr == NULL) {
        return false;
    }

    detail::WsdFileReader reader(pWsdData);

    if (!reader.ReadWaveSoundInfo(pSoundInfo, index)) {
        return false;
    }

    if (!reader.ReadWaveSoundNoteInfo(pNoteInfo, index, noteIndex)) {
        return false;
    }

    bool result =
        reader.ReadWaveInfo(pNoteInfo->waveIndex, pWaveInfo, pWaveAddr);
    return result;
}

} // namespace snd
} // namespace nw4r
