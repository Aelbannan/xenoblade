// Translation unit for kyoshin/plugin/pluginCfs
#include "kyoshin/cf/CfAward.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/cf/CfWeather.hpp"
// Plugin script functions

#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/CScriptObjectTable.hpp"
#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/plugin/pluginCfs.hpp"
#include "kyoshin/plugin/pluginArgs.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CGameOption.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/plugin/pluginCam.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlPc.hpp"
#include "monolib/scn/CScnColiHandle.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/CUIBattleManager.hpp"


// Destination map and area, the ends and the radius of the trigger, the two ends of the line the
// party arrives on; then optional: direction on arrival in degrees (360 keeps that of the leader),
// a name that the area does not keep, enable flag, and the BGM of the destination for the day and the night.
int setMapJumpArea(VMThread* pThread) {
    int idx = 16;
    int mapId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int areaId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int minX = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int minY = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    int minZ = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    int maxX = vmArgFixedGet(7, vmArgPtrGet(pThread, 6));
    int maxY = vmArgFixedGet(8, vmArgPtrGet(pThread, 7));
    int maxZ = vmArgFixedGet(9, vmArgPtrGet(pThread, 8));
    int radius = vmArgFixedGet(10, vmArgPtrGet(pThread, 9));
    int posAX = vmArgFixedGet(11, vmArgPtrGet(pThread, 10));
    int posAY = vmArgFixedGet(12, vmArgPtrGet(pThread, 11));
    int posAZ = vmArgFixedGet(13, vmArgPtrGet(pThread, 12));
    int posBX = vmArgFixedGet(14, vmArgPtrGet(pThread, 13));
    int posBY = vmArgFixedGet(15, vmArgPtrGet(pThread, 14));
    int posBZ = vmArgFixedGet(16, vmArgPtrGet(pThread, 15));

    int yaw = getOptInt(pThread, idx, 0x168);
    const char* name = getOptString(pThread, idx, nullptr);
    int flag = getOptInt(pThread, idx, 0);
    int bgmDay = getOptInt(pThread, idx, 0);
    int bgmNight = vmArgOmitChk(pThread, idx) ? 0 : vmArgIntGet(idx, vmArgPtrGet(pThread, idx++));

    ml::CVec3 min;
    min.x = (float)minX / 4096.0f;
    min.y = (float)minY / 4096.0f;
    min.z = (float)minZ / 4096.0f;
    ml::CVec3 max;
    max.x = (float)maxX / 4096.0f;
    max.y = (float)maxY / 4096.0f;
    max.z = (float)maxZ / 4096.0f;
    ml::CVec3 posA;
    posA.x = (float)posAX / 4096.0f;
    posA.y = (float)posAY / 4096.0f;
    posA.z = (float)posAZ / 4096.0f;
    ml::CVec3 posB;
    posB.x = (float)posBX / 4096.0f;
    posB.y = (float)posBY / 4096.0f;
    posB.z = (float)posBZ / 4096.0f;
    float r = (float)radius / 4096.0f;

    cf::CfObjectColl* mgr = cf::CfGameManager::createCollisionArea();
    if (mgr != nullptr) {
        mgr->setJumpPos(&posA, &posB, r, 360.0f);
        mgr->setupMapJump(&min, &max, r);

        ml::CVec3 center = (min + max) * 0.5f;
        mgr->setPos(&center);
        mgr->setMapArea(mapId, areaId, name);
        mgr->setVisible(flag != 0);
        mgr->mJumpYaw = yaw;
    }

    cf::CfGameManager::setNextFieldBgm(bgmDay, bgmNight, 4.0f);
    return 0;
}

void cf::CfObjectPoint::setPos(const ml::CVec3* vec) {
    mPos = *vec;
}

// setMapJumpArea with a box as trigger: destination map and area, box position, box size and
// arrival position, then the same optional arguments.
int setMapJumpAreaBox(VMThread* pThread) {
    int idx = 12;
    int mapId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int areaId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int boxX = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int boxY = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    int boxZ = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    int sizeX = vmArgFixedGet(7, vmArgPtrGet(pThread, 6));
    int sizeY = vmArgFixedGet(8, vmArgPtrGet(pThread, 7));
    int sizeZ = vmArgFixedGet(9, vmArgPtrGet(pThread, 8));
    int posX = vmArgFixedGet(10, vmArgPtrGet(pThread, 9));
    int posY = vmArgFixedGet(11, vmArgPtrGet(pThread, 10));
    int posZ = vmArgFixedGet(12, vmArgPtrGet(pThread, 11));

    int yaw = getOptInt(pThread, idx, 0x168);
    const char* name = getOptString(pThread, idx, nullptr);
    int flag = getOptInt(pThread, idx, 0);
    int bgmDay = getOptInt(pThread, idx, 0);
    int bgmNight = vmArgOmitChk(pThread, idx) ? 0 : vmArgIntGet(idx, vmArgPtrGet(pThread, idx++));

    ml::CVec3 box;
    box.x = (float)boxX / 4096.0f;
    box.y = (float)boxY / 4096.0f;
    box.z = (float)boxZ / 4096.0f;
    ml::CVec3 pos;
    pos.x = (float)posX / 4096.0f;
    pos.y = (float)posY / 4096.0f;
    pos.z = (float)posZ / 4096.0f;
    ml::CVec3 size;
    size.x = (float)sizeX / 4096.0f;
    size.y = (float)sizeY / 4096.0f;
    size.z = (float)sizeZ / 4096.0f;

    cf::CfObjectColl* mgr = cf::CfGameManager::createCollisionArea();
    if (mgr != nullptr) {
        mgr->setJumpPos(&pos, &pos, 0.1f, 360.0f);
        mgr->setupMapJumpBox(&box, &size, 0.0f);
        mgr->setMapArea(mapId, areaId, name);
        mgr->setVisible(flag != 0);
        mgr->mJumpYaw = yaw;
    }

    cf::CfGameManager::setNextFieldBgm(bgmDay, bgmNight, 4.0f);
    return 0;
}

