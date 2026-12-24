// Translation unit for kyoshin/plugin/pluginCfs
#include "kyoshin/cf/CfAward.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"  // CtrlObjectParam U16-row helpers (owner)
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfWeather.hpp"
// Plugin script functions

// Retail calls CItemBlock_getKindSlot/CItemBlock_getGemOwner with a full-width character id (no truncation
// mask at call sites); CfGameManager.hpp declares dataId as u16,
// which forces a rlwinm mask on every call and trips the illegal-overload
// rule if redeclared alongside. Rename the header forms out of the way for
// this TU and declare the retail (int) shapes instead.
#include "kyoshin/cf/CItemBlockApi.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/plugin/pluginCfs.hpp"
#include "kyoshin/plugin/pluginArgs.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/code_80296898.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/plugin/pluginCam.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlPc.hpp"
#include "monolib/scn/code_804BC9EC.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/UnkClass_805764CC.hpp"

// Retail passes the character id to CItemBlock_getKindSlot untruncated; the
// CfGameManager.hpp declaration takes u16, which would force a rlwinm mask
// at every call. This int-param extern "C" overload resolves instead for
// integer arguments (approved reloc-name fix, PLAN.md 17.6).

// code_800B06A4.cpp .sbss wait-pop timer (no owner header declares it).
extern f32 sFieldResetFloat;

// Imports whose definitions are C-linkage functions in other units (no owner
// header declares them yet).
extern "C" {
    void CTaskGame_setLoadScreen(int, int);

    // CDeviceVI::isTvFormatPal is a static member declared in CDeviceVI.hpp.
    // CItem_initItemImplInstances now uses its definition's
    // CItemImpl*signature from CfGameManager.hpp; item pointers
    // are cast at the call sites.


    // CtrlRemote_SetSharedBit: declared (u32,u32) by CfGameManager.hpp:767 - local
    // (int,int) form conflicts (10197). The header decl was removed by a
    // concurrent rename, so spell the (u32,u32) form locally (identical
    // redeclaration is harmless even if a header provides it again).
    void CtrlRemote_SetSharedBit(u32, u32);
}
void gmWalkByName(const char*);
void CTaskGame_callCGameInit();
int scanBattleReady();
void CtrlObjectParam_RefreshAllEquipImpls();
void CItemBlock_clearSlotCnt();
void UIBattleReleaseAll();


// --- setMapJumpArea (us-8004785c) ---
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
    const char* name = getOptString(pThread, idx, NULL);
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

    cf::CfObjectColl* mgr = static_cast<cf::CfObjectColl*>(cf::CfGameManager::createBdatCollisionObj());
    if (mgr != NULL) {
        mgr->setupVecPair(&posA, &posB, r, 360.0f);
        mgr->setupVecsState1(&min, &max, r);

        ml::CVec3 center = (min + max) * 0.5f;
        mgr->CfObject_setMoveTargetVec(&center);
        mgr->setResIdPairName(mapId, areaId, name);
        mgr->setPointEnabled(flag != 0);
        mgr->field_0x148 = yaw;
    }

    cf::CfGameManager::setNextFieldBgm(bgmDay, bgmNight, 4.0f);
    return 0;
}

void cf::CfObjectPoint::CfObject_setMoveTargetVec(const ml::CVec3* vec) {
    mPos = *vec;
}

// --- setMapJumpAreaBox (us-80047e18) ---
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
    const char* name = getOptString(pThread, idx, NULL);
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

    cf::CfObjectColl* mgr = static_cast<cf::CfObjectColl*>(cf::CfGameManager::createBdatCollisionObj());
    if (mgr != NULL) {
        mgr->setupVecPair(&pos, &pos, 0.1f, 360.0f);
        mgr->setupRotBoxFromAVec(&box, &size, 0.0f);
        mgr->setResIdPairName(mapId, areaId, name);
        mgr->setPointEnabled(flag != 0);
        mgr->field_0x148 = yaw;
    }

    cf::CfGameManager::setNextFieldBgm(bgmDay, bgmNight, 4.0f);
    return 0;
}

// --- setWarpArea (us-80048238) ---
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
    const char* name = getOptString(pThread, idx, NULL);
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

    cf::CfObjectColl* mgr = static_cast<cf::CfObjectColl*>(cf::CfGameManager::createBdatCollisionObj());
    if (mgr != NULL) {
        mgr->setupVecsState6(&min, &max, effectOut, soundOut, effectIn, soundIn, r);
        mgr->setupVecPair(&posA, &posB, r, 360.0f);

        ml::CVec3 center = (min + max) * 0.5f;
        mgr->CfObject_setMoveTargetVec(&center);
        mgr->setResIdPairName(mapId, areaId, name);
        mgr->setPointEnabled(flag != 0);
        mgr->field_0x148 = yaw;
    }

    cf::CfGameManager::setNextFieldBgm(bgmDay, bgmNight, 4.0f);
    return 0;
}

