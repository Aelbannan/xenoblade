#define CTTASK_INLINE_DTOR
// Auto-scaffolded catalog TU for kyoshin/cf/CTaskREvtSequence
// Replace stubs with high-level C/C++ during decomp.

#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include <types.h>
#include "kyoshin/code_801A929C.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CInfoCf.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "nw4r/g3d/res/g3d_resfile.h"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"
#include "monolib/scn/CScn.hpp"
#include <string.h>

// CTaskCulling::setOccDisabled (static) is called by Term. Note: this TU does
// NOT include harness_catalog.hpp (which would pull CTaskGameEff.hpp's
// minimal `class CScn` and collide with the real monolib CScn below).
#include "kyoshin/cf/CTaskCulling.hpp"

#include "kyoshin/cf/CTaskREvtSequence.hpp"
#include "kyoshin/menu/CMenuEnemyState.hpp"  // EneSt_MarkUnk54 (real owner)

#include "kyoshin/realtimeevt/CREvtModelMap.hpp"
#include "kyoshin/realtimeevt/CREvtModelObj.hpp"
#include "kyoshin/realtimeevt/CREvtModelPc.hpp"
// CTaskGameEffAfter.hpp pre-declares the retail __ptmf_test runtime helper
// with C linkage (the out-of-line Move specialization below dispatches its
// callback through it).
#include "kyoshin/cf/CTaskGameEffAfter.hpp"
// CfGameManager::func_80086B5C (static) is called by EvtSeqPublishIdHalfwords.
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
// CDeviceFile::readFile (static) is called by EvtSeqBeginFileRead.
#include "monolib/device/CDeviceFile.hpp"
// CDeviceVI::getTargetFramerate (static) is called by EvtSeqUpdateRealtimeEvents.
#include "monolib/device/CDeviceVI.hpp"
// CDeviceSC::getLanguage (static) is called by EvtSeqOnFileEvent.
#include "monolib/device/CDeviceSC.hpp"
// CPathUtil::getFilePtrFromPath (static) is called by EvtSeqXorSeqBuffer.
#include "monolib/util/CPathUtil.hpp"
// CFileHandle::getData (inline) is used by EvtSeqOnFileEvent.
#include "monolib/device/CFileHandle.hpp"
// ml::CCol4::white/black are passed to CScn::startFade by EvtSeqPumpCxStream.
#include "monolib/math/CCol4.hpp"
// CGame::setTaskManagerUpdateCount (static) is called by EvtSeqStopSequence.
#include "kyoshin/CGame.hpp"
#include "libs/monolib/src/scn/IScnEnvCtl.hpp"  // +0x2F3C map env-light controller (CfObjectMap::mEnvLgtCtrl)
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/realtimeevt/CREvtLight.hpp"
// nw4r g3d resource walk used by EvtSeqResolveAnmChr / EvtSeqFindResAddr.
#include "nw4r/g3d/res/g3d_resfile.h"
#include "nw4r/g3d/res/g3d_resdict.h"
#include "nw4r/g3d/res/g3d_resuser.h"
#include "nw4r/db/db_assert.h"
// CX streaming-uncompression context (EvtSeqOnFileEvent / EvtSeqPumpCxStream).
#include "revolution/cx/CXStreamingUncompression.h"
#include "kyoshin/realtimeevt/CREvtObj.hpp"
#include "kyoshin/realtimeevt/CREvtModel.hpp"
// Construct the task: copy the sequence name, set up the realtime-event list
// (invalid alloc handle) and zero the state block, publish the global
// instance pointer, then arm the event-sequence flag bits from the name
// substrings.
cf::CTaskREvtSequence::CTaskREvtSequence(const char* name)
    : field_0x5C(0), mPath(name), mEvtList(mtl::INVALID_HANDLE) {
    f32 f0 = 0.0f;
    field_0xB4 = 0;
    field_0xB8 = 0;
    field_0xBC = 0;
    field_0xC0 = 0;
    field_0xC4 = 0;
    field_0xC8 = 0;
    field_0xCC = 0;
    field_0xD0 = 0;
    field_0xD4 = 0;
    field_0xD8 = 0;
    field_0xDC = 0;
    field_0xE0 = 0;
    field_0xE4 = 0;
    field_0xE8 = 0;
    field_0xEC = 0;
    field_0xF0 = 0;
    field_0xF4 = 0;
    field_0xF8 = 0;
    field_0xFC = 0;
    field_0x100 = 0;
    field_0x104 = 0;
    field_0x108 = 0;
    field_0x109 = 1;
    field_0x10C = 0;
    field_0x110 = 0;
    field_0x114 = 0;
    field_0x115 = 0;
    field_0x116 = 0;
    field_0x118 = 0;
    field_0x11C = 0;
    field_0x120 = 0;
    field_0x124 = 0;
    field_0x128 = 0;
    field_0x12C = f0;
    field_0x130 = 1;
    field_0x134 = 0;
    field_0x138 = 0;
    spEvtSeqState = this;
    // Retail zeroes the id-list pointer block (0x23C..0x24F) with its own
    // memset before the 0x100-byte buffer clear.
    memset(&field_0x23C, 0, 0x14);
    memset(mBuf13C, 0, 0x100);
    if (strstr(name, lbl_eu_80503098) != 0) {
        field_0x5C |= 0x1000;
    }
    if (EneSt_GetSingleton() != 0 && isEventPending() == 0 &&
        strstr(name, &lbl_eu_80503098[0xB]) != 0) {
        EneSt_GetSingleton()->markUnk54();
    }
    if (strstr(name, &lbl_eu_80503098[0x16]) != 0) {
        field_0x5C |= 0xA000;
    }
}

cf::CTaskREvtSequence::~CTaskREvtSequence() {
    spEvtSeqState = 0;
}

unsigned long EvtSeqGetStateBit14() {
    return (spEvtSeqState->field_0x5C >> 14) & 1;
}

unsigned long EvtSeqGetStateBit12() {
    return (spEvtSeqState->field_0x5C >> 12) & 1;
}

void EvtSeqPublishIdHalfwords() {
    // Publish the halfword pair (field_0x116/0x118) to CfGameManager, then to
    // the global-sda consumer; the retail re-reads spEvtSeqState between
    // the two calls (the first call may update it).
    cf::CfGameManager::func_80086B5C(spEvtSeqState->field_0x116,
                                     spEvtSeqState->field_0x118, 0);
    ((CTaskEnvironment*)getGlobalSda())->SetClock(spEvtSeqState->field_0x116,
                  spEvtSeqState->field_0x118, 0);
}

u32 EvtSeqGetStateBit5(void) {
    cf::CTaskREvtSequence* g = spEvtSeqState;
    return (g->field_0x5C >> 5) & 1;
}

u32 EvtSeqGetSharedState() { return (u32)spEvtSeqState; }
void EvtSeqSetBgmGateFlag(int a) {
    // Toggle the 0x8 / 0x100 bits of the shared state flag word, then fade
    // the BGM volume back in when the gate bit is set. The reassigned local
    // mirrors the retail second load of spEvtSeqState (shared by both
    // branches of the first if).
    cf::CTaskREvtSequence* p = spEvtSeqState;
    p->field_0x5C |= 0x8;
    p = spEvtSeqState;
    if (a != 0) {
        p->field_0x5C |= 0x100;
    } else {
        p->field_0x5C &= ~0x100;
    }
    if (a != 0) {
        MenuSnd_StopSlot0Clear_9318(0, 0.0f);
        MenuSnd_StopSlot1_9424(0.0f);
    }
}

u32 EvtSeqGetStateBit10() {
    cf::CTaskREvtSequence* p = spEvtSeqState;
    if (p == 0) {
        return 0;
    }
    return (p->field_0x5C >> 10) & 1;
}

int cf::CREvtModel::checkRunGuard() {
    // Event-run guard chain: flag bits 7/8 off, state byte gate + flag bit 16
    // clear, state count >= 5, id word != 0xFFFFFFFF; then compare id+1
    // against state->field_0xF8 (signed). On the high side, dispatch the
    // +0x40 table slot when the +0x38 halfword's bits 16-23 match; otherwise
    // dispatch the +0x3C slot and arm the state byte on a nonzero return.
    u32 flags = mFlags;
    if (flags & 0x80) {
        return 0;
    }
    if (flags & 0x100) {
        return 0;
    }
    cf::CTaskREvtSequence* st = spEvtSeqState;
    if (st->field_0x114 != 0 && (st->field_0x5C & 0x8000) == 0) {
        return 0;
    }
    if ((s32)st->field_0x100 < 5) {
        return 0;
    }
    if (mPtr1C->mStartStep == 0xFFFFFFFF) {
        return 0;
    }
    u32 f8 = st->field_0xF8;
    if ((s32)(mPtr1C->mStartStep + 1) > (s32)f8) {
        u32 h = mPtr1C->mPackedSlots[0];
        if (h != 0 && (s32)((h >> 8) & 0xFF) == (s32)f8) {
            releaseAnims();
        }
        return 0;
    }
    if (reset()) {
        spEvtSeqState->field_0x114 = 1;
    }
    return 1;
}

void cf::CTaskREvtSequence::BootSequence() {
    // Sequence boot: gate on the sequence system + UI state, publish the id
    // halfwords, install the +0x3C move-callback table, and arm the
    // event-sequence flag bits (2, then 40) once the event manager is up.
    if (UIBattleHasPendingLoads() != 0) {
        return;
    }
    if (CfRes_isGridLoadIdle() == 0) {
        return;
    }
    cf::CfGameManager::handleBattleEnd();
    cf::CfGameManager::getClockTime(&this->field_0x116, &this->field_0x118);
    this->field_0x134 = (u16)getReloadParam2();
    mMoveFunc = &CTaskREvtSequence::BeginFileRead;
    if (isEventPending() == 0) {
        return;
    }
    gEventSequenceFlags |= 0x2;
    gmWalkByMask((void*)4);
    gEventSequenceFlags |= 0x40;
}

void cf::CTaskREvtSequence::BeginFileRead() {
    // Kick the UI-state flag toggle, then asynchronously read the sequence
    // file: the name lives at +0x60 and the IWorkEvent callback sub-object at
    // +0x54 (null-guarded address-of-member). Finally install the 3-word ptmf
    // table with the same store order as Init (0x40, 0x3C, 0x44).
    InfoCfSetBit2ClearBit1();
    // Upcast to the +0x54 IWorkEvent secondary base; MWCC null-guards the
    // adjustment (retail: cmpwi/mr/beq/addi).
    IWorkEvent* evt = this;
    this->field_0xB8 = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), this->mPath.c_str(), evt, 0, 0x800);
    mMoveFunc = &CTaskREvtSequence::LoadSeqFile;
}

void cf::CTaskREvtSequence::LoadSeqFile() {
    // Load the sequence file: read size/flags from the header object, size the
    // arena chunk, free the old header buffer, then async-read into the new
    // buffer and install the +0x3C move-callback table.
    if (this->field_0xB8 != 0) {
        return;
    }
    UnkFileHeader* hdr = this->field_0xC0;
    u32 size = hdr->field_0x18;
    u16 flags = hdr->field_0x46;
    this->field_0x128 = initEvtMemArena(flags << 11, size);
    if (this->field_0xC0 != 0) {
        mtl::MemManager::deallocate(this->field_0xC0);
        this->field_0xC0 = 0;
    }
    this->field_0xC4 = reinterpret_cast<EvtSeqData*>(allocEvtMemAligned(size, 0x20, 0));
    IWorkEvent* evt = this;
    this->field_0xBC = CDeviceFile::readCommonArchiveFile(
        (mtl::ALLOC_HANDLE)this->field_0xC4, this->mPath.c_str(), evt, 0,
        (int)size);
    CDeviceFile::tryUpdateJobPriority(
        this->field_0xBC, 3);
    mMoveFunc = &CTaskREvtSequence::SetupObjLists;
}

