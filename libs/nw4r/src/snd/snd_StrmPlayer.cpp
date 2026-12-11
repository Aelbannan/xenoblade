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

    SoundThread::AutoLock lock;

    if (mSetupFlag) {
        // Tear down any active playback first (Shutdown inlines the virtual
        // Stop plus the task-pool release under its own AutoLock).
        Shutdown();
    }

    InitParam();

    mChannelCount = channels > 16 ? 16 : channels;

    // Enable one player-track slot per set bit in the mask (max 8 slots).
    int count = 0;
    u32 mask = trackMask;
    while (mask != 0) {
        if (mask & 1) {
            if (count >= 8) {
                break;
            }
            mTracks[count].activeFlag = true;
        }

        mask >>= 1;
        count++;
    }

    int trackCount = count > 8 ? 8 : count;
    mTrackCount = trackCount;

    if (trackCount == 0) {
        return 2;
    }

    mVoiceOutCount = voices;
    mBufferPool = pBufferPool;

    u32 level = OSDisableInterrupts();

    if (mChannelCount > 0) {
        // Allocate one buffer per channel; on failure release every buffer
        // allocated so far and report error code 1.
        int ok;
        int i = 0;
        for (; i < mChannelCount; i++) {
            void* pBuffer = mBufferPool->Alloc();
            if (pBuffer == NULL) {
                for (int j = 0; j < i; j++) {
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
            return 1;
        }

        mBufferAllocFlag = true;
    }

    OSRestoreInterrupts(level);

    mSetupFlag = true;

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


    mFileStream = pFileStream;
    mStartOffsetType = offsetType;
    mStartOffset = offset;

    // Reset the task state flags and mark the player active.
    mTaskErrorFlag = false;
    mTaskCancelFlag = false;
    mLoadingDelayFlag = false;
    mActiveFlag = true;

    // Registering derives the SoundThread::PlayerCallback subobject pointer
    // from this (MWCC emits the multiple-inheritance adjust + null check).
    SoundThread::GetInstance().RegisterPlayerCallback(this);

    StrmPlayer::StrmHeaderLoadTask* pTask = &mStrmHeaderLoadTask;
    pTask->strmPlayer = this;
    pTask->fileStream = mFileStream;
    pTask->startOffsetType = mStartOffsetType;
    pTask->startOffset = mStartOffset;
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
                pChannel = GetTrackChannel(*pTrack, ch);

                if (pChannel != NULL) {
                    ChannelParam& rParam = waveInfo.channelParam[ch];
                    rParam.dataAddr = pChannel->bufferAddress;
                    rParam.adpcmParam = pChannel->adpcmParam;
                    rParam.adpcmLoopParam = pChannel->adpcmLoopParam;
                    // Only the first byte of the buffer holds the ADPCM
                    // pred/scale; store it in the pred_scale slot.
                    rParam.adpcmParam.pred_scale =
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

    // Free-loop walking track pointer, declared early: MWCC colors the
    // callee-saved locals in creation order.
    StrmPlayer::StrmTrack* pTrack;

    {
        SoundThread::AutoLock lock;

        // Stop the voice on every player-track slot (fixed bound of 8, not
        // mTrackCount).
        for (int i = 0; i < 8; i++) {
            if (mTracks[i].activeFlag &&
                mTracks[i].voice != NULL) {
                mTracks[i].voice->Stop();
            }
        }

        if (mActiveFlag) {
            SoundThread::GetInstance().UnregisterPlayerCallback(this);
        }
    }

    TaskManager::GetInstance().CancelTask(
        reinterpret_cast<Task*>(&mStrmHeaderLoadTask));

    // Cancel every queued stream-data load task (interrupt-protected walk
    // from the back of the pending list).
    {
        ut::AutoInterruptLock lock;

        while (!mStrmDataLoadTaskList.IsEmpty()) {
            Task* pTask = &mStrmDataLoadTaskList.GetBack();
            TaskManager::GetInstance().CancelTask(pTask);
        }
    }

    // Release every allocated channel buffer.
    for (int i = 0; i < mChannelCount; i++) {
        if (mChannels[i].bufferAddress != NULL) {
            mBufferPool->Free(mChannels[i].bufferAddress);
            mChannels[i].bufferAddress = NULL;
        }
    }

    // Free every player-track voice.
    {
        ut::AutoInterruptLock lock;

        pTrack = mTracks;
        for (int i = 0; i < mTrackCount; i++) {
            if (pTrack->activeFlag && pTrack->voice != NULL) {
                pTrack->voice->Free();
                pTrack->voice = NULL;
            }
            pTrack++;
        }
    }

    {
        SoundThread::AutoLock lock;

        if (mFileStream != NULL) {
            mFileStream->Close();
            mFileStream = NULL;
        }
    }

    mStartedFlag = false;
    mPreparedFlag = false;
    mActiveFlag = false;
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
        StrmTrack& rTrack = mTracks[i];
        if (!loader.ReadStrmTrackInfo(&rTrack.info, i)) {
            return false;
        }
    }

    if (mStrmInfo.format == SAMPLE_FORMAT_DSP_ADPCM) {
        for (int i = 0; i < mChannelCount; i++) {
            StrmChannel& rChannel = mChannels[i];
            if (!loader.ReadAdpcmInfo(&rChannel.adpcmParam,
                                      &rChannel.adpcmLoopParam, i)) {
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

    // Retail uses a scope interrupt lock; the lock's scalarized mOldState
    // member occupies the last callee-saved slot.
    nw4r::ut::AutoInterruptLock lock;

    for (int i = 0; i < mTrackCount; i++) {
        nw4r::snd::detail::StrmPlayer::StrmTrack* pTrack =
            &mTracks[i];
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
                        &mTracks[j];
                    if (pFreeTrack->voice != NULL) {
                        pFreeTrack->voice->Free();
                        pFreeTrack->voice = NULL;
                    }
                }

                return false;
            }

            pTrack->voice = pVoice;
            pVoice->SetVoiceOutParamPitchDisableFlag(true);
        }
    }

    return true;
}

void StrmPlayer::Update() {

    if (!mActiveFlag) {
        return;
    }

    if (mTaskErrorFlag && !mTaskCancelFlag) {
        Stop();
        return;
    }

    // A dropped voice (track active with no voice) stops the whole player.
    // When the stream is not started the scan is skipped but processing
    // continues below (no early return).
    if (mStartedFlag) {
        StrmPlayer::StrmTrack* pTrack = mTracks;
        for (int i = 0; i < mTrackCount; i++) {
            if (pTrack->activeFlag && pTrack->voice == NULL) {
                Stop();
                return;
            }
            pTrack++;
        }
    }

    if (mLoadWaitFlag && mStrmDataLoadTaskList.IsEmpty()) {
        if (!CheckDiskDriveError()) {
            mLoadWaitFlag = false;
            UpdatePauseStatus();
        }
    }

    if (mLoadingDelayFlag) {
        mLoadingDelayFlag = false;
    }

    for (int i = 0; i < mTrackCount; i++) {
        UpdateVoiceParams(&mTracks[i]);
    }
}

void StrmPlayer::UpdateVoiceParams(StrmTrack* pTrack) {
    if (!pTrack->activeFlag) {
        return;
    }


    // Per-track mix, the nw4r detail idiom: seed accumulators from 1.0f/0.0f
    // and fold in each component. The u8 (file volume byte) and s32
    // (pan - 63/64) -> f32 conversions are MWCC-native 2^52-magic sequences
    // that pool into this unit's .sdata2, matching the retail pool exactly.
    f32 volume = 1.0f;
    volume *= GetVolume();
    volume *= pTrack->info.volume / 127.0f;
    volume *= pTrack->volume;

    f32 pitch = 1.0f;
    pitch *= GetPitch();

    f32 pan = 0.0f;
    pan += GetPan();
    // Pan bytes 0/1 select the hard-left path (retail keeps it as the
    // fall-through branch of the inverted test).
    if (pTrack->info.pan <= 1) {
        pan += (pTrack->info.pan - 63) / 63.0f;
    } else {
        pan += (pTrack->info.pan - 64) / 63.0f;
    }
    pan += pTrack->pan;

    f32 surroundPan = 0.0f;
    surroundPan += GetSurroundPan();

    f32 lpfFreq = 1.0f;
    lpfFreq += GetLpfFreq();

    f32 biquadValue = GetBiquadFilterValue();
    u8 remoteFilter = GetRemoteFilter();
    u8 biquadType = GetBiquadFilterType();

    f32 mainSend = 0.0f;
    mainSend += GetMainSend();

    f32 fxSend[nw4r::snd::AUX_BUS_NUM];
    for (int i = 0; i < nw4r::snd::AUX_BUS_NUM; i++) {
        fxSend[i] = 0.0f;
        fxSend[i] += GetFxSend(static_cast<nw4r::snd::AuxBus>(i));
    }

    f32 remoteOutVolume[WPAD_MAX_CONTROLLERS];
    f32 remoteSend[WPAD_MAX_CONTROLLERS];
    f32 remoteFxSend[WPAD_MAX_CONTROLLERS];
    for (int i = 0; i < WPAD_MAX_CONTROLLERS; i++) {
        remoteOutVolume[i] = GetRemoteOutVolume(i);

        remoteSend[i] = 0.0f;
        remoteSend[i] += GetRemoteSend(i);

        remoteFxSend[i] = 0.0f;
        remoteFxSend[i] += GetRemoteFxSend(i);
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
        pVoice->SetOutputLine(GetOutputLine());
        pVoice->SetMainOutVolume(GetMainOutVolume());
        pVoice->SetMainSend(mainSend);

        for (int i = 0; i < nw4r::snd::AUX_BUS_NUM; i++) {
            pVoice->SetFxSend(static_cast<nw4r::snd::AuxBus>(i), fxSend[i]);
        }

        for (int i = 0; i < WPAD_MAX_CONTROLLERS; i++) {
            pVoice->SetRemoteOutVolume(i, remoteOutVolume[i]);
            pVoice->SetRemoteSend(i, remoteSend[i]);
            pVoice->SetRemoteFxSend(i, remoteFxSend[i]);
        }

        for (int i = 0; i < mVoiceOutCount; i++) {
            pVoice->SetVoiceOutParam(i, GetVoiceOutParam(i));
        }
    }
    OSRestoreInterrupts(level);
}

bool StrmPlayer::CheckDiskDriveError() const {
    ut::DvdFileStream* pDvdStream =
        ut::DynamicCast<ut::DvdFileStream*>(mFileStream);

    if (pDvdStream == NULL) {
        return false;
    }

    s32 status = DVDGetDriveStatus();
    if (status == DVD_STATE_IDLE || status == DVD_STATE_BUSY) {
        return false;
    }

    return true;
}

StrmChannel* StrmPlayer::GetTrackChannel(const StrmTrack& rTrack,
                                                     int channelIndex) {
    if (channelIndex >= STRM_CHANNEL_NUM_PER_TRACK) {
        return NULL;
    }

    int index = rTrack.info.channelIndex[channelIndex];
    if (index >= STRM_CHANNEL_MAX) {
        return NULL;
    }

    return &mChannels[index];
}

void StrmPlayer::UpdateBuffer() {

    if (!mStartedFlag) {
        return;
    }

    if (!mTracks[0].activeFlag) {
        return;
    }

    Voice* pTrackVoice = mTracks[0].voice;
    if (pTrackVoice == NULL) {
        return;
    }

    if (CheckDiskDriveError()) {
        mLoadWaitFlag = true;
        UpdatePauseStatus();
    }

    if (!mPlayFinishFlag && !mNoRealtimeLoadFlag &&
        !mLoadWaitFlag) {
        // s32 local: retail compares the loop bound with a signed cmp.
        s32 block =
            pTrackVoice->GetCurrentPlayingSample() /
            mStrmInfo.blockSamples;

        // While (not do-while): retail jumps to the loop test first.
        while (mPlayingBufferBlockIndex != block) {
            if (!mLoadWaitFlag &&
                !mStrmDataLoadTaskList.IsEmpty() &&
                mCurBlockIndex >=
                    mBufferBlockCountBase - 2) {
                mLoadingDelayFlag = true;
                mLoadWaitFlag = true;
                UpdatePauseStatus();
                break;
            }

            UpdatePlayingBlockIndex();
            UpdateLoadingBlockIndex();
        }
    }
}

void StrmPlayer::UpdateLoopAddress(u32 startSample, u32 endSample) {
    ut::AutoInterruptLock lock;

    for (int i = 0; i < mTrackCount; i++) {
        StrmTrack* pTrack = &mTracks[i];
        if (!pTrack->activeFlag) {
            continue;
        }

        Voice* pVoice = pTrack->voice;
        if (pVoice == NULL) {
            continue;
        }

        for (int j = 0; j < pTrack->info.channelCount; j++) {
            StrmChannel* pChannel = GetTrackChannel(mTracks[i], j);
            pVoice->SetLoopStart(j, pChannel->bufferAddress, startSample);
            pVoice->SetLoopEnd(j, pChannel->bufferAddress, endSample);
        }

        pVoice->SetLoopFlag(true);
    }
}

void StrmPlayer::UpdatePlayingBlockIndex() {

    mPlayingDataBlockIndex++;

    // Wrapped past the last data block: loop back to the loop-start block
    // (loop counter saturates at INT_MAX) and refresh the voice loop address.
    if (mPlayingDataBlockIndex > mLastBlockIndex &&
        mStrmInfo.loopFlag) {
        mPlayingDataBlockIndex = mLoopStartBlockIndex;

        if (mLoopCounter < INT_MAX) {
            mLoopCounter++;
        }

        UpdateLoopAddress(0, mPlayingBufferBlockCount *
                                 mStrmInfo.blockSamples);
    }

    mPlayingBufferBlockIndex++;

    if (mPlayingBufferBlockIndex >= mPlayingBufferBlockCount) {
        s32 loadingCount = mLoadingBufferBlockCount;
        mPlayingBufferBlockIndex = 0;
        mPlayingBufferBlockCount = loadingCount;

        UpdateLoopAddress(0, loadingCount * mStrmInfo.blockSamples);
    }

    // One block before the buffer end: refresh the ADPCM loop context of
    // every streaming ADPCM voice, then clear the pending-update flags.
    if (mPlayingBufferBlockIndex == mPlayingBufferBlockCount - 1)
    {
        // One block before the buffer end: refresh the ADPCM loop context of
        // every streaming ADPCM voice.
        if (!mSkipUpdateAdpcmLoop && mValidAdpcmLoop) {
            // Walking track pointer; declaration order drives MWCC's
            // callee-saved coloring.
            StrmPlayer::StrmTrack* pTrack = mTracks;
            for (int i = 0; i < mTrackCount; pTrack++, i++) {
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
                pChannel = GetTrackChannel(*pTrack, j);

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

        mValidAdpcmLoop = false;
        mSkipUpdateAdpcmLoop = false;
    }

    if (mPlayingDataBlockIndex == mLastBlockIndex - 1) {
        UpdateDataLoopAddress(mPlayingBufferBlockIndex + 1);
    }
}

void StrmPlayer::UpdateDataLoopAddress(s32 endBlock) {
    if (mStrmInfo.loopFlag) {
        s32 startBlock = endBlock + 1;
        if (startBlock >= mPlayingBufferBlockCount) {
            startBlock -= mPlayingBufferBlockCount;
        }

        ut::AutoInterruptLock lock;

        UpdateLoopAddress(startBlock * mStrmInfo.blockSamples,
                          mStrmInfo.lastBlockSamples +
                              endBlock * mStrmInfo.blockSamples);

        if (mStrmInfo.format == SAMPLE_FORMAT_DSP_ADPCM) {
            for (int i = 0; i < mTrackCount; i++) {
                StrmTrack* pTrack = &mTracks[i];
                if (!pTrack->activeFlag) {
                    continue;
                }

                Voice* pVoice = pTrack->voice;
                if (pVoice == NULL) {
                    continue;
                }

                if (pVoice->GetFormat() == SAMPLE_FORMAT_DSP_ADPCM) {
                    pVoice->SetVoiceType(AxVoice::VOICE_TYPE_NORMAL);

                    for (int j = 0; j < pTrack->info.channelCount; j++) {
                        StrmChannel* pChannel = GetTrackChannel(*pTrack, j);
                        pVoice->SetAdpcmLoop(j, &pChannel->adpcmLoopParam);
                    }
                }
            }

            if (endBlock == mPlayingBufferBlockCount - 1) {
                mSkipUpdateAdpcmLoop = true;
            }
        }
    } else {
        SetLoopEndToZeroBuffer(endBlock);
    }
}

void StrmPlayer::SetLoopEndToZeroBuffer(int endBlock) {
    // Hoisted mirror pointer + walking track pointer; declaration order drives
    // MWCC's callee-saved coloring.

    u32 level = OSDisableInterrupts();

    StrmPlayer::StrmTrack* pTrack = mTracks;
    for (int i = 0; i < mTrackCount; pTrack++, i++) {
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
            pChannel = GetTrackChannel(*pTrack, j);

            pVoice->StopAtPoint(
                j, pChannel->bufferAddress,
                mStrmInfo.lastBlockSamples +
                    endBlock * mStrmInfo.blockSamples);
        }
    }

    OSRestoreInterrupts(level);

    mPlayFinishFlag = true;
}

void StrmPlayer::UpdateLoadingBlockIndex() {

    mCurBlockIndex++;

    if (mLoadFinishFlag) {
        return;
    }

    // The last data block loads the padded final block size.
    s32 blockSize;
    if (mLoadingDataBlockIndex <
        static_cast<s32>(mStrmInfo.numBlocks) - 1) {
        blockSize = mStrmInfo.blockSize;
    } else {
        blockSize = mStrmInfo.lastBlockPaddedSize;
    }

    // The per-block stream stride always uses the raw block size.
    u32 stride = mStrmInfo.blockHeaderOffset +
                 mStrmInfo.blockSize * mStrmInfo.numChannels;
    u32 size = mStrmInfo.blockHeaderOffset +
               blockSize * mChannelCount;
    s32 offset =
        mStrmInfo.dataOffset + mLoadingDataBlockIndex * stride;

    bool needUpdateAdpcmLoop = false;
    if (mLoadingBufferBlockIndex == 0 &&
        mStrmInfo.format == 3) {
        needUpdateAdpcmLoop = true;
    }

    StrmDataLoadTask* pTask = mStrmDataLoadTaskPool.Alloc();

    pTask->strmPlayer = this;
    pTask->fileStream = mFileStream;
    pTask->size = size;
    pTask->offset = offset;
    pTask->blockSize = blockSize;
    pTask->bufferBlockIndex = mLoadingBufferBlockIndex;
    pTask->needUpdateAdpcmLoop = needUpdateAdpcmLoop;

    u32 level = OSDisableInterrupts();

    mStrmDataLoadTaskList.PushBack(pTask);

    TaskManager::TaskPriority priority =
        mStartedFlag ? TaskManager::PRIORITY_HIGH
                           : TaskManager::PRIORITY_MIDDLE;

    TaskManager::GetInstance().AppendTask(pTask, priority);

    mLoadingDataBlockIndex++;

    if (mLoadingDataBlockIndex > mLastBlockIndex) {
        if (mStrmInfo.loopFlag) {
            mLoadingDataBlockIndex = mLoopStartBlockIndex;
        } else {
            mLoadFinishFlag = true;
            OSRestoreInterrupts(level);
            return;
        }
    }

    mLoadingBufferBlockIndex++;

    if (mLoadingBufferBlockIndex >= mLoadingBufferBlockCount) {
        mLoadingBufferBlockIndex = 0;
        mLoadingBufferBlockCount = CalcLoadingBufferBlockCount();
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

    if (mStrmInfo.blockSamples == 0) {
        return false;
    }

    int startSample;
    if (mStartOffsetType == START_OFFSET_TYPE_SAMPLE) {
        startSample = mStartOffset;
    } else if (mStartOffsetType == START_OFFSET_TYPE_MILLISEC) {
        startSample = (mStartOffset *
                       static_cast<s64>(mStrmInfo.sampleRate)) /
                      1000;
    }

    *pLoopCount = 0;

    // Loop-end comparison is unsigned (cmplw in retail).
    if (static_cast<u32>(startSample) >= mStrmInfo.loopEnd) {
        if (mStrmInfo.loopFlag) {
            s32 loopStart = mStrmInfo.loopStart;
            s32 loopEnd = mStrmInfo.loopEnd;
            s32 loopLength = loopEnd - loopStart;

            s32 startOffset2 = startSample - loopEnd;
            s32 startLoop = startOffset2 / loopLength;
            *pLoopCount = startLoop + 1;

            startSample = loopStart + (startOffset2 - (startLoop * loopLength));
        } else {
            return false;
        }
    }

    *pBlockIndex = startSample / static_cast<s32>(mStrmInfo.blockSamples);

    // Block offset remainder is computed unsigned (divwu in retail).
    *pBlockOffset = static_cast<u32>(startSample) %
                    static_cast<u32>(mStrmInfo.blockSamples);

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
    return reinterpret_cast<StrmTrack*>(&mTracks[index]);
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