// --- setMapPreloadArea (us-800487dc) ---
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
        static_cast<cf::CfObjectColl*>(cf::CfGameManager::createBdatCollisionObj());
    if (mgr != NULL) {
        mgr->setupVecsState0(&start, &end, r);
        mgr->setResIdPairName(mapId, areaId, 0);

        mgr->setPointEnabled(flag != 0);
    }

    return 0;
}

// --- mapJump (us-80048a5c) ---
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
        name = NULL;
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

    // Fixed-point -> float position (MWCC 0x4330/xoris conversion idiom);
    // separate assignments let each result die immediately (no FPR saves)
    ml::CVec3 pt;
    pt.x = (float)(s32)fx / 4096.0f;
    pt.y = (float)(s32)fy / 4096.0f;
    pt.z = (float)(s32)fz / 4096.0f;

    cf::CfGameManager::jumpMap(mapId & 0xFFFF, areaId & 0xFFFF,
                                           &pt, name,
                                           (float)yaw);
    cf::CfGameManager::setTownBgm(bgmDay, bgmNight, 4.0f, 1);
    return 0;
}

// --- setMapPreloadArea2 (us-80048c84) ---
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

    cf::CfObjectColl* area = static_cast<cf::CfObjectColl*>(cf::CfGameManager::createBdatCollisionObj());
    if (area != NULL) {
        ml::CVec3 top;
        top = bottom;
        top.y += h;
        area->setupVecsState0(&bottom, &top, r);
        area->setResIdPairName(mapId, areaId, NULL);
        area->setPointEnabled(flag != 0);
    }

    return 0;
}

// --- setEventArea (us-80048ecc) ---
// Trigger of a script event: name of the event, foot of the cylinder, radius and height; optional: a
// tag that the area does not keep and an enable flag.
int setEventArea(VMThread* pThread) {
    int idx = 7;
    const char* tag;
    const char* eventName;

    eventName = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    int x = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    int y = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int z = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    int radiusFixed = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    int heightFixed = vmArgFixedGet(7, vmArgPtrGet(pThread, 6));

    // Optional tag string (arg 7) and optional flag (arg 8).
    if (vmArgOmitChk(pThread, idx)) {
        tag = 0;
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

    cf::CfObjectColl* mgr = static_cast<cf::CfObjectColl*>(cf::CfGameManager::createBdatCollisionObj());
    if (mgr != NULL) {
        ml::CVec3 top;
        top.x = bottom.x;
        top.z = bottom.z;
        top.y = bottom.y + height;
        mgr->setupVecsState2(&bottom, &top, radius);
        mgr->setResIdPathName(eventName, tag);

        mgr->setPointEnabled(flag != 0);
    }

    return 0;
}

// --- delEventArea (us-80049130) ---
// Without a name all event areas go.
int delEventArea(VMThread* pThread) {
    const char* name;
    if (vmArgOmitChk(pThread, 1)) {
        name = 0;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, 1);
        name = vmArgStringGet(2, arg);
    }
    gmWalkByName(name);
    return 0;
}

// --- setTownArea (us-80049190) ---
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

    // Two trailing optional ints fetched and discarded. The rolling-index
    // bump sits between argument setup and the pointer fetch
    // (vmArgPtrGet(pThread, idx++)); the last block's read arm is inline.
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

    cf::CfObjectColl* mgr = static_cast<cf::CfObjectColl*>(cf::CfGameManager::createBdatCollisionObj());
    if (mgr != NULL) {
        ml::CVec3 top;
        top = bottom;
        top.y += h;
        mgr->setupVecsState3(&bottom, &top, r);

        if (name != NULL) {
            // The town has one resource name for the day and one for the night.
            ml::FixStr<32> resName;
            ml::FixStr<32> townName(name);

            resName = townName + "am";
            mgr->setNameSlot(resName.c_str(), 0);

            resName = townName + "pm";
            mgr->setNameSlot(resName.c_str(), 1);
        } else {
            mgr->setNameSlot(name, 0);
            mgr->setNameSlot(name, 1);
        }

        mgr->setPointEnabled(flag != 0);
    }

    return 0;
}

// --- addPopID (us-8004953c) ---
int addPopID(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    cf::CfGameManager::addPopId(vmArgIntGet(2, arg));
    return 0;
}

// --- setTimeSpeed (us-80049574) ---
int setTimeSpeed(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    cf::CfGameManager::setTimeSpeed(vmArgIntGet(2, arg));
    return 0;
}

// --- setPopSheet (us-800495ac) ---
int setPopSheet(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    cf::CfGameManager::setPopSheet(vmArgStringGet(2, arg));
    return 0;
}