void cf::CTaskREvtSequence::SetupObjLists() {
    // Event-sequence setup, run once the common-archive read has landed
    // (field_0xBC idle): walk the type-tagged tables in the sequence buffer
    // and publish each matched entry address into a scratch word, allocate
    // the realtime-event arena, and build the camera/model/light/movie
    // object lists. The buffer base (field_0xC4) is re-read at every use
    // because the object ctor calls may resize the buffer.
    if (this->field_0xBC != 0) {
        return;
    }
    // Walk 1: type 1 -> field_0xCC.
    {
        CREvtRecord* t = this->field_0xC4->GetFirstRecord();
        while (t->mType != -1) {
            if (t->mType == 1) {
                this->field_0xCC = static_cast<EvtSeqCC*>(t);
                break;
            }
            t = t->GetNext();
        }
    }
    this->field_0x10C = static_cast<cf::CREvtModel**>(mtl::MemManager::allocate_head(
        mtl::MemManager::getHandleMEM2(), 0x400, 4));
    // Walk 2: type 2 -> field_0xD0.
    {
        CREvtRecord* t = this->field_0xC4->GetFirstRecord();
        while (t->mType != -1) {
            if (t->mType == 2) {
                this->field_0xD0 = static_cast<UnkStateTable_D0*>(t);
                break;
            }
            t = t->GetNext();
        }
    }
    // Walk 3: type 3 -> field_0xD4.
    {
        CREvtRecord* t = this->field_0xC4->GetFirstRecord();
        while (t->mType != -1) {
            if (t->mType == 3) {
                this->field_0xD4 = static_cast<CREvtModelParam*>(t);
                break;
            }
            t = t->GetNext();
        }
    }
    // Walk 4: type 5 -> field_0xD8.
    {
        CREvtRecord* t = this->field_0xC4->GetFirstRecord();
        while (t->mType != -1) {
            if (t->mType == 5) {
                this->field_0xD8 = static_cast<CREvtParam*>(t);
                break;
            }
            t = t->GetNext();
        }
    }
    // Walk 5: type 4 -> field_0xDC.
    {
        CREvtRecord* t = this->field_0xC4->GetFirstRecord();
        while (t->mType != -1) {
            if (t->mType == 4) {
                this->field_0xDC = t;
                break;
            }
            t = t->GetNext();
        }
    }
    if (this->field_0xDC == 0) {
        // No camera table: arm the camera-rebuild flag and clear the
        // camera-active bit in the shared state.
        cf::CTaskREvtSequence* p = spEvtSeqState;
        p->field_0x5C |= 0x8;
        p = spEvtSeqState;
        p->field_0x5C &= ~0x100;
    }
    // Walk 6: type 0xa -> field_0xE0.
    {
        CREvtRecord* t = this->field_0xC4->GetFirstRecord();
        while (t->mType != -1) {
            if (t->mType == 0xA) {
                this->field_0xE0 = static_cast<EvtSeqSubtitleRecord*>(t);
                break;
            }
            t = t->GetNext();
        }
    }
    // Walk 7: type 0xb -> field_0xE8.
    {
        CREvtRecord* t = this->field_0xC4->GetFirstRecord();
        while (t->mType != -1) {
            if (t->mType == 0xB) {
                this->field_0xE8 = static_cast<UnkE8Table*>(t);
                break;
            }
            t = t->GetNext();
        }
    }
    // Walk 8: type 0xc -> field_0xEC.
    {
        CREvtRecord* t = this->field_0xC4->GetFirstRecord();
        while (t->mType != -1) {
            if (t->mType == 0xC) {
                this->field_0xEC = t;
                break;
            }
            t = t->GetNext();
        }
    }
    // Walk 9: type 0xe -> field_0xF0.
    {
        CREvtRecord* t = this->field_0xC4->GetFirstRecord();
        while (t->mType != -1) {
            if (t->mType == 0xE) {
                this->field_0xF0 = static_cast<UnkBB38Table*>(t);
                break;
            }
            t = t->GetNext();
        }
    }
    // Walk 10: type 0xf -> field_0xF4.
    {
        CREvtRecord* t = this->field_0xC4->GetFirstRecord();
        while (t->mType != -1) {
            if (t->mType == 0xF) {
                this->field_0xF4 = static_cast<CREvtMovieScript*>(t);
                break;
            }
            t = t->GetNext();
        }
    }
    // Walk 11: type 6 -> field_0xE4.
    {
        CREvtRecord* t = this->field_0xC4->GetFirstRecord();
        while (t->mType != -1) {
            if (t->mType == 6) {
                this->field_0xE4 = static_cast<UnkStateEntry_E4*>(t);
                break;
            }
            t = t->GetNext();
        }
    }
    // Count the realtime-event objects: camera + model/effect + light +
    // movie, with the light/movie counts zeroed when their tables are
    // absent.
    EvtSeqData* wb = this->field_0xC4;
    // Retail form: both counts are loaded up front and zeroed only when their
    // table pointer is null (branch-over-store shape).
    u32 light = wb->field_0x34;
    if (this->field_0xEC == 0) {
        light = 0;
    }
    u32 movie = wb->field_0x48;
    if (this->field_0xF4 == 0) {
        movie = 0;
    }
    u32 total =
        wb->field_0x28 + (light + movie) + (wb->field_0x20 + wb->field_0x24);
    mEvtList.reserve(mtl::MemManager::getHandleMEM2(), total);
    // Camera objects: allocate 0x448-byte blocks, construct from the type-4
    // table entries and append to the list.
    if (this->field_0xDC != 0 &&
        this->field_0xC4->field_0x28 != 0) {
        u32 i = 0;
        while (i <
               this->field_0xC4->field_0x28) {
            CREvtRecord* entry = this->field_0xDC->At(i);
            CREvtCamera* obj = new CREvtCamera(entry);
            mEvtList.push_back(obj);
            i++;
        }
    }
    // Type-3 (model/effect) entries: rename the known name strings and
    // resolve the entry through the model helper.
    if (this->field_0xD4 != 0 &&
        this->field_0xC4->field_0x20 != 0) {
        u32 i = 0;
        // Retail hoists the high halves of the two patched id words and the
        // shared count into callee-saved regs; the stores add 0x409 at use.
        // Declaration order matches the retail materialization order.
        u32 cnt3 = 3;
        u32 hi2 = 0x1C90;
        u32 hi1 = 0x1BE0;
        while (i <
               this->field_0xC4->field_0x20) {
            CREvtModelParam* entry = static_cast<CREvtModelParam*>(this->field_0xD4->At(i));
            if (cf::CfGameManager::isVisionPackLoaded() != 0) {
                char* name = entry->mName;
                if (strcmp(name, &lbl_eu_80503098[0x21]) == 0) {
                    strcpy(name, &lbl_eu_80503098[0x2A]);
                    entry->mResId =
                        hi1 + 0x409;
                    entry->mKind =
                        cnt3;
                } else if (strcmp(name, &lbl_eu_80503098[0x33]) == 0) {
                    strcpy(name, &lbl_eu_80503098[0x3C]);
                    entry->mResId =
                        hi2 + 0x409;
                    entry->mKind =
                        cnt3;
                }
            }
            mEvtList.push_back(cf::CREvtModel::create(entry));
            i++;
        }
    }
    // Effect objects (0x144-byte blocks, type-5 table entries).
    if (this->field_0xD8 != 0 &&
        this->field_0xC4->field_0x24 != 0) {
        u32 i = 0;
        while (i <
               this->field_0xC4->field_0x24) {
            CREvtParam* entry = static_cast<CREvtParam*>(this->field_0xD8->At(i));
            CREvtEffect* obj = new CREvtEffect(entry);
            mEvtList.push_back(obj);
            i++;
        }
    }
    // Light objects (0x24-byte blocks, type-0xc table entries).
    if (this->field_0xEC != 0 &&
        this->field_0xC4->field_0x34 != 0) {
        u32 i = 0;
        while (i <
               this->field_0xC4->field_0x34) {
            CREvtRecord* entry = this->field_0xEC->At(i);
            CREvtLight* obj = new CREvtLight(entry);
            mEvtList.push_back(obj);
            i++;
        }
    }
    // Movie objects (0x1c-byte blocks, type-0xf table entries).
    if (this->field_0xF4 != 0 &&
        this->field_0xC4->field_0x48 != 0) {
        u32 i = 0;
        while (i <
               this->field_0xC4->field_0x48) {
            CREvtMovieScript* entry = static_cast<CREvtMovieScript*>(this->field_0xF4->At(i));
            CREvtMovie* obj = new CREvtMovie(entry);
            mEvtList.push_back(obj);
            i++;
        }
    }
    // Reload-count / BGM flags from the buffer's flag word.
    u32 flags = this->field_0xC4->field_0x4C;
    if (flags & 0x1C) {
        if (flags & 0x4) {
            seedReloadTmr(1);
        } else if (flags & 0x8) {
            seedReloadTmr(2);
        } else if (flags & 0x10) {
            seedReloadTmr(0);
        }
        cf::CfGameManager::updatePresentationTick();
    }
    // Install the move callback (3-word ptmf at +0x3C) from the
    // camera-state dependent .data table.
    if (this->field_0x5C & 0x8) {
        mMoveFunc = &CTaskREvtSequence::FinishSequence;
    } else {
        mMoveFunc = &CTaskREvtSequence::UpdateRealtimeEvents;
    }
    if (MiniMapHasGlobalData() != 0) {
        MiniMapSetActiveFlag();
    }
    if (this->field_0x5C & 0x2000) {
        if (isVisionMenuActive() != 0) {
            activateVisionMenu();
        }
        if (EneSt_GetSingleton() != 0) {
            EneSt_GetSingleton()->markUnk54();
        }
    }
    // Play the movie entries (list slots [total2, total2+movieCount)).
    EvtSeqData* wb2 = this->field_0xC4;
    u32 total2 = (wb2->field_0x34 + wb2->field_0x24) +
                 (wb2->field_0x28 + wb2->field_0x20);
    for (u32 i = total2; i < total2 + this->field_0xC4->field_0x48; i++) {
        EvtMovie_StartPlayback_4980(static_cast<CREvtMovie*>(mEvtList[i]));
    }
    // Restore the BGM fade volume unless the sequence already uses it.
    EvtSeqCC* cc = this->field_0xCC;
    if (0.0f != cc->field_0x10) {
        MaruShadowStoreGlobalFloat(cc->field_0x10);
    }
}

void cf::CTaskREvtSequence::UpdateRealtimeEvents() {
    // Walk the realtime-event list once calling vfunc_1C on every entry, then
    // (unless a 60-frame cadence expired) a second walk that aborts the whole
    // function on a vfunc_10()==0 entry; finally reset the voice manager, run
    // the EvtSeqAdvanceSequence advance and install the +0x3C ptmf table.
    for (u32 n = 0; n < mEvtList.size(); n++) {
        mEvtList[n]->vfunc_1C();
    }
    // `flag` (retail r29) is initialized before the frame-rate call so it
    // lives across it in a callee-saved register.
    u32 flag = 0;
    u32 fps60 = CDeviceVI::getTargetFramerate() * 0x3c;
    this->field_0x138 = this->field_0x138 + 1;
    if (this->field_0x138 > fps60) {
        flag = 1;
    }
    if (flag == 0) {
        for (u32 m = 0; m < mEvtList.size(); m++) {
            if (mEvtList[m]->vfunc_10() == 0) {
                return;
            }
        }
    }
    CCharVoiceMan_FlushAll();
    AdvanceSequence(this->field_0xF8);
    // Install the move callback (3-word ptmf at +0x3C) from the .data table.
    // Pointer-walk (*src++) so MWCC folds the base addi into the first load
    // (retail emits lwzu + lwz / stw,stw / lwz,stw). Value locals are declared
    // before the pointer so the allocator assigns w0/w1 the low scratch regs.
    mMoveFunc = &CTaskREvtSequence::PumpCxStream;
    this->field_0x114 = 0;
}

int cf::CREvtObj::vfunc_10() { return 1; }