// setMapJumpArea with an upright trigger around one point (radius, height above and below it) and one
// arrival position; four more ids: effect and sound on leaving, effect and sound on arriving.
int setWarpArea(VMThread* pThread) {
    int idx = 16;
    int mapId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int areaId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int x = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int y = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    int z = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    int radius = vmArgFixedGet(7, vmArgPtrGet(pThread, 6));
    int top = vmArgFixedGet(8, vmArgPtrGet(pThread, 7));
    int bottom = vmArgFixedGet(9, vmArgPtrGet(pThread, 8));
    int posX = vmArgFixedGet(10, vmArgPtrGet(pThread, 9));
    int posY = vmArgFixedGet(11, vmArgPtrGet(pThread, 10));
    int posZ = vmArgFixedGet(12, vmArgPtrGet(pThread, 11));
    int effectOut = vmArgIntGet(13, vmArgPtrGet(pThread, 12));
    int soundOut = vmArgIntGet(14, vmArgPtrGet(pThread, 13));
    int effectIn = vmArgIntGet(15, vmArgPtrGet(pThread, 14));
    int soundIn = vmArgIntGet(16, vmArgPtrGet(pThread, 15));

    int yaw = getOptInt(pThread, idx, 0x168);
    const char* name = getOptString(pThread, idx, nullptr);
    int flag = getOptInt(pThread, idx, 0);
    int bgmDay = getOptInt(pThread, idx, 0);
    int bgmNight = vmArgOmitChk(pThread, idx) ? 0 : vmArgIntGet(idx, vmArgPtrGet(pThread, idx++));

    float r = (float)radius / 4096.0f;
    float up = (float)top / 4096.0f;
    float down = (float)bottom / 4096.0f;

    ml::CVec3 min;
    min.x = (float)x / 4096.0f;
    min.y = (float)y / 4096.0f - down;
    min.z = (float)z / 4096.0f;
    ml::CVec3 max;
    max.x = (float)x / 4096.0f;
    max.y = (float)y / 4096.0f + up;
    max.z = (float)z / 4096.0f;
    ml::CVec3 posA;
    posA.x = (float)posX / 4096.0f;
    posA.y = (float)posY / 4096.0f;
    posA.z = (float)posZ / 4096.0f;
    ml::CVec3 posB;
    posB = posA;

    cf::CfObjectColl* mgr = cf::CfGameManager::createCollisionArea();
    if (mgr != nullptr) {
        mgr->setupWarp(&min, &max, effectOut, soundOut, effectIn, soundIn, r);
        mgr->setJumpPos(&posA, &posB, r, 360.0f);

        ml::CVec3 center = (min + max) * 0.5f;
        mgr->setPos(&center);
        mgr->setMapArea(mapId, areaId, name);
        mgr->setVisible(flag != 0);
        mgr->mJumpYaw = yaw;
    }

    cf::CfGameManager::setNextFieldBgm(bgmDay, bgmNight, 4.0f);
    return 0;
}

// Map and area to load, the ends and the radius of the trigger; optional: an enable flag.
int setMapPreloadArea(VMThread* pThread) {
    int mapId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int areaId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int startX = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int startY = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    int startZ = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    int endX = vmArgFixedGet(7, vmArgPtrGet(pThread, 6));
    int endY = vmArgFixedGet(8, vmArgPtrGet(pThread, 7));
    int endZ = vmArgFixedGet(9, vmArgPtrGet(pThread, 8));
    int radius = vmArgFixedGet(10, vmArgPtrGet(pThread, 9));

    int flag;
    if (vmArgOmitChk(pThread, 10)) {
        flag = 0;
    } else {
        flag = vmArgIntGet(11, vmArgPtrGet(pThread, 10));
    }

    ml::CVec3 start;
    start.x = (float)startX / 4096.0f;
    start.y = (float)startY / 4096.0f;
    start.z = (float)startZ / 4096.0f;
    ml::CVec3 end;
    end.x = (float)endX / 4096.0f;
    end.y = (float)endY / 4096.0f;
    end.z = (float)endZ / 4096.0f;
    float r = (float)radius / 4096.0f;

    cf::CfObjectColl* mgr =
        cf::CfGameManager::createCollisionArea();
    if (mgr != nullptr) {
        mgr->setupMapPreload(&start, &end, r);
        mgr->setMapArea(mapId, areaId, nullptr);

        mgr->setVisible(flag != 0);
    }

    return 0;
}

// Destination map and area, position and direction in degrees; optional: name of the script event and
// the BGM of the town for the day and the night.
int mapJump(VMThread* pThread) {
    int idx = 7;
    int mapId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int areaId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int fx = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int fy = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    int fz = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    int yaw = vmArgIntGet(7, vmArgPtrGet(pThread, 6));

    const char* name;
    if (vmArgOmitChk(pThread, idx)) {
        name = nullptr;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        name = vmArgStringGet(idx, arg);
    }

    int bgmDay;
    if (vmArgOmitChk(pThread, idx)) {
        bgmDay = 0;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        bgmDay = vmArgIntGet(idx, arg);
    }

    int bgmNight = vmArgOmitChk(pThread, idx) ? 0 : vmArgIntGet(idx, vmArgPtrGet(pThread, idx++));

    ml::CVec3 pt((float)(s32)fx / 4096.0f, (float)(s32)fy / 4096.0f, (float)(s32)fz / 4096.0f);

    cf::CfGameManager::jumpMap(mapId & 0xFFFF, areaId & 0xFFFF,
                                           &pt, name,
                                           (float)yaw);
    cf::CfGameManager::setTownBgm(bgmDay, bgmNight, 4.0f, 1);
    return 0;
}

// setMapPreloadArea with an upright trigger: foot, radius and height.
int setMapPreloadArea2(VMThread* pThread) {
    int mapId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int areaId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int x = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int y = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    int z = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    int radius = vmArgFixedGet(7, vmArgPtrGet(pThread, 6));
    int height = vmArgFixedGet(8, vmArgPtrGet(pThread, 7));

    int flag;
    if (vmArgOmitChk(pThread, 8)) {
        flag = 0;
    } else {
        flag = vmArgIntGet(9, vmArgPtrGet(pThread, 8));
    }

    ml::CVec3 bottom;
    bottom.x = (float)x / 4096.0f;
    bottom.y = (float)y / 4096.0f;
    bottom.z = (float)z / 4096.0f;
    float r = (float)radius / 4096.0f;
    float h = (float)height / 4096.0f;

    cf::CfObjectColl* area = cf::CfGameManager::createCollisionArea();
    if (area != nullptr) {
        ml::CVec3 top;
        top = bottom;
        top.y += h;
        area->setupMapPreload(&bottom, &top, r);
        area->setMapArea(mapId, areaId, nullptr);
        area->setVisible(flag != 0);
    }

    return 0;
}