// --- changeWalker (us-800495e4) ---
int changeWalker(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int charId = vmArgIntGet(2, arg);
    cf::CfGameManager::changeLeader(charId, 1);
    return 0;
}

// --- eventStart (us-80049624) ---
int eventStart(VMThread* pThread) {
    int eventId;
    int idx = 1;
    if (vmArgOmitChk(pThread, idx)) {
        eventId = 0;
        idx++;
    } else {
        eventId = vmArgIntGet(2, vmArgPtrGet(pThread, idx++));
    }

    // Fused ternary keeps the priority value in the return-value register
    // across both arms, matching retail's register allocation.
    cf::CfGameManager::startEvent(
        eventId,
        vmArgOmitChk(pThread, idx)
            ? 0
            : vmArgIntGet(idx, vmArgPtrGet(pThread, idx++)));
    cf::CBattleManager::getInstance()->markList3ActorsFlag40();
    return 0;
}

int battleEventStart(VMThread* pThread) {
    gmGameFlags |= 0x40000;
    return 0;
}

// --- eventEnd (us-800496fc) ---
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

// --- delAttr (us-8004975c) ---
int delAttr(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    gmWalkByType(vmArgIntGet(2, arg));
    return 0;
}

// --- setMono (us-80049794) ---
int setMono(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int val = vmArgBoolGet(2, arg);
    setMonoFlag(val != 0);
    return 0;
}

// --- setMapDispID (us-800497d8) ---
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
    
    cf::CfObjectMap* gm = cf::CfGameManager::getGameSubManager();
    if (gm) {
        if (show) {
            if (model) CTaskLOD::activateLOD(dispId);
            if (scene) { getScnHandle()->clrSeenBit(dispId); }
            if (effect) gm->mMpf.forwardMpfCallB(dispId);
        } else {
            if (model) CTaskLOD::deactivateLOD(dispId);
            if (scene) { getScnHandle()->setSeenBit(dispId); }
            if (effect) gm->mMpf.forwardMpfCallC(dispId);
        }
    }
    return 0;
}

// --- loadCfEvent (us-80049918) ---
int loadCfEvent(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    const char* str = vmArgStringGet(2, arg);
    cf::CfGameManager::loadCfEvent(str);
    return 0;
}

// --- waitCfEvent (us-80049950) ---
int waitCfEvent(VMThread* pThread) {
    if (cf::CfGameManager::isEventActive()) {
        vmWaitModeSet(pThread);
    }
    return 0;
}

// --- isMainParty (us-80049990) ---
int isMainParty(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int charId = vmArgIntGet(2, arg);
    
    VMArg ret;
    int out[2]; // kind of party (1 main, 2 reserve) and place in it
    out[0] = 0;
    out[1] = -1;
    cf::CtrlObjectParamSlots* data = CtrlObjectParam_GetSlotTableBase();
    data->findTypeIndex(charId, &out[0], &out[1]);
    
    ret.type = (out[0] != 1) + VM_TYPE_TRUE;
    vmRetValSet(pThread, &ret);
    return 1;
}

// --- isResvParty (us-80049a28) ---
int isResvParty(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int charId = vmArgIntGet(2, arg);
    
    VMArg ret;
    int out[2]; // kind of party (1 main, 2 reserve) and place in it
    out[0] = 0;
    out[1] = -1;
    cf::CtrlObjectParamSlots* data = CtrlObjectParam_GetSlotTableBase();
    data->findTypeIndex(charId, &out[0], &out[1]);
    
    ret.type = (out[0] != 2) + VM_TYPE_TRUE;
    vmRetValSet(pThread, &ret);
    return 1;
}

// --- addParty (us-80049ac0) ---
int addParty(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int charId = vmArgIntGet(2, arg);

    // kind of party (1 main, 2 reserve) and place in it
    int out[2];
    out[0] = 0;
    out[1] = -1;
    CtrlObjectParam_GetSlotTableBase()->findTypeIndex(charId, &out[0], &out[1]);

    int inReserve = out[0] == 2;
    if (inReserve != 1 && inReserve != 2) {
        cf::CtrlObjectParamSlots* party = CtrlObjectParam_GetSlotTableBase();
        int replaced = 0; // the other id of the same character leaves

        if (charId == 9)       replaced = 6;
        else if (charId == 10) replaced = 7;
        else if (charId == 6)  replaced = 9;
        else if (charId == 7)  replaced = 10;
        else if (charId == 12) replaced = 4;
        else if (charId == 13) replaced = 4;

        if (replaced) party->clearValue(replaced);

        if (!party->insertValue(charId, 1)) {
            party->insertValue(charId, 2);
        }
    }

    cf::CfGameManager::setCharJoined(charId, 1);
    return 0;
}

