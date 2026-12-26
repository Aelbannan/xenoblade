#include "kyoshin/help/CHelp_Target.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/CEquipItemBox.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"



namespace cf{
    // Whether the player's target is of the kind mType: an enemy, a named enemy or an object of the kind TARGET.
    bool CHelp_Target::isTriggered(){
        CfObjectMove* objMove = cf::CfGameManager::getPlayer(0);
        CfObjectPc* objPc = getCfObjectPc(objMove);
        if(cf::CfGameManager::isSceneStopped()) return false;
        
        if(CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) return false;
        if(objPc == nullptr) return false;

        if(objPc->getTargetId() == 0) return false;

        switch(mType){
            case TARGET_ENEMY:
                if(getObjectEne(findObjectById(objPc->getTargetId())) == nullptr) return false;
            break;
            case TARGET_NAMED_ENEMY:
            {
                cf::CActorParam* actor = getObjectEne(findObjectById(objPc->getTargetId()));
                if(actor == nullptr) return false;
                if(actor->mNamed == 2) break;
                else return false;
            }
            break;
            case TARGET_OBJECT:
            {
                cf::CfObjectPoint* object = static_cast<cf::CfObjectPoint*>(
                    getObjectPoint(findObjectById(objPc->getTargetId())));
                if(object == nullptr) return false;
                if((s8)object->mKind == cf::CfObjectPoint::CF_OBJECT_POINT_KIND_TARGET) break;
                else return false;
            }
            break;
        }

        return true;
    }
}