// Trigger of a script event: name of the event, foot of the cylinder, radius and height; optional: a
// tag that the area does not keep and an enable flag.
int setEventArea(VMThread* pThread) {
    int idx = 7;
    const char* tag;

    const char* eventName = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    int x = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    int y = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int z = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    int radiusFixed = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    int heightFixed = vmArgFixedGet(7, vmArgPtrGet(pThread, 6));

    // Optional tag string (arg 7) and optional flag (arg 8).
    if (vmArgOmitChk(pThread, idx)) {
        tag = nullptr;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        tag = vmArgStringGet(idx, arg);
    }

    int flag = vmArgOmitChk(pThread, idx) ? 0 : vmArgIntGet(idx, vmArgPtrGet(pThread, idx++));

    ml::CVec3 bottom;
    bottom.x = (float)x / 4096.0f;
    bottom.y = (float)y / 4096.0f;
    bottom.z = (float)z / 4096.0f;
    float radius = (float)radiusFixed / 4096.0f;
    float height = (float)heightFixed / 4096.0f;

    cf::CfObjectColl* mgr = cf::CfGameManager::createCollisionArea();
    if (mgr != nullptr) {
        ml::CVec3 top;
        top.x = bottom.x;
        top.z = bottom.z;
        top.y = bottom.y + height;
        mgr->setupEvent(&bottom, &top, radius);
        mgr->setEventFile(eventName, tag);

        mgr->setVisible(flag != 0);
    }

    return 0;
}

// Without a name all event areas go.
int delEventArea(VMThread* pThread) {
    const char* name;
    if (vmArgOmitChk(pThread, 1)) {
        name = nullptr;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, 1);
        name = vmArgStringGet(2, arg);
    }
    gmRemoveEventAreas(name);
    return 0;
}

// Adds a town area: a cylinder from three coordinates, a radius and a height, with the resource
// name for the day ("<name>am") and for the night ("<name>pm").
int setTownArea(VMThread* pThread) {
    int flag;
    int idx;
    int x = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
    int y = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    int z = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int radius = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    int height = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    const char* name = vmArgStringGet(7, vmArgPtrGet(pThread, 6));

    idx = 7;
    if (vmArgOmitChk(pThread, idx)) {
        flag = 0;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        flag = vmArgIntGet(idx, arg);
    }

    // Two more optional numbers, not used.
    if (vmArgOmitChk(pThread, idx)) {
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        vmArgIntGet(idx, arg);
    }
    if (!vmArgOmitChk(pThread, idx)) {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        vmArgIntGet(idx, arg);
    }

    ml::CVec3 bottom;
    bottom.x = (float)x / 4096.0f;
    bottom.y = (float)y / 4096.0f;
    bottom.z = (float)z / 4096.0f;
    float r = (float)radius / 4096.0f;
    float h = (float)height / 4096.0f;

    cf::CfObjectColl* mgr = cf::CfGameManager::createCollisionArea();
    if (mgr != nullptr) {
        ml::CVec3 top;
        top = bottom;
        top.y += h;
        mgr->setupTown(&bottom, &top, r);

        if (name != nullptr) {
            // The town has one resource name for the day and one for the night.
            ml::FixStr<32> resName;
            ml::FixStr<32> townName(name);

            resName = townName + "am";
            mgr->setEventName(resName.c_str(), 0);

            resName = townName + "pm";
            mgr->setEventName(resName.c_str(), 1);
        } else {
            mgr->setEventName(name, 0);
            mgr->setEventName(name, 1);
        }

        mgr->setVisible(flag != 0);
    }

    return 0;
}

int addPopID(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    cf::CfGameManager::addPopId(vmArgIntGet(2, arg));
    return 0;
}

int setTimeSpeed(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    cf::CfGameManager::setTimeSpeed(vmArgIntGet(2, arg));
    return 0;
}

int setPopSheet(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    cf::CfGameManager::setPopSheet(vmArgStringGet(2, arg));
    return 0;
}

int changeWalker(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int charId = vmArgIntGet(2, arg);
    cf::CfGameManager::changeLeader(charId, 1);
    return 0;
}

int eventStart(VMThread* pThread) {
    int eventId;
    int idx = 1;
    if (vmArgOmitChk(pThread, idx)) {
        eventId = 0;
        idx++;
    } else {
        eventId = vmArgIntGet(2, vmArgPtrGet(pThread, idx++));
    }

    cf::CfGameManager::startEvent(
        eventId,
        vmArgOmitChk(pThread, idx)
            ? 0
            : vmArgIntGet(idx, vmArgPtrGet(pThread, idx++)));
    cf::CBattleManager::getInstance()->removeEnemies();
    return 0;
}

int battleEventStart(VMThread* pThread) {
    gmGameFlags |= GAME_FLAG_EVENT_STARTED;
    return 0;
}

int eventEnd(VMThread* pThread) {
    int val;
    if (vmArgOmitChk(pThread, 1)) {
        val = 0;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, 1);
        val = vmArgIntGet(2, arg);
    }
    cf::CfGameManager::endEvent(val);
    return 0;
}

int delAttr(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    gmRemoveAttrAreas(vmArgIntGet(2, arg));
    return 0;
}

int setMono(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int val = vmArgBoolGet(2, arg);
    gmSetMono(val != 0);
    return 0;
}

// Show or hide a part of the map: its model, its part of the scene and its map effects.
int setMapDispID(VMThread* pThread) {
    int dispId, show, model, scene, effect;
    
    {
        VMArg* arg = vmArgPtrGet(pThread, 1);
        dispId = vmArgIntGet(2, arg);
    }
    {
        VMArg* arg = vmArgPtrGet(pThread, 2);
        show = vmArgBoolGet(3, arg);
    }
    {
        VMArg* arg = vmArgPtrGet(pThread, 3);
        model = vmArgBoolGet(4, arg);
    }
    {
        VMArg* arg = vmArgPtrGet(pThread, 4);
        scene = vmArgBoolGet(5, arg);
    }
    {
        VMArg* arg = vmArgPtrGet(pThread, 5);
        effect = vmArgBoolGet(6, arg);
    }
    
    cf::CfObjectMap* gm = cf::CfGameManager::getMap();
    if (gm) {
        if (show) {
            if (model) CTaskLOD::showLOD(dispId);
            if (scene) { getScnHandle()->enableVolume(dispId); }
            if (effect) gm->mMpf.showPart(dispId);
        } else {
            if (model) CTaskLOD::hideLOD(dispId);
            if (scene) { getScnHandle()->disableVolume(dispId); }
            if (effect) gm->mMpf.hidePart(dispId);
        }
    }
    return 0;
}