void cf::CTaskREvtSequence::PumpCxStream() {
    // CX stream pump + event-state update. While the stream-active flag (bit
    // 25) is set, drain the 0x250 context in 0x2000-byte steps; on EOF clear
    // the bit again and move the walk cursor to the arena base. Then (unless
    // the 0x8 flag path already re-armed the move callback) arm the 0x20000
    // bit and, when the 0x200 gate is clear, walk the field_0xE8 table
    // arming the 0x1 bit of the event-window halfword for type-6 entries.
    u32 flag1;
    u32 flag2;
    if ((this->field_0x5C & 0x4) == 0) {
        return;
    }
    if (this->field_0x5C & 0x40) {
        // Drain the CX stream: keep pumping 0x2000-byte chunks until the
        // decompressor reports exhaustion, then reset the walk cursor.
        for (;;) {
            s32 n = CXReadUncompLH(
                reinterpret_cast<CXUncompContextLH*>(this->mCxBuffer),
                reinterpret_cast<const void*>(this->field_0x124), 0x2000);
            if (n <= 0) {
                this->field_0x5C &= ~0x40;
                this->field_0x120 =
                    reinterpret_cast<UnkSeq120*>(this->field_0x11C);
                break;
            }
            this->field_0x124 += 0x2000;
        }
    }
    if (this->field_0x5C & 0x8) {
        // Color the scene window by the buffer's type halfword, then install
        // the +0x3C move-callback table (0x80530A88).
        EvtSeqData* buf = this->field_0xC4;
        s16 t = buf->field_0x44;
        if (t == 2) {
            gmScene->startFade(0,
                          ml::CCol4::white);
        } else if (t != 3) {
            gmScene->startFade(0,
                          ml::CCol4::black);
        }
        mMoveFunc = &CTaskREvtSequence::FinishSequence;
        flag1 = 1;
    } else {
        flag1 = 0;
    }
    if (flag1 != 0) {
        return;
    }
    this->field_0x5C |= 0x20000;
    if (this->field_0x5C & 0x200) {
        return;
    }
    UnkE8Table* e8 = this->field_0xE8;
    mMoveFunc = &CTaskREvtSequence::StartSequence;
    flag1 = 0;
    flag2 = 0;
    if (e8 != 0) {
        for (u32 j = 0;
             j < this->field_0xC4->field_0x38;
             j++) {
            // Retail reloads the table base through the field each iteration.
            UnkE8Table* entry = static_cast<UnkE8Table*>(this->field_0xE8->At(j));
            switch (entry->field_0xA) {
            case UnkE8Table::EVT_SEQ_ENTRY_TYPE_BGM_STOP:
                if (entry->field_0x8 == 0) {
                    flag2 = 1;
                }
                flag1 = 1;
                break;
            case UnkE8Table::EVT_SEQ_ENTRY_TYPE_WINDOW_FLAG_6:
                gEventWindowFlags |= 1;
                break;
            }
        }
    }
    // Fade the BGM back in unless both walk flags were raised while the
    // event manager was already ready.
    if (flag1 == 0 || flag2 == 0 || isEventPending() != 0) {
        MenuSnd_StopSlot0Clear_9318(0, 0.16666667f);
        MenuSnd_StopSlot1_9424(0.16666667f);
        cf::CfGameManager::clearBdatTextEntries();
    }
    if (isEventPending() != 0) {
        gmPauseFlags |= 0x800000;
        cf::CfGameManager::stubEmptyD(0x1000, 1);
        CtrlWork::setDisabled(1);
    }
}

void cf::CTaskREvtSequence::StartSequence() {
    // Event-sequence start. Aborts while CfGameManager is busy or any
    // realtime-event entry reports busy (isBusy). Then: optional BGM
    // stream kick for the field_0xE0 subtitle table, id-halfword publish,
    // three manager object-list reset walks, a state-list ready scan (arms/
    // clears the 0x10000/0x8000 presentation bits), per-entry start/advance
    // dispatch, and the ptmf-table + fade setup tail.
    if (cf::CfGameManager::isSceneLoading() != 0) {
        return;
    }
    char buf[0x20];
    // Running length is kept in memory between the strcat calls (retail
    // spills it; the total itself is never consumed).
    volatile u32 len;
    {
        for (u32 n = 0; n < mEvtList.size(); n++) {
            cf::CREvtObj* e = mEvtList[n];
            if (e->isBusy()) {
                return;
            }
        }
    }
    if (this->field_0xE0 != 0) {
        // Build "<base><suffix 0x45><subtitle name>" and stream it as BGM at
        // the sequence's volume scale, picking the alloc handle from the
        // buffer's memory-bank flag bits.
        const char* base = evtGetBaseNameAddr();
        len = strlen(base);
        strcpy(buf, base);
        const char* sfx = &lbl_eu_80503098[0x45];
        u32 l2 = strlen(sfx);
        strcat(buf, sfx);
        len = len + l2;
        const char* tail = this->field_0xE0->mName;
        u32 l3 = strlen(tail);
        strcat(buf, tail);
        len = len + l3;
        u32 handle = gmScene->getBaseHandle();
        if ((this->field_0xC4->field_0x4C &
             1) != 0) {
            handle = static_cast<u32>(mtl::MemManager::getHandleMEM1());
        }
        if ((this->field_0xC4->field_0x4C &
             0x20) != 0) {
            handle = static_cast<u32>(mtl::MemManager::getHandleMEM2());
        }
        f32 vol = evtCalcStreamVolume() * 0.7f;
        CTaskGame_openStream(1, buf, vol, handle, 1, 0, 0);
    }
    // Publish the scene fade value, then the id halfword pair (only when
    // both are non-negative; the second consumer re-reads the buffer).
    reinterpret_cast<EvtSeqScnView*>(gmScene)
        ->field_0x5C->field_0xD4 = 20.0f;
    EvtSeqData* pair = this->field_0xC4;
    if (pair->field_0x40 >= 0 && pair->field_0x42 >= 0) {
        cf::CfGameManager::func_80086B5C(
            (u16)pair->field_0x40, (u16)pair->field_0x42, 0);
        pair = this->field_0xC4;
        ((CTaskEnvironment*)getGlobalSda())->SetClock((u16)pair->field_0x40,
                      (u16)pair->field_0x42, 0);
    }
    // Walk 1+2: full reset (two virtual steps + flags-object arm) over the
   // getGimmickListHead list; single-step reset over the getGimmickList list.
    // The container base is node->field_0x8 - 0x3E9C (null maps to 0, so the
    // retail still dispatches through the fixed 0x3E9C page).
    {
        for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getGimmickListHead()->begin();
             it != cf::CfGameManager::getGimmickListHead()->end(); it++) {
            cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
            actor->setPointEnabled(0);
            actor->CfObjectModel_setModelVisible(0);
            if (actor->mSubObj98 != 0) {
                actor->mSubObj98->vfunc84(1);
            }
        }
    }
    {
        for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getGimmickList()->begin();
             it != cf::CfGameManager::getGimmickList()->end(); it++) {
            static_cast<cf::CfObjectActor*>(*it)->setPointEnabled(0);
        }
    }
    // Ready scan over the realtime-event list from the camera slot on: any
    // resolved type-1 entry arms bit 16 of the shared state (and clears the
    // fade-out gate); otherwise clear the arm bit.
    {
        u32 flag = 0;
        for (u32 i = spEvtSeqState->field_0xC4->field_0x28;
             i < spEvtSeqState->field_0xC4->field_0x20 + spEvtSeqState->field_0xC4->field_0x28; i++) {
            cf::CREvtModel* e = static_cast<cf::CREvtModel*>(spEvtSeqState->mEvtList[i]);
            if (e->mField14 == 1 && e->vfunc_0C() != 0) {
                flag = 1;
            }
        }
        if (flag != 0) {
            spEvtSeqState->field_0x5C |= 0x10000;
        } else {
            spEvtSeqState->field_0x5C &= ~0x8000u;
        }
        if (flag == 0) {
            // Nothing armed: stop the tasks on the third manager's object
            // list, then reset the minimap system.
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::spawnGimmickEntity()->begin();
                 it != cf::CfGameManager::spawnGimmickEntity()->end(); it++) {
                cf::CfObjectModel* model = static_cast<cf::CfObjectModel*>(*it);
                if (model->mSubObj98 != 0) {
                    model->mSubObj98->vfunc80(1);
                }
            }
            cf::CfMapEffectManager::setPointEnabled(0);
        }
    }
    if (isEventPending() != 0) {
        bindPadSubobjects(0);
    }
    // Start every realtime-event entry, run the event dispatch advance, then
    // tick them once.
    {
        for (u32 n = 0; n < mEvtList.size(); n++) {
            cf::CREvtObj* e = mEvtList[n];
            e->vfunc_04();
        }
    }
    cf::CREvtModelMap::disablePoints();
    DispatchObjs();
    {
        for (u32 n = 0; n < mEvtList.size(); n++) {
            cf::CREvtObj* e = mEvtList[n];
            e->vfunc_1C();
        }
    }
    REvtCam_ActivateTasks(1);
    REvtCam_ActivateLodTasks();
    // Select the move-callback table by whether the walk continues past this
    // sequence step, tint the scene window to the BGM volume, mark the scene
    // render-active, and clear the frame counter / arm the 0x400 gate.
    EvtSeqCC* cc = this->field_0xCC;
    u32 next = this->field_0xF8 + 1;
    if (next < cc->field_0x8) {
        mMoveFunc = &CTaskREvtSequence::UpdateSeqAlt;
    } else {
        mMoveFunc = &CTaskREvtSequence::UpdateSequence;
    }
    {
        gmScene->startFade(0xF, ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    }
    gmScene->setPalFixFlag(1);
    this->field_0x104 = 0;
    this->field_0x5C |= 0x400;
}

bool cf::CREvtObj::isBusy() { return false; }

void cf::CTaskREvtSequence::UpdateSeqAlt() {
    // Event-sequence update (variant B): pump UpdateEvtTable, then the same
    // color/ptmf prologue as UpdateSequence. The walk-index snapshots (retail
    // r29/r28) are read before either branch so the 0x4-flag path can restore
    // them after the fade-counter increments.
    u32 cond;
    u32 snap104;
    u32 snap100;
    u32 cnt;
    u32 flag1;
    u32 flag2;
    UnkStateTable_D0* entry;
    UpdateEvtTable();
    if (cf::CfGameManager::isSceneLoading() != 0) {
        return;
    }
    if (this->field_0x5C & 0x8) {
        EvtSeqData* buf = this->field_0xC4;
        s16 t = buf->field_0x44;
        if (t == 2) {
            gmScene->startFade(0,
                          ml::CCol4::white);
        } else if (t != 3) {
            gmScene->startFade(0,
                          ml::CCol4::black);
        }
        mMoveFunc = &CTaskREvtSequence::FinishSequence;
        flag1 = 1;
    } else {
        flag1 = 0;
    }
    if (flag1 != 0) {
        return;
    }
    // The shared-state pointer is read once here (retail hoists the sda
    // load above both snapshot loads); field_0x100 is read once into `cnt`
    // and reused across the virtual-call walk for both compares.
    cf::CTaskREvtSequence* g = spEvtSeqState;
    snap104 = this->field_0x104;
    snap100 = this->field_0x100;
    if (g == 0) {
        flag2 = 1;
    } else {
        flag2 = (g->field_0x5C >> 18) & 1;
    }
    if (flag2 != 0) {
        gmScene->setTimeScale(0.00001f);
        cond = 0;
    } else {
        gmScene->setTimeScale(1.0f);
        UnkStateTable_D0* d0 = this->field_0xD0;
        entry = static_cast<UnkStateTable_D0*>(d0->At(this->field_0xF8));
        if (gmScene->getFrameDelta() > 0.0f) {
            this->field_0x104 += 1;
            this->field_0x100 += 1;
        }
        cond = this->field_0x100 >= entry->field_0xC;
    }
    if (cond != 0) {
        if ((this->field_0x5C & 0x4) == 0) {
            // Fade-in path: undo any fade-counter bump and arm the 0x800 bit.
            gmScene->setTimeScale(0.00001f);
            this->field_0x104 = snap104;
            this->field_0x5C |= 0x800;
            this->field_0x100 = snap100;
        } else {
            // Advance path: clear the 0x1000 gate, drain the CX stream,
            // advance the walk index and dispatch, then swap the ptmf table
            // depending on whether the walk index is exhausted.
            this->field_0x5C &= ~0x1000u;
            gmScene->setTimeScale(1.0f);
            for (;;) {
                s32 n = CXReadUncompLH(
                    reinterpret_cast<CXUncompContextLH*>(this->mCxBuffer),
                    reinterpret_cast<const void*>(this->field_0x124), 0x2000);
                if (n <= 0) {
                    this->field_0x5C &= ~0x40;
                    this->field_0x120 =
                        reinterpret_cast<UnkSeq120*>(this->field_0x11C);
                    break;
                }
                this->field_0x124 += 0x2000;
            }
            this->field_0xF8 += 1;
            DispatchObjs();
            EvtSeqCC* cc = this->field_0xCC;
            if (this->field_0xF8 + 1 < cc->field_0x8) {
                mMoveFunc = &CTaskREvtSequence::UpdateSeqAlt;
            } else {
                mMoveFunc = &CTaskREvtSequence::UpdateSequence;
            }
        }
    } else {
        cnt = this->field_0x100;
        if ((s32)cnt >= 1 && (this->field_0x5C & 0x400000) == 0) {
            for (u32 n = 0; n < mEvtList.size(); n++) {
                cf::CREvtObj* e = mEvtList[n];
                e->vfunc_08();
            }
            this->field_0x5C |= 0x100000;
        }
        if ((s32)cnt >= 2 && (this->field_0x5C & 0x200000) == 0) {
            EvtSeqCC* cc = this->field_0xCC;
            if (this->field_0xF8 + 1 < cc->field_0x8) {
                AdvanceSequence(this->field_0xF8 + 1);
            }
            this->field_0x5C |= 0x200000;
        }
    }
    {
        for (u32 n = 0; n < mEvtList.size(); n++) {
            cf::CREvtObj* e = mEvtList[n];
            e->vfunc_1C();
        }
    }
    if (cond != 0) {
        REvtCam_ActivateTasks(1);
    }
    if (cond != 0 || this->field_0x109 != 0) {
        RefreshEventLod();
    }
    this->field_0x109 = 0;
    if (cond != 0) {
        REvtCam_ActivateLodTasks();
    }
    this->field_0x114 = 0;
}

