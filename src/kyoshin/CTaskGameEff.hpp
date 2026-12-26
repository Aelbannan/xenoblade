#pragma once

#include <types.h>
#include "monolib/work/CProcess.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

// Effect-system singleton (gEffectSystem) and its lifecycle/render passes.
#include "monolib/effect/EffectRoot.hpp"

#include "kyoshin/cfsys/CfObjectImplMove.hpp"

// `mode` 1 is an effect of the caster itself, 2 one of the map, anything else a common one.
namespace cf { class CfObjectActor; class CfObjectEff; }

#include "monolib/scn/CScn.hpp"

#include "monolib/work/CTTask.hpp"
#include "monolib/util/reslist.hpp"

// The task that runs the effects.
class CTaskGameEff : public CTTask<CTaskGameEff>, private IScnRenderPair, private IScnRender {
public:
    class CEffRenderHighPrio : public IScnRender {
    public:
        virtual void cbRenderBefore(CScn* scene);
    };

    enum Flag {
        FLAG_STOPPED = 0x2 // name-guess: the effects stand still
    };

    CTaskGameEff(CScn* scene);
    virtual ~CTaskGameEff();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void Draw();
    // Frame-pair callback (frame 8): steps the effect schedules.
    virtual void cbRenderPair(CScn* scene, u32 frame);
    // Render callback (prio 1): runs the main effect pass for `scene`.
    virtual void cbRenderBefore(CScn* scene);

    // Game effect task singleton (spGameEffTask).
    static CTaskGameEff* getInstance();
    static void setEnabled(u32 enable);
    static CTaskGameEff* create(CProcess* parent, CScn* scene);
    static cf::CfObjectEff* attachEffect(cf::CfObjectActor* target, cf::CfObjectActor* host, u32 id,
                                         u32 mode);
    static cf::CfObjectEff* bindIndexedEffect(int index, cf::CfObjectMove* caster);
    static void registerScene(CScn* scene);
    static void unregisterScene(CScn* scene);

    /* 0x54 IScnRenderPair, 0x58 IScnRender */
    /* 0x5C */ CScn* mScene;
    /* 0x60 */ void* mMemAlloc; // pools of the effect system
    /* 0x64 */ u8 mActive;
    /* 0x68 */ u32 mFlags; // a Flag
    /* 0x6C */ f32 mSpeed; // 1 = normal
    /* 0x70 */ CEffRenderHighPrio mHighPrio;
    /* 0x74 */ reslist<CScn*> mSceneList;
}; // size 0x94

extern CTaskGameEff* spGameEffTask;

void noopGameEffTask();