int loadCfEvent(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    const char* str = vmArgStringGet(2, arg);
    cf::CfGameManager::loadCfEvent(str);
    return 0;
}

int waitCfEvent(VMThread* pThread) {
    if (cf::CfGameManager::isEventActive()) {
        vmWaitModeSet(pThread);
    }
    return 0;
}

int isMainParty(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int charId = vmArgIntGet(2, arg);
    
    VMArg ret;
    int out[2]; // kind of party (1 main, 2 reserve) and place in it
    out[0] = 0;
    out[1] = -1;
    cf::CtrlObjectParamSlots* data = cf::CtrlObjectParamWork::getSlots();
    data->findGroupIndex(charId, &out[0], &out[1]);
    
    ret.type = (out[0] != 1) + VM_TYPE_TRUE;
    vmRetValSet(pThread, &ret);
    return 1;
}

int isResvParty(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int charId = vmArgIntGet(2, arg);
    
    VMArg ret;
    int out[2]; // kind of party (1 main, 2 reserve) and place in it
    out[0] = 0;
    out[1] = -1;
    cf::CtrlObjectParamSlots* data = cf::CtrlObjectParamWork::getSlots();
    data->findGroupIndex(charId, &out[0], &out[1]);
    
    ret.type = (out[0] != 2) + VM_TYPE_TRUE;
    vmRetValSet(pThread, &ret);
    return 1;
}

int addParty(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int charId = vmArgIntGet(2, arg);

    // kind of party (1 main, 2 reserve) and place in it
    int out[2];
    out[0] = 0;
    out[1] = -1;
    cf::CtrlObjectParamWork::getSlots()->findGroupIndex(charId, &out[0], &out[1]);

    int inReserve = out[0] == 2;
    if (inReserve != 1 && inReserve != 2) {
        cf::CtrlObjectParamSlots* party = cf::CtrlObjectParamWork::getSlots();
        int replaced = 0; // the other id of the same character leaves

        if (charId == 9)       replaced = cf::CHARA_RIKI;
        else if (charId == 10) replaced = cf::CHARA_MELIA;
        else if (charId == cf::CHARA_RIKI) replaced = 9;
        else if (charId == cf::CHARA_MELIA) replaced = 10;
        else if (charId == 12) replaced = cf::CHARA_DUNBAN;
        else if (charId == 13) replaced = cf::CHARA_DUNBAN;

        if (replaced) party->removeMember(replaced);

        if (!party->addMember(charId, 1)) {
            party->addMember(charId, 2);
        }
    }

    cf::CfGameManager::setCharJoined(charId, 1);
    return 0;
}

// The ids of up to seven characters, the leader first, and an optional flag that respawns the party
// around the leader (default on). The three on the field keep their positions and directions.
int makeParty(VMThread* pThread) {
    int idx = 2;
    int pcId0 = vmArgIntGet(2, vmArgPtrGet(pThread, 1));

    int pcId1 = getOptInt(pThread, idx, 0);
    int pcId2 = getOptInt(pThread, idx, 0);
    int pcId3 = getOptInt(pThread, idx, 0);
    int pcId4 = getOptInt(pThread, idx, 0);
    int pcId5 = getOptInt(pThread, idx, 0);
    int pcId6 = getOptInt(pThread, idx, 0);
    BOOL respawn = vmArgOmitChk(pThread, idx) ? TRUE : vmArgBoolGet(idx, vmArgPtrGet(pThread, idx++));

    s16 party[9];
    memset(party, 0, 0x12);
    party[0] = pcId0;
    party[1] = pcId1;
    party[2] = pcId2;
    party[3] = pcId3;
    party[4] = pcId4;
    party[5] = pcId5;
    party[6] = pcId6;

    ml::CVec3 pos[3];
    float yaw[3];
    float zero = 0.0f;
    for (int i = 0; i < 3; i++) {
        pos[i] = ml::CVec3::zero;
        yaw[i] = zero;
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
        if (player != nullptr) {
            pos[i] = *player->getPosVector();
            yaw[i] = player->getRotY();
        }
    }

    cf::CfGameManager::setParty(party, 1);

    if (respawn != 0) {
        cf::CtrlObjectParamSlots* slots = cf::CtrlObjectParamWork::getSlots();
        cf::CfGameManager::changeLeader(slots->ids.battle[0], 1);
    }

    if (cf::CfGameManager::getStoryProgress() == 1 &&
        cf::CfGameManager::isNewGamePlus()) {
        CUIBattleManager::releaseAll();
    }

    for (int i = 0; i < 3; i++) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
        if (player != nullptr) {
            player->setPos(&pos[i]);
            player->setRotY(yaw[i]);
        }
    }

    return 0;
}

// Defined out of class: CfCamFollow::trackSlope calls it.
float cf::CfObject::getRotY() {
    return this->mRot.y;
}

// Ids of the three guests, 0 for those left out.
int makeGuestParty(VMThread* pThread) {
    int npcId0, npcId1;
    int argNo = 1;
    
    if (vmArgOmitChk(pThread, 1)) { npcId0 = 0; argNo = 2; }
    else { VMArg* arg = vmArgPtrGet(pThread, argNo++); npcId0 = vmArgIntGet(argNo, arg); }
    
    if (vmArgOmitChk(pThread, argNo)) { npcId1 = 0; argNo++; }
    else { VMArg* arg = vmArgPtrGet(pThread, argNo++); npcId1 = vmArgIntGet(argNo, arg); }
    
    if (vmArgOmitChk(pThread, argNo)) { argNo = 0; }
    else { VMArg* arg = vmArgPtrGet(pThread, argNo++); argNo = vmArgIntGet(argNo, arg); }
    
    cf::CtrlObjectParamSlots* party = cf::CtrlObjectParamWork::getSlots();
    party->ids.guests[0] = npcId0 & 0xFFFF;
    party->ids.guests[1] = npcId1 & 0xFFFF;
    party->ids.guests[2] = argNo & 0xFFFF;
    party->validate();
    return 0;
}

