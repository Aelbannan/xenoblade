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
        Shutdown();
    }

    InitParam();
    mChannelCount = ut::Min(channels, STRM_CHANNEL_MAX);

    u32 bitMask = trackMask;

    int trackIndex;
    for (trackIndex = 0; bitMask; bitMask >>= 1, trackIndex++) {
        if (!(bitMask & 1)) {
            continue;
        }

        if (trackIndex >= STRM_TRACK_MAX) {
            break;
        }

        mTracks[trackIndex].activeFlag = true;
    }

    mTrackCount = ut::Min(trackIndex, STRM_TRACK_MAX);
    if (mTrackCount == 0) {
        return 2;
    }

    mVoiceOutCount = voices;
    mBufferPool = pBufferPool;

    {
        ut::AutoInterruptLock lockIntr;

        if (mChannelCount > 0) {
            if (!AllocStrmBuffers()) {
                return 1;
            }
            mBufferAllocFlag = true;
        }
    }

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
        if (!AllocVoices(mVoiceOutCount)) {
            FreeStrmBuffers();
            return false;
        }

        s32 blockIndex = 0;
        u32 blockOffset = 0;
        s32 loopCount = 0;

        if (!CalcStartOffset(&blockIndex, &blockOffset, &loopCount)) {
            return false;
        }

        mLoopCounter += loopCount;

        u32 sampleBufferLen = mDataBlockSize * mPlayingBufferBlockCount;
        u32 sampleCount = GetSampleByByte(
            sampleBufferLen, mStrmInfo.sampleFormat);

        for (int i = 0; i < mTrackCount; i++) {
            StrmTrack& rTrack = mTracks[i];
            if (!rTrack.activeFlag) {
                continue;
            }

            WaveInfo waveData;

            waveData.sampleFormat = mStrmInfo.sampleFormat;
            waveData.loopFlag = true;
            waveData.numChannels = rTrack.info.channelCount;
            waveData.sampleRate = mStrmInfo.sampleRate;
            waveData.loopStart = 0;
            waveData.loopEnd = sampleCount;

            for (int j = 0; j < rTrack.info.channelCount; j++) {
                StrmChannel* pChannel = GetTrackChannel(rTrack, j);
                if (pChannel == NULL) {
                    continue;
                }

                ChannelParam& rParam = waveData.channelParam[j];

                rParam.dataAddr = pChannel->bufferAddress;
                rParam.adpcmParam = pChannel->adpcmParam;
                rParam.adpcmLoopParam = pChannel->adpcmLoopParam;
                rParam.adpcmParam.pred_scale =
                    *static_cast<u8*>(pChannel->bufferAddress);
            }

            {
                ut::AutoInterruptLock lock;

                if (rTrack.voice != NULL) {
                    rTrack.voice->Setup(waveData, blockOffset);
                    rTrack.voice->SetVoiceType(AxVoice::VOICE_TYPE_STREAM);
                    rTrack.voice->Start();
                }
            }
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

u32 StrmPlayer::GetSampleByByte(u32 byte, SampleFormat format) {
    u32 samples = 0;

    switch (format) {
    case SAMPLE_FORMAT_DSP_ADPCM: {
        samples = (byte >> 3) * 14;

        if (u32 frac = byte & 0x07) {
            samples += (frac - 1) * 2;
        }
    } break;

    case SAMPLE_FORMAT_PCM_S8:
        samples = byte;
        break;

    case SAMPLE_FORMAT_PCM_S16:
        samples = byte / 2;
        break;

    default:
        break;
    }

    return samples;
}

void StrmPlayer::Stop() {
    {
        SoundThread::AutoLock lock;

        for (int i = 0; i < STRM_TRACK_MAX; i++) {
            if (mTracks[i].activeFlag) {
                if (Voice* pVoice = mTracks[i].voice) {
                    pVoice->Stop();
                }
            }
        }

        if (mActiveFlag) {
            SoundThread::GetInstance().UnregisterPlayerCallback(this);
        }
    }

    TaskManager::GetInstance().CancelTask(
        reinterpret_cast<Task*>(&mStrmHeaderLoadTask));

    {
        ut::AutoInterruptLock lock;

        while (!mStrmDataLoadTaskList.IsEmpty()) {
            StrmDataLoadTask* pTask = &mStrmDataLoadTaskList.GetBack();
            TaskManager::GetInstance().CancelTask(pTask);
        }
    }

    FreeStrmBuffers();
    FreeVoices();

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

f32 StrmPlayerConstPool(u8 volume, s32 pan) {
    f32 zero = 0.0f;
    f32 signedPan = (f32)pan;
    f32 unsignedVol = (f32)volume;
    return zero + signedPan + unsignedVol;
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
        mTracks[i].volume = 1.0f;
        mTracks[i].pan = 0.0f;
        mTracks[i].voice = NULL;
    }

    for (int i = 0; i < STRM_CHANNEL_MAX; i++) {
        mChannels[i].bufferAddress = NULL;
    }
}

#pragma opt_strength_reduction off
#pragma opt_propagation off
#pragma opt_common_subs off
#pragma opt_loop_invariants off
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

    if (IsAdpcm()) {
        for (int i = 0; i < mChannelCount; i++) {
            StrmChannel& rChannel = mChannels[i];
            if (!loader.ReadAdpcmInfo(&rChannel.adpcmParam,
                                      &rChannel.adpcmLoopParam, i)) {
                return false;
            }
        }

        if (offset != 0) {
            s32 sample = offset;
            if (offsetType == START_OFFSET_TYPE_SAMPLE) {
                sample = offset;
            } else if (offsetType == START_OFFSET_TYPE_MILLISEC) {
                sample = offset * mStrmInfo.sampleRate / 1000;
            }

            s32 block = sample / static_cast<s32>(mStrmInfo.blockSamples);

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
    if (ut::DvdFileStream* pDvdStream =
            ut::DynamicCast<ut::DvdFileStream*>(pFileStream)) {
        pDvdStream->SetPriority(DVD_PRIO_HIGH);
    }

    ut::AutoMutexLock lock(sLoadBufferMutex);

    DCInvalidateRange(sLoadBuffer, LOAD_BUFFER_SIZE);

    int loadOffset = offset + mStrmInfo.blockHeaderOffset;
    u16 adpcmPredScale[STRM_CHANNEL_MAX];

    int currentChannel = 0;
    while (currentChannel < mChannelCount) {
        int loadChannelCount = CHANNEL_MAX;

        if (currentChannel + loadChannelCount > mChannelCount) {
            loadChannelCount = mChannelCount - currentChannel;
        }

        u32 loadSize = blockSize * loadChannelCount;

        pFileStream->Seek(loadOffset, ut::FileStream::SEEK_ORIGIN_BEG);

        s32 resultSize = pFileStream->Read(sLoadBuffer, loadSize);
        if (resultSize != loadSize) {
            return false;
        }

        for (int i = 0; i < loadChannelCount; i++) {
            if (needUpdateAdpcmLoop) {
                adpcmPredScale[currentChannel] = sLoadBuffer[blockSize * i];
            }

            u32 len = blockSize;
            void* pSource = ut::AddOffsetToPtr(sLoadBuffer, blockSize * i);
            void* pDest =
                ut::AddOffsetToPtr(mChannels[currentChannel].bufferAddress,
                                   mDataBlockSize * blockIndex);

            std::memcpy(pDest, pSource, len);
            DCFlushRange(pDest, len);

            currentChannel++;
        }

        loadOffset += loadSize;
    }

    if (needUpdateAdpcmLoop) {
        SetAdpcmLoopContext(mChannelCount, adpcmPredScale);
    }

    if (!mPreparedFlag) {
        mPrepareCounter--;

        if (mPrepareCounter == 0) {
            mPreparedFlag = true;
        }
    }

    return true;
}
#pragma opt_loop_invariants reset
#pragma opt_common_subs reset
#pragma opt_propagation reset
#pragma opt_strength_reduction reset

// Reads the already-populated mStrmInfo and allocates the channel buffers
// from the pool.
bool StrmPlayer::SetupPlayer() {
    u32 strmBufferSize = mBufferPool->GetBlockSize();

    s32 blockIndex = 0;
    u32 blockOffset = 0;
    s32 loopCount = 0;
    if (!CalcStartOffset(&blockIndex, &blockOffset, &loopCount)) {
        return false;
    }

    mLoopStartBlockIndex = mStrmInfo.loopStart / mStrmInfo.blockSamples;
    mLastBlockIndex = mStrmInfo.numBlocks - 1;

    mDataBlockSize = mStrmInfo.blockSize;
    if (mDataBlockSize > DATA_BLOCK_SIZE_MAX) {
        return false;
    }

    mBufferBlockCount = strmBufferSize / mDataBlockSize;
    if (mBufferBlockCount < DATA_BLOCK_COUNT_MIN) {
        return false;
    }

    if (mBufferBlockCount > DATA_BLOCK_COUNT_MAX) {
        mBufferBlockCount = DATA_BLOCK_COUNT_MAX;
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
        mLoadingBufferBlockCount = CalcLoadingBufferBlockCount();
    }

    mPlayingBufferBlockCount = mLoadingBufferBlockCount;

    ut::AutoInterruptLock lock;

    if (!mBufferAllocFlag) {
        if (!AllocStrmBuffers()) {
            return false;
        }

        mBufferAllocFlag = true;
    }

    return true;
}

bool StrmPlayer::AllocStrmBuffers() {
    for (int i = 0; i < mChannelCount; i++) {
        void* pBuffer = mBufferPool->Alloc();

        if (pBuffer == NULL) {
            for (int j = 0; j < i; j++) {
                mBufferPool->Free(mChannels[j].bufferAddress);
                mChannels[j].bufferAddress = NULL;
            }

            return false;
        }

        mChannels[i].bufferAddress = pBuffer;
    }

    return true;
}

void StrmPlayer::FreeStrmBuffers() {
    for (int i = 0; i < mChannelCount; i++) {
        if (mChannels[i].bufferAddress == NULL) {
            continue;
        }

        mBufferPool->Free(mChannels[i].bufferAddress);
        mChannels[i].bufferAddress = NULL;
    }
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

void StrmPlayer::FreeVoices() {
    ut::AutoInterruptLock lock;

    for (int i = 0; i < mTrackCount; i++) {
        StrmTrack& rTrack = mTracks[i];
        if (!rTrack.activeFlag) {
            continue;
        }

        if (rTrack.voice != NULL) {
            rTrack.voice->Free();
            rTrack.voice = NULL;
        }
    }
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

    f32 volume = 1.0f;
    volume *= GetVolume();
    volume *= pTrack->info.volume / 127.0f;
    volume *= pTrack->volume;

    f32 pitchRatio = 1.0f;
    pitchRatio *= GetPitch();

    f32 pan = 0.0f;
    pan += GetPan();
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

    int biquadType = GetBiquadFilterType();
    f32 biquadValue = GetBiquadFilterValue();

    int remoteFilter = 0;
    remoteFilter += GetRemoteFilter();

    f32 mainSend = 0.0f;
    mainSend += GetMainSend();

    f32 fxSend[AUX_BUS_NUM];
    for (int i = 0; i < AUX_BUS_NUM; i++) {
        fxSend[i] = 0.0f;
        fxSend[i] += GetFxSend(static_cast<AuxBus>(i));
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

    ut::AutoInterruptLock lock;

    if (Voice* pVoice = pTrack->voice) {
        pVoice->SetVolume(volume);
        pVoice->SetPitch(pitchRatio);
        pVoice->SetPan(pan);
        pVoice->SetSurroundPan(surroundPan);
        pVoice->SetLpfFreq(lpfFreq);
        pVoice->SetBiquadFilter(biquadType, biquadValue);
        pVoice->SetRemoteFilter(remoteFilter);
        pVoice->SetOutputLine(GetOutputLine());
        pVoice->SetMainOutVolume(GetMainOutVolume());
        pVoice->SetMainSend(mainSend);

        for (int i = 0; i < AUX_BUS_NUM; i++) {
            AuxBus bus = static_cast<AuxBus>(i);
            pVoice->SetFxSend(bus, fxSend[i]);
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
    if (mPlayingDataBlockIndex > mLastBlockIndex) {
        if (mStrmInfo.loopFlag) {
            mPlayingDataBlockIndex = mLoopStartBlockIndex;

            if (mLoopCounter < LONG_MAX) {
                mLoopCounter++;
            }

            UpdateLoopAddress(0, mPlayingBufferBlockCount *
                                     mStrmInfo.blockSamples);
        }
    }

    mPlayingBufferBlockIndex++;
    if (mPlayingBufferBlockIndex >= mPlayingBufferBlockCount) {
        mPlayingBufferBlockIndex = 0;
        mPlayingBufferBlockCount = mLoadingBufferBlockCount;

        UpdateLoopAddress(0, mPlayingBufferBlockCount * mStrmInfo.blockSamples);
    }

    if (mPlayingBufferBlockIndex == mPlayingBufferBlockCount - 1) {
        if (!mSkipUpdateAdpcmLoop && mValidAdpcmLoop) {
            for (int i = 0; i < mTrackCount; i++) {
                StrmTrack& rTrack = mTracks[i];

                if (!rTrack.activeFlag) {
                    continue;
                }

                Voice* pVoice = rTrack.voice;
                if (pVoice == NULL) {
                    continue;
                }

                if (pVoice->GetFormat() == SAMPLE_FORMAT_DSP_ADPCM) {
                    ut::AutoInterruptLock lock;

                    for (int j = 0; j < rTrack.info.channelCount; j++) {
                        StrmChannel* pChannel = GetTrackChannel(rTrack, j);

                        AdpcmLoopParam loop;
                        loop.loop_pred_scale = pChannel->adpcmPredScale;
                        loop.loop_yn1 = 0;
                        loop.loop_yn2 = 0;

                        pVoice->SetAdpcmLoop(j, &loop);
                    }

                    pVoice->SetVoiceType(AxVoice::VOICE_TYPE_STREAM);
                }
            }
        }

        mValidAdpcmLoop = false;
        mSkipUpdateAdpcmLoop = false;
    }

    if (mPlayingDataBlockIndex == mLastBlockIndex - 1) {
        s32 endBufferBlockIndex = mPlayingBufferBlockIndex + 1;
        UpdateDataLoopAddress(endBufferBlockIndex);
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

        if (IsAdpcm()) {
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
    if (mLoadingBufferBlockIndex == 0 && IsAdpcm()) {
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
    if (!IsAdpcm()) {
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
