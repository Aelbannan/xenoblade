#include <nw4r/snd.h>
#include <nw4r/ut.h>

#include <climits>
#include <cstring>

// Retail .sdata2 pool is [0.0f, 2^52 signed, 2^52 unsigned, 1.0f, 127.0f,
// 63.0f]: a dead-stripped function before InitParam created 0.0f and both
// int->float magics first. InitParam references the 0.0f/1.0f slots by name
// so the compiler-built pool (from UpdateVoiceParams) keeps that order.
extern const f32 lbl_eu_8066A060; // 0.0f
extern const f32 lbl_eu_8066A078; // 1.0f

namespace nw4r {
namespace snd {
namespace detail {

u8 StrmPlayer::sLoadBuffer[LOAD_BUFFER_SIZE];
OSMutex StrmPlayer::sLoadBufferMutex;
bool StrmPlayer::sStaticInitFlag;

// Mirrors the locked header's RuntimeTypeInfo::IsDerivedFrom inline (early
// returns); the retail LoadStreamData walks the chain against DvdFileStream::typeInfo
// instead of the C++ static member symbol.
inline bool TypeInfoIsDerivedFrom(const ut::detail::RuntimeTypeInfo* pInfo,
                                  const ut::detail::RuntimeTypeInfo* pTarget) {
    for (const ut::detail::RuntimeTypeInfo* pIt = pInfo; pIt != NULL;
         pIt = pIt->mParentTypeInfo) {
        if (pIt == pTarget) {
            return true;
        }
    }

    return false;
}

// Voice pitch-modulation gate byte at retail offset +0xA1 (see snd_Voice.cpp
// field_0xA1); snd_Voice.h's stale layout lacks the byte at this offset.
struct VoicePitchGateLayout {
    u8 _pad0x0[0xA1];
    u8 field_0xA1; // at 0xA1
};

// Shared disk-status probe: downcast the stream at +0x828 to DvdFileStream by
// walking the runtime type-info chain against DvdFileStream::typeInfo, then report
// whether the DVD drive is busy. Used by UpdateBuffer / Update.
inline bool IsDvdStreamBusy(ut::FileStream* pFileStream) {
    // Stream result declared first steers callee-saved coloring (r29), the
    // type-info address second (r30); both arms assign so the failure paths
    // share one NULL store.
    ut::FileStream* pStream;
    const ut::detail::RuntimeTypeInfo* pDvdTypeInfo = &ut::DvdFileStream::typeInfo;

    if (pFileStream != NULL &&
        TypeInfoIsDerivedFrom(pFileStream->GetRuntimeTypeInfo(),
                              pDvdTypeInfo)) {
        pStream = pFileStream;
    } else {
        pStream = NULL;
    }

    // Named u32 local forces MWCC's branchless normalize idiom
    // (xori/cntlzw/slw/srwi for the unsigned >1 drive-busy test).
    // if/else (not init-then-if) puts the zero-store on the fallthrough
    // path after the branch, matching retail.
    u32 busy;
    if (pStream == NULL) {
        busy = 0;
    } else {
        busy = (u32)DVDGetDriveStatus() > 1;
    }
    return busy != 0;
}

StrmPlayer::StrmPlayer()
    : mSetupFlag(false), mActiveFlag(false), mFileStream(NULL) {
    // One-time init of the shared load-buffer mutex (plain linker label in
    // retail, guarded by an .sdata flag byte).
    // Qualified: snd_StrmPlayer.h also declares a (stale) class member of
    // this name, and unqualified lookup inside a member would pick it.
    if (StrmPlayer::sStaticInitFlag == 0) {
        OSInitMutex(&StrmPlayer::sLoadBufferMutex);
        StrmPlayer::sStaticInitFlag = 1;
    }

    mStrmDataLoadTaskPool.Create(
        mStrmDataLoadTaskArea, DATA_BLOCK_COUNT_MAX * sizeof(StrmDataLoadTask));
}

StrmPlayer::~StrmPlayer() {
    Shutdown();
}

// Retail 4-argument StrmPlayer::Setup(StrmBufferPool*, int, u16, int) is a
// member, but the stale header declares only the 1-argument overload; emit
// the retail symbol as a free function (same ABI).
// Retail 4-argument StrmPlayer::Setup(StrmBufferPool*, int, u16, int).
int StrmPlayer::Setup(StrmBufferPool* pBufferPool, int channels, u16 trackMask,
                      int voices) {
    StrmPlayer* self = this;

    SoundThread::AutoLock lock;

    if (self->mSetupFlag) {
        // Tear down any active playback first (Shutdown inlines the virtual
        // Stop plus the task-pool release under its own AutoLock).
        Shutdown();
    }

    InitParam();

    self->mChannelCount = channels > 16 ? 16 : channels;

    // Enable one player-track slot per set bit in the mask (max 8 slots).
    int count = 0;
    u32 mask = trackMask;
    while (mask != 0) {
        if (mask & 1) {
            if (count >= 8) {
                break;
            }
            self->mTracks[count].activeFlag = true;
        }

        mask >>= 1;
        count++;
    }

    int trackCount = count > 8 ? 8 : count;
    self->mTrackCount = trackCount;

    if (trackCount == 0) {
        return 2;
    }

    self->mVoiceOutCount = voices;
    self->mBufferPool = pBufferPool;

    u32 level = OSDisableInterrupts();

    if (self->mChannelCount > 0) {
        // Allocate one buffer per channel; on failure release every buffer
        // allocated so far and report error code 1.
        int ok;
        int i = 0;
        for (; i < self->mChannelCount; i++) {
            void* pBuffer = self->mBufferPool->Alloc();
            if (pBuffer == NULL) {
                for (int j = 0; j < i; j++) {
                    self->mBufferPool->Free(
                        self->mChannels[j].bufferAddress);
                    self->mChannels[j].bufferAddress = NULL;
                }

                ok = 0;
                goto report;
            }

            self->mChannels[i].bufferAddress = pBuffer;
        }

        ok = 1;

    report:
        if (ok == 0) {
            OSRestoreInterrupts(level);
            return 1;
        }

        self->mBufferAllocFlag = true;
    }

    OSRestoreInterrupts(level);

    self->mSetupFlag = true;

    return 0;
}

void StrmPlayer::Shutdown() {
    Stop();

    {
        SoundThread::AutoLock lock;

        if (!mSetupFlag) {
            return;
        }

        mBufferPool = NULL;
        mStrmDataLoadTaskPool.Destroy(
            mStrmDataLoadTaskArea, DATA_BLOCK_COUNT_MAX * sizeof(StrmDataLoadTask));

        mSetupFlag = false;
    }
}

// Retail 3-argument overload (no voices argument; mVoiceOutCount keeps its
// previous value).
bool StrmPlayer::Prepare(ut::FileStream* pFileStream,
                         StartOffsetType offsetType, int offset) {
    SoundThread::AutoLock lock;

    StrmPlayer* self = this;

    self->mFileStream = pFileStream;
    self->mStartOffsetType = offsetType;
    self->mStartOffset = offset;

    // Reset the task state flags and mark the player active.
    self->mTaskErrorFlag = false;
    self->mTaskCancelFlag = false;
    self->mLoadingDelayFlag = false;
    self->mActiveFlag = true;

    // Registering derives the SoundThread::PlayerCallback subobject pointer
    // from this (MWCC emits the multiple-inheritance adjust + null check).
    SoundThread::GetInstance().RegisterPlayerCallback(this);

    StrmPlayer::StrmHeaderLoadTask* pTask = &self->mStrmHeaderLoadTask;
    pTask->strmPlayer = this;
    pTask->fileStream = self->mFileStream;
    pTask->startOffsetType = self->mStartOffsetType;
    pTask->startOffset = self->mStartOffset;
    TaskManager::GetInstance().AppendTask(reinterpret_cast<Task*>(pTask));

    return true;
}

bool StrmPlayer::Start() {
    SoundThread::AutoLock lock;

    if (!mPreparedFlag) {
        return false;
    }

    if (!mStartedFlag) {
        // Declaration order drives MWCC callee-saved coloring (descending).
        u32 loopFlag;
        u32 loopStartSample;
        u32 loopEndSamples;
        StrmPlayer::StrmTrack* pTrack;
        int i;
        int ch;
        StrmChannel* pChannel;
        u32 level;

        if (!AllocVoices(mVoiceOutCount)) {
            // Indexed access: MWCC strength-reduces to a this-based stride
            // register with the 0x838 displacement kept inline (retail shape).
            for (i = 0; i < mChannelCount; i++) {
                if (mChannels[i].bufferAddress != NULL) {
                    mBufferPool->Free(mChannels[i].bufferAddress);
                    mChannels[i].bufferAddress = NULL;
                }
            }

            return false;
        }

        s32 blockIndex = 0;
        u32 blockOffset = 0;
        s32 loopCount = 0;
        if (!CalcStartOffset(&blockIndex, &blockOffset,
                             &loopCount)) {
            return false;
        }

        mLoopCounter += loopCount;

        // Loop-end sample count for the wave data: bytes * samples-per-byte
        // for the stream format (2 = PCM8, 1 = PCM16, 3 = ADPCM).
        u32 bytes = mDataBlockSize * mPlayingBufferBlockCount;

        loopEndSamples = 0;
        switch (mStrmInfo.format) {
        case 3:
            // DSP ADPCM: 8 bytes hold 14 samples; a partial frame decodes
            // two samples per byte after the first header byte.
            loopEndSamples = (bytes >> 3) * 14;
            {
                u32 rem = bytes & 7;
                if (rem != 0) {
                    loopEndSamples += (rem - 1) * 2;
                }
            }
            break;

        case 2:
            loopEndSamples = bytes;
            break;

        case 1:
            loopEndSamples = bytes >> 1;
            break;
        }

        // Hoisted wave-info constants (retail keeps these in callee-saved
        // registers across the track loop).
        loopFlag = true;
        loopStartSample = 0;

        // Walking track pointer (stride 0x38), as in retail.
        pTrack = mTracks;
        for (i = 0; i < mTrackCount; pTrack++, i++) {
            if (!pTrack->activeFlag) {
                continue;
            }

            WaveInfo waveInfo;
            waveInfo.sampleFormat =
                static_cast<SampleFormat>(mStrmInfo.format);
            waveInfo.loopFlag = loopFlag;
            waveInfo.numChannels = pTrack->info.channelCount;
            waveInfo.sampleRate = mStrmInfo.sampleRate;
            waveInfo.loopStart = loopStartSample;
            waveInfo.loopEnd = loopEndSamples;

            for (ch = 0; ch < pTrack->info.channelCount; ch++) {
                if (ch >= 2) {
                    pChannel = NULL;
                } else {
                    s32 channelIndex = pTrack->info.channelIndex[ch];
                    if (channelIndex >= 16) {
                        pChannel = NULL;
                    } else {
                        pChannel = &mChannels[channelIndex];
                    }
                }

                if (pChannel != NULL) {
                    ChannelParam& rParam = waveInfo.channelParam[ch];
                    rParam.dataAddr = pChannel->bufferAddress;
                    rParam.adpcmInfo.param = pChannel->adpcmParam;
                    rParam.adpcmInfo.loopParam = pChannel->adpcmLoopParam;
                    // Only the first byte of the buffer holds the ADPCM
                    // pred/scale; store it in the pred_scale slot.
                    rParam.adpcmInfo.param.pred_scale =
                        *reinterpret_cast<u8*>(pChannel->bufferAddress);
                }
            }

            level = OSDisableInterrupts();
            if (pTrack->voice != NULL) {
                pTrack->voice->Setup(waveInfo, blockOffset);
                pTrack->voice->SetVoiceType(AxVoice::VOICE_TYPE_STREAM);
                pTrack->voice->Start();
            }
            OSRestoreInterrupts(level);
        }

        if (blockIndex == mStrmInfo.numBlocks - 2) {
            UpdateDataLoopAddress(1);
        } else if (blockIndex == mStrmInfo.numBlocks - 1) {
            UpdateDataLoopAddress(0);
        }

        UpdatePauseStatus();
        mStartedFlag = true;
    }

    return true;
}

void StrmPlayer::Stop() {
    StrmPlayer* self = this;

    // Free-loop walking track pointer, declared early: MWCC colors the
    // callee-saved locals in creation order.
    StrmPlayer::StrmTrack* pTrack;

    {
        SoundThread::AutoLock lock;

        // Stop the voice on every player-track slot (fixed bound of 8, not
        // mTrackCount).
        for (int i = 0; i < 8; i++) {
            if (self->mTracks[i].activeFlag &&
                self->mTracks[i].voice != NULL) {
                self->mTracks[i].voice->Stop();
            }
        }

        if (self->mActiveFlag) {
            SoundThread::GetInstance().UnregisterPlayerCallback(this);
        }
    }

    TaskManager::GetInstance().CancelTask(
        reinterpret_cast<Task*>(&self->mStrmHeaderLoadTask));

    // Cancel every queued stream-data load task (interrupt-protected walk
    // from the back of the pending list).
    {
        ut::AutoInterruptLock lock;

        while (!self->mStrmDataLoadTaskList.IsEmpty()) {
            Task* pTask = &self->mStrmDataLoadTaskList.GetBack();
            TaskManager::GetInstance().CancelTask(pTask);
        }
    }

    // Release every allocated channel buffer.
    for (int i = 0; i < self->mChannelCount; i++) {
        if (self->mChannels[i].bufferAddress != NULL) {
            self->mBufferPool->Free(self->mChannels[i].bufferAddress);
            self->mChannels[i].bufferAddress = NULL;
        }
    }

    // Free every player-track voice.
    {
        ut::AutoInterruptLock lock;

        pTrack = self->mTracks;
        for (int i = 0; i < self->mTrackCount; i++) {
            if (pTrack->activeFlag && pTrack->voice != NULL) {
                pTrack->voice->Free();
                pTrack->voice = NULL;
            }
            pTrack++;
        }
    }

    {
        SoundThread::AutoLock lock;

        if (self->mFileStream != NULL) {
            self->mFileStream->Close();
            self->mFileStream = NULL;
        }
    }

    self->mStartedFlag = false;
    self->mPreparedFlag = false;
    self->mActiveFlag = false;
}

void StrmPlayer::Pause(bool flag) {
    SoundThread::AutoLock lock;

    mPauseFlag = flag;

    if (flag) {
        mLoadWaitFlag = true;
    }

    UpdatePauseStatus();
}

void StrmPlayer::InitParam() {
    BasicPlayer::InitParam();

    mStartedFlag = false;
    mPreparedFlag = false;
    mLoadFinishFlag = false;

    mPauseFlag = false;
    mPauseStatus = false;

    mLoadWaitFlag = false;
    mNoRealtimeLoadFlag = false;

    mPlayFinishFlag = false;

    mSkipUpdateAdpcmLoop = false;
    mValidAdpcmLoop = false;

    mBufferAllocFlag = false;
    mLoopCounter = 0;

    mVoiceOutCount = 1;
    mCurBlockIndex = 0;

    for (int i = 0; i < 8; i++) {
        mTracks[i].activeFlag = false;
        mTracks[i].volume = lbl_eu_8066A078;
        mTracks[i].pan = lbl_eu_8066A060;
        mTracks[i].voice = NULL;
    }

    for (int i = 0; i < STRM_CHANNEL_MAX; i++) {
        mChannels[i].bufferAddress = NULL;
    }
}

bool StrmPlayer::LoadHeader(ut::FileStream* pFileStream,
                            StartOffsetType offsetType, int offset) {
    ut::AutoMutexLock lock(sLoadBufferMutex);

    StrmFileLoader loader(*pFileStream);
    if (!loader.LoadFileHeader(sLoadBuffer, LOAD_BUFFER_SIZE)) {
        return false;
    }

    if (!loader.ReadStrmInfo(&mStrmInfo)) {
        return false;
    }

    if (mChannelCount == 0) {
        int channels = loader.GetChannelCount();
        if (channels > STRM_CHANNEL_MAX) {
            channels = STRM_CHANNEL_MAX;
        }
        mChannelCount = channels;
    }

    for (int i = 0; i < mTrackCount; i++) {
        StrmTrack* pTrack = &mTracks[i];
        if (!loader.ReadStrmTrackInfo(&pTrack->info, i)) {
            return false;
        }
    }

    if (mStrmInfo.format == SAMPLE_FORMAT_DSP_ADPCM) {
        for (int i = 0; i < mChannelCount; i++) {
            if (!loader.ReadAdpcmInfo(&mChannels[i].adpcmParam,
                                      &mChannels[i].adpcmLoopParam, i)) {
                return false;
            }
        }

        if (offset != 0) {
            if (offsetType == START_OFFSET_TYPE_SAMPLE) {
                // Already a sample index
            } else if (offsetType == START_OFFSET_TYPE_MILLISEC) {
                offset = offset * mStrmInfo.sampleRate / 1000;
            }

            s32 block = offset / static_cast<s32>(mStrmInfo.blockSamples);

            u16 yn1[STRM_CHANNEL_MAX];
            u16 yn2[STRM_CHANNEL_MAX];

            if (!loader.ReadAdpcBlockData(yn1, yn2, block,
                                          mStrmInfo.numChannels)) {
                return false;
            }

            for (int i = 0; i < mStrmInfo.numChannels; i++) {
                mChannels[i].adpcmParam.yn1 = yn1[i];
                mChannels[i].adpcmParam.yn2 = yn2[i];
            }
        }
    }

    if (!SetupPlayer()) {
        return false;
    }

    mPrepareCounter = 0;
    for (int i = 0; i < mBufferBlockCountBase; i++) {
        UpdateLoadingBlockIndex();
        mPrepareCounter++;

        if (mLoadFinishFlag) {
            break;
        }
    }

    if (mStrmInfo.numBlocks <= 2 && !mStrmInfo.loopFlag) {
        SetLoopEndToZeroBuffer(mStrmInfo.numBlocks - 1);
    }

    return true;
}

bool StrmPlayer::LoadStreamData(ut::FileStream* pFileStream, int offset,
                                u32 size, u32 blockSize, int blockIndex,
                                bool needUpdateAdpcmLoop) {
    ut::DvdFileStream* pDvdStream =
        ut::DynamicCast<ut::DvdFileStream*>(pFileStream);

    if (pDvdStream != NULL) {
        pDvdStream->SetPriority(DVD_PRIO_HIGH);
    }

    ut::AutoMutexLock lock(sLoadBufferMutex);
    DCInvalidateRange(sLoadBuffer, LOAD_BUFFER_SIZE);

    u16 adpcmPredScale[STRM_CHANNEL_MAX];
    s32 loadOffset = offset + mStrmInfo.blockHeaderOffset;

    for (int i = 0; i < mChannelCount;) {
        int loadChannels = 2;
        if (i + loadChannels > mChannelCount) {
            loadChannels = mChannelCount - i;
        }

        u32 loadSize = blockSize * loadChannels;
        pFileStream->Seek(loadOffset, ut::FileStream::SEEK_ORIGIN_BEG);
        if (pFileStream->Read(sLoadBuffer, loadSize) != loadSize) {
            return false;
        }

        for (int j = 0; j < loadChannels; j++) {
            if (needUpdateAdpcmLoop) {
                adpcmPredScale[i] = sLoadBuffer[blockSize * j];
            }

            void* pDst = ut::AddOffsetToPtr(mChannels[i].bufferAddress,
                                            mDataBlockSize * blockIndex);
            std::memcpy(pDst, sLoadBuffer + blockSize * j, blockSize);
            DCFlushRange(pDst, blockSize);

            i++;
        }

        loadOffset += loadSize;
    }

    if (needUpdateAdpcmLoop) {
        SetAdpcmLoopContext(mChannelCount, adpcmPredScale);
    }

    if (!mPreparedFlag) {
        if (--mPrepareCounter == 0) {
            mPreparedFlag = true;
        }
    }

    return true;
}

// Reads the already-populated mStrmInfo and allocates the channel buffers
// from the pool.
bool StrmPlayer::SetupPlayer() {

    u32 poolBlockSize = mBufferPool->GetBlockSize();

    s32 blockIndex = 0;
    u32 blockOffset = 0;
    s32 loopCount = 0;
    if (!CalcStartOffset(&blockIndex, &blockOffset, &loopCount)) {
        return false;
    }

    mDataBlockSize = mStrmInfo.blockSize;
    s32 loopStartBlockIndex =
        mStrmInfo.loopStart / mStrmInfo.blockSamples;
    mLastBlockIndex = mStrmInfo.numBlocks - 1;
    mLoopStartBlockIndex = loopStartBlockIndex;

    if (mDataBlockSize > 0x2000) {
        return false;
    }

    mBufferBlockCount = poolBlockSize / mDataBlockSize;
    if (mBufferBlockCount < 4) {
        return false;
    }
    if (mBufferBlockCount > 0x20) {
        mBufferBlockCount = 0x20;
    }

    mBufferBlockCountBase = mBufferBlockCount - 1;
    mChangeNumBlocks = mBufferBlockCountBase;

    mPlayingDataBlockIndex = blockIndex;
    mLoadingDataBlockIndex = blockIndex;
    mLoadingBufferBlockIndex = 0;
    mPlayingBufferBlockIndex = 0;

    if (mNoRealtimeLoadFlag) {
        mLoadingBufferBlockCount = mStrmInfo.numBlocks;
    } else {
        // Retail sizes the preload from mBufferBlockCount here.
        s32 restBlocks =
            (mLastBlockIndex - mBufferBlockCount) + 1;

        s32 loadingCount = mBufferBlockCountBase;
        if ((mBufferBlockCountBase + 1 - restBlocks) %
                ((mLastBlockIndex - mLoopStartBlockIndex) + 1) ==
            0) {
            loadingCount = mBufferBlockCountBase + 1;
        }

        mLoadingBufferBlockCount = loadingCount;
    }

    mPlayingBufferBlockCount = mLoadingBufferBlockCount;

    u32 level = OSDisableInterrupts();
    if (!mBufferAllocFlag) {
        int ok;
        int i;
        for (i = 0; i < mChannelCount; i++) {
            void* pBuffer = mBufferPool->Alloc();
            if (pBuffer == NULL) {
                // Roll back the buffers granted so far.
                int j;
                for (j = 0; j < i; j++) {
                    mBufferPool->Free(
                        mChannels[j].bufferAddress);
                    mChannels[j].bufferAddress = NULL;
                }

                ok = 0;
                goto report;
            }

            mChannels[i].bufferAddress = pBuffer;
        }

        ok = 1;
    report:
        if (ok == 0) {
            OSRestoreInterrupts(level);
            return false;
        }

        mBufferAllocFlag = true;
    }
    OSRestoreInterrupts(level);
    return true;
}

bool StrmPlayer::AllocVoices(int voices) {
    StrmPlayer* self = this;

    // Retail uses a scope interrupt lock; the lock's scalarized mOldState
    // member occupies the last callee-saved slot.
    nw4r::ut::AutoInterruptLock lock;

    for (int i = 0; i < self->mTrackCount; i++) {
        nw4r::snd::detail::StrmPlayer::StrmTrack* pTrack =
            &self->mTracks[i];
        if (pTrack->activeFlag) {
            nw4r::snd::detail::Voice* pVoice =
                nw4r::snd::detail::VoiceManager::GetInstance().AllocVoice(
                    pTrack->info.channelCount, voices, 0xFF,
                    &StrmPlayer::VoiceCallbackFunc,
                    pTrack);

            if (pVoice == NULL) {
                // Allocation failed: free the voices already granted to
                // earlier tracks and bail out.
                for (int j = 0; j < i; j++) {
                    nw4r::snd::detail::StrmPlayer::StrmTrack* pFreeTrack =
                        &self->mTracks[j];
                    if (pFreeTrack->voice != NULL) {
                        pFreeTrack->voice->Free();
                        pFreeTrack->voice = NULL;
                    }
                }

                return false;
            }

            pTrack->voice = pVoice;
            // Disable per-voice pitch modulation for streamed voices (see
            // snd_Voice.cpp field_0xA1 pitch-modulation gate).
            reinterpret_cast<nw4r::snd::detail::VoicePitchGateLayout*>(pVoice)
                ->field_0xA1 = 1;
        }
    }

    return true;
}

void StrmPlayer::Update() {
    StrmPlayer* self = this;

    if (!self->mActiveFlag) {
        return;
    }

    if (self->mTaskErrorFlag && !self->mTaskCancelFlag) {
        Stop();
        return;
    }

    // A dropped voice (track active with no voice) stops the whole player.
    // When the stream is not started the scan is skipped but processing
    // continues below (no early return).
    if (self->mStartedFlag) {
        StrmPlayer::StrmTrack* pTrack = self->mTracks;
        for (int i = 0; i < self->mTrackCount; i++) {
            if (pTrack->activeFlag && pTrack->voice == NULL) {
                Stop();
                return;
            }
            pTrack++;
        }
    }

    if (self->mLoadWaitFlag && self->mStrmDataLoadTaskList.IsEmpty()) {
        if (!IsDvdStreamBusy(self->mFileStream)) {
            self->mLoadWaitFlag = false;
            UpdatePauseStatus();
        }
    }

    if (self->mLoadingDelayFlag) {
        self->mLoadingDelayFlag = false;
    }

    for (int i = 0; i < self->mTrackCount; i++) {
        UpdateVoiceParams(&self->mTracks[i]);
    }
}

void StrmPlayer::UpdateVoiceParams(StrmTrack* pTrack) {
    if (!pTrack->activeFlag) {
        return;
    }

    StrmPlayer* self = this;

    // Per-track mix, the nw4r detail idiom: seed accumulators from 1.0f/0.0f
    // and fold in each component. The u8 (file volume byte) and s32
    // (pan - 63/64) -> f32 conversions are MWCC-native 2^52-magic sequences
    // that pool into this unit's .sdata2, matching the retail pool exactly.
    f32 volume = 1.0f;
    volume *= self->GetVolume();
    volume *= pTrack->info.volume / 127.0f;
    volume *= pTrack->volume;

    f32 pitch = 1.0f;
    pitch *= self->GetPitch();

    f32 pan = 0.0f;
    pan += self->GetPan();
    // Pan bytes 0/1 select the hard-left path (retail keeps it as the
    // fall-through branch of the inverted test).
    if (pTrack->info.pan <= 1) {
        pan += (pTrack->info.pan - 63) / 63.0f;
    } else {
        pan += (pTrack->info.pan - 64) / 63.0f;
    }
    pan += pTrack->pan;

    f32 surroundPan = 0.0f;
    surroundPan += self->GetSurroundPan();

    f32 lpfFreq = 1.0f;
    lpfFreq += self->GetLpfFreq();

    f32 biquadValue = self->GetBiquadFilterValue();
    u8 remoteFilter = self->GetRemoteFilter();
    u8 biquadType = self->GetBiquadFilterType();

    f32 mainSend = 0.0f;
    mainSend += self->GetMainSend();

    f32 fxSend[nw4r::snd::AUX_BUS_NUM];
    for (int i = 0; i < nw4r::snd::AUX_BUS_NUM; i++) {
        fxSend[i] = 0.0f;
        fxSend[i] += self->GetFxSend(static_cast<nw4r::snd::AuxBus>(i));
    }

    f32 remoteOutVolume[WPAD_MAX_CONTROLLERS];
    f32 remoteSend[WPAD_MAX_CONTROLLERS];
    f32 remoteFxSend[WPAD_MAX_CONTROLLERS];
    for (int i = 0; i < WPAD_MAX_CONTROLLERS; i++) {
        remoteOutVolume[i] = self->GetRemoteOutVolume(i);

        remoteSend[i] = 0.0f;
        remoteSend[i] += self->GetRemoteSend(i);

        remoteFxSend[i] = 0.0f;
        remoteFxSend[i] += self->GetRemoteFxSend(i);
    }

    // The voice cursor is declared before the interrupt level so MWCC
    // creates (and colors) it first.
    nw4r::snd::detail::Voice* pVoice;

    u32 level = OSDisableInterrupts();
    pVoice = pTrack->voice;
    if (pVoice != NULL) {
        pVoice->SetVolume(volume);
        pVoice->SetPitch(pitch);
        pVoice->SetPan(pan);
        pVoice->SetSurroundPan(surroundPan);
        pVoice->SetLpfFreq(lpfFreq);
        pVoice->SetBiquadFilter(biquadType, biquadValue);
        pVoice->SetRemoteFilter(remoteFilter);
        pVoice->SetOutputLine(self->GetOutputLine());
        pVoice->SetMainOutVolume(self->GetMainOutVolume());
        pVoice->SetMainSend(mainSend);

        for (int i = 0; i < nw4r::snd::AUX_BUS_NUM; i++) {
            pVoice->SetFxSend(static_cast<nw4r::snd::AuxBus>(i), fxSend[i]);
        }

        for (int i = 0; i < WPAD_MAX_CONTROLLERS; i++) {
            pVoice->SetRemoteOutVolume(i, remoteOutVolume[i]);
            pVoice->SetRemoteSend(i, remoteSend[i]);
            pVoice->SetRemoteFxSend(i, remoteFxSend[i]);
        }

        for (int i = 0; i < self->mVoiceOutCount; i++) {
            pVoice->SetVoiceOutParam(i, self->GetVoiceOutParam(i));
        }
    }
    OSRestoreInterrupts(level);
}

void StrmPlayer::UpdateBuffer() {
    StrmPlayer* self = this;

    if (!self->mStartedFlag) {
        return;
    }

    if (!self->mTracks[0].activeFlag) {
        return;
    }

    Voice* pTrackVoice = self->mTracks[0].voice;
    if (pTrackVoice == NULL) {
        return;
    }

    bool dvdBusy = IsDvdStreamBusy(self->mFileStream);
    if (dvdBusy) {
        self->mLoadWaitFlag = true;
        UpdatePauseStatus();
    }

    if (!self->mPlayFinishFlag && !self->mNoRealtimeLoadFlag &&
        !self->mLoadWaitFlag) {
        // s32 local: retail compares the loop bound with a signed cmp.
        s32 block =
            pTrackVoice->GetCurrentPlayingSample() /
            self->mStrmInfo.blockSamples;

        // While (not do-while): retail jumps to the loop test first.
        while (self->mPlayingBufferBlockIndex != block) {
            if (!self->mLoadWaitFlag &&
                !self->mStrmDataLoadTaskList.IsEmpty() &&
                self->mCurBlockIndex >=
                    self->mBufferBlockCountBase - 2) {
                self->mLoadingDelayFlag = true;
                self->mLoadWaitFlag = true;
                UpdatePauseStatus();
                break;
            }

            UpdatePlayingBlockIndex();
            UpdateLoadingBlockIndex();
        }
    }
}

void StrmPlayer::UpdateLoopAddress(u32 startSample, u32 endSample) {
    // Retail holds the interrupt level in a saved register for the whole
    // function (mr r3, r31 / bl OSRestoreInterrupts at the single exit).
    u32 level = OSDisableInterrupts();

    StrmPlayer* self = this;

    // Field flags go through a walking track pointer; the channel-index
    // lookup walks a raw byte pointer from the player base -- each track's
    // info.channelIndex lives at player + 0xB88 + 0x38*i (track array at
    // 0xB78 + fileInfo offset 0x10), matching retail's second induction
    // register and folded load displacement.
    // Declaration order drives MWCC's callee-saved coloring.
    StrmChannel* pChannel;
    StrmPlayer::StrmTrack* pTrackField;
    u8* pIdxWalk;
    int i;
    Voice* pVoice;
    int j;

    pTrackField = self->mTracks;
    pIdxWalk = reinterpret_cast<u8*>(self);

    for (i = 0; i < self->mTrackCount;
         pTrackField++, pIdxWalk += sizeof(StrmTrack), i++) {
        if (!pTrackField->activeFlag) {
            continue;
        }

        pVoice = pTrackField->voice;
        if (pVoice == NULL) {
            continue;
        }

        for (j = 0; j < pTrackField->info.channelCount; j++) {
            // Per-channel record; channels beyond the first two or with an
            // out-of-range channel index resolve to NULL (the buffer address
            // is still loaded through the null pointer, as in retail).
            if (j >= 2) {
                pChannel = NULL;
            } else {
                // mTracks[i].info.channelIndex[j]
                int channelIndex = pIdxWalk[0xB88 + j];
                if (channelIndex >= 16) {
                    pChannel = NULL;
                } else {
                    pChannel = &self->mChannels[channelIndex];
                }
            }

            pVoice->SetLoopStart(j, pChannel->bufferAddress, startSample);
            pVoice->SetLoopEnd(j, pChannel->bufferAddress, endSample);
        }

        pVoice->SetLoopFlag(true);
    }

    OSRestoreInterrupts(level);
}

void StrmPlayer::UpdatePlayingBlockIndex() {
    StrmPlayer* self = this;

    self->mPlayingDataBlockIndex++;

    // Wrapped past the last data block: loop back to the loop-start block
    // (loop counter saturates at INT_MAX) and refresh the voice loop address.
    if (self->mPlayingDataBlockIndex > self->mLastBlockIndex &&
        self->mStrmInfo.loopFlag) {
        self->mPlayingDataBlockIndex = self->mLoopStartBlockIndex;

        if (self->mLoopCounter < INT_MAX) {
            self->mLoopCounter++;
        }

        UpdateLoopAddress(0, self->mPlayingBufferBlockCount *
                                 self->mStrmInfo.blockSamples);
    }

    self->mPlayingBufferBlockIndex++;

    if (self->mPlayingBufferBlockIndex >= self->mPlayingBufferBlockCount) {
        s32 loadingCount = self->mLoadingBufferBlockCount;
        self->mPlayingBufferBlockIndex = 0;
        self->mPlayingBufferBlockCount = loadingCount;

        UpdateLoopAddress(0, loadingCount * self->mStrmInfo.blockSamples);
    }

    // One block before the buffer end: refresh the ADPCM loop context of
    // every streaming ADPCM voice, then clear the pending-update flags.
    if (self->mPlayingBufferBlockIndex == self->mPlayingBufferBlockCount - 1)
    {
        // One block before the buffer end: refresh the ADPCM loop context of
        // every streaming ADPCM voice.
        if (!self->mSkipUpdateAdpcmLoop && self->mValidAdpcmLoop) {
            // Walking track pointer; declaration order drives MWCC's
            // callee-saved coloring.
            StrmPlayer::StrmTrack* pTrack = self->mTracks;
            for (int i = 0; i < self->mTrackCount; pTrack++, i++) {
            if (!pTrack->activeFlag || pTrack->voice == NULL) {
                continue;
            }

            Voice* pVoice = pTrack->voice;
            if (pVoice->GetFormat() != SAMPLE_FORMAT_DSP_ADPCM) {
                continue;
            }

            u32 level = OSDisableInterrupts();

            for (int j = 0; j < pTrack->info.channelCount; j++) {
                // Channels beyond the first two or with an out-of-range
                // channel index resolve to NULL; retail still loads the
                // pred-scale through the (null) pointer.
                StrmChannel* pChannel;
                if (j >= 2) {
                    pChannel = NULL;
                } else {
                    // Signed local: retail compares channelIndex >= 16 with
                    // a signed cmpi (see AxVoice.cpp IsAdpcm note).
                    s32 channelIndex = pTrack->info.channelIndex[j];
                    if (channelIndex >= 16) {
                        pChannel = NULL;
                    } else {
                        pChannel = &self->mChannels[channelIndex];
                    }
                }

                AdpcmLoopParam loopParam;
                loopParam.loop_pred_scale = pChannel->adpcmPredScale;
                loopParam.loop_yn1 = 0;
                loopParam.loop_yn2 = 0;

                pVoice->SetAdpcmLoop(j, &loopParam);
            }

            pVoice->SetVoiceType(AxVoice::VOICE_TYPE_STREAM);

            OSRestoreInterrupts(level);
            }
        }

        self->mValidAdpcmLoop = false;
        self->mSkipUpdateAdpcmLoop = false;
    }

    if (self->mPlayingDataBlockIndex == self->mLastBlockIndex - 1) {
        UpdateDataLoopAddress(self->mPlayingBufferBlockIndex + 1);
    }
}

void StrmPlayer::UpdateDataLoopAddress(s32 endBlock) {
    // Same idiom as SetLoopEndToZeroBuffer (byte-matched): self first, then
    // interrupt level, walking track pointer, inner-scope loop counters.
    StrmPlayer* self = this;

    if (self->mStrmInfo.loopFlag) {
        u32 level;
        s32 startBlock = endBlock + 1;
        if (startBlock >= self->mPlayingBufferBlockCount) {
            startBlock -= self->mPlayingBufferBlockCount;
        }

        level = OSDisableInterrupts();

        UpdateLoopAddress(startBlock * self->mStrmInfo.blockSamples,
                          self->mStrmInfo.lastBlockSamples +
                              endBlock * self->mStrmInfo.blockSamples);

        if (static_cast<s32>(self->mStrmInfo.format) == 3) {
            // Refresh the ADPCM loop context of every streaming voice.
            StrmPlayer::StrmTrack* pTrack = self->mTracks;
            for (int i = 0; i < self->mTrackCount; pTrack++, i++) {
                if (!pTrack->activeFlag) {
                    continue;
                }

                Voice* pVoice = pTrack->voice;
                if (pVoice == NULL) {
                    continue;
                }

                if (pVoice->GetFormat() == 3) {
                    pVoice->SetVoiceType(AxVoice::VOICE_TYPE_NORMAL);

                    for (int j = 0; j < pTrack->info.channelCount;
                         j++) {
                        // Channels beyond the first two or with an
                        // out-of-range channel index resolve to NULL; the
                        // member offset of loopParam is still folded into
                        // the (null) pointer.
                        StrmChannel* pChannel;
                        if (j >= 2) {
                            pChannel = NULL;
                        } else {
                            s32 channelIndex =
                                pTrack->info.channelIndex[j];
                            if (channelIndex >= 16) {
                                pChannel = NULL;
                            } else {
                                pChannel =
                                    &self->mChannels[channelIndex];
                            }
                        }

                        pVoice->SetAdpcmLoop(j,
                                             &pChannel->adpcmLoopParam);
                    }
                }
            }

            if (endBlock == self->mPlayingBufferBlockCount - 1) {
                self->mSkipUpdateAdpcmLoop = true;
            }
        }

        OSRestoreInterrupts(level);
        return;
    }

    SetLoopEndToZeroBuffer(endBlock);
}

void StrmPlayer::SetLoopEndToZeroBuffer(int endBlock) {
    // Hoisted mirror pointer + walking track pointer; declaration order drives
    // MWCC's callee-saved coloring.
    StrmPlayer* self = this;

    u32 level = OSDisableInterrupts();

    StrmPlayer::StrmTrack* pTrack = self->mTracks;
    for (int i = 0; i < self->mTrackCount; pTrack++, i++) {
        if (!pTrack->activeFlag) {
            continue;
        }

        Voice* pVoice = pTrack->voice;
        if (pVoice == NULL) {
            continue;
        }

        for (int j = 0; j < pTrack->info.channelCount; j++) {
            // Channels beyond the first two or with an out-of-range channel
            // index resolve to NULL; retail still loads the buffer address
            // through the (null) pointer.
            StrmChannel* pChannel;
            if (j >= 2) {
                pChannel = NULL;
            } else {
                int channelIndex = pTrack->info.channelIndex[j];
                if (channelIndex >= 16) {
                    pChannel = NULL;
                } else {
                    pChannel = &self->mChannels[channelIndex];
                }
            }

            pVoice->StopAtPoint(
                j, pChannel->bufferAddress,
                self->mStrmInfo.lastBlockSamples +
                    endBlock * self->mStrmInfo.blockSamples);
        }
    }

    OSRestoreInterrupts(level);

    self->mPlayFinishFlag = true;
}

void StrmPlayer::UpdateLoadingBlockIndex() {
    StrmPlayer* self = this;

    self->mCurBlockIndex++;

    if (self->mLoadFinishFlag) {
        return;
    }

    // The last data block loads the padded final block size.
    s32 blockSize;
    if (self->mLoadingDataBlockIndex <
        static_cast<s32>(self->mStrmInfo.numBlocks) - 1) {
        blockSize = self->mStrmInfo.blockSize;
    } else {
        blockSize = self->mStrmInfo.lastBlockPaddedSize;
    }

    // The per-block stream stride always uses the raw block size.
    u32 stride = self->mStrmInfo.blockHeaderOffset +
                 self->mStrmInfo.blockSize * self->mStrmInfo.numChannels;
    u32 size = self->mStrmInfo.blockHeaderOffset +
               blockSize * self->mChannelCount;
    s32 offset =
        self->mStrmInfo.dataOffset + self->mLoadingDataBlockIndex * stride;

    bool needUpdateAdpcmLoop = false;
    if (self->mLoadingBufferBlockIndex == 0 &&
        self->mStrmInfo.format == 3) {
        needUpdateAdpcmLoop = true;
    }

    StrmDataLoadTask* pTask = self->mStrmDataLoadTaskPool.Alloc();

    pTask->strmPlayer = this;
    pTask->fileStream = self->mFileStream;
    pTask->size = size;
    pTask->offset = offset;
    pTask->blockSize = blockSize;
    pTask->bufferBlockIndex = self->mLoadingBufferBlockIndex;
    pTask->needUpdateAdpcmLoop = needUpdateAdpcmLoop;

    u32 level = OSDisableInterrupts();

    self->mStrmDataLoadTaskList.PushBack(pTask);

    TaskManager::TaskPriority priority =
        self->mStartedFlag ? TaskManager::PRIORITY_HIGH
                           : TaskManager::PRIORITY_MIDDLE;

    TaskManager::GetInstance().AppendTask(pTask, priority);

    self->mLoadingDataBlockIndex++;

    if (self->mLoadingDataBlockIndex > self->mLastBlockIndex) {
        if (self->mStrmInfo.loopFlag) {
            self->mLoadingDataBlockIndex = self->mLoopStartBlockIndex;
        } else {
            self->mLoadFinishFlag = true;
            OSRestoreInterrupts(level);
            return;
        }
    }

    self->mLoadingBufferBlockIndex++;

    if (self->mLoadingBufferBlockIndex >= self->mLoadingBufferBlockCount) {
        self->mLoadingBufferBlockIndex = 0;
        self->mLoadingBufferBlockCount = CalcLoadingBufferBlockCount();
    }

    OSRestoreInterrupts(level);
}

void StrmPlayer::UpdatePauseStatus() {
    ut::AutoInterruptLock lock;

    bool pauseStatus = false;

    if (this->mPauseFlag) {
        pauseStatus = true;
    }

    if (this->mLoadWaitFlag) {
        pauseStatus = true;
    }

    if (pauseStatus !=
        this->mPauseStatus) {
        for (int i = 0;
             i < this->mTrackCount;
             i++) {
            if (this
                ->mTracks[i].activeFlag &&
                this
                    ->mTracks[i].voice != NULL) {
                this
                    ->mTracks[i].voice->Pause(pauseStatus);
            }
        }

        this->mPauseStatus =
            pauseStatus;
    }
}

int StrmPlayer::CalcLoadingBufferBlockCount() const {
    int restBlocks = (mLastBlockIndex - mLoadingDataBlockIndex) + 1;
    int loopBlocks = (mLastBlockIndex - mLoopStartBlockIndex) + 1;

    if ((mBufferBlockCountBase + 1 - restBlocks) % loopBlocks == 0) {
        return mBufferBlockCountBase + 1;
    }

    return mBufferBlockCountBase;
}

bool StrmPlayer::CalcStartOffset(s32* pBlockIndex, u32* pBlockOffset,
                                 s32* pLoopCount) {
    StrmPlayer* self = this;

    if (self->mStrmInfo.blockSamples == 0) {
        return false;
    }

    int startSample;
    if (self->mStartOffsetType == START_OFFSET_TYPE_SAMPLE) {
        startSample = self->mStartOffset;
    } else if (self->mStartOffsetType == START_OFFSET_TYPE_MILLISEC) {
        startSample = (self->mStartOffset *
                       static_cast<s64>(self->mStrmInfo.sampleRate)) /
                      1000;
    }

    *pLoopCount = 0;

    // Loop-end comparison is unsigned (cmplw in retail).
    if (static_cast<u32>(startSample) >= self->mStrmInfo.loopEnd) {
        if (self->mStrmInfo.loopFlag) {
            s32 loopStart = self->mStrmInfo.loopStart;
            s32 loopEnd = self->mStrmInfo.loopEnd;
            s32 loopLength = loopEnd - loopStart;

            s32 startOffset2 = startSample - loopEnd;
            s32 startLoop = startOffset2 / loopLength;
            *pLoopCount = startLoop + 1;

            startSample = loopStart + (startOffset2 - (startLoop * loopLength));
        } else {
            return false;
        }
    }

    *pBlockIndex = startSample / static_cast<s32>(self->mStrmInfo.blockSamples);

    // Block offset remainder is computed unsigned (divwu in retail).
    *pBlockOffset = static_cast<u32>(startSample) %
                    static_cast<u32>(self->mStrmInfo.blockSamples);

    return true;
}

void StrmPlayer::VoiceCallbackFunc(Voice* pDropVoice,
                                   Voice::VoiceCallbackStatus status,
                                   void* pCallbackArg) {
    // The voice manager passes the owning StrmTrack (not the player) as the
    // callback argument; dropping the voice clears track->voice (+0x4).
    StrmPlayer::StrmTrack* pTrack = static_cast<StrmPlayer::StrmTrack*>(pCallbackArg);
    ut::AutoInterruptLock lock;

    switch (status) {
    case Voice::CALLBACK_STATUS_FINISH_WAVE:
    case Voice::CALLBACK_STATUS_CANCEL: {
        pDropVoice->Free();
        pTrack->voice = NULL;
        break;
    }

    case Voice::CALLBACK_STATUS_DROP_VOICE:
    case Voice::CALLBACK_STATUS_DROP_DSP: {
        pTrack->voice = NULL;
        break;
    }

    default: {
        return;
    }
    }
}

void StrmPlayer::SetAdpcmLoopContext(int channels, u16* pPredScale) {
    if (mStrmInfo.format != SAMPLE_FORMAT_DSP_ADPCM) {
        return;
    }

    for (int i = 0; i < channels && i < STRM_CHANNEL_MAX; i++) {
        mChannels[i].adpcmPredScale = pPredScale[i];
    }

    mValidAdpcmLoop = true;
}

// Sets the volume of every player track selected by the bit mask.
void StrmPlayer::SetTrackVolume(u32 trackFlags, f32 volume) {
    ut::AutoInterruptLock lock;

    for (int i = 0; i < mTrackCount && trackFlags != 0; i++) {
        if (trackFlags & 1) {
            mTracks[i].volume = volume;
        }

        trackFlags >>= 1;
    }
}

StrmPlayer::StrmTrack* StrmPlayer::GetPlayerTrack(int index) {
    if (index > 7) {
        return NULL;
    }

    // mTracks is at retail offset +0xB78; see layout-mirror note above.
    StrmPlayer* self = this;
    return reinterpret_cast<StrmTrack*>(&self->mTracks[index]);
}

StrmPlayer::StrmHeaderLoadTask::StrmHeaderLoadTask()
    : strmPlayer(NULL), fileStream(NULL), startOffset(0) {}

void StrmPlayer::StrmHeaderLoadTask::Execute() {
    if (!strmPlayer->LoadHeader(fileStream, startOffsetType, startOffset)) {
        // mTaskErrorFlag is at retail offset +0x124; see layout-mirror note.
        strmPlayer->mTaskErrorFlag =
            true;
    }
}

void StrmPlayer::StrmHeaderLoadTask::Cancel() {}

void StrmPlayer::StrmHeaderLoadTask::OnCancel() {
    // mTaskCancelFlag is at retail offset +0x125; see layout-mirror note.
    strmPlayer->mTaskCancelFlag =
        true;

    if (fileStream != NULL && fileStream->CanCancel()) {
        if (fileStream->CanAsync()) {
            fileStream->CancelAsync(NULL, NULL);
        } else {
            fileStream->Cancel();
        }
    }
}

StrmPlayer::StrmDataLoadTask::StrmDataLoadTask()
    : strmPlayer(NULL),
      fileStream(NULL),
      size(0),
      offset(0),
      blockSize(0),
      bufferBlockIndex(-1),
      needUpdateAdpcmLoop(false) {}

void StrmPlayer::StrmDataLoadTask::Execute() {
    if (!strmPlayer->LoadStreamData(fileStream, offset, size, blockSize,
                                    bufferBlockIndex, needUpdateAdpcmLoop)) {
        // mTaskErrorFlag is at retail offset +0x124; see layout-mirror note.
        strmPlayer->mTaskErrorFlag =
            true;
    }

    ut::AutoInterruptLock lock;

    // List at +0x194 / pool at +0x1A0 are retail offsets; see layout-mirror
    // note. The pool Free inlines the deleting-dtor call plus FreeImpl, and
    // each statement re-reads strmPlayer so retail reloads the player pointer
    // from the task after the Erase call.
    strmPlayer
        ->mStrmDataLoadTaskList.Erase(this);
    strmPlayer
        ->mStrmDataLoadTaskPool.Free(this);

    // Decrement the pending load-task count at player +0x168 while the
    // interrupt lock is still held.
    strmPlayer->mCurBlockIndex--;
}

void StrmPlayer::StrmDataLoadTask::Cancel() {
    ut::AutoInterruptLock lock;

    // List at +0x194 / pool at +0x1A0 are retail offsets; see layout-mirror
    // note. Two separate strmPlayer reads so the member is reloaded after the
    // Erase call, matching retail.
    strmPlayer
        ->mStrmDataLoadTaskList.Erase(this);
    strmPlayer
        ->mStrmDataLoadTaskPool.Free(this);
}

void StrmPlayer::StrmDataLoadTask::OnCancel() {
    // mTaskCancelFlag is at retail offset +0x125; see layout-mirror note.
    strmPlayer->mTaskCancelFlag =
        true;

    if (fileStream != NULL && fileStream->CanCancel()) {
        if (fileStream->CanAsync()) {
            fileStream->CancelAsync(NULL, NULL);
        } else {
            fileStream->Cancel();
        }
    }
}

} // namespace detail
} // namespace snd
} // namespace nw4r

unsigned char absorb_pad_snd_StrmPlayer_sbss_4[4];
