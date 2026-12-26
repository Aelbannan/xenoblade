#pragma once
#include "kyoshin/StagedText.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/CfWeather.hpp"
#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/EvtSeq.hpp"
#include "kyoshin/cf/CTaskEnvironment.hpp"
#include "kyoshin/menu/MenuSnd.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include <revolution/cx/CXStreamingUncompression.h>
#include "monolib/util/resvector.hpp"
#include "kyoshin/realtimeevt/CREvtMem.hpp"
#include "kyoshin/realtimeevt/CREvtLight.hpp"
#include "kyoshin/realtimeevt/CREvtCamera.hpp"
#include "kyoshin/realtimeevt/CREvtEffect.hpp"
#include "kyoshin/realtimeevt/CREvtMovie.hpp"
#include "kyoshin/realtimeevt/CREvtRecord.hpp"
#include "kyoshin/realtimeevt/CREvtModel.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "nw4r/g3d/res/g3d_resanmchr.h"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"

void gmRemoveByKind(u32 mask);

// Names of the members below are guesses from their use (name-guess).

// Head of the data of one step: offsets from its start to the resource table and to the
// bind lists of the objects.
struct EvtSeqStepData {
    u8 gap00[0x14];         // 0x00
    u32 mResourceOffset;    // 0x14
    u32 mModelBindOffset;   // 0x18
    u32 mEffectBindOffset;  // 0x1C
    u32 mCameraBindOffset;  // 0x20
    u32 mLightBindOffset;   // 0x24
    u32 mNextOffset;        // 0x28: to the next step in the same chunk, 0 for the last one

    // Data block at `offset` from the start of the step.
    template <typename T> T* GetData(u32 offset) { return EvtSeqOffsetPtr<T>(this, offset); }
    // Bind list at `offset`: elements follow its 0xC-byte header.
    template <typename T> T* GetBindList(u32 offset) { return EvtSeqOffsetPtr<T>(GetData<u8>(offset), 0xC); }
};

// Record of kind 1: the sequence as a whole.
struct EvtSeqInfo : CREvtRecord {
    u32 mStepCount;    // 0x08
    u8 gap0C[0x4];     // 0x0C
    f32 mShadowLift;  // 0x10: for setMaruShadowLift, 0 leaves it alone
};

// Record of kind 2: one step (cut) of the sequence.
struct EvtSeqStep : CREvtRecord {
    u8 gap08[0x04];    // 0x08
    u32 mLength;       // 0x0C: frames, -1 until the camera animation gives it
    u32 mDataSize;     // 0x10: compressed size of the step data
    u32 mFileOffset;   // 0x14: of the step data
    u8 gap18[0x20];    // 0x18-0x37
    u32 mFlags;        // 0x38
    f32 mShadowLift;  // 0x3C: as in EvtSeqInfo

    enum Flags {
        FLAG_ROOF_ON = 0x1,        // sets CScnEnvLgtCtrlResList::FLAG_INDOOR of the scene
        FLAG_ROOF_OFF = 0x2,       // clears it
        FLAG_OCCLUSION_OFF = 0x8
    };
};  // size 0x40

// Record of kind 6, also the resource table of a step: where the data of an object starts.
struct EvtSeqResource : CREvtRecord {
    u8 gap08[0x04];   // 0x08
    u32 mDataOffset;  // 0x0C
    u8 gap10[0x04];   // 0x10
};  // size 0x14

// Record of kind 0xA: the sound stream that plays along with the sequence.
struct EvtSeqStreamRecord : CREvtRecord {
    u8 gap08[0x04];   // 0x08
    char mName[1];    // 0x0C
};

// Record of kind 0xB: something that happens at a given frame of the sequence.
struct EvtSeqSoundEvent : CREvtRecord {
    u16 mFrame;           // 0x08: 0 = before the sequence starts
    u8 mKind;             // 0x0A: EntryType
    u8 gap0B;             // 0x0B
    s16 mFadeFrames;      // 0x0C: negative = one second
    u16 mCondition;       // 0x0E: of BGM_PLAY: Condition
    union {
        s8 mVolume;       // 0x10: percent (BGM_VOLUME)
        char mBgmName[1]; // 0x10: name of the BGM (SUB_BGM_PLAY, BGM_PLAY)
    };

    f32 GetFadeSec() const {
        return mFadeFrames < 0 ? 1.0f : mFadeFrames * CDeviceVI::getSecPerFrame();
    }

    // name-guess: when a BGM is started.
    enum Condition {
        CONDITION_NONE = 0,
        CONDITION_NOT_AT_NIGHT = 1,
        CONDITION_AT_NIGHT = 2
    };