// --- makeParty (us-80049bf8) ---
// The ids of up to seven characters, the leader first, and an optional flag that respawns the party
// around the leader (default on). The three on the field keep their positions and directions.
int makeParty(VMThread* pThread) {
    int idx = 2;
    int id0 = vmArgIntGet(2, vmArgPtrGet(pThread, 1));

    int id1 = getOptInt(pThread, idx, 0);
    int id2 = getOptInt(pThread, idx, 0);
    int id3 = getOptInt(pThread, idx, 0);
    int id4 = getOptInt(pThread, idx, 0);
    int id5 = getOptInt(pThread, idx, 0);
    int id6 = getOptInt(pThread, idx, 0);
    BOOL respawn = vmArgOmitChk(pThread, idx) ? TRUE : vmArgBoolGet(idx, vmArgPtrGet(pThread, idx++));

    u16 party[9];
    memset(party, 0, 0x12);
    party[0] = id0;
    party[1] = id1;
    party[2] = id2;
    party[3] = id3;
    party[4] = id4;
    party[5] = id5;
    party[6] = id6;

    ml::CVec3 pos[3];
    float yaw[3];
    float zero = 0.0f;
    for (int i = 0; i < 3; i++) {
        pos[i] = ml::CVec3::zero;
        yaw[i] = zero;
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
        if (player != NULL) {
            pos[i] = *player->CfObject_getPosVector();
            yaw[i] = player->CfObject_getMoveHeadAngle();
        }
    }

    cf::CfGameManager::setParty(party, 1);

    if (respawn != 0) {
        cf::CtrlObjectParamSlots* slots = CtrlObjectParam_GetSlotTableBase();
        cf::CfGameManager::changeLeader(slots->ids.arr1[0], 1);
    }

    if (cf::CfGameManager::getStoryProgress() == 1 &&
        cf::CfGameManager::isVisionPackLoaded()) {
        UIBattleReleaseAll();
    }

    for (int i = 0; i < 3; i++) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
        if (player != NULL) {
            player->CfObject_setMoveTargetVec(&pos[i]);
            player->CfObject_setMoveHeadAngle(yaw[i]);
        }
    }

    return 0;
}

// Kept out of line here: retail's cfCam_nop2194 reaches this body through a
// direct bl, which an in-class inline would fold away.
float cf::CfObject::CfObject_getMoveHeadAngle() {
    return this->mRot.y;
}

// --- makeGuestParty (us-80049f84) ---
// Rolling optional-arg walk; the index bump sits between argument setup and
// the call in retail, written here as a post-increment on vmArgPtrGet's arg.
int makeGuestParty(VMThread* pThread) {
    int id0, id1;
    int v31 = 1;
    
    if (vmArgOmitChk(pThread, 1)) { id0 = 0; v31 = 2; }
    else { VMArg* arg = vmArgPtrGet(pThread, v31++); id0 = vmArgIntGet(v31, arg); }
    
    if (vmArgOmitChk(pThread, v31)) { id1 = 0; v31++; }
    else { VMArg* arg = vmArgPtrGet(pThread, v31++); id1 = vmArgIntGet(v31, arg); }
    
    if (vmArgOmitChk(pThread, v31)) { v31 = 0; }
    else { VMArg* arg = vmArgPtrGet(pThread, v31++); v31 = vmArgIntGet(v31, arg); }
    
    cf::CtrlObjectParamSlots* party = CtrlObjectParam_GetSlotTableBase();
    party->ids.arr3[0] = id0 & 0xFFFF;
    party->ids.arr3[1] = id1 & 0xFFFF;
    party->ids.arr3[2] = v31 & 0xFFFF;
    party->validate();
    return 0;
}

// --- delParty (us-8004a0a0) ---
int delParty(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int charId = vmArgIntGet(2, arg);
    cf::CtrlObjectParamSlots* party = CtrlObjectParam_GetSlotTableBase();
    party->clearValue(charId);
    return 0;
}

// --- addItem (us-8004a0ec) ---
int addItem(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int itemId = vmArgIntGet(2, arg);
    // Retail tests the record pointer through the int neg/or/srwi idiom
    // (no bool/compare form of the pointer reproduces it).
    int result = (int)CItem_thunkAllocRecord(itemId, 1);
    
    VMArg ret;
    ret.type = !((u32)(-result | result) >> 31) + VM_TYPE_TRUE;
    vmRetValSet(pThread, &ret);
    return 1;
}

// --- delItem (us-8004a160) ---
int delItem(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int itemId = vmArgIntGet(2, arg);
    
    int count;
    if (vmArgOmitChk(pThread, 2)) {
        count = 1;
    } else {
        VMArg* arg2 = vmArgPtrGet(pThread, 2);
        count = vmArgIntGet(3, arg2);
    }
    
    CItem_consumeFamilyCnt(itemId & 0xFFFF, count);
    return 0;
}