void cf::CREvtObj::vfunc_08() {}

void cf::CTaskREvtSequence::UpdateSequence() {
    // Main event-sequence update: run the CX pump + event dispatch
    // (EvtSeqUpdateEvtTable), then (unless CfGameManager is busy) color the scene
    // window and install a move-callback table when the 0x8 flag is set,
    // otherwise advance the event walk (fade the scene, bump the counters,
    // compare the walk index against the table entry) and dispatch the
    // realtime-event list. `less` (retail r31) is the signed walk-index <
    // entry-limit comparison used twice at the end.
    UpdateEvtTable();
    if (cf::CfGameManager::isSceneLoading() != 0) {
        return;
    }
    bool flag1;
    if (this->field_0x5C & 0x8) {
        EvtSeqData* buf = this->field_0xC4;
        s16 t = buf->field_0x44;
        if (t == 2) {
            gmScene->startFade(0,
                          ml::CCol4::white);
        } else if (t != 3) {
            gmScene->startFade(0,
                          ml::CCol4::black);
        }
        mMoveFunc = &CTaskREvtSequence::FinishSequence;
        flag1 = true;
    } else {
        flag1 = false;
    }
    if (flag1 != 0) {
        return;
    }
    // flag2: co-op presentation bit (1 when the shared state is absent).
    u32 flag2;
    if (spEvtSeqState == 0) {
        flag2 = 1;
    } else {
        flag2 = (spEvtSeqState->field_0x5C >> 18) & 1;
    }
    // cond (retail r31): unsigned field_0x100 >= entry->field_0xC, kept in a
    // callee-saved register across the walks and re-tested before BB38.
    u32 cond;
    if (flag2 != 0) {
        gmScene->setTimeScale(0.00001f);
        cond = 0;
    } else {
        gmScene->setTimeScale(1.0f);
        UnkStateTable_D0* d0 = this->field_0xD0;
        UnkStateTable_D0* entry = static_cast<UnkStateTable_D0*>(d0->At(this->field_0xF8));
        if (gmScene->getFrameDelta() > 0.0f) {
            this->field_0x104 += 1;
            this->field_0x100 += 1;
        }
        cond = this->field_0x100 >= entry->field_0xC;
    }
    if (cond != 0) {
        mMoveFunc = &CTaskREvtSequence::FinishSequence;
    } else {
        if ((s32)this->field_0x100 >= 1) {
            if ((this->field_0x5C & 0x400000) == 0) {
                for (u32 n = 0; n < mEvtList.size(); n++) {
                    mEvtList[n]->vfunc_08();
                }
                this->field_0x5C |= 0x400000;
            }
        }
    }
    {
        for (u32 n = 0; n < mEvtList.size(); n++) {
            cf::CREvtObj* e = mEvtList[n];
            e->vfunc_1C();
        }
    }
    // Final fade-out check recomputes the table entry locally (retail does
    // not reuse the flag2-branch pointer here).
    {
        UnkStateTable_D0* d0 = this->field_0xD0;
        UnkStateTable_D0* entry = static_cast<UnkStateTable_D0*>(d0->At(this->field_0xF8));
        if ((u32)this->field_0x100 >=
            (u32)(entry->field_0xC - 0xF)) {
            if ((this->field_0x5C & 0x800000) == 0) {
                EvtSeqData* buf = this->field_0xC4;
                s16 t = buf->field_0x44;
                if (t == 2) {
                    gmScene->startFade(0xF,
                                  ml::CCol4::white);
                } else if (t != 3) {
                    gmScene->startFade(0xF,
                                  ml::CCol4::black);
                }
                this->field_0x5C |= 0x800000;
            }
        }
    }
    if (cond != 0) {
        RefreshEventLod();
    }
    this->field_0x114 = 0;
}

