#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainActor.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"

namespace cf {
// Party-member chain participant (size 0x80). Its vtable (retail 0x805384E0)
// is emitted by CChainActorPc.o, the key-function TU; the ctor and dtor are
// inline and are emitted by their first user, CChainActorList.o.
class CChainActorPc : public CChainActor {
public:
    CChainActorPc() {}
    virtual void attach(CfObjectActor* obj);
    virtual void update();
    virtual void detach();
    virtual void setChainMode(u32 enable);
    virtual void setMoveLock(u32 enable);
    virtual int checkReady(int target);
    virtual void bindEffect(int link, CChainActor* next, int arg);
    virtual void makeEffect();
    virtual void reloadVoice(int mode, CChainActor* other) {
        CChain_ReloadVoiceDispatch(mode, mObj, other ? other->mObj : 0);
    }
    virtual int queryVoice() { return CChain_QueryVoiceNode(); }
    virtual int isPrimary() const;
    virtual int isChainableWith(CChainActor* other) { return isChainableWith(other->mObj); }
    inline virtual int isChainableWith(CfObjectActor* obj); // body in CChainActorInline.hpp
    virtual int hasStock() const;
    virtual void clearStock() const;
    virtual int getSlotType();
    virtual int getCharaId();
    virtual int isEnabled() { return true; }
    virtual void releaseEffect(int obj) { mEffect.unlinkOnOwnerMatch(obj); }
    virtual void setTargetId(int key);
    virtual int isLocked();
    virtual ~CChainActorPc() {}

    CChainEffect mEffect; // 0x74
};
}

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
