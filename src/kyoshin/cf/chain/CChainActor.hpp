#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainTemp.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"
#include <cstring>

namespace cf {
    class CfObjectActor;

    // One who takes part in a chain attack. CChainActorPc and CChainActorEne derive from it and add a CChainEffect.
    class CChainActor {
    public:
        CfObjectActor* mObj;     // 0x0 battle object
        CChainTemp mChainTemp;   // 0x4
        u16 mFlags;              // 0x6C ChainActorFlag

        // name-guess: bits of mFlags.
        enum ChainActorFlag {
            CHAIN_ACTOR_IN_CHAIN = 1,
            CHAIN_ACTOR_HELD = 2 // held in place while a chain runs
        };

        CChainActor() {
            mFlags = 0;
            mObj = nullptr;
        }
        virtual ~CChainActor() {}

        virtual void attach(CfObjectActor* obj);                     // +0x0C
        virtual void update();                          // +0x10
        virtual void detach();                          // +0x14
        virtual void setChainMode(u32 enable);          // +0x18
        virtual void setMoveLock(u32 enable);           // +0x1C
        virtual int checkReady(int target);             // +0x20
        virtual int checkArtsUsable(int menu);          // +0x24
        virtual bool isReadyToAct();                      // +0x28
        virtual int isIdle() const;                 // +0x2C
        virtual void bindEffect(int link, CChainActor* next, int withSound) {}  // +0x30
        virtual void makeEffect() {}                    // +0x34
        virtual void speak(int mode, CChainActor* other) {}  // +0x38 mode: ChainVoiceMode
        virtual int isSpeaking() { return 0; }          // +0x3C
        virtual bool isPrimary() const { return false; }           // +0x40
        virtual bool isChainableWith(CChainActor* other) { return false; }      // +0x44
        virtual bool isChainableWith(CfObjectActor* obj) { return false; }      // +0x48
        virtual bool hasStock() const { return false; }            // +0x4C
        virtual void clearStock() const {}                    // +0x50
        virtual int getSlotType() { return 0; }         // +0x54
        virtual int getCharaId();                       // +0x58
        virtual bool isEnabled() { return false; }           // +0x5C
        virtual bool isAlwaysValid() { return false; }       // +0x60
        virtual void releaseEffect(cf::CfObjectActor* obj) {}          // +0x64
        virtual int getTargetId();                        // +0x68
        virtual void setTargetId(int id);                 // +0x6C
        virtual bool isDead();                           // +0x70
        virtual bool isLocked() { return false; }            // +0x74

        // Inlined into the checks above (CChainActor.cpp). name-guess: all four.
        bool isInRange(int target);
        int checkArts(int slot, int options);
        bool isReverseArts(int slot);
        bool isTalentReady(int slot);
    };
}