// --- totalItem (us-8004a1ec) ---
int totalItem(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int itemId = vmArgIntGet(2, arg);
    int count = CItem_sumFamilyByte6(itemId);
    
    VMArg ret;
    ret.type = 3;
    ret.value.intVal = count;
    vmRetValSet(pThread, &ret);
    return 1;
}

// --- equipItem (us-8004a24c) ---
// Reads a character id plus five optional slot ids (rolling omitted-index,
// defaults -1), then for each equip slot 0..4 syncs the character record and
// (for party characters 1-11) the inventory entry.
int equipItem(VMThread* vmThread) {
    CItemData* slotRec;
    bool keepCurrent;
    int idx = 2;
    int charId = vmArgIntGet(2, vmArgPtrGet(vmThread, 1));

    int id0 = getOptInt(vmThread, idx, -1);
    int id1 = getOptInt(vmThread, idx, -1);
    int id2 = getOptInt(vmThread, idx, -1);
    int id3 = getOptInt(vmThread, idx, -1);
    int id4 = vmArgOmitChk(vmThread, idx) ? -1 : vmArgIntGet(idx, vmArgPtrGet(vmThread, idx++));

    if (CtrlRemote_TouchBitByArg(0x3508)) {
        return 0;
    }

    int changed = 0;
    int slots[5];
    slots[0] = id0;
    slots[1] = id1;
    slots[2] = id2;
    slots[3] = id3;
    slots[4] = id4;

    cf::CtrlObjectParamEntry* charData = CtrlObjectParam_GetCharEntry(charId & 0xFFFF);
    cf::CtrlObjectParamSlots* mgrData = CtrlObjectParam_GetSlotTableBase();
    int inParty = mgrData->hasValue(charId);

    for (int slot = 0; slot <= 4; slot++) {
        slotRec = charData->getEquipItem(slot);
        int itemId = slots[slot];
        int requested = itemId;
        int act = 0;

        if (slotRec != NULL) {
            // Same item type already equipped: nothing to do
            if (itemId >= 0 && itemId != (int)(slotRec->field_00 >> 20)) {
                // Item-type probe via the singleton (result discarded)
                CItem_initItemImplInstances(slotRec)->clear(slotRec);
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
                CItem_findOrCreateRec(itemId, &outShort, 1, &outInt);
                charData->writeEquipSlot(slot, outShort);
            } else {
                charData->setSlotRowId(slot, itemId);
            }

            // Equip-slot index -> item-type id
            int type = 0;
            if (slot == 0) type = 4;
            else if (slot == 1) type = 5;
            else if (slot == 2) type = 6;
            else if (slot == 3) type = 7;
            else if (slot == 4) type = 8;
            else if (slot == 5) type = 2;

            if (1 <= charId && charId <= 11) {
                CItemData* invSlot = CItemBlock_getKindSlot(type, charId, 0);
                if (itemId != 0) {
                    if (requested >= 0) {
                        invSlot->initFromFamily((u16)itemId, 1);
                    }
                } else {
                    CItem_initItemImplInstances(invSlot)->clear(invSlot);
                }

                for (int k = 0; k < 8; k++) {
                    CItemGemOwner* ref = CItemBlock_getGemOwner(charId, k);
                    if (ref->mSlot == slot + 1) {
                        s16 scratch;
                        CItem_clearCharSubSlot(charId, k, &scratch);
                    }
                }
            }
        }
    }

    if (changed) {
        walkListByItemId(charId, 0);
    }

    return 0;
}

// --- equipWeapon (us-8004a608) ---
int equipWeapon(VMThread* pThread) {
    CItemData* weaponSlot;
    int charId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int weaponId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));

    if (CtrlRemote_TouchBitByArg(0x3508)) {
        return 0;
    }

    cf::CtrlObjectParamEntry* charData = CtrlObjectParam_GetCharEntry((u16)charId);
    weaponSlot = charData->getEquipItem(5);

    if (weaponSlot != NULL) {
        if (weaponId != (int)(weaponSlot->field_00 >> 20)) {
            CItem_initItemImplInstances(weaponSlot)->clear(weaponSlot);
            u32 created;
            s16 slotVal;
            CItem_findOrCreateRec(weaponId, &slotVal, 1, &created);
            charData->setEquipSlot5(slotVal);
            walkListByItemId(charId, 0);
            gmPauseFlags |= 0x08000000;
        }
    } else {
        CtrlObjectParam_GetCharEntry((u16)charId)->setSlotRowId(5, weaponId);

        if (1 <= charId && charId <= 11) {
            s16 syncId;
            CItemData* invSlot = CItemBlock_getKindSlot(2, charId, 0);
            if (weaponId != 0) {
                invSlot->initFromFamily((u16)weaponId, 1);
                invSlot->reCount();
            } else {
                CItem_initItemImplInstances(invSlot)->clear(invSlot);
            }

            for (int k = 0; k < 8; k++) {
                CItemGemOwner* slotRef = CItemBlock_getGemOwner(charId, k);
                if (slotRef->mSlot == 6) {
                    CItem_clearCharSubSlot(charId, k, &syncId);
                }
            }
        }
    }

    return 0;
}