int delParty(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int charId = vmArgIntGet(2, arg);
    cf::CtrlObjectParamSlots* party = cf::CtrlObjectParamWork::getSlots();
    party->removeMember(charId);
    return 0;
}

int addItem(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int itemId = vmArgIntGet(2, arg);
    int added = CItemBlock::addItem(itemId, 1) != nullptr;

    VMArg ret;
    ret.type = (added == 0) + VM_TYPE_TRUE;
    vmRetValSet(pThread, &ret);
    return 1;
}

int delItem(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int itemId = vmArgIntGet(2, arg);
    
    int count;
    if (vmArgOmitChk(pThread, 2)) {
        count = 1;
    } else {
        VMArg* countArg = vmArgPtrGet(pThread, 2);
        count = vmArgIntGet(3, countArg);
    }
    
    CItemBlock::removeItem(itemId & 0xFFFF, count);
    return 0;
}

int totalItem(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int itemId = vmArgIntGet(2, arg);
    int count = CItemBlock::countItem(itemId);
    
    VMArg ret;
    ret.type = VM_TYPE_INT;
    ret.value.intVal = count;
    vmRetValSet(pThread, &ret);
    return 1;
}

// Character id and up to five equipment ids (-1 when left out). Puts each one into the record of the character and, for
// the party characters 1-11, into its inventory entry.
int equipItem(VMThread* vmThread) {
    bool keepCurrent;
    int idx = 2;
    int charId = vmArgIntGet(2, vmArgPtrGet(vmThread, 1));

    int itemId0 = getOptInt(vmThread, idx, -1);
    int itemId1 = getOptInt(vmThread, idx, -1);
    int itemId2 = getOptInt(vmThread, idx, -1);
    int itemId3 = getOptInt(vmThread, idx, -1);
    int itemId4 = vmArgOmitChk(vmThread, idx) ? -1 : vmArgIntGet(idx, vmArgPtrGet(vmThread, idx++));

    if (getGameFlag(FLAG_GAME_CLEAR)) {
        return 0;
    }

    int changed = 0;
    int slots[5];
    slots[0] = itemId0;
    slots[1] = itemId1;
    slots[2] = itemId2;
    slots[3] = itemId3;
    slots[4] = itemId4;

    cf::CtrlObjectParamEntry* charData = cf::CtrlObjectParamWork::getCharEntry(charId & 0xFFFF);
    cf::CtrlObjectParamSlots* mgrData = cf::CtrlObjectParamWork::getSlots();
    int inParty = mgrData->hasMember(charId);

    for (int slot = 0; slot <= cf::CtrlObjectParamEquipStats::SLOT_LEGG; slot++) {
        CItemData* slotRec = charData->getEquipItem(slot);
        int itemId = slots[slot];
        int requested = itemId;
        int act = 0;

        if (slotRec != nullptr) {
            // Nothing to do when it is equipped already.
            if (itemId >= 0 && itemId != (int)(slotRec->mBits >> 20)) {
                // The item that was there goes.
                slotRec->getImpl()->clear(slotRec);
                changed = 1;
                act = 1;
            }
        } else {
            keepCurrent = itemId < 0;
            if (keepCurrent) {
                // Negative id: read back the currently equipped id
                itemId = charData->getSlotRowId(slot);
            }
            if (!keepCurrent) {
                act = 1;
            }
            changed = 1;
        }

        if (act) {
            if (inParty) {
                s16 outShort;
                u32 outInt;
                CItemBlock::findOrCreateItem(itemId, &outShort, 1, &outInt);
                charData->writeEquipSlot(slot, outShort);
            } else {
                charData->setSlotRowId(slot, itemId);
            }

            // The kind of item that belongs in the slot.
            int kind = ITEM_KIND_NONE;
            if (slot == cf::CtrlObjectParamEquipStats::SLOT_HEAD) kind = ITEM_KIND_HEAD;
            else if (slot == cf::CtrlObjectParamEquipStats::SLOT_BODY) kind = ITEM_KIND_BODY;
            else if (slot == cf::CtrlObjectParamEquipStats::SLOT_ARM) kind = ITEM_KIND_ARM;
            else if (slot == cf::CtrlObjectParamEquipStats::SLOT_WAIST) kind = ITEM_KIND_WAIST;
            else if (slot == cf::CtrlObjectParamEquipStats::SLOT_LEGG) kind = ITEM_KIND_LEGG;
            else if (slot == cf::CtrlObjectParamEquipStats::SLOT_WEAPON) kind = ITEM_KIND_WEAPON;

            if (1 <= charId && charId <= 11) {
                CItemData* invSlot = CItemBlock::getHeldItem(kind, charId, 0);
                if (itemId != 0) {
                    if (requested >= 0) {
                        invSlot->initItem((u16)itemId, 1);
                    }
                } else {
                    invSlot->getImpl()->clear(invSlot);
                }

                for (int k = 0; k < 8; k++) {
                    CItemGemOwner* ref = CItemBlock::getGemOwner(charId, k);
                    if (ref->mSlot == slot + 1) {
                        s16 scratch;
                        CItemBlock::returnHeldGem(charId, k, &scratch);
                    }
                }
            }
        }
    }

    if (changed) {
        setupPcFrame(charId, 0);
    }

    return 0;
}

