#pragma once

#include <types.h>
#include "kyoshin/CUIWindowManager.hpp"

#include "monolib/util/FixStr.hpp"
#include "monolib/work.hpp"

class CTaskGame;

namespace cf{
    class CTaskGameCf : public CTTask<CTaskGameCf>{
        static CTaskGameCf* spInstance;

    public:
        CTaskGameCf(CProcess* taskGame, BOOL setFlag8);
        virtual ~CTaskGameCf();

        static CTaskGameCf* getInstance();
        // name-guess: bits of mFlags, named after their use.
        enum Flag {
            FLAG_EXIT = 0x1, // the mission ends
            FLAG_FINISHED = 0x2, // all is released
            FLAG_KEEP_MANAGER = 0x4, // the game manager stays for the next mission; beginExit clears this first
            FLAG_PAUSE_MODE = 0x8 // sets PAUSE_FLAG_PAUSE_MODE
        };

        static CTaskGameCf* create(CProcess* pParent, int setFlag8);

        virtual void Init() override;
        virtual void Term() override;
        virtual void Draw() override;

        bool chkFlagBit(u32 bit) const {
            return mFlags & (1 << bit);
        }

        void setFlagBit(u32 bit, bool state){
            if(state){
                mFlags |= (1 << bit);
            } else {
                mFlags &= ~(1 << bit);
            }
        }

        void reqExit();
        void startMode1New();
        void startMode2Con();
        void startMission(u16 mapId, u16 mapSub, const char* scriptName, s16 scriptNameIndex);

        void startNewGame();
        void initNewGame();
        void startContinue();
        void initContinue();
        void chainNextMove();
        void setPooledMove();
        void bootGameWorld();
        void tickExitCheck();
        void beginExit();
        void waitExit();
        void finishExit();

        //0x0-0x54: CTTask
        u32 mFlags; // 0x54 bitfield, Flag. name-guess
        CTaskGame* pTaskGame; // 0x58
        u16 mMapId; // 0x5C (mapId arg of CfGameManager::enterMap)
        u16 mMapSub; // 0x5E (mapSub arg of CfGameManager::enterMap)
        u16 mClockHour; // 0x60 (hour arg of CfGameManager::setClock / setPlayClock)
        u16 mClockMinute; // 0x62 (minute arg of CfGameManager::setClock / setPlayClock)
        ml::FixStr<32> mScriptName; // 0x64 (name arg of CfGameManager::enterMap)
        u16 mScriptNameIndex; // 0x88 (nameIndex arg of CfGameManager::enterMap)
        s32 mExitWaitCount; // 0x8C (exit wait countdown set in beginExit, ticked in waitExit)
    }; //size = 0x90

} //namespace cf

#include "kyoshin/cf/CfGameManagerData.hpp"

class CScnNw4r;
class CView;

class CUIBattleManager;
namespace cf { struct CtrlObjectParamSlots; }
#include "kyoshin/cf/CtrlRemoteApi.hpp"
