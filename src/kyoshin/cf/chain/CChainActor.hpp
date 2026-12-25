#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainTemp.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"
#include <cstring>

namespace cf {
    class CfObjectActor;

    // Chain participant (size 0x74, vptr at +0x70). The player and enemy
    // participants (CChainActorPc / CChainActorEne) derive from it and add a
    // CChainEffect at +0x74. The vtable is emitted by
    // CChain.o, the key-function TU (attach is the first non-inline virtual).
    // The small inline virtuals are retail's weak copies: CChain.o emits
    // each one after the first function that calls it, the rest at its end.
    class CChainActor {
    public:
        CfObjectActor* mObj;     // 0x0 battle object
        CChainTemp mChainTemp;   // 0x4
        u16 mFlags;              // 0x6C 1 in a chain, 2 held in place. name-guess
        // 0x70: vtable

        CChainActor() {
            mFlags = 0;
            mObj = 0;
        }
        virtual ~CChainActor() {}

        virtual void attach(CfObjectActor* obj);                     // +0x0C
        virtual void update();                          // +0x10
        virtual void detach();                          // +0x14
        virtual void setChainMode(u32 enable);          // +0x18
        virtual void setMoveLock(u32 enable);           // +0x1C
        virtual int checkReady(int target);             // +0x20
        virtual int checkArtsUsable(int menu);          // +0x24
        virtual int checkFacing();                      // +0x28
        virtual int checkVoice() const;                 // +0x2C
        virtual void bindEffect(int link, CChainActor* next, int arg) {}  // +0x30
        virtual void makeEffect() {}                    // +0x34
        virtual void reloadVoice(int mode, CChainActor* other) {}  // +0x38
        virtual int queryVoice() { return 0; }          // +0x3C
        virtual int isPrimary() const { return 0; }           // +0x40
        virtual int isChainableWith(CChainActor* other) { return 0; }      // +0x44
        virtual int isChainableWith(CfObjectActor* obj) { return 0; }      // +0x48
        virtual int hasStock() const { return 0; }            // +0x4C
        virtual void clearStock() const {}                    // +0x50
        virtual int getSlotType() { return 0; }         // +0x54
        virtual int getCharaId();                       // +0x58
        virtual int isEnabled() { return 0; }           // +0x5C
        virtual int isAlwaysValid() { return 0; }       // +0x60
        virtual void releaseEffect(int obj) {}          // +0x64
        virtual int getTargetId();                        // +0x68
        virtual void setTargetId(int key);                // +0x6C
        virtual int isBusy();                           // +0x70
        virtual int isLocked() { return 0; }            // +0x74

        // Inlined into the checks above (CChainActor.cpp). name-guess: all four.
        int isInRange(int target);
        int checkArts(int slot, int options);
        int isReverseArts(int slot);
        int isTalentReady(int slot);
    };
}