int equipWeapon(VMThread* pThread) {
    int charId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int weaponId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));

    if (getGameFlag(FLAG_GAME_CLEAR)) {
        return 0;
    }

    cf::CtrlObjectParamEntry* charData = cf::CtrlObjectParamWork::getCharEntry((u16)charId);
    CItemData* weaponSlot = charData->getEquipItem(cf::CtrlObjectParamEquipStats::SLOT_WEAPON);

    if (weaponSlot != nullptr) {
        if (weaponId != (int)(weaponSlot->mBits >> 20)) {
            weaponSlot->getImpl()->clear(weaponSlot);
            u32 created;
            s16 slotVal;
            CItemBlock::findOrCreateItem(weaponId, &slotVal, 1, &created);
            charData->setEquipWeapon(slotVal);
            setupPcFrame(charId, 0);
            gmPauseFlags |= PAUSE_FLAG_WEAPON_CHANGED;
        }
    } else {
        cf::CtrlObjectParamWork::getCharEntry((u16)charId)->setSlotRowId(5, weaponId);

        if (1 <= charId && charId <= 11) {
            s16 syncId;
            CItemData* invSlot = CItemBlock::getHeldItem(ITEM_KIND_WEAPON, charId, 0);
            if (weaponId != 0) {
                invSlot->initItem((u16)weaponId, 1);
                invSlot->reCount();
            } else {
                invSlot->getImpl()->clear(invSlot);
            }

            for (int k = 0; k < 8; k++) {
                CItemGemOwner* slotRef = CItemBlock::getGemOwner(charId, k);
                if (slotRef->mSlot == 6) {
                    CItemBlock::returnHeldGem(charId, k, &syncId);
                }
            }
        }
    }

    return 0;
}

// How many gem slots the weapon of a character has: the equipped one, or without one the
// weapon that is kept for the character (getHeldItem).
int getWeaponSlot(VMThread* vmThread) {

    VMArg* arg = vmArgPtrGet(vmThread, 1);
    int charId = vmArgIntGet(2, arg);
    cf::CtrlObjectParamEntry* charData = cf::CtrlObjectParamWork::getCharEntry(charId & 0xFFFF);
    int slotNum = 0;
    CItemData* slotData = charData->getEquipItem(cf::CtrlObjectParamEquipStats::SLOT_WEAPON);

    if (slotData != nullptr) {
        CItemImpl* inst = slotData->getImpl();
        slotNum = inst->getSlotNum(slotData) & 0xFFFF;
    } else {
        // The order of the two tests matters: the other way round they become one range test.
        do {
            if (1 > charId) break;
            if (charId > 11) break;
            CItemData* invSlot = CItemBlock::getHeldItem(ITEM_KIND_WEAPON, charId, 0);
            if ((invSlot->mBits >> 16 & 0xF) == ITEM_KIND_WEAPON) {
                CItemImpl* inst = invSlot->getImpl();
                slotNum = inst->getSlotNum(invSlot) & 0xFFFF;
            }
        } while (0);
    }

    VMArg ret;
    ret.type = VM_TYPE_INT;
    ret.value.intVal = slotNum;
    vmRetValSet(vmThread, &ret);
    return 1;
}

// Sets how many gem slots that weapon has.
int setWeaponSlot(VMThread* vmThread) {

    VMArg* arg = vmArgPtrGet(vmThread, 1);
    int charId = vmArgIntGet(2, arg);
    arg = vmArgPtrGet(vmThread, 2);
    int slotNum = vmArgIntGet(3, arg);

    cf::CtrlObjectParamEntry* charData = cf::CtrlObjectParamWork::getCharEntry(charId & 0xFFFF);
    CItemData* slotData = charData->getEquipItem(cf::CtrlObjectParamEquipStats::SLOT_WEAPON);

    if (slotData != nullptr) {
        CItemImpl* inst = slotData->getImpl();
        inst->setSlotNum(slotData, slotNum);
    } else {
        // Order of the tests as in getWeaponSlot.
        do {
            if (1 > charId) break;
            if (11 < charId) break;
            CItemData* invSlot = CItemBlock::getHeldItem(ITEM_KIND_WEAPON, charId, 0);
            CItemImpl* inst = invSlot->getImpl();
            inst->setSlotNum(invSlot, slotNum);
        } while (0);
    }

    VMArg ret;
    ret.type = VM_TYPE_INT;
    ret.value.intVal = slotNum;
    vmRetValSet(vmThread, &ret);
    return 1;
}

int waitEventRes(VMThread* vmThread) {
    int waitMode = 0;

    if (!cf::CfGameManager::isEventResReady()) {
        waitMode = 1;
    }

    if (waitMode) {
        vmWaitModeSet(vmThread);
    }

    return 0;
}

// Four colour components in fixed point and optionally a number of frames.
int setFade(VMThread* vmThread) {
    VMArg* arg = vmArgPtrGet(vmThread, 1);
    int fixedR = vmArgFixedGet(2, arg);
    arg = vmArgPtrGet(vmThread, 2);
    int fixedG = vmArgFixedGet(3, arg);
    arg = vmArgPtrGet(vmThread, 3);
    int fixedB = vmArgFixedGet(4, arg);
    arg = vmArgPtrGet(vmThread, 4);
    int fixedA = vmArgFixedGet(5, arg);

    int frames;
    if (vmArgOmitChk(vmThread, 5)) {
        frames = 0;
    } else {
        frames = vmArgIntGet(6, vmArgPtrGet(vmThread, 5));
    }

    ml::CCol4 color;
    color.r = (float)(s32)fixedR / 4096.0f;
    color.g = (float)(s32)fixedG / 4096.0f;
    color.b = (float)(s32)fixedB / 4096.0f;
    color.a = (float)(s32)fixedA / 4096.0f;

    cf::CfGameManager::startFade(frames & 0xFFFF, color, 1);
    return 0;
}

// Copy the parameters of one character to another one, which then no longer counts as joined.
int applyPcPrm(VMThread* vmThread) {
    int srcCharId;
    int dstCharId;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        srcCharId = vmArgIntGet(2, arg);
    }

    {
        VMArg* arg = vmArgPtrGet(vmThread, 2);
        dstCharId = vmArgIntGet(3, arg);
    }

    if (getGameFlag(FLAG_GAME_CLEAR)) {
        return 0;
    }

    cf::CfGameManager::copyCharParam(srcCharId, dstCharId);
    cf::CfGameManager::setCharJoined(dstCharId, 0);
    return 0;
}

// Hide the other characters near an object: the object and the distance from it. The distance is a
// fixed-point argument that is used without the division by 4096.
int setDispOffArea(VMThread* vmThread) {
    VMArg* arg = vmArgPtrGet(vmThread, 1);
    VMArg* ocObj = vmArgOCGet(2, arg);
    arg = vmArgPtrGet(vmThread, 2);
    int distance = vmArgFixedGet(3, arg);

    cf::CfObject* obj = CScriptObjectTable::getInstance()->lookup(ocObj->value.uintVal);

    if (obj != nullptr) {
        CfObjectManager* manager = getInstance();
        manager->setDispOffArea(obj, 1, distance);
    }

    return 0;
}

