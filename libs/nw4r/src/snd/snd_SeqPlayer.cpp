#include <nw4r/snd.h>
#include <nw4r/ut.h>

namespace {

inline const u8* GetParserBaseAddr(nw4r::snd::detail::SeqTrack* pTrack) {
    return pTrack->GetParserTrackParam().baseAddr;
}

} // namespace

namespace nw4r {
namespace snd {
namespace detail {

volatile s16 SeqPlayer::mGlobalVariable[GLOBAL_VARIABLE_NUM];

// Unregisters the callbacks and closes every open track under the sound-thread
// mutex.
inline void SeqPlayer::FinishPlayer() {
    SoundThread::AutoLock lock;

    if (this->mStartedFlag) {
        SoundThread::GetInstance().UnregisterPlayerCallback(this);
        this->mStartedFlag = false;
    }

    if (this->mActiveFlag) {
        DisposeCallbackManager::GetInstance().UnregisterDisposeCallback(
            this);
        this->mActiveFlag = false;
    }

    for (int i = 0; i < TRACK_NUM; i++) {
        SoundThread::AutoLock trackLock;

        SeqTrack* pTrack = GetPlayerTrack(i);
        if (pTrack == NULL) {
            continue;
        }
        pTrack->Close();
        this->mSeqTrackAllocator->FreeTrack(mTracks[i]);
        mTracks[i] = NULL;
    }
}

// Resets the global variables.
void SeqPlayer::InitSeqPlayer() {
    for (int i = 0; i < GLOBAL_VARIABLE_NUM; i++) {
        mGlobalVariable[i] = DEFAULT_VARIABLE_VALUE;
    }
}

SeqPlayer::SeqPlayer() {
    mActiveFlag = false;
    mStartedFlag = false;
    mPauseFlag = false;
    mReleasePriorityFixFlag = false;

    mTempoRatio = 1.0f;
    mTickFraction = 0.0f;
    mSkipTickCounter = 0;
    mSkipTimeCounter = 0.0f;
    mPanRange = 1.0f;
    mTickCounter = 0;
    mVoiceOutCount = 0;

    mSeqUserprocCallback = NULL;
    mSeqUserprocCallbackArg = NULL;

    mParserParam.tempo = DEFAULT_TEMPO;
    mParserParam.timebase = DEFAULT_TIMEBASE;
    mParserParam.volume = 127;
    mParserParam.priority = DEFAULT_PRIORITY;
    mParserParam.callback = NULL;

    for (int i = 0; i < LOCAL_VARIABLE_NUM; i++) {
        mLocalVariable[i] = DEFAULT_VARIABLE_VALUE;
    }
    for (int i = 0; i < TRACK_NUM; i++) {
        mTracks[i] = NULL;
    }
}


SeqPlayer::~SeqPlayer() {
    {
        SoundThread::AutoLock lock;

        // FinishPlayer fully inlined here by -ipa (same as Stop).
        FinishPlayer();
    }

}

void SeqPlayer::InitParam(int voices, NoteOnCallback* pCallback) {
    BasicPlayer::InitParam();

    mStartedFlag = false;
    mPauseFlag = false;
    mTempoRatio = 1.0f;
    mSkipTickCounter = 0;
    mSkipTimeCounter = 0.0f;
    mPanRange = 1.0f;
    mTickCounter = 0;
    mVoiceOutCount = voices;

    mParserParam.tempo = DEFAULT_TEMPO;
    mParserParam.timebase = DEFAULT_TIMEBASE;
    mParserParam.volume = 127;
    mParserParam.priority = 64;
    mParserParam.callback = pCallback;

    mTickFraction = 0.0f;

    for (int i = 0; i < LOCAL_VARIABLE_NUM; i++) {
        mLocalVariable[i] = DEFAULT_VARIABLE_VALUE;
    }
    for (int i = 0; i < TRACK_NUM; i++) {
        mTracks[i] = NULL;
    }
}

SeqPlayer::SetupResult SeqPlayer::Setup(SeqTrackAllocator* pAllocator,
                                        u32 allocTrackFlags, int voices,
                                        NoteOnCallback* pCallback) {
    SoundThread::AutoLock lock;

    {
        SoundThread::AutoLock stopLock;

        FinishPlayer();
    }

    InitParam(voices, pCallback);

    {
        ut::AutoInterruptLock intLock;

        int count = 0;
        for (u32 trackFlags = allocTrackFlags; trackFlags != 0;
             trackFlags >>= 1) {
            if (trackFlags & 1) {
                count++;
            }
        }

        if (count > pAllocator->GetAllocatableTrackCount()) {
            return SETUP_ERR_CANNOT_ALLOCATE_TRACK;
        }

        u32 trackFlags = allocTrackFlags;
        for (int i = 0; trackFlags != 0; trackFlags >>= 1, i++) {
            if (trackFlags & 1) {
                SeqTrack* pTrack = pAllocator->AllocTrack(this);

                SoundThread::AutoLock trackLock;

                if (i > TRACK_NUM - 1) {
                    continue;
                }
                mTracks[i] = pTrack;
                pTrack->SetPlayerTrackNo(i);
            }
        }
    }

    DisposeCallbackManager::GetInstance().RegisterDisposeCallback(this);

    mSeqTrackAllocator = pAllocator;
    mActiveFlag = true;

    return SETUP_SUCCESS;
}

void SeqPlayer::SetSeqData(const void* pBase, s32 offset) {
    SoundThread::AutoLock lock;

    SeqTrack* pTrack = GetPlayerTrack(0);

    if (pBase != NULL) {
        pTrack->SetSeqData(pBase, offset);
        pTrack->Open();
    }
}

bool SeqPlayer::Start() {
    SoundThread::AutoLock lock;

    SoundThread::GetInstance().RegisterPlayerCallback(this);
    mStartedFlag = true;

    return true;
}

void SeqPlayer::Stop() {
    SoundThread::AutoLock lock;

    FinishPlayer();
}

void SeqPlayer::Pause(bool flag) {
    SoundThread::AutoLock lock;

    mPauseFlag = flag;

    for (int i = 0; i < TRACK_NUM; i++) {
        SeqTrack* pTrack = GetPlayerTrack(i);

        if (pTrack != NULL) {
            pTrack->PauseAllChannel(flag);
        }
    }
}

void SeqPlayer::Skip(OffsetType type, int offset) {
    SoundThread::AutoLock lock;

    if (!mActiveFlag) {
        return;
    }

    switch (type) {
    case OFFSET_TYPE_TICK: {
        mSkipTickCounter += offset;
        break;
    }

    case OFFSET_TYPE_MILLISEC: {
        mSkipTimeCounter += offset;
        break;
    }
    }
}

void SeqPlayer::SetTempoRatio(f32 tempo) {
    mTempoRatio = tempo;
}

void SeqPlayer::SetChannelPriority(int priority) {
    mParserParam.priority = priority;
}

void SeqPlayer::SetReleasePriorityFix(bool flag) {
    mReleasePriorityFixFlag = flag;
}

void SeqPlayer::SetLocalVariable(int idx, s16 value) {
    mLocalVariable[idx] = value;
}

void SeqPlayer::SetGlobalVariable(int idx, s16 value) {
    mGlobalVariable[idx] = value;
}

void SeqPlayer::SetTrackVolume(u32 trackFlags, f32 volume) {
    ut::AutoInterruptLock lock;

    for (int i = 0; i < TRACK_NUM && trackFlags != 0; trackFlags >>= 1, i++) {
        if (trackFlags & 1) {
            SeqTrack* pTrack = GetPlayerTrack(i);

            if (pTrack != NULL) {
                pTrack->SetVolume(volume);
            }
        }
    }
}

void SeqPlayer::SetTrackPitch(u32 trackFlags, f32 pitch) {
    ut::AutoInterruptLock lock;

    for (int i = 0; i < TRACK_NUM && trackFlags != 0; trackFlags >>= 1, i++) {
        if (trackFlags & 1) {
            SeqTrack* pTrack = GetPlayerTrack(i);

            if (pTrack != NULL) {
                pTrack->SetPitch(pitch);
            }
        }
    }
}

void SeqPlayer::SetSeqUserprocCallback(SeqUserprocCallback callback,
                                       void* arg) {
    mSeqUserprocCallback = callback;
    mSeqUserprocCallbackArg = arg;
}

void SeqPlayer::CallSeqUserprocCallback(u16 usertype, SeqTrack* pTrack) {
    if (mSeqUserprocCallback == NULL) {
        return;
    }

    SeqUserprocCallbackParam param;
    param.variablePtr = &mLocalVariable[0];
    param.variablePtr2 = mGlobalVariable;
    param.variablePtr3 = pTrack->GetVariablePtr(0);
    param.cmpFlag = pTrack->GetParserTrackParam().mmlParserParam.cmpFlag;

    mSeqUserprocCallback(usertype, &param, mSeqUserprocCallbackArg);

    pTrack->GetParserTrackParam().mmlParserParam.cmpFlag = param.cmpFlag;
}

void SeqPlayer::InvalidateData(const void* pStart, const void* pEnd) {
    SoundThread::AutoLock lock;

    if (mActiveFlag) {
        for (int i = 0; i < TRACK_NUM; i++) {
            SeqTrack* pTrack = GetPlayerTrack(i);
            if (pTrack == NULL) {
                continue;
            }

            const u8* pBase = GetParserBaseAddr(pTrack);
            if (pStart <= pBase && pBase <= pEnd) {
                SeqTrack* pRemovedTrack = NULL;

                {
                    SoundThread::AutoLock stopLock;

                    FinishPlayer();
                }
                break;
            }
        }
    }
}

void SeqPlayer::SetPlayerTrack(int idx, SeqTrack* pTrack) {
    SoundThread::AutoLock lock;

    if (idx > TRACK_NUM - 1) {
        return;
    }

    mTracks[idx] = pTrack;
    pTrack->SetPlayerTrackNo(idx);
}

SeqTrack* SeqPlayer::GetPlayerTrack(int idx) {
    if (idx > TRACK_NUM - 1) {
        return NULL;
    }

    return mTracks[idx];
}

int SeqPlayer::ParseNextTick(bool doNoteOn) {
    SoundThread::AutoLock lock;

    bool active = false;
    SeqTrack* pRemovedTrack = NULL;

    for (int i = 0; i < TRACK_NUM; i++) {
        SeqTrack* pTrack = GetPlayerTrack(i);
        if (pTrack == NULL) {
            continue;
        }

        pTrack->UpdateChannelLength();

        if (pTrack->ParseNextTick(doNoteOn) < 0) {
            do {
                SoundThread::AutoLock lock2;

                SeqTrack* pClose = GetPlayerTrack(i);
                if (pClose == NULL) {
                    break;
                }

                pClose->Close();
                mSeqTrackAllocator->FreeTrack(mTracks[i]);
                mTracks[i] = pRemovedTrack;
            } while (false);
        }

        if (pTrack->IsOpened()) {
            active = true;
        }
    }

    if (!active) {
        return 1;
    }

    return 0;
}

volatile s16* SeqPlayer::GetVariablePtr(int idx) {
    if (idx < LOCAL_VARIABLE_NUM) {
        return &mLocalVariable[idx];
    }

    if (idx < VARIABLE_NUM) {
        return &mGlobalVariable[idx - LOCAL_VARIABLE_NUM];
    }

    return NULL;
}

void SeqPlayer::Update() {
    SoundThread::AutoLock lock;

    if (!mActiveFlag) {
        return;
    }

    if (!mStartedFlag) {
        return;
    }

    if (mSkipTickCounter != 0 || mSkipTimeCounter > 0.0f) {
        SkipTick();

    } else if (!mPauseFlag) {
        UpdateTick(3);
    }

    {
        SoundThread::AutoLock paramLock;

        for (int i = 0; i < TRACK_NUM; i++) {
            SeqTrack* pTrack = GetPlayerTrack(i);

            if (pTrack != NULL) {
                pTrack->UpdateChannelParam();
            }
        }
    }
}

void SeqPlayer::UpdateTick(int msec) {
    // Base tempo: mTempoRatio * (timebase * tempo) / 60000
    f32 tickPerMsec =
        mTempoRatio * (f32)(mParserParam.timebase * mParserParam.tempo) /
        60000.0f;
    if (0.0f == tickPerMsec) {
        return;
    }

    f32 nextMsec = mTickFraction / tickPerMsec;
    f32 restMsec = (f32)msec;

    while (nextMsec < restMsec) {
        restMsec -= nextMsec;

        if (ParseNextTick(true) != 0) {
            FinishPlayer();
            return;
        }

        mTickCounter++;

        tickPerMsec = mTempoRatio *
                      (f32)(mParserParam.timebase * mParserParam.tempo) /
                      60000.0f;
        if (0.0f == tickPerMsec) {
            return;
        }

        nextMsec = 1.0f / tickPerMsec;
    }

    nextMsec -= restMsec;
    mTickFraction = nextMsec * tickPerMsec;
}

void SeqPlayer::SkipTick() {
    // Release every voice on every open track before skipping ahead.
    for (int i = 0; i < TRACK_NUM; i++) {
        SeqTrack* pTrack = GetPlayerTrack(i);

        if (pTrack != NULL) {
            pTrack->ReleaseAllChannel(127);
            pTrack->FreeAllChannel();
        }
    }

    int tickCount = 0;
    while (mSkipTickCounter != 0 ||
           mSkipTimeCounter *
                   (mTempoRatio * (mParserParam.timebase * mParserParam.tempo) /
                    60000.0f) >=
               1.0f) {
        if (tickCount >= MAX_SKIP_TICK_PER_FRAME) {
            return;
        }

        // Consume one skipped tick, or the time equivalent of one tick.
        if (mSkipTickCounter != 0) {
            mSkipTickCounter--;
        } else {
            mSkipTimeCounter -=
                1.0f / (mTempoRatio *
                        (mParserParam.timebase * mParserParam.tempo) /
                        60000.0f);
        }

        if (ParseNextTick(false)) {
            FinishPlayer();
            return;
        }

        mTickCounter++;
        tickCount++;
    }

    mSkipTimeCounter = 0.0f;
}


Channel* SeqPlayer::NoteOn(int bankNo, const NoteOnInfo& rInfo) {
    return mParserParam.callback->NoteOn(this, bankNo, rInfo);
}

} // namespace detail
} // namespace snd
} // namespace nw4r