// --- getWeaponSlot (us-8004a7c8) ---
// Reads the equipped weapon id of a character. Prefers the character's
// weapon slot record (+0x1C list, index 5); if absent, falls back to the
// inventory slot 2 entry when its item-type nibble is 2 (weapon).
int getWeaponSlot(VMThread* vmThread) {
    CItemData* slotData;
    int charId;
    int itemId;

    VMArg* arg = vmArgPtrGet(vmThread, 1);
    charId = vmArgIntGet(2, arg);
    cf::CtrlObjectParamEntry* charData = CtrlObjectParam_GetCharEntry(charId & 0xFFFF);
    itemId = 0;
    slotData = charData->getEquipItem(5);

    if (slotData != NULL) {
        CItemImpl* inst = CItem_initItemImplInstances(slotData);
        itemId = inst->getSlotNum(slotData) & 0xFFFF;
    } else {
        // Swapped first guard blocks MWCC's unsigned-range fusion so the
        // two signed cmpi/branch pairs stay byte-identical to retail.
        do {
            if (1 > charId) break;
            if (charId > 11) break;
            CItemData* invSlot = CItemBlock_getKindSlot(2, charId, 0);
            // Item-type nibble sits at bits 16-19; reading it unsigned lets
            // MWCC fold shift+mask into a single rotate and emit cmpli.
            if ((invSlot->field_00 >> 16 & 0xF) == 2) {
                CItemImpl* inst = CItem_initItemImplInstances(invSlot);
                itemId = inst->getSlotNum(invSlot) & 0xFFFF;
            }
        } while (0);
    }

    VMArg ret;
    ret.type = 3;
    ret.value.intVal = itemId;
    vmRetValSet(vmThread, &ret);
    return 1;
}

// --- setWeaponSlot (us-8004a8d8) ---
// Writes a weapon id into the character's weapon slot (or the inventory
// fallback for guest characters 1-11 without a slot record).
int setWeaponSlot(VMThread* vmThread) {
    CItemData* slotData;
    int charId;
    int itemId;

    VMArg* arg = vmArgPtrGet(vmThread, 1);
    charId = vmArgIntGet(2, arg);
    arg = vmArgPtrGet(vmThread, 2);
    itemId = vmArgIntGet(3, arg);

    cf::CtrlObjectParamEntry* charData = CtrlObjectParam_GetCharEntry(charId & 0xFFFF);
    slotData = charData->getEquipItem(5);

    if (slotData != NULL) {
        CItemImpl* inst = CItem_initItemImplInstances(slotData);
        inst->setSlotNum(slotData, itemId);
    } else {
        // Swapped-operand guards block MWCC's range-check fusion (see getWeaponSlot).
        do {
            if (1 > charId) break;
            if (11 < charId) break;
            CItemData* invSlot = CItemBlock_getKindSlot(2, charId, 0);
            CItemImpl* inst = CItem_initItemImplInstances(invSlot);
            inst->setSlotNum(invSlot, itemId);
        } while (0);
    }

    VMArg ret;
    ret.type = 3;
    ret.value.intVal = itemId;
    vmRetValSet(vmThread, &ret);
    return 1;
}

// --- waitEventRes (us-8004a9ec) ---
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

// --- setFade (us-8004aa44) ---
// Converts four fixed-point color args (and an optional frame count) to a
// float RGBA array; the (f32)(s32) casts emit MWCC's 0x4330/xoris/lfd/fsubs
// idiom with the magic and the 4096.0 divisor pooled/named like retail.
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

// --- applyPcPrm (us-8004ab9c) ---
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

    if (CtrlRemote_TouchBitByArg(0x3508)) {
        return 0;
    }

    cf::CfGameManager::copyCharParam(srcCharId, dstCharId);
    cf::CfGameManager::setCharJoined(dstCharId, 0);
    return 0;
}

// --- setDispOffArea (us-8004ac34) ---
// Hide the other characters near an object: the object and the distance from it. The distance is a
// fixed-point argument that is used without the division by 4096.
int setDispOffArea(VMThread* vmThread) {
    VMArg* arg = vmArgPtrGet(vmThread, 1);
    VMArg* ocObj = static_cast<VMArg*>(vmArgOCGet(2, arg));
    arg = vmArgPtrGet(vmThread, 2);
    int distance = vmArgFixedGet(3, arg);

    cf::CfObject* obj = ArtsSelect_Lookup(ArtsSelect_GetContainer(), ocObj->value.uintVal);

    if (obj != NULL) {
        UnkClass_805764CC* manager = getInstance();
        manager->setTrackedTarget(obj, 1, distance);
    }

    return 0;
}