int setScheduleType(VMThread* vmThread) {
    VMArg* ocObj;
    int enable;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        ocObj = vmArgOCGet(2, arg);
    }

    {
        VMArg* arg = vmArgPtrGet(vmThread, 2);
        enable = vmArgBoolGet(3, arg);
    }

    cf::CfObjectMove* obj = static_cast<cf::CfObjectMove*>(CScriptObjectTable::getInstance()->lookup(ocObj->value.uintVal));

    if (obj != nullptr) {
        int flags = (int)obj->mKindFlags;
        if (flags & cf::CfObject::KIND_NPC) {
            obj->setScheduleType(enable != 0);
        }
    }

    return 0;
}

int setWeather(VMThread* vmThread) {
    int weatherId;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        weatherId = vmArgIntGet(2, arg);
    }

    setCurWeather(weatherId);
    return 0;
}

int setWeatherArea(VMThread* vmThread) {
    int areaId;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        areaId = vmArgIntGet(2, arg);
    }

    setCurWeatherArea(areaId);
    return 0;
}

// Set the gimmicks with the id to a state: 0 start, 1 stop, 2 finished (only gimmicks of type 1).
int setGimmick(VMThread* vmThread) {
    int gimmickId;
    int state;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        gimmickId = vmArgIntGet(2, arg);
    }

    {
        VMArg* arg = vmArgPtrGet(vmThread, 2);
        state = vmArgIntGet(3, arg);
    }

    CGimmickGlobal* gimmicks = getGimmickGlobal();
    if (gimmicks) {
        if (state == 0)
            gimmicks->startGimmick(gimmickId);
        else if (state == 1)
            gimmicks->stopGimmick(gimmickId);
        else if (state == 2)
            gimmicks->finishGimmick(gimmickId);
    }

    return 0;
}

int setElvGim(VMThread* vmThread) {
    int gimmickId;
    int value;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        gimmickId = vmArgIntGet(2, arg);
    }

    {
        VMArg* arg = vmArgPtrGet(vmThread, 2);
        value = vmArgIntGet(3, arg);
    }

    CGimmickGlobal* unk = getGimmickGlobal();
    if (unk) {
        unk->setElvGim(gimmickId, value);
    }

    return 0;
}

int setActMapObj(VMThread* vmThread) {
    int mapObjId;
    int state;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        mapObjId = vmArgIntGet(2, arg);
    }

    {
        VMArg* arg = vmArgPtrGet(vmThread, 2);
        state = vmArgIntGet(3, arg);
    }

    cf::CfObjectMove* mapObj = cf::CfMapObjList::getEntry(mapObjId & 0xFFFF);
    if (mapObj != nullptr) {
        if (mapObj->mTarget[0] != nullptr) {
            mapObj->startAct(state, 0, -1, 1);
        }
    }

    return 0;
}

int getMapID(VMThread* vmThread) {
    VMArg ret;
    ret.type = VM_TYPE_INT;
    ret.value.intVal = cf::CfGameManager::getMapId();
    vmRetValSet(vmThread, &ret);
    return 1;
}

int clearGimmickJump(VMThread* vmThread) {
    gmGameFlags = gmGameFlags & ~GAME_FLAG_GIMMICK_JUMP;

    if (gmGameFlags & GAME_FLAG_FIELD_READY) {
        cf::CfGameManager::clearGimmickJump();
    }

    return 0;
}

// Whether the place 1..3 of the main party is taken.
int partyMember(VMThread* vmThread) {
    int memberIdx;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        memberIdx = vmArgIntGet(2, arg);
    }

    cf::CtrlObjectParamSlots* partyData = cf::CtrlObjectParamWork::getSlots();
    int charId = partyData->ids.battle[memberIdx - 1];

    VMArg ret;
    ret.type = !charId + VM_TYPE_TRUE;
    vmRetValSet(vmThread, &ret);
    return 1;
}

#include "kyoshin/cf/CPartyGauge.hpp"

int clearPartyGauge(VMThread* vmThread) {
    if (cf::CBattleManager::getInstance() != nullptr) {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        bm->mPartyGauge.setClamped(0);
    }
    return 0;
}

int waitPop(VMThread* vmThread) {
    if (!isPopReady()) {
        if (!(gmPauseFlags & PAUSE_FLAG_WAIT_POP)) {
            sPopWaitTime = 0.0f;
        }
        gmPauseFlags |= PAUSE_FLAG_WAIT_POP;
        vmWaitModeSet(vmThread);
    } else {
        gmPauseFlags &= ~PAUSE_FLAG_WAIT_POP;
    }

    return 0;
}

int partyWarp(VMThread* vmThread) {
    for (int i = 1; i < 3; i++) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
        if (player != nullptr) {
            cf::CtrlPc* ctrl = static_cast<cf::CtrlPc*>(player->getController());
            if (ctrl != nullptr) {
                ctrl->mMovePc.requestWarp(1);
            }
        }
    }
    return 0;
}

int setMoney(VMThread* vmThread) {
    int amount;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        amount = vmArgIntGet(2, arg);
    }

    CItemBlock::setMoney(amount);
    return 0;
}

int addMoney(VMThread* vmThread) {
    int amount;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        amount = vmArgIntGet(2, arg);
    }

    CItemBlock::addMoney(amount);
    return 0;
}

int isTimeSkip(VMThread* vmThread) {
    int bit = gmPauseFlags.test(PAUSE_FLAG_TIME_SKIP);
    int result = (bit == 0) ? 2 : 1;

    VMArg ret;
    ret.type = result;
    vmRetValSet(vmThread, &ret);
    return 1;
}

int delHoldBox(VMThread* vmThread) {
    int charId;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        charId = vmArgIntGet(2, arg);
    }

    for (int kind = ITEM_KIND_HEAD; kind <= ITEM_KIND_LEGG; kind++) {
        CItemBlock::setHeldFlag(charId, 0, kind);
    }

    CItemBlock::setHeldFlag(charId, 0, ITEM_KIND_WEAPON);

    s16 buf;
    for (int k = 0; k < 8; k++) {
        CItemGemOwner* slotRef = CItemBlock::getGemOwner(charId, k);
        if (slotRef->mSlot != 0) {
            CItemBlock::returnHeldGem(charId, k, &buf);
        }
    }

    return 0;
}

