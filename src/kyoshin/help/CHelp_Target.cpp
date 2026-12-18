#include "kyoshin/help/CHelp_Target.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/CEquipItemBox.hpp"



// Defined in CfObjectEff.cpp with the real C++ name; a plain declaration
// emits the retail linker symbol.

namespace cf{
    // Validate whether the current help target satisfies conditions
    // for this help type. Checks object existence, global state,
    // and type-specific criteria via switch on mType (1=simple, 2=enemy, 3=object).
    UNKWORD CHelp_Target::isTriggered(){
        CfObjectMove* objMove = cf::CfGameManager::getPlayer(0);
        CfObjectPc* objPc = getCfObjectPc(objMove);
        if(cf::CfGameManager::isSceneLoading() != 0) return false;
        
        CfGameManager* gameMgr = CfGameManager::getInstance();
        (void)gameMgr; // unused but retail calls it
        
        if(cf::CfGameManager::isGlobalCamFlagSet(0x4000000) != 0) return false;
        if(objPc == nullptr) return false;

        if(objPc->CObjectParam_getSelfObjectId() == false) return false;

        switch(mType){
            case 1:
                // Simple existence check
                if(getEffOwner__((cf::CfObject*)findObjectById(objPc->CObjectParam_getSelfObjectId())) == nullptr) return false;
            break;
            case 2:
            {
                cf::CActorParam* actor =
                    getEffOwner__((cf::CfObject*)findObjectById(objPc->CObjectParam_getSelfObjectId()));
                if(actor == nullptr) return false;
                if(actor->unk15F0 == 2) break;
                else return false;
            }
            break;
            case 3:
            {
                cf::CfObjectPoint* object = static_cast<cf::CfObjectPoint*>(
                    getValidObject(findObjectById(objPc->CObjectParam_getSelfObjectId())));
                if(object == nullptr) return false;
                if((s8)object->mFlag91 == cf::CfObjectPoint::CF_OBJECT_POINT_KIND_TARGET) break;
                else return false;
            }
            break;
        }

        return true;
    }
}
