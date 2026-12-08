#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainActor.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"

namespace cf {
// Party-member chain participant (size 0x80). Its vtable (retail 0x805384E0)
// is emitted by CChainActorPc.o, the key-function TU; the ctor and dtor live
// in CChainActorList.o, so the dtor is declared after the overrides to keep
// it from becoming the key function.
class CChainActorPc : public CChainActor {
public:
    CChainActorPc();
    virtual void attach(CChainBattleObj* obj);
    virtual void update();
    virtual void detach();
    virtual void setChainMode(u32 enable);
    virtual void setMoveLock(u32 enable);
    virtual int checkReady(int target);
    virtual void bindEffect(int link, CChainActor* next, int arg);
    virtual void makeEffect();
    virtual void reloadVoice(int mode, CChainActor* other) {
        CChain_ReloadVoiceDispatch((u8*)mode, (CChainBattleObjTail*)unk0, other ? (int)other->unk0 : 0);
    }
    virtual int queryVoice() { return CChain_QueryVoiceNode(); }
    virtual int isPrimary() const;
    virtual int isChainableWith(CChainActor* other) { return isChainableWith(other->unk0); }
    virtual int isChainableWith(CChainBattleObj* obj) { return (obj->field_3F00 >> 1) & 1; }
    virtual int hasStock() const;
    virtual void clearStock() const;
    virtual int getSlotType();
    virtual int getCharaId();
    virtual int isEnabled() { return true; }
    virtual void releaseEffect(int obj) { chainUnlinkOnOwnerMatch(&mEffect, obj); }
    virtual void setRunKey(int key);
    virtual int isLocked();
    virtual ~CChainActorPc();

    CChainEffect mEffect; // 0x74
};
}

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
extern "C" int isBattleStatusActive(void*, int);
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