int getWeaponID(VMThread* vmThread) {
    int charId;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        charId = vmArgIntGet(2, arg);
    }

    cf::CtrlObjectParamEntry* charData = cf::CtrlObjectParamWork::getCharEntry(charId & 0xFFFF);

    VMArg ret;
    ret.type = VM_TYPE_INT;
    ret.value.intVal = charData->mItemIds[5];
    vmRetValSet(vmThread, &ret);
    return 1;
}

int clearTbox(VMThread* pThread) {
    CfObjectManager* ptr = getInstance();
    if (ptr) ptr->clearTbox();
    return 0;
}

int returnTitle(VMThread* pThread) {
    CTaskGame::restartGame();
    return 0;
}

int dispLoading(VMThread* pThread) {
    CTaskGame::setLoadScreen(1, 0);
    return 0;
}

int addItemLimit(VMThread* vmThread) {
    int limit;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        limit = vmArgIntGet(2, arg);
    }

    CItemBlock::addItemLimit(limit);
    return 0;
}

int clearItemLimit(VMThread* pThread) {
    CItemBlock::clearItemLimit();
    return 0;
}

int clearEquipGem(VMThread* pThread) {
    cf::CtrlObjectParamWork::clearAllEquipGems();
    return 0;
}

int setPcCtrl(VMThread* vmThread) {
    int enable;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        enable = vmArgBoolGet(2, arg);
    }

    gmGameFlags = enable ? (gmGameFlags & ~GAME_FLAG_PC_CTRL_OFF) : (gmGameFlags | GAME_FLAG_PC_CTRL_OFF);
    return 0;
}

int setFieldVision(VMThread* pThread) {
    gmPauseFlags |= PAUSE_FLAG_FIELD_VISION;
    return 0;
}

int saveNamedCount(VMThread* vmThread) {
    int count = countNamedDefeated();
    int total = count + getGameFlag(FLAG_NAMED_COUNT);
    setGameFlag(FLAG_NAMED_COUNT, total < 0 ? 0 : (total > 0x3E7 ? 0x3E7 : total));
    return 0;
}

int isPal(VMThread* vmThread) {
    int isPal = CDeviceVI::isTvFormatPal();
    int result = (isPal == 0) ? 2 : 1;

    VMArg ret;
    ret.type = result;
    vmRetValSet(vmThread, &ret);
    return 1;
}

int setIgnorePal(VMThread* vmThread) {
    VMArg* arg = vmArgPtrGet(vmThread, 1);
    int val = vmArgBoolGet(2, arg);
    gmScene->setPalFixed(val != 0);
    return 0;
}

int isVoiceJP(VMThread* vmThread) {
    int lang = CGameOption::getInstance()->mVoiceLanguage;

    VMArg ret;
    ret.type = (lang != 1) + VM_TYPE_TRUE;
    vmRetValSet(vmThread, &ret);
    return 1;
}

static PluginFuncData sPluginCfsFuncDataTable[] = {
    { "mapJump", mapJump },
    { "setMapJumpArea", setMapJumpArea },
    { "setMapJumpAreaBox", setMapJumpAreaBox },
    { "setWarpArea", setWarpArea },
    { "setMapPreloadArea", setMapPreloadArea },
    { "setMapPreloadArea2", setMapPreloadArea2 },
    { "setEventArea", setEventArea },
    { "delEventArea", delEventArea },
    { "setTownArea", setTownArea },
    { "setPopSheet", setPopSheet },
    { "addPopID", addPopID },
    { "setTimeSpeed", setTimeSpeed },
    { "changeWalker", changeWalker },
    { "eventStart", eventStart },
    { "eventEnd", eventEnd },
    { "battleEventStart", battleEventStart },
    { "delAttr", delAttr },
    { "setMono", setMono },
    { "setMapDispID", setMapDispID },
    { "loadCfEvent", loadCfEvent },
    { "addItem", addItem },
    { "delItem", delItem },
    { "totalItem", totalItem },
    { "equipItem", equipItem },
    { "equipWeapon", equipWeapon },
    { "getWeaponSlot", getWeaponSlot },
    { "setWeaponSlot", setWeaponSlot },
    { "waitEventRes", waitEventRes },
    { "waitCfEvent", waitCfEvent },
    { "isMainParty", isMainParty },
    { "isResvParty", isResvParty },
    { "addParty", addParty },
    { "delParty", delParty },
    { "makeParty", makeParty },
    { "makeGuestParty", makeGuestParty },
    { "setFade", setFade },
    { "applyPcPrm", applyPcPrm },
    { "setDispOffArea", setDispOffArea },
    { "setWeather", setWeather },
    { "setWeatherArea", setWeatherArea },
    { "setGimmick", setGimmick },
    { "setElvGim", setElvGim },
    { "setActMapObj", setActMapObj },
    { "getMapID", getMapID },
    { "clearGimmickJump", clearGimmickJump },
    { "partyMember", partyMember },
    { "clearPartyGauge", clearPartyGauge },
    { "waitPop", waitPop },
    { "partyWarp", partyWarp },
    { "setMoney", setMoney },
    { "addMoney", addMoney },
    { "isTimeSkip", isTimeSkip },
    { "delHoldBox", delHoldBox },
    { "getWeaponID", getWeaponID },
    { "clearTbox", clearTbox },
    { "setScheduleType", setScheduleType },
    { "returnTitle", returnTitle },
    { "dispLoading", dispLoading },
    { "addItemLimit", addItemLimit },
    { "clearItemLimit", clearItemLimit },
    { "clearEquipGem", clearEquipGem },
    { "setPcCtrl", setPcCtrl },
    { "setFieldVision", setFieldVision },
    { "saveNamedCount", saveNamedCount },
    { "isPal", isPal },
    { "setIgnorePal", setIgnorePal },
    { "isVoiceJP", isVoiceJP },
    { nullptr, nullptr },
};

void pluginCfsRegist(){
    vmPluginRegist("cfs", sPluginCfsFuncDataTable);
}
