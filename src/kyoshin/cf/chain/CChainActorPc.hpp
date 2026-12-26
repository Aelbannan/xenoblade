#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainActor.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"

namespace cf {
// A party member in a chain attack.
class CChainActorPc : public CChainActor {
public:
    CChainActorPc() {}
    virtual void attach(CfObjectActor* obj);
    virtual void update();
    virtual void detach();
    virtual void setChainMode(u32 enable);
    virtual void setMoveLock(u32 enable);
    virtual int checkReady(int target);
    virtual void bindEffect(int link, CChainActor* next, int withSound);
    virtual void makeEffect();
    virtual void reloadVoice(int mode, CChainActor* other) {
        reloadChainVoice(mode, mObj, other ? other->mObj : nullptr);
    }
    virtual int queryVoice() { return queryChainVoice(); }
    virtual bool isPrimary() const;
    virtual bool isChainableWith(CChainActor* other) { return isChainableWith(other->mObj); }
    inline virtual bool isChainableWith(CfObjectActor* obj); // body in CChainActorInline.hpp
    virtual bool hasStock() const;
    virtual void clearStock() const;
    virtual int getSlotType();
    virtual int getCharaId();
    virtual bool isEnabled() { return true; }
    virtual void releaseEffect(cf::CfObjectActor* obj) { mEffect.unlinkOnOwnerMatch(obj); }
    virtual void setTargetId(int key);
    virtual bool isLocked();
    virtual ~CChainActorPc() {}

    // Shared external declarations
    int findBattleActor();

    CChainEffect mEffect; // 0x74
};
}

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