void cf::CTaskREvtSequence::FinishSequence() {
    // Publish the id halfwords to CfGameManager and the global-sda consumer,
    // arm the reload counter, reset the scene fade value, and (once the event
    // manager is up and the presentation flag is clear) push a flat fade vec
    // into the scene. Then run the sequence teardown chain and, if the camera
    // manager holds a live player object, restore its fov/position floats.
    cf::CfGameManager::func_80086B5C(this->field_0x116,
                                     this->field_0x118, 0);
    ((CTaskEnvironment*)getGlobalSda())->SetClock(this->field_0x116, this->field_0x118, 0);
    seedReloadTmr(this->field_0x134);
    EvtSeqScnView* scene = reinterpret_cast<EvtSeqScnView*>(gmScene);
    scene->field_0x5C->field_0xD4 = 5.0f;
    if (isEventPending() != 0 && (gmPauseFlags & 0x01000000) == 0) {
        gmScene->startFade(0xF, ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    }
    // Cast keeps MWCC from inlining the empty sibling stub (tiny body).
    StopSequence();
    evtGetManagerAddr();
    evtTeardownActive();
    // The retail re-fetches the camera manager between each gate; keep the
    // calls separate so MWCC emits the four real bl's.
    if (cf::CfGameManager::getCameraDataBlock() != 0) {
        if (cf::CfGameManager::getCameraDataBlock()->mCamera != 0) {
            cf::CfGameManager::getCameraDataBlock()->setFov(30.0f);
            // Local keeps the player object in one register (retail reuses r3
            // across the two float stores and the ScnCamDepthUp call).
            CScnItemCamera* player = cf::CfGameManager::getCameraDataBlock()->mCamera;
            player->mNearZ = 0.1f;
            player->mFarZ = 85000.0f;
            ScnCamDepthUp(player);
        }
    }
}

void cf::CTaskREvtSequence::AdvanceSequence(u32 idx) {
    // Event-sequence advance: if the sequence file handle is idle, clear the
    // 0x4 flag, select the entry at `idx` in the field_0xD0 table, and either
    // advance the field_0x120 walk cursor or (re)load the sequence file into
    // the arena. `aligned` rounds the entry size up to a 0x800 boundary.
    // When `idx` is nonzero, also refresh matching realtime-event entries
    // (name-data word +0x30 == idx) via vfunc_24.
    if (this->field_0xFC != 0) {
        return;
    }
    u32 flags = this->field_0x5C & ~0x4;
    this->field_0x5C = flags;
    UnkStateTable_D0* d0 = this->field_0xD0;
    UnkStateTable_D0* entry =
        static_cast<UnkStateTable_D0*>(d0->At(idx));
    UnkSeq120* adv = this->field_0x120;
    if (adv != 0 && adv->field_0x28 != 0) {
        this->field_0x120 = (UnkSeq120*)((u8*)adv + adv->field_0x28);
        this->field_0x5C = flags | 0x4;
    } else {
        u32 alloc = (u32)getEvtMemSlot(this->field_0x130 == 0);
        this->field_0x11C = alloc;
        s32 size = entry->field_0x10;
        s32 rem = size % 0x800;
        s32 aligned = size;
        if (rem != 0) {
            aligned = size + (0x800 - rem);
        }
        u32 endAddr = alloc + this->field_0x128 - aligned;
        IWorkEvent* evt = this;
        this->field_0xFC = CDeviceFile::readCommonArchiveFile(
            endAddr, this->mPath.c_str(), evt, entry->field_0x14,
            entry->field_0x10);
        CDeviceFile::tryUpdateJobPriority(
            this->field_0xFC, 2);
    }
    if (idx != 0) {
        for (s32 k = 0; k < spEvtSeqState->field_0x110; k++) {
            cf::CREvtModel* e = spEvtSeqState->field_0x10C[k];
            if ((u32)idx == e->mPtr1C->mField30) {
                e->vfunc_24();
            }
        }
    }
}

void cf::CREvtModel::vfunc_24() {}

void cf::CTaskREvtSequence::DispatchObjs() {
    // Event-sequence dispatch. The walk header's bind lists are cached into
    // the object (0x23C-0x24C), then the camera/model/effect/light lists are
    // walked feeding each realtime-event object its data: the bind's data
    // index selects a 0x14-byte entry whose +0xC offset locates the object's
    // data inside the walk block (none when the index is -1). `n` is the
    // running list index carried across the loops.
    u32 i;
    UnkStateTable_D0* entry;
    UnkSeq120* walk;
    u32 n = 0;
    this->field_0x100 = 0;
    u32 idx = this->field_0xF8;
    UnkStateTable_D0* table = this->field_0xD0;
    walk = this->field_0x120;
    entry = static_cast<UnkStateTable_D0*>(table->At(idx));
    this->field_0x24C = walk->GetData<UnkStateEntry_E4>(walk->field_0x14);
    this->field_0x23C = walk->GetBindList<EvtSeqModelBind>(walk->field_0x18);
    this->field_0x240 = walk->GetBindList<EvtSeqEffectBind>(walk->field_0x1C);
    this->field_0x244 = walk->GetBindList<EvtSeqCamBind>(walk->field_0x20);
    this->field_0x248 = walk->GetBindList<EvtSeqLightBind>(walk->field_0x24);

    // Cameras: a -1 entry limit is back-filled from the camera.
    for (i = 0; i < this->field_0xC4->field_0x28; i++) {
        u32 dataIdx = this->field_0x244[i].mDataIdx;
        nw4r::g3d::ResFileData* data;
        if (dataIdx == 0xFFFFFFFF) {
            data = NULL;
        } else {
            data = walk->GetData<nw4r::g3d::ResFileData>(this->field_0x24C[dataIdx].field_0x0C);
        }
        static_cast<CREvtCamera*>(mEvtList[n])->setupEvent(data, &this->field_0x244[i]);
        if (entry->field_0xC == 0xFFFFFFFF) {
            entry->field_0xC = static_cast<CREvtCamera*>(mEvtList[n])->mField43C;
        }
        n++;
    }
    // Models.
    for (i = 0; i < this->field_0xC4->field_0x20; i++) {
        u32 dataIdx = this->field_0x23C[i].mDataIdx;
        nw4r::g3d::ResFileData* data;
        if (dataIdx == 0xFFFFFFFF) {
            data = NULL;
        } else {
            data = walk->GetData<nw4r::g3d::ResFileData>(this->field_0x24C[dataIdx].field_0x0C);
        }
        static_cast<cf::CREvtModel*>(mEvtList[n++])->setEventData(data, &this->field_0x23C[i]);
    }
    // Effects.
    for (i = 0; i < this->field_0xC4->field_0x24; i++) {
        u32 dataIdx = this->field_0x240[i].mDataIdx;
        nw4r::g3d::ResFileData* data;
        if (dataIdx == 0xFFFFFFFF) {
            data = NULL;
        } else {
            data = walk->GetData<nw4r::g3d::ResFileData>(this->field_0x24C[dataIdx].field_0x0C);
        }
        static_cast<CREvtEffect*>(mEvtList[n++])->initModel(data, &this->field_0x240[i]);
    }
    // Lights (only when the sequence has a light table).
    if (this->field_0xEC != 0) {
        for (i = 0; i < this->field_0xC4->field_0x34; i++) {
            u32 dataIdx = this->field_0x248[i].mDataIdx;
            const char* data;
            if (dataIdx == 0xFFFFFFFF) {
                data = NULL;
            } else {
                data = walk->GetData<const char>(this->field_0x24C[dataIdx].field_0x0C);
            }
            static_cast<CREvtLight*>(mEvtList[n++])->setResource(
                data, &this->field_0x248[i]);
        }
    }
    // Movies.
    for (i = 0; i < this->field_0xC4->field_0x48; i++) {
        EvtMovie_TogglePlayback_4BA4(static_cast<CREvtMovie*>(mEvtList[n++]));
    }

    // Apply the entry's scene / fade flags: arm or clear the scene bit 0x4,
    // restore the BGM volume and arm the culling state, then clear bits
    // 8-11 of the object flag word. Retail re-reads the flag word into a
    // scratch register for each test (no cached local).
    if (entry->field_0x38 & 1) {
        reinterpret_cast<EvtSeqScn7C*>(gmScene)->field_0x7C[0] |= 4;
    }
    if (entry->field_0x38 & 2) {
        reinterpret_cast<EvtSeqScn7C*>(gmScene)->field_0x7C[0] &= ~4u;
    }
    if (0.0f != entry->field_0x3C) {
        MaruShadowStoreGlobalFloat(entry->field_0x3C);
    }
    cf::CTaskCulling::setOccDisabled((entry->field_0x38 >> 3) & 1);
    this->field_0x5C &= ~0xF00000;
}

void* EvtSeqResolveListEntryAddr(int idx) {
    cf::CTaskREvtSequence* p = spEvtSeqState;
    UnkStateEntry_E4* list = p->field_0xE4;
    if (list == 0) {
        return 0;
    }
    return (u8*)p->field_0xC4 + list[idx].field_0x0C;
}

IEffectAct* EvtSeqFindEventByNameData(u32 nameId) {
    // Walk the realtime-event list; the first entry whose name-data id matches
    // `nameData` is asked to resolve (vtable+0x14), and the resolved object's
    // vtable+0xA8 result is returned. The walk bounds are re-read from the
    // shared state in the loop header each iteration (retail reloads
    // spEvtSeqState there and reuses it for the entry load).
    for (u32 i = spEvtSeqState->field_0xC4->field_0x28;
         i < spEvtSeqState->field_0xC4->field_0x20 + spEvtSeqState->field_0xC4->field_0x28; i++) {
        cf::CREvtModel* entry = static_cast<cf::CREvtModel*>(spEvtSeqState->mEvtList[i]);
        if (nameId == entry->mPtr1C->mNameId) {
            if (entry->vfunc_0C() != 0) {
                return entry->vfunc_0C()->vfuncA8();
            }
        }
    }
    return 0;
}

CScnItemModel* cf::CREvtModel::vfunc_0C() { return mModel; }

int EvtSeqGetCounter100() {
    cf::CTaskREvtSequence* p = spEvtSeqState;
    if (p == 0) {
        return 0;
    }
    return p->field_0x100;
}

u32 EvtSeqGetEntryLimit() {
    cf::CTaskREvtSequence* p = spEvtSeqState;
    if (p == 0) {
        return 0;
    }
    UnkStateTable_D0* arr = p->field_0xD0;
    u32 idx = p->field_0xF8;
    UnkStateTable_D0* entry = static_cast<UnkStateTable_D0*>(arr->At(idx));
    return entry->field_0xC;
}

int EvtSeqGetCounter104() {
    cf::CTaskREvtSequence* p = spEvtSeqState;
    if (p == 0) {
        return 0;
    }
    return p->field_0x104;
}

int EvtSeqGetWalkIndex() {
    cf::CTaskREvtSequence* p = spEvtSeqState;
    if (p == 0) {
        return 0;
    }
    return p->field_0xF8;
}

void cf::CTaskREvtSequence::Init() {
    field_0x12C = MaruShadowLoadGlobalFloat();
    // Install the move callback (3-word ptmf at +0x3C) from the .data table.
    // Pointer-walk (*src++) so MWCC folds the base addi into the first load
    // (retail emits lwzu + lwz / stw,stw / lwz,stw). Value locals are declared
    // before the pointer so the allocator assigns w0/w1 the low scratch regs
    // (retail: lwzu r3 / lwz r0 / lis r4).
    mMoveFunc = &CTaskREvtSequence::BootSequence;
}

void cf::CTaskREvtSequence::Term() {
    // Clear the scene's byte flag, then run the sequence teardown callback if
    // the 0x115 gate is clear. EvtSeqStopSequence's stub body is empty, so call it
    // through a cast to stop MWCC from inlining/eliding the call.
    gmScene->setPalFixFlag(0);
    if (field_0x115 == 0) {
        StopSequence();
    }
    CTaskCulling::setOccDisabled(0);
    gEventSequenceFlags &= ~0x40;
    MaruShadowStoreGlobalFloat(field_0x12C);
}

// Event-sequence teardown (retail EvtSeqStopSequence, the body behind
// cf::CTaskREvtSequence::Term): stop the VI pipeline, reset every manager
// list, cancel pending async file loads, drain the realtime-event entry
// array, apply BGM/fade events from the sequence buffer, then release the
// scene callback and restore task-manager state.
void cf::CTaskREvtSequence::StopSequence() {
    CDeviceVI::waitForDrawDone();
    this->field_0x115 = 1;
    if (isEventPending() != 0) {
        gmPauseFlags &= ~0x00800000u;
        cf::CfGameManager::stubEmptyD(0x1000, 0);
    }
    cf::CREvtModelMap::enablePoints();
    if (this->field_0x10C != 0) {
        mtl::MemManager::deallocate(this->field_0x10C);
        this->field_0x10C = 0;
    }
    reinterpret_cast<EvtSeqMgrTaskView*>(evtGetManagerAddr())->field_0x1B8 = 1;
    // Walk 1: full two-step reset + flags-object arm over the manager's
    // object list. Container base is node->field_0x8 - 0x3E9C (null maps to
    // 0 so dispatch still happens through the fixed page).
    {
        for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getGimmickListHead()->begin();
             it != cf::CfGameManager::getGimmickListHead()->end(); it++) {
            cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
            actor->setPointEnabled(1);
            actor->CfObjectModel_setModelVisible(1);
            if (actor->mSubObj98 != 0) {
                actor->mSubObj98->vfunc84(0);
            }
        }
    }
    // Walk 2: single-step reset over the second manager object list.
    {
        for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getGimmickList()->begin();
             it != cf::CfGameManager::getGimmickList()->end(); it++) {
            static_cast<cf::CfObjectActor*>(*it)->setPointEnabled(1);
        }
    }
    // Stop the tasks on the third list unless presentation mode is armed and
    // the shared event state has bit 16 set.
    if ((gmPauseFlags & 0x01000000) != 0 ||
        (spEvtSeqState->field_0x5C & 0x00010000) == 0) {
        for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::spawnGimmickEntity()->begin();
             it != cf::CfGameManager::spawnGimmickEntity()->end(); it++) {
            cf::CfObjectModel* model = static_cast<cf::CfObjectModel*>(*it);
            if (model->mSubObj98 != 0) {
                model->mSubObj98->vfunc80(0);
            }
        }
        cf::CfMapEffectManager::setPointEnabled(1);
    }
    if (isEventPending() != 0) {
        bindPadSubobjects(1);
    }
    // Cancel the three async file loads (direct read / common archive /
    // sequence chunk); cancelling the archive also drops its buffer.
    if (this->field_0xB8 != 0) {
        CDeviceFile::cancel(
            this->field_0xB8);
        this->field_0xB8 = 0;
    }
    if (this->field_0xBC != 0) {
        CDeviceFile::cancel(
            this->field_0xBC);
        this->field_0xBC = 0;
        this->field_0xC4 = 0;
    }
    if (this->field_0xFC != 0) {
        CDeviceFile::cancel(
            this->field_0xFC);
        this->field_0xFC = 0;
    }
    if (this->field_0xC4 != 0) {
        // Drain pass: stop any live type-3 realtime entry; entries with flag
        // bit 7 also get their release callback and are removed from the
        // list. Repeat while anything was removed. The array base is
        // re-read through self on every access (retail addressing).
        bool removed;
        u32 i;
        u32 off;
        do {
            removed = false;
            for (i = 0, off = 0; i < mEvtList.size(); i++, off += 4) {
                cf::CREvtModel* e = static_cast<cf::CREvtModel*>(mEvtList[i]);
                if (e != 0 && e->mType == 3) {
                    e->reset();
                    removed = true;
                    if ((e->mFlags & 0x80) != 0) {
                        delete mEvtList[i];
                        mEvtList[i] = 0;
                    }
                }
            }
        } while (removed);
        REvtCam_ActivateTasks(0);
        // Final sweep: release whatever remains.
        for (i = 0, off = 0; i < mEvtList.size(); i++, off += 4) {
            if (mEvtList[i] != 0) {
                delete mEvtList[i];
                mEvtList[i] = 0;
            }
        }
        // LOD table: re-arm each active row through CTaskLOD.
        for (u32 j = 0;
             j < this->field_0xC4->field_0x38;
             j++) {
            UnkBB38Table* t = static_cast<UnkBB38Table*>(this->field_0xF0->At(j));
            u8 b = t->field_0x9;
            if (b != 0 && b != 0xFF) {
                CTaskLOD::activateLOD(t->field_0xA);
            }
        }
        // BGM/fade event rows: only when the fade-out gate bit is clear and
        // a duration table is loaded.
        if ((this->field_0x5C & 0x00400000) == 0) {
            if (this->field_0x108 == 0 && this->field_0xE8 != 0) {
                for (u32 k = 0;
                     k < this->field_0xC4
                             ->field_0x38;
                     k++) {
                    UnkE8Table* e = static_cast<UnkE8Table*>(this->field_0xE8->At(k));
                    u16 id = e->field_0x8;
                    if (id != 0 && (s32)id >= (s32)this->field_0x104) {
                        u8 ty = e->field_0xA;
                        if (ty == UnkE8Table::EVT_SEQ_ENTRY_TYPE_BGM_SET ||
                            ty == UnkE8Table::EVT_SEQ_ENTRY_TYPE_BGM_RESTART) {
                            if (ty == UnkE8Table::EVT_SEQ_ENTRY_TYPE_BGM_RESTART) {
                                // Gate halfword: 0 always plays, 1 plays when
                                // the DBC gate misses, 2 plays when it hits.
                                u16 gate = e->field_0xE;
                                bool play = false;
                                if (gate == 0) {
                                    play = true;
                                } else if (gate == 1) {
                                    u32 cond = spEvtSeqState != 0 &&
                                               cf::CfGameManager::getCurrentSlotIndex() == 4;
                                    if (cond == 0) {
                                        play = true;
                                    }
                                } else if (gate == 2) {
                                    u32 cond = spEvtSeqState != 0 &&
                                               cf::CfGameManager::getCurrentSlotIndex() == 4;
                                    if (cond != 0) {
                                        play = true;
                                    }
                                }
                                if (!play) {
                                    continue;
                                }
                            }
                            // Negative duration means a fixed volume;
                            // otherwise convert frames to seconds.
                            f32 f1;
                            s16 dur = e->field_0xC;
                            if (dur < 0) {
                                f1 = 1.0f;
                            } else {
                                f1 = (f32)dur * CDeviceVI::getSecPerFrame();
                            }
                            if (ty == UnkE8Table::EVT_SEQ_ENTRY_TYPE_BGM_SET) {
                                MenuSnd_SetBGM_89034(
                                    reinterpret_cast<const char*>(&e->field_0x10),
                                    1, f1, 1.0f);
                            } else {
                                MenuSnd_RestartBGM_88D34(
                                    reinterpret_cast<const char*>(&e->field_0x10),
                                    1, f1, 1.0f);
                            }
                        }
                    }
                }
            }
            // Type-tag pass: rows tagged 4/6 set/clear the event-window bit.
            if (this->field_0xE8 != 0) {
                u16 bits = gEventWindowFlags;
                for (u32 k = 0;
                     k < this->field_0xC4
                             ->field_0x38;
                     k++) {
                    UnkE8Table* e = static_cast<UnkE8Table*>(this->field_0xE8->At(k));
                    u8 ty = e->field_0xA;
                    if (ty == UnkE8Table::EVT_SEQ_ENTRY_TYPE_WINDOW_FLAG_SET) {
                        bits |= 1;
                    } else if (ty == UnkE8Table::EVT_SEQ_ENTRY_TYPE_WINDOW_FLAG_6) {
                        bits &= ~1u;
                    }
                    gEventWindowFlags = bits;
                }
            }
        }
    }
    // Presentation mode fades the BGM out; otherwise only reset the screen
    // dimmer once the event manager is up.
    if ((this->field_0x5C & 0x00400000) != 0) {
        if ((gmPauseFlags & 0x01000000) == 0) {
            CTaskGame_resetStream();
        }
        MenuSnd_StopSlot0Clear_9318(0, 0.0f);
        MenuSnd_StopSlot1_9424(0.0f);
    } else {
        if (isEventPending() != 0 && (gmPauseFlags & 0x01000000) == 0) {
            CTaskGame_resetStream();
        }
    }
    // Push a flat black fade into the scene when no sequence data remains.
    if (isEventPending() == 0 && this->field_0xC4 != 0 &&
        this->field_0xC4->field_0x44 == 3) {
        gmScene->startFade(0,
                      ml::CCol4::black);
    }
    if (this->field_0xC0 != 0) {
        mtl::MemManager::deallocate(this->field_0xC0);
        this->field_0xC0 = 0;
    }
    // Detach the render callback (+0x58 IScnRender sub-object) and shut down
    // the shared menu-text state.
    if ((this->field_0x5C & 0x08000000) != 0) {
        if (this != 0) {
            gmScene->removeRenderCB(
                this);
        }
        __dt__80261B1C();
    }
    freeEvtMemAll();
    cf::CfGameManager::finalizeGameState();
    if (cf::CfGameManager::getGameSubManager() != nullptr) {
        if (cf::CfGameManager::getGameSubManager()->mEnvLgtCtrl != nullptr) {
            IScnEnvCtl* fx = cf::CfGameManager::getGameSubManager()->mEnvLgtCtrl;
            fx->scnLgtSetFlag31(1);
        }
    }
    if (isEventPending() != 0) {
        CtrlWork::setDisabled(0);
    }
    CtrlWork::setRestrict(0);
    CGame::setTaskManagerUpdateCount(1);
    this->field_0xC4 = 0;
    if ((this->field_0x5C & 0x04000000) != 0) {
        updateScnCounter__FUl(0);
    }
    if (MiniMapHasGlobalData() == 0) {
        if (isEventPending() == 0 &&
            strstr(this->mPath.c_str(), &lbl_eu_80503098[0x49]) == 0) {
            CUICfManager_createQueuedMenus();
        }
    }
    if ((this->field_0x5C & 0x00040000) != 0) {
        if (isVisionMenuActive() == 0) {
            UIBattleCreateVisionMenu(0);
        }
        if (EneSt_GetSingleton() == 0) {
            CUICfManager_queueEventMenu();
        }
    }
}