    enum EntryType {
        EVT_SEQ_ENTRY_TYPE_SUB_BGM_PLAY = 1,
        EVT_SEQ_ENTRY_TYPE_BGM_PLAY = 2,
        EVT_SEQ_ENTRY_TYPE_BGM_STOP = 3,
        EVT_SEQ_ENTRY_TYPE_KEEP_EVENT_BGM = 4, // the BGM of the event goes on after it
        EVT_SEQ_ENTRY_TYPE_BGM_VOLUME = 5,
        EVT_SEQ_ENTRY_TYPE_HOLD_FIELD_BGM = 6, // MenuSndFlags::EVENT_BGM is set during the event
        EVT_SEQ_ENTRY_TYPE_KEEP_WEATHER_SOUNDS = 7 // CMapSounds::setKeepWeather
    };
};

// Record of kind 0xE: a part of the map to hide while the map model mName is shown.
struct EvtSeqLodPart : CREvtRecord {
    u8 gap08[0x01];    // 0x08
    u8 mWasVisible;    // 0x09: 0xFF until it is hidden for the first time
    s16 mLod;          // 0x0A: id for CTaskLOD
    char mName[0x40];  // 0x0C
};  // size 0x4C

// Text block of one language.
struct EvtSeqText {
    u32 mOffset;     // 0x00
    u32 pad_04;      // 0x04: not read
};

// Head of a sequence file. CTaskREvtSequence reads it twice: the first 0x800 bytes for the
// sizes, then the whole data. CTaskREvent reads the first 0x8000 bytes to look at the records.
// EvtSeqDecode decodes it.
struct EvtSeqData {
    enum RecordKind {
        RECORD_INFO = 1,
        RECORD_STEP = 2,
        RECORD_MODEL = 3,
        RECORD_CAMERA = 4,
        RECORD_EFFECT = 5,
        RECORD_RESOURCE = 6,
        RECORD_STREAM = 0xA,
        RECORD_SOUND_EVENT = 0xB,
        RECORD_LIGHT = 0xC,
        RECORD_LOD_PART = 0xE,
        RECORD_MOVIE = 0xF
    };
    enum EndFade {
        END_FADE_WHITE = 2,
        END_FADE_NONE = 3  // every other value fades to black
    };
    enum Flags {
        FLAG_STREAM_MEM1 = 0x1,
        FLAG_MOVIE_MEM2 = 0x2,
        FLAG_WEATHER_AREA_1 = 0x4,
        FLAG_WEATHER_AREA_2 = 0x8,
        FLAG_WEATHER_AREA_0 = 0x10,
        FLAG_STREAM_MEM2 = 0x20
    };

    u8 gap00[0x8];           // 0x00
    u32 mRecordOffset;       // 0x08: to the first record

    CREvtRecord* GetFirstRecord() { return EvtSeqOffsetPtr<CREvtRecord>(this, mRecordOffset); }

    // Sets `out` to the first record of this kind, if there is one.
    template <typename T> void FindRecord(s32 kind, T*& out) {
        CREvtRecord* t = GetFirstRecord();
        while (t->mType != -1) {
            if (t->mType == kind) {
                out = static_cast<T*>(t);
                break;
            }
            t = t->GetNext();
        }
    }

    u8 gap0C[0x04];          // 0x0C-0x0F
    s32 mCipherSize;         // 0x10: encrypted bytes after the first 0x800
    u8 gap14[0x04];          // 0x14-0x17
    u32 mDataSize;           // 0x18: bytes to load
    u8 gap1C[0x04];          // 0x1C-0x1F
    u32 mModelCount;         // 0x20
    u32 mEffectCount;        // 0x24
    u32 mCameraCount;        // 0x28
    u8 gap2C[0x08];          // 0x2C-0x33
    u32 mLightCount;         // 0x34
    u32 mSoundEventCount;    // 0x38
    u32 mLodPartCount;       // 0x3C
    s16 mHour;               // 0x40: time of day during the event, negative to keep the clock
    s16 mMinute;             // 0x42
    s16 mEndFade;            // 0x44: EndFade
    u16 mArenaSize;          // 0x46: event arena size in 0x800 blocks
    u32 mMovieCount;         // 0x48
    u32 mFlags;              // 0x4C
    EvtSeqText mTexts[6];    // 0x50: one per language
    u32 mLoadAhead;          // 0x80: extra steps by which models are loaded ahead
};