// --- setScheduleType (us-8004ace0) ---
int setScheduleType(VMThread* vmThread) {
    VMArg* ocObj;
    int enable;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        ocObj = static_cast<VMArg*>(vmArgOCGet(2, arg));
    }

    {
        VMArg* arg = vmArgPtrGet(vmThread, 2);
        enable = vmArgBoolGet(3, arg);
    }

    cf::CfObjectMove* obj = static_cast<cf::CfObjectMove*>(ArtsSelect_Lookup(ArtsSelect_GetContainer(), ocObj->value.uintVal));

    if (obj != NULL) {
        int flags = (int)obj->unk64;
        if (flags & 0x08) {
            obj->forwardNpcSignal(enable != 0);
        }
    }

    return 0;
}

// --- setWeather (us-8004ad78) ---
int setWeather(VMThread* vmThread) {
    int weatherId;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        weatherId = vmArgIntGet(2, arg);
    }

    CfWeather_set(weatherId);
    return 0;
}

// --- setWeatherArea (us-8004adb0) ---
int setWeatherArea(VMThread* vmThread) {
    int areaId;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        areaId = vmArgIntGet(2, arg);
    }

    CfWeather_setArea(areaId);
    return 0;
}

// --- setGimmick (us-8004ade8) ---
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

    CGimmickGlobal* unk = getUnk80664658();
    if (unk) {
        if (state == 0)
            unk->dispatch14ByRow(gimmickId);
        else if (state == 1)
            unk->dispatch18ByRow(gimmickId);
        else if (state == 2)
            unk->dispatch1CType1(gimmickId);
    }

    return 0;
}

// --- setElvGim (us-8004ae94) ---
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

    CGimmickGlobal* unk = getUnk80664658();
    if (unk) {
        unk->toggleElevatorLod(gimmickId, value);
    }

    return 0;
}

// --- setActMapObj (us-8004af14) ---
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

    cf::CfObjectMove* mapObj = static_cast<cf::CfObjectMove*>(cf::CfMapObjList::getEntry(mapObjId & 0xFFFF));
    if (mapObj != NULL) {
        if (mapObj->mTarget[0] != 0) {
            mapObj->setAnimModeArgs(state, 0, -1, 1);
        }
    }

    return 0;
}

// --- getMapID (us-8004afac) ---
int getMapID(VMThread* vmThread) {
    VMArg ret;
    ret.type = 3;
    ret.value.intVal = cf::CfGameManager::getMapId();
    vmRetValSet(vmThread, &ret);
    return 1;
}

// --- clearGimmickJump (us-8004aff4) ---
int clearGimmickJump(VMThread* vmThread) {
    unsigned long flags = gmGameFlags;
    gmGameFlags = flags & ~0x80000;

    if (flags & 0x80) {
        cf::CfGameManager::clearGimmickJump();
    }

    return 0;
}

// --- partyMember (us-8004b02c) ---
// Whether the place 1..3 of the main party is taken.
int partyMember(VMThread* vmThread) {
    int memberIdx;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        memberIdx = vmArgIntGet(2, arg);
    }

    cf::CtrlObjectParamSlots* partyData = CtrlObjectParam_GetSlotTableBase();
    int charId = partyData->ids.arr1[memberIdx - 1];

    VMArg ret;
    ret.type = !charId + VM_TYPE_TRUE;
    vmRetValSet(vmThread, &ret);
    return 1;
}

#include "kyoshin/menu/code_8018C5FC.hpp"

// --- clearPartyGauge (us-8004b0a8) ---
int clearPartyGauge(VMThread* vmThread) {
    cf::CBattleManager* battleMgr = cf::CBattleManager::getInstance();
    if (battleMgr != NULL) {
        cf::CBattleManager* gauge = cf::CBattleManager::getInstance();
        gauge->unk194.setClamped(0);
    }
    return 0;
}

// --- waitPop (us-8004b0e4) ---
int waitPop(VMThread* vmThread) {
    if (!scanBattleReady()) {
        if (!(gmPauseFlags & 0x10)) {
            sFieldResetFloat = 0.0f;
        }
        gmPauseFlags |= 0x10;
        vmWaitModeSet(vmThread);
    } else {
        gmPauseFlags &= ~0x10;
    }

    return 0;
}