void cf::CTaskREvtSequence::Draw() {}

bool cf::CTaskREvtSequence::OnFileEvent(CEventFile* ev) {
    // Async file-event handler for the three CDeviceFile handles (0xB8 direct
    // read, 0xBC common-archive read, 0xFC sequence-chunk read). A load event
    // (field_00 == 1) releases the handle's buffer, publishes the language
    // entry / fade state, or arms the CX streaming-uncompression context.
    if (ev->mFileHandle == this->field_0xB8) {
        if (ev->unk0 == 1) {
            this->field_0x5C |= 0x1;
            CFileHandle* h = this->field_0xB8;
            this->field_0xC0 = static_cast<UnkFileHeader*>(h->getData());
            EvtSeqXorSeqBuffer(ev->mName,
                static_cast<EvtC450Buf*>(ev->field_10), 0x800);
        }
        this->field_0xB8 = 0;
        return true;
    }
    if (ev->mFileHandle == this->field_0xBC) {
        if (ev->unk0 == 1) {
            this->field_0x5C |= 0x2;
            EvtSeqXorSeqBuffer(ev->mName,
                static_cast<EvtC450Buf*>(ev->field_10), 0xFFFFFFFF);
            s32 lang = CDeviceSC::getLanguage();
            if ((u8)lang > 5) {
                lang = 1;
            }
            EvtSeqData* buf = this->field_0xC4;
            u32 v = buf->field_0x50[lang].field_0x0;
            if (lang <= 5 && v < ev->field_14) {
                this->field_0x5C |= 0x10;
                // Upcast to the +0x58 IScnRender secondary base (MWCC
                // null-guards the adjustment).
                IScnRender* cb = this;
                gmScene->addRenderCB(cb, 0x12, 0);
                TextState_Init(gmScene->getView(-1));
                TextState_Reset((int)((u8*)this->field_0xC4 + v));
            }
        }
        this->field_0xBC = 0;
        return true;
    }
    if (ev->mFileHandle == this->field_0xFC) {
        if (ev->unk0 == 1) {
            this->field_0x5C |= 0x4;
            this->field_0x130 = this->field_0x130 == 0 ? 1 : 0;
            memset(this->mCxBuffer, 0, 0x8a8);
            CXInitUncompContextLH(
                reinterpret_cast<CXUncompContextLH*>(this->mCxBuffer),
                reinterpret_cast<void*>(this->field_0x11C));
            this->field_0x5C |= 0x40;
            this->field_0x124 =
                reinterpret_cast<EvtSeqHandle8*>(this->field_0xFC)->field_0x8;
        }
        this->field_0xFC = 0;
        return true;
    }
    return false;
}

cf::CREvtModelObj* cf::CREvtModelObj::findSameName() {
    // Walk the realtime-event list (bounds clamped to the state limit); return
    // the first type-3 entry, other than self, whose name string matches
    // self's name (evtModelDataPtr -> field_0x1C + 0x10).
    cf::CTaskREvtSequence* st = spEvtSeqState;
    EvtSeqData* obj = st->field_0xC4;
    // Retail reads the count field directly (an inline size() gives a
    // 6-register swap).
    u32 limit = st->mEvtList.mCount;
    // MWCC allocates callee-saved registers in REVERSE declaration order:
    // entry (declared last) -> r27, i -> r28, end -> r29, name -> r30, and the
    // strength-reduced list offset -> r31, matching the retail build exactly.
    const char* nameEntry;
    u32 end;
    u32 i;
    cf::CREvtModel* entry;
    i = obj->field_0x28;
    end = i + obj->field_0x20;
    if (end > limit) {
        end = limit;
    }
    for (; i < end; i++) {
        entry = static_cast<cf::CREvtModel*>(spEvtSeqState->mEvtList[i]);
        if (entry->mField14 == 3 && entry != this) {
            nameEntry = (const char*)entry->evtModelDataPtr();
            if (strcmp((const char*)evtModelDataPtr(), nameEntry) == 0) {
                return static_cast<cf::CREvtModelObj*>(entry);
            }
        }
    }
    return 0;
}