namespace cf {

// Plays a realtime event ("/ev/realtime/vs<number>.rev"). The sequence is cut into steps;
// the data of a step is loaded and uncompressed while the one before it runs.
class CTaskREvtSequence : public CTTask<CTaskREvtSequence>, IWorkEvent, IScnRender {
public:
    enum Flags {
        FLAG_HEADER_READ = 0x1,
        FLAG_DATA_READ = 0x2,
        FLAG_STEP_READ = 0x4,          // the data of the next step is in memory
        FLAG_FINISH = 0x8,             // ends at the next opportunity
        FLAG_HAS_TEXT = 0x10,          // draws the texts of the event
        FLAG_SCENE_HEAP = 0x20,        // nothing sets it; files may fall back to the scene heap
        FLAG_UNCOMPRESSING = 0x40,
        FLAG_MUTE = 0x100,             // silence at the end, no pending sound events
        FLAG_HOLD = 0x200,             // loaded, but does not start before this is cleared
        FLAG_STARTED = 0x400,
        FLAG_PC_OWN_FILES = 0x800,     // needsOwnFiles says yes for every pc model
        FLAG_FIXED_OUTFITS = 0x1000,   // party members do not wear their equipment
        FLAG_RESTORE_MENUS = 0x2000,   // opens the vision menu and the enemy window again
        FLAG_OPTIMAL_ALLOC = 0x4000,   // nothing sets it
        FLAG_RESET_AT_ONCE = 0x8000,   // models need not wait for each other to be reset
        FLAG_HAS_MAP_MODEL = 0x10000,  // the map itself stays visible
        FLAG_LOADED = 0x20000,
        FLAG_WAIT_FOR_STREAM = 0x40000,
        FLAG_WAIT_FOR_STEP = 0x80000,  // stands still until the next step is loaded
        // Of the current step, cleared when one starts.
        FLAG_STEP_BEGUN = 0x100000,
        FLAG_NEXT_REQUESTED = 0x200000,
        FLAG_LAST_STEP_BEGUN = 0x400000,
        FLAG_END_FADE = 0x800000,
        FLAG_STEP_MASK = 0xF00000
    };

    CTaskREvtSequence(const char* name);
    virtual ~CTaskREvtSequence();
    virtual void Init();
    virtual void Term();
    virtual void Draw();
    virtual bool OnFileEvent(CEventFile* ev);
    virtual void cbRenderBefore(CScn* scene);

    // The states of the task in their order (installed into CTTask::mMoveFunc).
    void BootSequence();
    void ReadHeader();
    void ReadData();
    void CreateObjects();
    void WaitForObjects();
    void WaitForStep();
    void StartSequence();
    void UpdateStep();
    void UpdateLastStep();
    void FinishSequence();

    // Fades out the way the event wants it.
    void startEndFade(u32 frames) {
        s16 fade = mData->mEndFade;
        if (fade == EvtSeqData::END_FADE_WHITE) {
            gmScene->startFade(frames, ml::CCol4::white);
        } else if (fade != EvtSeqData::END_FADE_NONE) {
            gmScene->startFade(frames, ml::CCol4::black);
        }
    }

    // Uncompresses what is left of the step data.
    void finishUncompress() {
        for (;;) {
            if (CXReadUncompLH(&mCxBuffer, mStepSource, 0x2000) <= 0) {
                mSeqFlags &= ~FLAG_UNCOMPRESSING;
                mStepData = EvtSeqOffsetPtr<EvtSeqStepData>(mStepChunk, 0);
                break;
            }
            mStepSource += 0x2000;
        }
    }

    // Ends the event when that was asked for.
    bool checkFinish() {
        if (mSeqFlags & FLAG_FINISH) {
            startEndFade(0);
            mMoveFunc = &CTaskREvtSequence::FinishSequence;
            return true;
        }
        return false;
    }

    // Data of the current step by its index in the resource table, 0 for index -1.
    template <typename T> T* getStepResource(EvtSeqStepData* data, u32 idx) {
        if (idx == 0xFFFFFFFF) {
            return nullptr;
        }
        return data->GetData<T>(mStepResources[idx].mDataOffset);
    }

    EvtSeqStep* getStep() const { return EVT_SEQ_RECORD(EvtSeqStep, mSteps, mStep); }
    u32 advanceFrame();
    void LoadStep(u32 idx);
    void StartStep();
    void StopSequence();
    void RequestFinish();
    void UpdateSoundEvents();
    void HideLodParts();

    bool isFlag(u32 mask) const { return mSeqFlags & mask; }
    cf::CREvtModel* getModel(int i) const { return mSortedModels[i]; }
    cf::CREvtModel** getModels() const { return mSortedModels; }
    u8 getClaims(int i) const { return mClaims[i]; }

