#pragma once

#include <types.h>
#include "monolib/work/CProcess.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

// Effect-system singleton (gEffectSystem) and its lifecycle/render passes.
#include "monolib/effect/EffectRoot.hpp"

#include "kyoshin/cfsys/CfObjectImplMove.hpp"

// Effect attach helper (retail-unmangled): resolve an effect by id (mode 1:
// the host's CfObjectMove loader at vtable 0x220, 2: createBattleActor,
// otherwise createNpcActor) and bind it to the target's CfObjectMove base.
namespace cf { class CfObjectActor; class CfObjectEff; }
extern "C" cf::CfObjectEff* attachEffectById(cf::CfObjectActor* target, cf::CfObjectActor* host, u32 id, u32 mode);

// C-linkage retail effect helpers (CfObjectMove/CScn management).



#include "monolib/scn/CScn.hpp"

// CRTP task base - canonical monolib template (declared-only members so the
// owning unit cpp can emit the retail out-of-line Move/Draw/dtor symbols via
// explicit `template<>` specializations).
#include "monolib/work/CTTask.hpp"
#include "monolib/util/reslist.hpp"

// Battle effect task. Retail .data holds the real class data: the primary
// CProcess vtable, sub-vtables for the IScnRenderPair (+0x54) and IScnRender
// (+0x58) bases with -0x54/-0x58 thunks, the appended overriders
// cbRenderPair/cbRenderBefore, the reslist<P4CScn> and CEffRenderHighPrio
// vtables and the CTTask<12CTaskGameEff> vtable.
class CTaskGameEff : public CTTask<CTaskGameEff>, private IScnRenderPair, private IScnRender {
    friend void registerEffScene(CScn* scene);
    friend void unregisterEffectScene(CScn* scene);
public:
    // High-priority render callback subobject at 0x70 (prio 0xe).
    class CEffRenderHighPrio : public IScnRender {
    public:
        virtual ~CEffRenderHighPrio() {}
        virtual void cbRenderBefore(CScn* scene);
    };

    CTaskGameEff(CScn* scene);
    virtual ~CTaskGameEff();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void Draw();
    // Frame-pair callback (frame 8): steps the effect schedules.
    virtual void cbRenderPair(CScn* scene);
    // Render callback (prio 1): runs the main effect pass for `scene`.
    virtual void cbRenderBefore(CScn* scene);

    /* 0x54 IScnRenderPair, 0x58 IScnRender */
    /* 0x5C */ CScn* mScene;
    /* 0x60 */ u32 mMemAlloc;
    /* 0x64 */ u8 mActive;
    /* 0x68 */ u32 field_0x68;
    /* 0x6C */ f32 field_0x6C;
    /* 0x70 */ CEffRenderHighPrio mHighPrio;
    /* 0x74 */ reslist<CScn*> mSceneList;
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
