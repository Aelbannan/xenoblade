#pragma once

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"

#include <types.h>
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

namespace cf { class CfResPcImpl; }


#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

// Imports used by CfObjectPc_refreshGauge.
extern u16 gmMapId;
extern u16 gmAreaId;
// cf::CfSoundMan lives on kyoshin/cf/CfSoundMan.hpp (single definition;
// include it where playActorSound is needed).

namespace cf {
    // A character of the party.
    class CfObjectPc : public CfObjectActor {
    public:
        CfObjectPc();
        virtual ~CfObjectPc();                        //0x5A0
        virtual int initialize(CfObjectImpl* impl);       //0x5D4 (CfObject slot 0x58: initialise)
        virtual void resetState();      //0x5D8 (CfObject slot 0x5C: enable hook)
        virtual void update();      //0x5DC (CfObject slot 0x60: per-frame update)
        virtual void release();   //0x5E0 (CfObject slot 0x68)
        virtual void loadRow();  //0x5E4 (CObjectParam slot 0x48: refresh arts data)
        virtual void scanArtsEntries();               //0x5E8
        virtual int resetArtsState();                 //0x5EC
        virtual void applyArtsParam(int param);       //0x5F0
        virtual void dispatchPlayerBranch();          //0x5F4
        virtual void resetActionTable();              //0x5F8
        virtual void setupActionTable();              //0x5FC
        virtual void triggerActionRefreshA();         //0x600
        virtual void triggerActionRefreshB();         //0x604
        virtual void startEffect(int a, CfObjectModel* b, int c, u16 d, u8 e); //0x608 (CfObjectMove slot 0x204)

        // Overrides that reuse an existing offset-0 slot (CActorParam tail).
        virtual void updateStats(CtrlObjectParamEntry* arts);            //0xA4
        virtual int getExpToNextLevel();                    //0x1EC
        virtual void gainExpApSp(u32 exp, u32 ap, u32 sp);  //0x1F4
        virtual void loadArtsSet();                    //0x32C
        virtual void loadAttackSet();                    //0x330
        virtual void onStatsUpdate();                    //0x348
        virtual void updateRecasts(float step);              //0x354
        virtual int levelUp();                     //0x35C

        // Non-virtual helpers.
        void setupFrame(u32 arg);
        void applyArtsEntry(u32 destRow, s32 itemId);
        int applyDamageFloor(int flag);

        //0x0-45C0: CfObjectActor
        float mDamageTimer; // 0x45C0 time on a damage floor since the last damage
    };
}