    static u32 usesOptimalAlloc();
    static u32 usesFixedOutfits();
    static void restoreClock();
    static u32 usesSceneHeap();
    static CTaskREvtSequence* getInstance();
    static void requestFinish(int stopBgm);
    static bool isStarted();
    static void* getResource(int idx);
    // Bdat / data loading
    static IEffectAct* findEffectAct(u32 nameId);
    static int getStepFrame();
    static u32 getStepLength();
    static int getFrame();
    static int getStepIndex();
    static CTaskREvtSequence* create(CProcess* parent, const char* name);
    static void holdStart();
    static void releaseStart();
    static u32 moviesUseMem2();
    static bool isNight();
    static void setWaitForStream(bool flag);
    static bool isWaitingForStep();
    bool canCatchUp();

    //0x000-0x054 CTTask
    //0x054-0x058 IWorkEvent
    //0x058-0x05C IScnRender
    u32 mSeqFlags;                    // 0x5C
    ml::FixStr<64> mPath;             // 0x60-0xA3 file name
    resvector<cf::CREvtObj*> mObjects;  // 0xA4-0xB3 cameras, models, effects, lights, movies
    u32 field_0xB4;                   // 0xB4 only cleared
    CFileHandle* mHeaderFile;         // 0xB8
    CFileHandle* mDataFile;           // 0xBC
    EvtSeqData* mHeader;              // 0xC0 the first 0x800 bytes, freed when the data is requested
    EvtSeqData* mData;                // 0xC4
    u32 field_0xC8;                   // 0xC8 only cleared
    // First record of each kind in mData, 0 when there is none.
    EvtSeqInfo* mInfo;                // 0xCC
    EvtSeqStep* mSteps;               // 0xD0
    CREvtModelParam* mModelParams;    // 0xD4
    CREvtParam* mEffectParams;        // 0xD8
    CREvtCameraParam* mCameraParams;  // 0xDC
    EvtSeqStreamRecord* mStream;      // 0xE0
    EvtSeqResource* mResources;       // 0xE4
    EvtSeqSoundEvent* mSoundEvents;   // 0xE8
    CREvtLightParam* mLightParams;    // 0xEC
    EvtSeqLodPart* mLodParts;         // 0xF0
    CREvtMovieScript* mMovieScripts;  // 0xF4
    u32 mStep;                        // 0xF8 current step
    CFileHandle* mStepFile;           // 0xFC
    u32 mStepFrame;                   // 0x100 frames since the step started
    u32 mFrame;                       // 0x104 frames since the sequence started
    u8 mBgmChanged;                   // 0x108 a sound event has changed the BGM
    u8 mFirstUpdate;                  // 0x109
    cf::CREvtModel** mSortedModels;   // 0x10C by the step they are for, room for 256
    s32 mSortedModelCount;            // 0x110
    u8 mModelReset;                   // 0x114 a model was reset in this frame
    u8 mStopped;                      // 0x115 StopSequence has run
    // Clock before the event, put back after it.
    u16 mOldHour;                     // 0x116
    u16 mOldMinute;                   // 0x118
    u8 gap11A[0x02];                  // 0x11A-0x11B
    u8* mStepChunk;                   // 0x11C CREvtMem chunk the next steps are uncompressed to
    EvtSeqStepData* mStepData;        // 0x120 data of the current step
    const u8* mStepSource;            // 0x124 compressed data still to be read
    u32 mChunkSize;                   // 0x128
    f32 mOldShadowLift;              // 0x12C getMaruShadowLift() before the event
    u32 mChunkIndex;                  // 0x130 chunk that was filled last, 0 or 1
    u16 mOldWeatherArea;              // 0x134 weather area before the event
    u8 gap136[0x02];                  // 0x136-0x137
    u32 mWaitFrames;                  // 0x138 frames spent in WaitForObjects
    u8 mClaims[0x100];                // 0x13C-0x23B models that load in each step (a pc counts as 6)
    // Lists of the current step.
    EvtSeqModelBind* mModelBinds;     // 0x23C
    EvtSeqEffectBind* mEffectBinds;   // 0x240
    EvtSeqCamBind* mCameraBinds;      // 0x244
    EvtSeqLightBind* mLightBinds;     // 0x248
    EvtSeqResource* mStepResources;   // 0x24C
    CXUncompContextLH mCxBuffer;      // 0x250-0xAF7
};
} // namespace cf

// The live sequence task (set by the ctor, cleared by the dtor).
extern cf::CTaskREvtSequence* spEvtSeqState;

const char* evtGetBaseNameAddr();
class CFileHandle;