// --- partyWarp (us-8004b154) ---
int partyWarp(VMThread* vmThread) {
    for (int i = 1; i < 3; i++) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
        if (player != NULL) {
            cf::CtrlPc* ctrl = (cf::CtrlPc*)player->CfObject_getCurrentTarget();
            if (ctrl != NULL) {
                ctrl->mMovePc.condFullReset(1);
            }
        }
    }
    return 0;
}

// --- setMoney (us-8004b1dc) ---
int setMoney(VMThread* vmThread) {
    int amount;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        amount = vmArgIntGet(2, arg);
    }

    CItemBlock_setMoney(amount);
    return 0;
}

// --- addMoney (us-8004b214) ---
int addMoney(VMThread* vmThread) {
    int amount;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        amount = vmArgIntGet(2, arg);
    }

    CItemBlock_addMoney(amount);
    return 0;
}

// --- isTimeSkip (us-8004b24c) ---
int isTimeSkip(VMThread* vmThread) {
    unsigned long flags = gmPauseFlags;
    int bit = (flags >> 26) & 1;
    int result = (bit == 0) ? 2 : 1;

    VMArg ret;
    ret.type = result;
    vmRetValSet(vmThread, &ret);
    return 1;
}

// --- delHoldBox (us-8004b288) ---
int delHoldBox(VMThread* vmThread) {
    int charId;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        charId = vmArgIntGet(2, arg);
    }

    for (int slot = 4; slot <= 8; slot++) {
        CItemBlock_setKindFlag(charId, 0, slot);
    }

    CItemBlock_setKindFlag(charId, 0, 2);

    s16 buf;
    for (int k = 0; k < 8; k++) {
        CItemGemOwner* slotRef = CItemBlock_getGemOwner(charId, k);
        if (slotRef->mSlot != 0) {
            CItem_clearCharSubSlot(charId, k, &buf);
        }
    }

    return 0;
}

// --- getWeaponID (us-8004b338) ---
int getWeaponID(VMThread* vmThread) {
    int charId;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        charId = vmArgIntGet(2, arg);
    }

    cf::CtrlObjectParamEntry* charData = CtrlObjectParam_GetCharEntry(charId & 0xFFFF);

    VMArg ret;
    ret.type = 3;
    ret.value.intVal = charData->field_02[5];
    vmRetValSet(vmThread, &ret);
    return 1;
}

int clearTbox(VMThread* pThread) {
    UnkClass_805764CC* ptr = getInstance();
    if (ptr) ptr->resetTboxThenMask();
    return 0;
}

int returnTitle(VMThread* pThread) {
    CTaskGame_callCGameInit();
    return 0;
}

int dispLoading(VMThread* pThread) {
    CTaskGame_setLoadScreen(1, 0);
    return 0;
}

// --- addItemLimit (us-8004b41c) ---
int addItemLimit(VMThread* vmThread) {
    int limit;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        limit = vmArgIntGet(2, arg);
    }

    CItemBlock_addSlotCount(limit);
    return 0;
}

int clearItemLimit(VMThread* pThread) {
    CItemBlock_clearSlotCnt();
    return 0;
}

int clearEquipGem(VMThread* pThread) {
    CtrlObjectParam_RefreshAllEquipImpls();
    return 0;
}

// --- setPcCtrl (us-8004b49c) ---
int setPcCtrl(VMThread* vmThread) {
    int enable;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        enable = vmArgBoolGet(2, arg);
    }

    gmGameFlags = enable ? (gmGameFlags & ~0x2000) : (gmGameFlags | 0x2000);
    return 0;
}

int setFieldVision(VMThread* pThread) {
    gmPauseFlags |= 0x20000000;
    return 0;
}

// --- saveNamedCount (us-8004b4fc) ---
int saveNamedCount(VMThread* vmThread) {
    int count = countCollepedia();
    int total = count + CtrlRemote_TouchBitByArg(0x10A);
    CtrlRemote_SetSharedBit(0x10A, total < 0 ? 0 : (total > 0x3E7 ? 0x3E7 : total));
    return 0;
}

// --- isPal (us-8004b55c) ---
int isPal(VMThread* vmThread) {
    int isPal = CDeviceVI::isTvFormatPal();
    int result = (isPal == 0) ? 2 : 1;

    VMArg ret;
    ret.type = result;
    vmRetValSet(vmThread, &ret);
    return 1;
}

// --- setIgnorePal (us-8004b5a8) ---
int setIgnorePal(VMThread* vmThread) {
    VMArg* arg = vmArgPtrGet(vmThread, 1);
    int val = vmArgBoolGet(2, arg);
    gmScene->setPalFixFlag(val != 0);
    return 0;
}

// --- isVoiceJP (us-8004b5f4) ---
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
    { 0, 0 },
};

void pluginCfsRegist(){
    vmPluginRegist("cfs", sPluginCfsFuncDataTable);
}