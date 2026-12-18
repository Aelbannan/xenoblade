#pragma once

#include <types.h>
#include "monolib/work/CProcess.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

// Effect-singleton utilities with retail-unmangled C linkage (referenced from
// cbRenderBefore/runEffectPassB; operate on the effect singleton gEffectSystem).
extern "C" void func_804CBB84(void*, void*);
extern "C" void EffRender_PassFilteredB(void*);
extern "C" void EffSys_ResetAlpha(void*);
extern "C" void EffSys_Thunk8688(void*);
// Per-frame effect update helpers (runEffectPassA) and singleton teardown
// (Term) - retail unmangled C linkage like the others.
extern "C" void EffSys_DriveRandom(void*, f32);
extern "C" void EffRender_PassFirst(void*);
extern "C" void EffRender_PassFilteredA(void*);
extern "C" void EffRender_PassSecond(void*);
extern "C" void EffSys_Teardown(void*);
// C++ linkage (code_804C8718.cpp); the singleton arg is unused by the body.
void EffSys_StepSchedules(void* self);

// Default effect time constant used by setEffectEnabled when the caller does not
// supply an explicit time (retail sdata2 float).

// Default effect time constant stored into field_0x6C by the ctor (sdata2).

// 3-word view of a pointer-to-member-function slot (mMoveFunc/mDrawFunc),
// used by the raw-init ctor to null both callback hooks.
struct CTaskGameEffPtmf {
    u32 w[3];
};

// Effect-singleton setup helpers (retail unmangled; operate on gEffectSystem).
// EffSys_GetConstBase queries the effect resource size; EffSys_Startup/804CBAA8 bind
// the effect buffer and attach the scene to the singleton.
void* EffSys_GetConstBase(void);
extern "C" void EffSys_Startup(void*, void*, void*);
extern "C" void EffSys_InitScene(void*, void*, int);

// Raw CProcess constructor + global null pointer-to-member-function constant
// (used by the raw-init style ctor, mirroring CTaskGameEffAfter).
extern "C" void __ct__8CProcessFv(CProcess* self);

// Retail vtables / thunk pointers in .data. lbl_eu_80525BFC is the final
// CTaskGameEff vtable; lbl_eu_80525CAC the interim; the 0x54/0x58/0x70/0x74
// fields hold CScn render-callback thunks.
extern const u8 lbl_eu_80525BFC[];
extern const u8 lbl_eu_80525CAC[];
extern const u8 lbl_eu_80525C90[];
extern const u8 lbl_eu_80525C84[];
extern const u8 lbl_eu_80525C6C[];

#include "kyoshin/cfsys/CfObjectImplMove.hpp"

// Effect attach helper (retail-unmangled): resolve an effect by id (mode 1:
// the host's CfObjectMove loader at vtable 0x220, 2: createBattleActor,
// otherwise createNpcActor) and bind it to the target's CfObjectMove base.
namespace cf { class CfObjectActor; class CfObjectEff; }
extern "C" cf::CfObjectEff* attachEffectById(cf::CfObjectActor* target, cf::CfObjectActor* host, u32 id, u32 mode);

// C-linkage retail effect helpers (CfObjectMove/CScn management).



#include "monolib/scn/CScn.hpp"

// Layout mirror of the retail _reslist_base<CScn> instantiation (same shape
// as monolib's reslist.hpp template). The retail dtor symbols use old flat
// template mangling, so the destructor is a plain global function over this.
struct EffResListNode {
    EffResListNode* mNext;   // 0x00
    EffResListNode* mPrev;   // 0x04
    CScn* mItem;             // 0x08 - stored scene pointer

    // Mirror of _reslist_node<T*>::setItem - the retail inline guards on the
    // node address itself (addic. rX, node, 8), not on the stored value.
    void setItem(CScn* value) {
        CScn** dest = &mItem;
        if (dest != nullptr) {
            try {
                *dest = value;
            } catch (...) {
                throw;
            }
        }
    }
};
struct ResListCScn {
    void* mVtable;             // 0x00 - _reslist_base<CScn> vtable
    EffResListNode* mHead;     // 0x04 - &mStartNode
    EffResListNode mStartNode; // 0x08
    EffResListNode* mList;     // 0x14 - slot array
    int mCapacity;             // 0x18
    u8 unk1C;                  // 0x1C - when true, array is not owned

    int findFirstEmptySlotIndex() {
        int i = 0;
        while (i < mCapacity) {
            if (mList[i].mNext == nullptr) break;
            i++;
        }
        return i;
    }

    void push_back(CScn* item) {
        // Expanded like the proven CF_QUEUE_MENU shape: loop-carried i
        // declared/colored first, then startNode/capacity assigned in that
        // order so startNode colors above capacity.
        EffResListNode* startNode = mHead;
        int capacity;
        int i = 0;
        EffResListNode* temp;
        capacity = mCapacity;
        goto slot_check;
    slot_body:
        if (mList[i].mNext == nullptr) {
            goto slot_found;
        }
        i++;
    slot_check:
        if (i < capacity) {
            goto slot_body;
        }
    slot_found:
        temp = &mList[i];
        temp->setItem(item);
        temp->mNext = startNode;
        temp->mPrev = startNode->mPrev;
        startNode->mPrev->mNext = temp;
        startNode->mPrev = temp;
    }
};

// Doubly-linked node of the effect scene list (embedded in CTaskGameEff at
// 0x7C; the mSceneList field at 0x78 points at the self-linked header node).
struct EffListNode {
    EffListNode* next;   // 0x00
    EffListNode* prev;   // 0x04
    CScn* scene;         // 0x08
};

// CRTP task base - canonical monolib template (declared-only members so the
// owning unit cpp can emit the retail out-of-line Move/Draw/dtor symbols via
// explicit `template<>` specializations).
#include "monolib/work/CTTask.hpp"
#include "monolib/util/reslist.hpp"

class CTaskGameEff : public CTTask<CTaskGameEff> {
public:
    // High-priority render callback subobject at 0x70 (prio 1). Its dtor is
    // the retail __dt__Q212CTaskGameEff18CEffRenderHighPrioFv; declared-only
    // so the containing dtor emits an out-of-line member-dtor call.
    class CEffRenderHighPrio : public IScnRender {
    public:
        virtual ~CEffRenderHighPrio();
    };

    virtual ~CTaskGameEff();
    void Init();
    void Term();
    void Move();
    void cbRenderBefore();
    void Draw();
    /* 0x54 */ IScnRender field_0x54;    // render callback (prio 0xe)
    /* 0x58 */ IScnRender field_0x58;    // render callback (prio 8)
    /* 0x5C */ CScn* mScene;
    /* 0x60 */ u32 mMemAlloc;
    /* 0x64 */ u8 mActive;
    /* 0x68 */ u32 field_0x68;
    /* 0x6C */ f32 field_0x6C;
    /* 0x70 */ CEffRenderHighPrio field_0x70;   // render callback (prio 1)
    /* 0x74 */ ResListCScn mSceneList;          // scene list (vtable lbl_eu_80525C6C)
}; // size 0x94

// Effect-task singleton (set by Init; renamed from the retail .sbss label).
extern CTaskGameEff* spGameEffTask;


// Thin owner-API header for kyoshin/CTaskGameEff.cpp's C-linkage exports
// (CTaskGameEff.hpp itself is heavy). Retail names are unmangled.

// Resolve effect `index` off the game manager, attach it to `manager` (an
// embedded CfObjectMove sub-object, may be null) and return it (or null).
extern "C" void* bindIndexedEffect(int index, void* manager);

// Game effect task singleton (spGameEffTask).
CTaskGameEff* getEffectTask();