int cf::CREvtModelObj::isSameNameBusy() {
    // Walk the realtime-event list (bounds clamped to the state limit); return
    // 1 for the first type-3 entry, other than this, whose name matches this's
    // name (evtModelDataPtr -> field_0x1C + 0x10) and that is busy (0x48/0x40).
    // Register allocation mirrors findSameName (list offset r31 ..
    // entry r27, this r26).
    const char* nameEntry;
    u32 end;
    u32 i;
    cf::CREvtModelObj* entry;
    cf::CTaskREvtSequence* st = spEvtSeqState;
    EvtSeqData* obj = st->field_0xC4;
    // Retail reads the count field directly (an inline size() gives a
    // 6-register swap).
    u32 limit = st->mEvtList.mCount;
    i = obj->field_0x28;
    end = i + obj->field_0x20;
    if (end > limit) {
        end = limit;
    }
    for (; i < end; i++) {
        entry = static_cast<cf::CREvtModelObj*>(spEvtSeqState->mEvtList[i]);
        if (entry->mField14 == 3 && entry != this) {
            nameEntry = (const char*)entry->evtModelDataPtr();
            if (strcmp((const char*)evtModelDataPtr(), nameEntry) == 0) {
                int busy =
                    entry->mAllocData != 0 || entry->mFileHandle != 0;
                if (busy) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

cf::CTaskREvtSequence* EvtSeqCreateTask(CProcess* parent, const char* name) {
    // Factory: construct the task in work memory and register it under
    // `parent`.
    cf::CTaskREvtSequence* obj =
        new (CWorkThreadSystem::getWorkMem()) cf::CTaskREvtSequence(name);
    obj->Regist(parent, false);
    return obj;
}

int EvtSeqResolveAnmChr(CScnItemAnim* anim, const char* name, s32* out) {
    // Walk the ResFile's character animations and look `name` up in each
    // animation's user data; the first hit publishes its first S32 value.
    int numAnmChr = anim->mResFile.GetResAnmChrNumEntries();
    for (int i = 0; i < numAnmChr; i++) {
        nw4r::g3d::ResAnmChr anmChr(ItemAnim_GetChr_E708(anim, i));
        nw4r::g3d::ResUserData userData(anmChr.GetResUserData());
        if (!userData.IsValid()) {
            continue;
        }
        nw4r::g3d::ResUserDataItem item = userData.GetResUserDataItem(name);
        if (!item.IsValid()) {
            break;
        }
        nw4r::g3d::ResUserDataItemData::ValueType type = item.GetValueType();
        u32 numData = item.GetNumData();
        *out = item.GetValueS32Array()[0];
        return 1;
    }
    return 0;
}

int EvtSeqResolveAnmChr2(CScnItemAnim* anim, const char* name, s32* out, s32* out2) {
    int numAnmChr = anim->mResFile.GetResAnmChrNumEntries();
    for (int i = 0; i < numAnmChr; i++) {
        nw4r::g3d::ResAnmChr anmChr(ItemAnim_GetChr_E708(anim, i));
        nw4r::g3d::ResUserData userData(anmChr.GetResUserData());
        if (!userData.IsValid()) {
            continue;
        }
        nw4r::g3d::ResUserDataItem item = userData.GetResUserDataItem(name);
        if (!item.IsValid()) {
            break;
        }
        nw4r::g3d::ResUserDataItemData::ValueType type = item.GetValueType();
        *out2 = item.GetNumData();
        *out = reinterpret_cast<s32>(item.GetValueS32Array());
        return 1;
    }
    return 0;
}

int EvtSeqFindResFloat(CScnItemAnim* anim, const char* name, f32* out) {
    int numAnmChr = anim->mResFile.GetResAnmChrNumEntries();
    for (int i = 0; i < numAnmChr; i++) {
        nw4r::g3d::ResAnmChr anmChr(ItemAnim_GetChr_E708(anim, i));
        nw4r::g3d::ResUserData userData(anmChr.GetResUserData());
        if (!userData.IsValid()) {
            continue;
        }
        nw4r::g3d::ResUserDataItem item = userData.GetResUserDataItem(name);
        if (!item.IsValid()) {
            break;
        }
        nw4r::g3d::ResUserDataItemData::ValueType type = item.GetValueType();
        u32 numData = item.GetNumData();
        *out = item.GetValueF32Array()[0];
        return 1;
    }
    return 0;
}

int EvtSeqFindResAddr(CScnItemAnim* anim, const char* name, s32* out) {
    int numAnmChr = anim->mResFile.GetResAnmChrNumEntries();
    for (int i = 0; i < numAnmChr; i++) {
        nw4r::g3d::ResAnmChr anmChr(ItemAnim_GetChr_E708(anim, i));
        nw4r::g3d::ResUserData userData(anmChr.GetResUserData());
        if (!userData.IsValid()) {
            continue;
        }
        nw4r::g3d::ResUserDataItem item = userData.GetResUserDataItem(name);
        if (!item.IsValid()) {
            break;
        }
        nw4r::g3d::ResUserDataItemData::ValueType type = item.GetValueType();
        *out = reinterpret_cast<s32>(item.GetValueString());
        return 1;
    }
    return 0;
}

int EvtSeqCheckRegionStatus(CScnItemAnim* anim) {
    // Gate on the global sda, then resolve a name string from the 0x80503098
    // pool at +0x5D and branch on the resulting status value against the
    // region code from Env_RegionCode (0/1/2): != 0 / != 1 / != 2 / == 2.
    if (getGlobalSda() == 0) {
        return 0;
    }
    s32 out = 0;
    const char* name = (const char*)lbl_eu_80503098;
    // Retail calls the sibling out of line; a direct call auto-inlines it
    // here (the retail inline budget is not reproduced yet), so the call
    // goes through a function-pointer cast.
    ((int(*)(CScnItemAnim*, const char*, s32*))EvtSeqResolveAnmChr)(anim, name + 0x5D, &out);
    getGlobalSda();
    int v = (int)Env_RegionCode();
    switch (out) {
    case 1:
        return v != 0;
    case 2:
        return v != 1;
    case 3:
        return v != 2;
    case 4:
        return v == 2;
    }
    return 0;
}

void cf::CTaskREvtSequence::UpdateEvtTable() {
    // Event-sequence update: arm the minimap/event gates, pump the CX stream,
    // then walk the field_0xE8 table for the entry matching field_0x104 and
    // dispatch its type (1/2/3/5/7) to the menu sound/BGM helpers. The frame
    // duration is scaled by getSecPerFrame when non-negative.
    if (MiniMapHasGlobalData() != 0) {
        MiniMapSetActiveFlag();
    }
    if (isEventPending() != 0) {
        cf::CfGameManager::stubEmptyD(0x1000, 1);
    }
    if (this->field_0x5C & 0x40) {
        s32 n = CXReadUncompLH(
            reinterpret_cast<CXUncompContextLH*>(this->mCxBuffer),
            reinterpret_cast<const void*>(this->field_0x124), 0x2000);
        if (n <= 0) {
            this->field_0x5C &= ~0x20;
            this->field_0x120 = reinterpret_cast<UnkSeq120*>(this->field_0x11C);
        } else {
            this->field_0x124 += 0x2000;
        }
    }
    IdTable_SeekIndex(this->field_0x104);
    if (this->field_0xE8 == 0) {
        return;
    }
    if (cf::CfGameManager::isSceneLoading() != 0) {
        return;
    }
    u32 i;
    for (i = 0; i < this->field_0xC4->field_0x38;
         i++) {
        UnkE8Table* entry = static_cast<UnkE8Table*>(this->field_0xE8->At(i));
        u16 id = entry->field_0x8;
        if (id == 0) {
            continue;
        }
        if (id != this->field_0x104) {
            continue;
        }
        f32 dur;
        if (entry->field_0xC < 0) {
            dur = 1.0f;
        } else {
            f32 fps = CDeviceVI::getSecPerFrame();
            dur = (f32)(s32)entry->field_0xC * fps;
        }
        u8 type = entry->field_0xA;
        switch (type) {
        case UnkE8Table::EVT_SEQ_ENTRY_TYPE_BGM_SET:
            MenuSnd_SetBGM_89034(reinterpret_cast<const char*>(
                              reinterpret_cast<u8*>(entry) + 0x10),
                          1, dur, 1.0f);
            this->field_0x108 = 1;
            break;
        case UnkE8Table::EVT_SEQ_ENTRY_TYPE_BGM_RESTART:
            if (entry->field_0xE == 0) {
                MenuSnd_RestartBGM_88D34(reinterpret_cast<const char*>(
                                  reinterpret_cast<u8*>(entry) + 0x10),
                              1, dur, 1.0f);
            } else {
                if (entry->field_0xE == 1) {
                    u32 c1 = (spEvtSeqState != 0) &&
                             (cf::CfGameManager::getCurrentSlotIndex() == 4);
                    if (c1 == 0) {
                        MenuSnd_RestartBGM_88D34(reinterpret_cast<const char*>(
                                          reinterpret_cast<u8*>(entry) + 0x10),
                                      1, dur, 1.0f);
                    }
                }
                if (entry->field_0xE == 2) {
                    u32 c2 = (spEvtSeqState != 0) &&
                             (cf::CfGameManager::getCurrentSlotIndex() == 4);
                    if (c2 != 0) {
                        MenuSnd_RestartBGM_88D34(reinterpret_cast<const char*>(
                                          reinterpret_cast<u8*>(entry) + 0x10),
                                      1, dur, 1.0f);
                    }
                }
            }
            cf::CfGameManager::clearBdatTextEntries();
            this->field_0x108 = 1;
            break;
        case UnkE8Table::EVT_SEQ_ENTRY_TYPE_BGM_STOP:
            MenuSnd_StopSlot0Clear_9318(0, dur);
            break;
        case UnkE8Table::EVT_SEQ_ENTRY_TYPE_SLOT_VOLUME:
            MenuSnd_PushSlotVolume_896C(0, 0, 0.01f * (f32)(s32)entry->field_0x10,
                          dur);
            MenuSnd_PushSlotVolume_896C(1, 0, 0.01f * (f32)(s32)entry->field_0x10,
                          dur);
            break;
        case UnkE8Table::EVT_SEQ_ENTRY_TYPE_RESTRICT:
            CtrlWork::setRestrict(1);
            break;
        }
    }
}

void cf::CTaskREvtSequence::RefreshEventLod() {
    // Outer walk over type-1 event entries (bounds from self->field_0xC4);
    // for each with a nonzero +0x3C gate, inner-walk the field_0xF0 table
    // (dynamic stride at +0x4) matching the name string against the entry's
    // name; on a match refresh the +0x9 LOD byte (if 0xFF) and arm the +0xA
    // task. Locals: i r30, entry r29, j r28, e r27, self r31.
    if (this->field_0xF0 == 0) {
        return;
    }
    u32 i;
    cf::CREvtModelMap* entry;
    u32 j;
    UnkBB38Table* e;
    i = 0;
    while (i < this->field_0xC4->field_0x20) {
        entry = static_cast<cf::CREvtModelMap*>(mEvtList[this->field_0xC4->field_0x28 + i]);
        if (entry->mField14 == 1) {
            if (entry->mVisible == 0) {
                return;
            }
            j = 0;
            while (j <
                   this->field_0xC4
                       ->field_0x3C) {
                e = static_cast<UnkBB38Table*>(this->field_0xF0->At(j));
                if (strcmp(&e->mName[0],
                           (const char*)entry->evtModelDataPtr()) == 0) {
                    if (e->field_0x9 == 0xFF) {
                        e->field_0x9 =
                            (u8)CTaskLOD::getLODData(e->field_0xA);
                    }
                    CTaskLOD::deactivateLOD(e->field_0xA);
                }
                j++;
            }
        }
        i++;
    }
}

void cf::CREvtModel::insertRtEvent() {
    // Insert `this` into the realtime-event list, sorted by the name-data
    // priority word (+0x30): find an existing same-name entry with a HIGHER
    // priority and replace it in place, otherwise append at the end. Either
    // way run a bubble-sort pass over the whole list afterwards. The outer
    // walk uses the cached state pointer while the sorts re-read the global.
    //
    // Register-allocation notes (from hexdiff iterations):
    // - Retail mapping: this r31, scaled r30, count r29, eName r28,
    //   selfName r27, state r26, i r25 (stmw r25). Sort-loop temporaries
    //   are anonymous volatiles (gp/base r4, j r5, swapped r6, scaledJ r7,
    //   b r8, a r9, addr r10).
    // - Declaration order below is retail's allocation order
    //   (first-declared -> highest register), which matches siblings in
    //   this TU. BUT any variable initialized DIRECTLY from the global
    //   spEvtSeqState jumps the allocation queue to the top slot: here
    //   state lands in r30 instead of r26, shifting scaled/count/eName/
    //   selfName down one. Embedding the load in count's initializer
    //   (`count = (state = lbl)->f110`, kept below - it fixes i to r25)
    //   narrows but does not remove the jump (embedding the load in
    //   count's initializer pins i to r25). Also ruled out: routing the
    //   global through a dead intermediary pointer - the coalescer merges
    //   it straight back. Open problem: find a source shape where the
    //   global-loaded pointer does not claim the top callee-saved register.
    // - Reloc drift: decomp emits one FEWER spEvtSeqState reference than
    //   retail - retail reloads the global for the append's array base even
    //   though the cached state register holds the same value (decomp
    //   forwards it, including across the strcmp call). Every sort-pass
    //   reload site then pairs off by a +-4-byte shift.
    u32 scaled;
    s32 count;
    CREvtModelParam* eName;
    CREvtModelParam* selfName;
    cf::CTaskREvtSequence* state;
    s32 i;
    i = 0;
    scaled = 0;
    count = (state = spEvtSeqState)->field_0x110;
    while (i < count) {
        // Load order mirrors retail: base, this's name data, then the entry
        // (lwzx), then the entry's name data.
        selfName = mPtr1C;
        eName = (*(cf::CREvtModel**) (
            (u8*)state->field_0x10C + scaled))->mPtr1C;
        if (strcmp(&eName->mName[0], &selfName->mName[0]) == 0) {
            if (eName->mField30 > selfName->mField30) {
                state->field_0x10C[i] = this;
                // Bubble-sort pass 1 (list unchanged in length).
                int swapped;
                s32 j;
                u32 scaledJ;
                do {
                    swapped = 0;
                    j = 0;
                    scaledJ = 0;
                    while (j < (s32)spEvtSeqState->field_0x110 - 1) {
                        cf::CREvtModel* a = *(cf::CREvtModel**) (
                            (u8*)spEvtSeqState->field_0x10C + scaledJ);
                        cf::CREvtModel* b = *(cf::CREvtModel**) (
                            (u8*)spEvtSeqState->field_0x10C + scaledJ + 4);
                        if (a->mPtr1C->mField30 >
                            b->mPtr1C->mField30) {
                            *(cf::CREvtModel**)((u8*)spEvtSeqState
                                                     ->field_0x10C +
                                                 scaledJ + 4) = a;
                            swapped = 1;
                            *(cf::CREvtModel**)((u8*)spEvtSeqState
                                                     ->field_0x10C +
                                                 scaledJ) = b;
                        }
                        scaledJ += 4;
                        j++;
                    }
                } while (swapped != 0);
                return;
            }
        }
        scaled += 4;
        i++;
    }
    // Append at the end of the list, then bubble-sort pass 2.
    spEvtSeqState->field_0x10C[state->field_0x110] = this;
    state->field_0x110 = state->field_0x110 + 1;
    int swapped;
    s32 j;
    u32 scaledJ;
    do {
        swapped = 0;
        j = 0;
        scaledJ = 0;
        while (j < (s32)spEvtSeqState->field_0x110 - 1) {
            cf::CREvtModel* a = *(cf::CREvtModel**)(
                (u8*)spEvtSeqState->field_0x10C + scaledJ);
            cf::CREvtModel* b = *(cf::CREvtModel**)(
                (u8*)spEvtSeqState->field_0x10C + scaledJ + 4);
            if (a->mPtr1C->mField30 > b->mPtr1C->mField30) {
                *(cf::CREvtModel**)((u8*)spEvtSeqState->field_0x10C +
                                     scaledJ + 4) = a;
                swapped = 1;
                *(cf::CREvtModel**)((u8*)spEvtSeqState->field_0x10C +
                                     scaledJ) = b;
            }
            scaledJ += 4;
            j++;
        }
    } while (swapped != 0);
}

int cf::CREvtModel::probeEvtSlot(u32* out) {
    // Event-slot claim probe (called from the realtime-event dispatcher).
    // Inactive while the shared state walk is past its first frame window;
    // otherwise scans this model's claimed id/slot table for a slot matching
    // the current state index and, on a hit, advances the shared per-index
    // byte counter (+6 when the event is a type-2, else +1) and reports the
    // id through `out`.
    s32 sum;  // declared first: drives MWCC's callee-saved coloring (r31)
    cf::CTaskREvtSequence* st = spEvtSeqState;
    if ((s32)st->field_0xF8 >= 1 && (s32)st->field_0x100 < 3) {
        return 0;
    }
    if (mFlags & 0x100) {
        // Packed-slot path: scan the eight halfword slots at mPtr1C+0x38.
        // A nonzero slot whose low byte minus (slot-table base + 2) equals
        // field_0xF8 claims the frame.
        // Two groups of four keeps the retail mtctr=2 shape: the inner
        // constant-trip scan unrolls while the counted outer loop stays
        // rolled. Everything reads through this/state directly.
        for (int row = 0; row < 2; row++) {
            for (int k = 0; k < 4; k++) {
                u16 h = mPtr1C
                            ->mPackedSlots[row * 4 + k];
                if (h == 0) {
                    goto notFound;
                }
                if (spEvtSeqState->field_0xF8 ==
                    (h & 0xFF) -
                    (spEvtSeqState->field_0xC4
                         ->field_0x80 +
                     2)) {
                    if (out != 0) {
                        *out = h & 0xFF;
                    }
                    return 1;
                }
            }
        }
    notFound:
        return 0;
    }
    CREvtModelParam* p1c = mPtr1C;
    u32 idv = p1c->mField30;
    if (idv < 2) {
        if (out != 0) {
            *out = idv;
        }
        return 1;
    }
    if (p1c->mFlags & 0x400000) {
        return 1;
    }
    // Accumulate the weight words of the D0-table entries over the slots
    // between the current state index and the claim; crossing 150 with a
    // live (< 8) counter byte triggers the advance. Then a second, unweighted
    // backward scan accepts any live counter byte.
    sum = 0;
    if (isEvtDataFlagSet() == 0) {
        // Re-read the shared state and this model's slot object after the
        // probe call - neither is kept live across the call.
        cf::CTaskREvtSequence* post = spEvtSeqState;
        CREvtModelParam* pc = mPtr1C;
        u32 idv2 = pc->mField30;
        u32 f8 = post->field_0xF8;
        u32 base = post->field_0xC4->field_0x80;
        u32 diff = idv2 - f8;
        if (diff < base + 3) {
            u32 idx = idv2 - 1;
            while ((s32)idx >= (s32)f8) {
                // Weight word of the idx-th D0-table entry; both the table
                // pointer and the stride are re-read here each iteration.
                UnkStateTable_D0* d0 = post->field_0xD0;
                sum += static_cast<UnkStateTable_D0*>(d0->At(idx))
                           ->field_0xC;
                if (post->mBuf13C[idx] < 8 && sum >= 0x96) {
                    post->mBuf13C[f8] +=
                        (u8)((s32)mField14 == 2 ? 6 : 1);
                    if (out != 0) {
                        *out = mPtr1C
                                   ->mField30;
                    }
                    return 1;
                }
                idx--;
            }
        }
        if (diff < base + 5) {
            // Second scan reads the shared state afresh.
            cf::CTaskREvtSequence* cur = spEvtSeqState;
            u32 idx = idv2 - 1;
            while ((s32)idx >= (s32)f8) {
                if (cur->mBuf13C[idx] < 8) {
                    post->mBuf13C[f8] +=
                        (u8)((s32)mField14 == 2 ? 6 : 1);
                    if (out != 0) {
                        *out = mPtr1C
                                   ->mField30;
                    }
                    return 1;
                }
                idx--;
            }
        }
    }
    // Final gate: only when the claimed slot directly follows the state index.
    u32 finId =
        mPtr1C->mField30;
    cf::CTaskREvtSequence* fin = spEvtSeqState;
    if (fin->field_0xF8 == finId - 1) {
        fin->mBuf13C[fin->field_0xF8] +=
            (u8)((s32)mField14 == 2 ? 6 : 1);
        if (out != 0) {
            *out = mPtr1C
                       ->mField30;
        }
        return 1;
    }
    return 0;
}

u32 EvtSeqResolvePackedResId(u32 resId) {
    // Resolve a packed resource id to the matching object's packed id: walk
    // the CfGameManager object list, and for each node whose container has a
    // live model object (+0x4594 / +0x4598), derive the object's packed id
    // from its name and compare the minute field (out1 / 10) against the
    // request's; return the first match. Fall back to
    // getBdatEntryColumn(..., 5) and return the original id if that does not match.
    u32 a0, a1, a2, a3;
    Tok_Unpack(resId, &a0, &a1, &a2, &a3);
    u32 b0, b1, b2, b3;
    for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getGimmickListHead()->begin();
         it != cf::CfGameManager::getGimmickListHead()->end(); it++) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        CScnItemModel* part = actor->mField6F8[0];
        if (part != 0) {
            u32 packed = Tok_ParseFile(part->getName());
            Tok_Unpack(packed, &b0, &b1, &b2, &b3);
            if (b1 / 10 == a1 / 10) {
                return packed;
            }
        }
        part = actor->mField6F8[1];
        if (part != 0) {
            u32 packed = Tok_ParseFile(part->getName());
            Tok_Unpack(packed, &b0, &b1, &b2, &b3);
            if (b1 / 10 == a1 / 10) {
                return packed;
            }
        }
    }
    // Reuse the b outputs so the frame matches retail (one shared out-buffer
    // for both post-walk unpacks).
    u32 fallback = cf::CfGameManager::getBdatEntryColumn(a1 / 10, 5);
    Tok_Unpack(fallback, &b0, &b1, &b2, &b3);
    u32 result = resId;
    if (b1 / 10 == a1 / 10) {
        result = fallback;
    }
    return result;
}

void cf::CTaskREvtSequence::cbRenderBefore(CScn*) {
    if (gmPauseFlags & 0x01000000) {
        return;
    }
    TextState_DrawStaged();
}

void EvtSeqSetStateBit9() {
    cf::CTaskREvtSequence* p = spEvtSeqState;
    if (p != 0) {
        p->field_0x5C |= 0x200;
    }
}

void EvtSeqClearStateBit9() {
    cf::CTaskREvtSequence* p = spEvtSeqState;
    if (p != 0) {
        p->field_0x5C &= ~0x200;
    }
}

int cf::CREvtModelPc::checkRunGate() {
    // Event-run gate: if the 0x800 flag is set, the walk is already armed.
    // Otherwise walk the realtime event list for a type-2 entry (other than
    // this) whose packed name token unpacks to payload id 3 or 8; any other
    // type-2 entry sets the 0x800 flag on the shared state and stops the walk.
    // The walk bounds come from the loaded sequence view at +0xC4 and are
    // clamped to the state limit at +0xA8.
    if (spEvtSeqState->field_0x5C & 0x800) {
        return 1;
    }
    EvtSeqData* obj =
        spEvtSeqState->field_0xC4;
    u32 end = obj->field_0x28 + obj->field_0x20;
    if (end > spEvtSeqState->mEvtList.size()) {
        end = spEvtSeqState->mEvtList.size();
    }
    for (u32 i = obj->field_0x28; i < end; i++) {
        cf::CREvtModel* entry =
            static_cast<cf::CREvtModel*>(spEvtSeqState->mEvtList[i]);
        if (entry->mField14 == 2 && entry != this) {
            u32 out0, out1, out2, out3;
            Tok_Unpack(
                entry->mPtr1C->mResId,
                &out0, &out1, &out2, &out3);
            if (out1 == 3 || out1 == 8) {
                return 1;
            }
            spEvtSeqState->field_0x5C |= 0x800;
            break;
        }
    }
    return 0;
}

u32 EvtSeqGetC4FlagBit1() {
    cf::CTaskREvtSequence* p = spEvtSeqState;
    if (p == 0) {
        return 0;
    }
    EvtSeqData* q = p->field_0xC4;
    if (q == 0) {
        return 0;
    }
    return (q->field_0x4C >> 1) & 1;
}

u32 EvtSeqIsSlotIndexFour() {
    cf::CTaskREvtSequence* p = spEvtSeqState;
    if (p == 0) {
        return 0;
    }
    return cf::CfGameManager::getCurrentSlotIndex() == 4;
}

void EvtSeqXorSeqBuffer(const char* path, EvtC450Buf* buf, s32 limit) {
    // Filename-strip + byte cipher. The path's file portion is copied into a
    // local key buffer with its extension stripped (searching for the
    // sDotExtStr marker), then `buf`'s data area
    // (buf[0 .. buf->field_0x10 + 0x800)) is XOR-encrypted byte by byte:
    // byte = seed ^ ~(byte ^ key[keyIdx]), seed++ per byte; keyIdx wraps at
    // the key length (and at 256). The first 132 bytes go through a fixed
    // 33x4 loop, then the remainder runs until the end marker / limit.
    char nameBuf[0x20];
    s32 nameLen;
    char stripped[0x20];
    s32 strippedLen;
    const char* filePtr;
    int extLen;
    int extOff;
    int dotLen;
    char* p;
    char* pEnd;
    u8* dst;
    u32 seed;
    u32 keyIdx;
    u32 byteCount;
    u32 end;

    nameBuf[0] = 0;
    nameLen = 0;
    filePtr = ml::CPathUtil::getFilePtrFromPath(path);
    nameLen = strlen(filePtr);
    strcpy(nameBuf, filePtr);
    extLen = nameLen;
    if (extLen == 0) {
        extOff = -1;
    } else {
        dotLen = strlen(sDotExtStr);
        p = (nameBuf - 1) + extLen;
        pEnd = nameBuf - 1;
        while (p != pEnd) {
            if (strncmp(p, sDotExtStr, dotLen) == 0) {
                extOff = (int)(p - nameBuf);
                goto found_ext;
            }
            p--;
        }
        extOff = -1;
    }
found_ext:
    if (extOff + 1 > 1) {
        stripped[0] = 0;
        strippedLen = 0;
        if (extLen != 0) {
            if (extOff != -1) {
                strncpy(stripped, nameBuf, extOff);
                stripped[extOff] = 0;
                strippedLen = strlen(stripped);
            }
            nameLen = strlen(stripped);
            strcpy(nameBuf, stripped);
        }
    }
    // Fixed first phase: 33 iterations x 4 bytes = 132 bytes.
    seed = 0xC2;
    keyIdx = 0;
    byteCount = 0;
    dst = reinterpret_cast<u8*>(buf);
    for (byteCount = 0; byteCount < 0x84; byteCount += 4) {
        u8 k0 = (u8)keyIdx;
        keyIdx = keyIdx + 1;
        u8 b0 = dst[0];
        u8 nk0 = (u8)keyIdx;
        u8 kb0 = (u8)nameBuf[k0];
        dst[0] = (u8)(seed ^ (u8)~(b0 ^ kb0));
        seed = seed + 1;
        if ((s32)nk0 >= nameLen) {
            keyIdx = 0;
        }
        u8 k1 = (u8)keyIdx;
        keyIdx = keyIdx + 1;
        u8 b1 = dst[1];
        u8 nk1 = (u8)keyIdx;
        u8 kb1 = (u8)nameBuf[k1];
        dst[1] = (u8)(seed ^ (u8)~(b1 ^ kb1));
        seed = seed + 1;
        if ((s32)nk1 >= nameLen) {
            keyIdx = 0;
        }
        u8 k2 = (u8)keyIdx;
        keyIdx = keyIdx + 1;
        u8 b2 = dst[2];
        u8 nk2 = (u8)keyIdx;
        u8 kb2 = (u8)nameBuf[k2];
        dst[2] = (u8)(seed ^ (u8)~(b2 ^ kb2));
        seed = seed + 1;
        if ((s32)nk2 >= nameLen) {
            keyIdx = 0;
        }
        u8 k3 = (u8)keyIdx;
        keyIdx = keyIdx + 1;
        u8 b3 = dst[3];
        u8 nk3 = (u8)keyIdx;
        u8 kb3 = (u8)nameBuf[k3];
        dst[3] = (u8)(seed ^ (u8)~(b3 ^ kb3));
        seed = seed + 1;
        if ((s32)nk3 >= nameLen) {
            keyIdx = 0;
        }
        dst += 4;
    }
    // Remainder until the end marker, stopping at `limit` when non-negative.
    end = (u32)buf->field_0x10 + 0x800;
    dst = reinterpret_cast<u8*>(buf) + byteCount;
    while (byteCount < end) {
        if (limit >= 0 && (s32)byteCount >= limit) {
            break;
        }
        u8 k0 = (u8)keyIdx;
        keyIdx = keyIdx + 1;
        u8 b0 = dst[0];
        u8 nk0 = (u8)keyIdx;
        u8 kb0 = (u8)nameBuf[k0];
        dst[0] = (u8)(seed ^ (u8)~(b0 ^ kb0));
        seed = seed + 1;
        if ((s32)nk0 >= nameLen) {
            keyIdx = 0;
        }
        byteCount++;
        dst++;
    }
}

void EvtSeqSetStateBit18(bool flag) {
    cf::CTaskREvtSequence* p = spEvtSeqState;
    if (p == 0) {
        return;
    }
    if (flag) {
        p->field_0x5C |= 0x40000;
    } else {
        p->field_0x5C &= ~0x40000;
    }
}

u32 EvtSeqGetStateBit19() {
    cf::CTaskREvtSequence* p = spEvtSeqState;
    if (p == 0) {
        return 0;
    }
    return (p->field_0x5C >> 19) & 1;
}

int EvtSeqCheckWalkGate(cf::CTaskREvtSequence* p) {
    UnkStateTable_D0* table;
    u32 f100;
    u32 entry;
    f100 = p->field_0x100;
    if ((int)f100 <= 1 && (int)p->field_0xF8 > 0) {
        return 0;
    }
    // Walk the 0xD0 table: entry address = table + stride * field_0xF8.
    table = p->field_0xD0;
    entry = static_cast<UnkStateTable_D0*>(table->At(p->field_0xF8))->field_0xC;
    // Retail falls through to `return 0`; the branch target returns 1.
    if (f100 >= entry - 3) {
        return 0;
    }
    return 1;
}

// Out-of-line CTTask<cf::CTaskREvtSequence> specialization: dispatch the
// +0x3C move callback (tested through the retail __ptmf_test helper) via the
// __ptmf_scall machinery.
template<>
void CTTask<cf::CTaskREvtSequence>::Move() {
    if (__ptmf_test(&mMoveFunc)) {
        (static_cast<cf::CTaskREvtSequence*>(this)->*mMoveFunc)();
    }
}

// Dispatch the +0x48 draw callback through __ptmf_test/__ptmf_scall (retail
// Draw__32CTTask<Q22cf17CTaskREvtSequence>Fv, same shape as Move at +0x3C).
template<>
void CTTask<cf::CTaskREvtSequence>::Draw() {
    if (__ptmf_test(&mDrawFunc)) {
        (static_cast<cf::CTaskREvtSequence*>(this)->*mDrawFunc)();
    }
}
