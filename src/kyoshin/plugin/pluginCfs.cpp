// Translation unit for kyoshin/plugin/pluginCfs
#include "kyoshin/cf/CfAward.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"  // CtrlObjectParam U16-row helpers (owner)
#include "kyoshin/cf/CtrlRemoteApi.hpp"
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
// header declares them yet): CTaskGame, CItem, cf/code_8016F2E0, code_800B06A4,
// CfObjectColl and monolib code_804BC9EC.
extern "C" {
    void CTaskGame_setLoadScreen(int, int);
    void updateReloadFloat(int);
    void seedReloadTmr(int);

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


// Batch 1: Plugin functions (pluginCfs.cpp)
// ============================================================================

// Optional trailing arguments: read the one at idx, or take the default when the script leaves it
// out. idx steps past it either way.
static inline int getOptInt(VMThread* pThread, int& idx, int def) {
    int value;
    if (vmArgOmitChk(pThread, idx)) {
        value = def;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        value = vmArgIntGet(idx, arg);
    }
    return value;
}

static inline const char* getOptString(VMThread* pThread, int& idx, const char* def) {
    const char* value;
    if (vmArgOmitChk(pThread, idx)) {
        value = def;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        value = vmArgStringGet(idx, arg);
    }
    return value;
}

// --- setMapJumpArea (us-8004785c) ---
// Two ids, the box corners, the two return positions and a radius, then an optional fade
// (default 0x168), name, enable flag and the two text ids queued when the jump triggers.
int setMapJumpArea(VMThread* pThread) {
    int mapId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int jumpId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int minX = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int minY = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    int minZ = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    int maxX = vmArgFixedGet(7, vmArgPtrGet(pThread, 6));
    int maxY = vmArgFixedGet(8, vmArgPtrGet(pThread, 7));
    int maxZ = vmArgFixedGet(9, vmArgPtrGet(pThread, 8));
    int posAX = vmArgFixedGet(10, vmArgPtrGet(pThread, 9));
    int posAY = vmArgFixedGet(11, vmArgPtrGet(pThread, 10));
    int posAZ = vmArgFixedGet(12, vmArgPtrGet(pThread, 11));
    int posBX = vmArgFixedGet(13, vmArgPtrGet(pThread, 12));
    int posBY = vmArgFixedGet(14, vmArgPtrGet(pThread, 13));
    int posBZ = vmArgFixedGet(15, vmArgPtrGet(pThread, 14));
    int radius = vmArgFixedGet(16, vmArgPtrGet(pThread, 15));

    int idx = 16;
    int fade = getOptInt(pThread, idx, 0x168);
    const char* name = getOptString(pThread, idx, NULL);
    int flag = getOptInt(pThread, idx, 0);
    int textA = getOptInt(pThread, idx, 0);
    int textB = getOptInt(pThread, idx, 0);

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
        mgr->setResIdPairName(mapId, jumpId, name);
        mgr->setPointEnabled(flag != 0);
        mgr->field_0x148 = fade;
    }

    cf::CfGameManager::queueBdatTextB(textA, textB, 4.0f);
    return 0;
}

void cf::CfObjectPoint::CfObject_setMoveTargetVec(const ml::CVec3* vec) {
    mPos = *vec;
}

// --- setMapJumpAreaBox (us-80047e18) ---
// setMapJumpArea for a box: two ids, box position, return position and box size, then the same
// optional arguments.
int setMapJumpAreaBox(VMThread* pThread) {
    int mapId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int jumpId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int boxX = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int boxY = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    int boxZ = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    int posX = vmArgFixedGet(7, vmArgPtrGet(pThread, 6));
    int posY = vmArgFixedGet(8, vmArgPtrGet(pThread, 7));
    int posZ = vmArgFixedGet(9, vmArgPtrGet(pThread, 8));
    int sizeX = vmArgFixedGet(10, vmArgPtrGet(pThread, 9));
    int sizeY = vmArgFixedGet(11, vmArgPtrGet(pThread, 10));
    int sizeZ = vmArgFixedGet(12, vmArgPtrGet(pThread, 11));

    int idx = 12;
    int fade;
    if (vmArgOmitChk(pThread, idx)) {
        fade = 0x168;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        fade = vmArgIntGet(idx, arg);
    }

    const char* name;
    if (vmArgOmitChk(pThread, idx)) {
        name = NULL;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        name = vmArgStringGet(idx, arg);
    }

    int flag;
    if (vmArgOmitChk(pThread, idx)) {
        flag = 0;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        flag = vmArgIntGet(idx, arg);
    }

    int textA;
    if (vmArgOmitChk(pThread, idx)) {
        textA = 0;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        textA = vmArgIntGet(idx, arg);
    }

    int textB;
    if (vmArgOmitChk(pThread, idx)) {
        textB = 0;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        textB = vmArgIntGet(idx, arg);
    }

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
        mgr->setResIdPairName(mapId, jumpId, name);
        mgr->setPointEnabled(flag != 0);
        mgr->field_0x148 = fade;
    }

    cf::CfGameManager::queueBdatTextB(textA, textB, 4.0f);
    return 0;
}

// --- setWarpArea (us-80048238) ---
// Builds a warp region from a base point plus two y-offset corners and a
// mirrored corner pair, hands it to the manager, then stores the optional
// fade timer and notifies through vtable slot 0x158.
int setWarpArea(VMThread* pThread) {
    int mapId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int jumpId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int x = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int y = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    int z = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    int radius = vmArgFixedGet(7, vmArgPtrGet(pThread, 6));
    int top = vmArgFixedGet(8, vmArgPtrGet(pThread, 7));
    int bottom = vmArgFixedGet(9, vmArgPtrGet(pThread, 8));
    int posX = vmArgFixedGet(10, vmArgPtrGet(pThread, 9));
    int posY = vmArgFixedGet(11, vmArgPtrGet(pThread, 10));
    int posZ = vmArgFixedGet(12, vmArgPtrGet(pThread, 11));
    int resA = vmArgIntGet(13, vmArgPtrGet(pThread, 12));
    int resB = vmArgIntGet(14, vmArgPtrGet(pThread, 13));
    int resC = vmArgIntGet(15, vmArgPtrGet(pThread, 14));
    int resD = vmArgIntGet(16, vmArgPtrGet(pThread, 15));

    int idx = 16;
    int fade = getOptInt(pThread, idx, 0x168);
    const char* name = getOptString(pThread, idx, NULL);
    int flag = getOptInt(pThread, idx, 0);
    int textA = getOptInt(pThread, idx, 0);
    int textB = getOptInt(pThread, idx, 0);

    float h = (float)top / 4096.0f;
    float r = (float)radius / 4096.0f;

    ml::CVec3 min;
    min.x = (float)x / 4096.0f;
    min.y = (float)y / 4096.0f - (float)bottom / 4096.0f;
    min.z = (float)z / 4096.0f;
    ml::CVec3 max;
    max.x = (float)x / 4096.0f;
    max.y = (float)y / 4096.0f + h;
    max.z = (float)z / 4096.0f;
    ml::CVec3 posA;
    posA.x = (float)posX / 4096.0f;
    posA.y = (float)posY / 4096.0f;
    posA.z = (float)posZ / 4096.0f;
    ml::CVec3 posB;
    posB = posA;

    cf::CfObjectColl* mgr = static_cast<cf::CfObjectColl*>(cf::CfGameManager::createBdatCollisionObj());
    if (mgr != NULL) {
        mgr->setupVecsState6(&min, &max, resA, resB, resC, resD, r);
        mgr->setupVecPair(&posA, &posB, r, 360.0f);

        ml::CVec3 center = (min + max) * 0.5f;
        mgr->CfObject_setMoveTargetVec(&center);
        mgr->setResIdPairName(mapId, jumpId, name);
        mgr->setPointEnabled(flag != 0);
        mgr->field_0x148 = fade;
    }

    cf::CfGameManager::queueBdatTextB(textA, textB, 4.0f);
    return 0;
}

// --- setMapPreloadArea (us-800487dc) ---
// All fixed-point -> float conversions happen up front; the warp height stays
// live in a local across the manager fetch so MWCC colors it into the
// callee-saved f31 (retail saves/restores f31 around the whole body).
int setMapPreloadArea(VMThread* pThread) {
    int argA = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int argB = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int fx0 = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int fy0 = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    int fz0 = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    int fx1 = vmArgFixedGet(7, vmArgPtrGet(pThread, 6));
    int fy1 = vmArgFixedGet(8, vmArgPtrGet(pThread, 7));
    int fz1 = vmArgFixedGet(9, vmArgPtrGet(pThread, 8));
    int fw = vmArgFixedGet(10, vmArgPtrGet(pThread, 9));

    int flag;
    if (vmArgOmitChk(pThread, 10)) {
        flag = 0;
    } else {
        flag = vmArgIntGet(11, vmArgPtrGet(pThread, 10));
    }

    // Stack-slot order matches retail: min block low (0x8, declared first),
    // max block high (0x14); max converts first.
    float boxMax[3];
    float boxMin[3];

    // Builtin biased int->float casts emit MWCC's 0x4330/xoris idiom; the
    // The builtin cast pools one 2^52 magic double in this TU's .sdata2.
    boxMax[0] = (float)(s32)fx0 / 4096.0f;
    boxMax[1] = (float)(s32)fy0 / 4096.0f;
    boxMax[2] = (float)(s32)fz0 / 4096.0f;
    boxMin[0] = (float)(s32)fx1 / 4096.0f;
    boxMin[1] = (float)(s32)fy1 / 4096.0f;
    boxMin[2] = (float)(s32)fz1 / 4096.0f;
    float scale = (float)(s32)fw / 4096.0f;

    cf::CfObjectColl* mgr =
        static_cast<cf::CfObjectColl*>(cf::CfGameManager::createBdatCollisionObj());
    if (mgr != NULL) {
        mgr->setupVecsState0((const ml::CVec3*)boxMax, (const ml::CVec3*)boxMin, scale);
        mgr->setResIdPairName(argA, argB, 0);

        // Preload notifier dispatch through CfGameManager vtable slot 0x158.
        mgr->setPointEnabled(flag != 0);
    }

    return 0;
}

// --- mapJump (us-80048a5c) ---
int mapJump(VMThread* pThread) {
    int areaId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int subId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int fx = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int fy = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    int fz = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    int rot = vmArgIntGet(7, vmArgPtrGet(pThread, 6));

    int idx = 7;
    const char* name;
    if (vmArgOmitChk(pThread, idx)) {
        name = NULL;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        name = vmArgStringGet(idx, arg);
    }

    int flag;
    if (vmArgOmitChk(pThread, idx)) {
        flag = 0;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        flag = vmArgIntGet(idx, arg);
    }

    // The fade frames end up in the index itself, like makeGuestParty's last argument.
    if (vmArgOmitChk(pThread, idx)) {
        idx = 0;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        idx = vmArgIntGet(idx, arg);
    }

    // Fixed-point -> float position (MWCC 0x4330/xoris conversion idiom);
    // separate assignments let each result die immediately (no FPR saves)
    ml::CVec3 pt;
    pt.x = (float)(s32)fx / 4096.0f;
    pt.y = (float)(s32)fy / 4096.0f;
    pt.z = (float)(s32)fz / 4096.0f;

    cf::CfGameManager::queueSceneEventA(areaId & 0xFFFF, subId & 0xFFFF,
                                           &pt, name,
                                           (float)rot);
    cf::CfGameManager::func_8007C374(flag, idx, 4.0f, 1);
    return 0;
}

// --- setMapPreloadArea2 (us-80048c84) ---
int setMapPreloadArea2(VMThread* pThread) {
    int argA = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int argB = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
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
        area->setResIdPairName(argA, argB, NULL);
        area->setPointEnabled(flag != 0);
    }

    return 0;
}

// --- setEventArea (us-80048ecc) ---
// Builds an event trigger area from a fixed-point base point plus top/bottom
// y extents, hands it to the manager, tags it with two strings, then fires
// the preload notifier (vtable slot 0x158) gated by an optional flag.
int setEventArea(VMThread* pThread) {
    const char* tag;
    const char* eventName;

    eventName = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    int x = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    int y = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int z = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    int topFixed = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    int bottomFixed = vmArgFixedGet(7, vmArgPtrGet(pThread, 6));

    // Optional tag string (arg 7) and optional flag (arg 8).
    int idx = 7;
    if (vmArgOmitChk(pThread, idx)) {
        tag = 0;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        tag = vmArgStringGet(idx, arg);
    }

    int flag;
    if (vmArgOmitChk(pThread, idx)) {
        flag = 0;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        flag = vmArgIntGet(idx, arg);
    }

    // Fixed-point -> float conversions in retail store order; the three base
    // coordinates stay contiguous so the array can be passed by pointer.
    float box[3];
    box[0] = (float)(s32)x / 4096.0f;
    box[1] = (float)(s32)y / 4096.0f;
    box[2] = (float)(s32)z / 4096.0f;
    float top = (float)(s32)topFixed / 4096.0f;
    float bottom = (float)(s32)bottomFixed / 4096.0f;

    cf::CfObjectColl* mgr = static_cast<cf::CfObjectColl*>(cf::CfGameManager::createBdatCollisionObj());
    if (mgr != NULL) {
        ml::CVec3 pt;
        pt.x = box[0];
        pt.z = box[2];
        pt.y = box[1] + bottom;
        mgr->setupVecsState2((const ml::CVec3*)box, &pt, top);
        mgr->setResIdPathName(eventName, tag);

        // Preload notifier dispatch through CfGameManager vtable slot 0x158.
        mgr->setPointEnabled(flag != 0);
    }

    return 0;
}

// --- delEventArea (us-80049130) ---
int delEventArea(VMThread* pThread) {
    const char* str;
    if (vmArgOmitChk(pThread, 1)) {
        str = 0;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, 1);
        str = vmArgStringGet(2, arg);
    }
    gmWalkByName(str);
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

        // Preload notifier dispatch through CfGameManager vtable slot 0x158.
        mgr->setPointEnabled(flag != 0);
    }

    return 0;
}

// --- addPopID (us-8004953c) ---
int addPopID(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    cf::CfGameManager::resetFieldState(vmArgIntGet(2, arg));
    return 0;
}

// --- setTimeSpeed (us-80049574) ---
int setTimeSpeed(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    cf::CfGameManager::resetControllerState(vmArgIntGet(2, arg));
    return 0;
}

// --- setPopSheet (us-800495ac) ---
int setPopSheet(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    cf::CfGameManager::syncFieldAndBattle(vmArgStringGet(2, arg));
    return 0;
}

// --- changeWalker (us-800495e4) ---
int changeWalker(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int val = vmArgIntGet(2, arg);
    cf::CfGameManager::func_80080888(val & 0xFFFF, 1);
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
    cf::CfGameManager::loadFieldPartyState(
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
    cf::CfGameManager::func_80085FB8(val);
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
int setMapDispID(VMThread* pThread) {
    int v26, v27, v28, v29, v30;
    
    {
        VMArg* arg = vmArgPtrGet(pThread, 1);
        v26 = vmArgIntGet(2, arg);
    }
    {
        VMArg* arg = vmArgPtrGet(pThread, 2);
        v27 = vmArgBoolGet(3, arg);
    }
    {
        VMArg* arg = vmArgPtrGet(pThread, 3);
        v28 = vmArgBoolGet(4, arg);
    }
    {
        VMArg* arg = vmArgPtrGet(pThread, 4);
        v29 = vmArgBoolGet(5, arg);
    }
    {
        VMArg* arg = vmArgPtrGet(pThread, 5);
        v30 = vmArgBoolGet(6, arg);
    }
    
    cf::CfObjectMap* gm = cf::CfGameManager::getGameSubManager();
    if (gm) {
        if (v27) {
            if (v28) CTaskLOD::activateLOD(v26);
            if (v29) { getScnHandle()->clrSeenBit(v26); }
            if (v30) gm->field_0xF0.forwardMpfCallB(v26);
        } else {
            if (v28) CTaskLOD::deactivateLOD(v26);
            if (v29) { getScnHandle()->setSeenBit(v26); }
            if (v30) gm->field_0xF0.forwardMpfCallC(v26);
        }
    }
    return 0;
}

// --- loadCfEvent (us-80049918) ---
int loadCfEvent(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    const char* str = vmArgStringGet(2, arg);
    cf::CfGameManager::notifyFieldChange(str);
    return 0;
}

// --- waitCfEvent (us-80049950) ---
int waitCfEvent(VMThread* pThread) {
    if (cf::CfGameManager::isAnyFieldFlagSet()) {
        vmWaitModeSet(pThread);
    }
    return 0;
}

// --- isMainParty (us-80049990) ---
int isMainParty(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int val = vmArgIntGet(2, arg);
    
    VMArg ret;
    int out[2];
    out[0] = 0;
    out[1] = -1;
    cf::CtrlObjectParamSlots* data = CtrlObjectParam_GetSlotTableBase();
    data->findTypeIndex(val, &out[0], &out[1]);
    
    ret.type = (out[0] != 1) + VM_TYPE_TRUE;
    vmRetValSet(pThread, &ret);
    return 1;
}

// --- isResvParty (us-80049a28) ---
int isResvParty(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int val = vmArgIntGet(2, arg);
    
    VMArg ret;
    int out[2];
    out[0] = 0;
    out[1] = -1;
    cf::CtrlObjectParamSlots* data = CtrlObjectParam_GetSlotTableBase();
    data->findTypeIndex(val, &out[0], &out[1]);
    
    ret.type = (out[0] != 2) + VM_TYPE_TRUE;
    vmRetValSet(pThread, &ret);
    return 1;
}

// --- addParty (us-80049ac0) ---
int addParty(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int v31 = vmArgIntGet(2, arg);

    // out slot pair probed from the party manager (count / reserved)
    int out[2];
    out[0] = 0;
    out[1] = -1;
    CtrlObjectParam_GetSlotTableBase()->findTypeIndex(v31, &out[0], &out[1]);

    // count==2 (or the folded duplicate test) skips the group bookkeeping
    int isEq = out[0] == 2;
    if (isEq != 1 && isEq != 2) {
        cf::CtrlObjectParamSlots* data2 = CtrlObjectParam_GetSlotTableBase();
        int group = 0;

        if (v31 == 9)       group = 6;
        else if (v31 == 10) group = 7;
        else if (v31 == 6)  group = 9;
        else if (v31 == 7)  group = 10;
        else if (v31 == 12) group = 4;
        else if (v31 == 13) group = 4;

        if (group) data2->clearValue(group);

        if (!data2->insertValue(v31, 1)) {
            data2->insertValue(v31, 2);
        }
    }

    cf::CfGameManager::setResourceFlag(v31, 1);
    return 0;
}

// --- makeParty (us-80049bf8) ---
// Reads a leader id plus six optional party ids and a warp flag, fills an
// 18-byte u16 party record, snapshots each player's position/scale, applies
// the party, then restores positions/scales through the player vtable.
int makeParty(VMThread* pThread) {
    int id0 = vmArgIntGet(2, vmArgPtrGet(pThread, 1));

    int idx = 2;
    int id1 = getOptInt(pThread, idx, 0);
    int id2 = getOptInt(pThread, idx, 0);
    int id3 = getOptInt(pThread, idx, 0);
    int id4 = getOptInt(pThread, idx, 0);
    int id5 = getOptInt(pThread, idx, 0);
    int id6 = getOptInt(pThread, idx, 0);
    BOOL warpFlag;
    if (vmArgOmitChk(pThread, idx)) {
        warpFlag = TRUE;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        warpFlag = vmArgBoolGet(idx, arg);
    }

    // 18-byte party record: seven u16 ids then zero tail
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
    float scale[3];
    // Zero scale held in a local across the loop so MWCC colors it into
    // the callee-saved f31 (retail saves/restores f31).
    float zeroF = 0.0f;
    for (int i = 0; i < 3; i++) {
        pos[i] = ml::CVec3::zero;
        scale[i] = zeroF;
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
        if (player != NULL) {
            pos[i] = *player->CfObject_getPosVector();
            scale[i] = player->CfObject_getMoveHeadAngle();
        }
    }

    cf::CfGameManager::func_8007F1FC(party, 1);

    if (warpFlag != 0) {
        cf::CtrlObjectParamSlots* d = CtrlObjectParam_GetSlotTableBase();
        cf::CfGameManager::func_80080888(d->ids.arr1[0] & 0xFFFF, 1);
    }

    if (cf::CfGameManager::getQueuedFileEventCount() == 1 &&
        cf::CfGameManager::isVisionPackLoaded()) {
        UIBattleReleaseAll();
    }

    for (int i = 0; i < 3; i++) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
        if (player != NULL) {
            player->CfObject_setMoveTargetVec(&pos[i]);
            player->CfObject_setMoveHeadAngle(scale[i]);
        }
    }

    return 0;
}

// Kept out of line here: retail's cfCam_nop2194 reaches this body through a
// direct bl, which an in-class inline would fold away.
float cf::CfObject::CfObject_getMoveHeadAngle() {
    return this->mRot.y;
}

CActInput* cf::CfObjectMove::CfObject_getCurrentTarget() {
    ::CActParamAnim* ptr = static_cast< ::CActParamAnim*>(mTarget[0]);
    if (ptr != NULL) {
        return ptr->owner08;
    }
    return mTarget6C0;
}

// --- makeGuestParty (us-80049f84) ---
// Rolling optional-arg walk; the index bump sits between argument setup and
// the call in retail, written here as a post-increment on vmArgPtrGet's arg.
int makeGuestParty(VMThread* pThread) {
    int v30, v29;
    int v31 = 1;
    
    if (vmArgOmitChk(pThread, 1)) { v30 = 0; v31 = 2; }
    else { VMArg* arg = vmArgPtrGet(pThread, v31++); v30 = vmArgIntGet(v31, arg); }
    
    if (vmArgOmitChk(pThread, v31)) { v29 = 0; v31++; }
    else { VMArg* arg = vmArgPtrGet(pThread, v31++); v29 = vmArgIntGet(v31, arg); }
    
    if (vmArgOmitChk(pThread, v31)) { v31 = 0; }
    else { VMArg* arg = vmArgPtrGet(pThread, v31++); v31 = vmArgIntGet(v31, arg); }
    
    cf::CtrlObjectParamSlots* data = CtrlObjectParam_GetSlotTableBase();
    data->ids.arr3[0] = v30 & 0xFFFF;
    data->ids.arr3[1] = v29 & 0xFFFF;
    data->ids.arr3[2] = v31 & 0xFFFF;
    data->validate();
    return 0;
}

// --- delParty (us-8004a0a0) ---
int delParty(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int v31 = vmArgIntGet(2, arg);
    cf::CtrlObjectParamSlots* data = CtrlObjectParam_GetSlotTableBase();
    data->clearValue(v31);
    return 0;
}

// --- addItem (us-8004a0ec) ---
int addItem(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int val = vmArgIntGet(2, arg);
    // Retail tests the record pointer through the int neg/or/srwi idiom
    // (no bool/compare form of the pointer reproduces it).
    int result = (int)CItem_thunkAllocRecord(val & 0xFFFF, 1);
    
    VMArg ret;
    ret.type = !((u32)(-result | result) >> 31) + VM_TYPE_TRUE;
    vmRetValSet(pThread, &ret);
    return 1;
}

// --- delItem (us-8004a160) ---
int delItem(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int v31 = vmArgIntGet(2, arg);
    
    int val;
    if (vmArgOmitChk(pThread, 2)) {
        val = 1;
    } else {
        VMArg* arg2 = vmArgPtrGet(pThread, 2);
        val = vmArgIntGet(3, arg2);
    }
    
    CItem_consumeFamilyCnt(v31 & 0xFFFF, val);
    return 0;
}

// --- totalItem (us-8004a1ec) ---
int totalItem(VMThread* pThread) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    int val = vmArgIntGet(2, arg);
    int count = CItem_sumFamilyByte6(val & 0xFFFF);
    
    VMArg ret;
    ret.type = 3;
    ret.value.intVal = count;
    vmRetValSet(pThread, &ret);
    return 1;
}

// ============================================================================
// Target functions to match (batch 2)
// ============================================================================

// --- equipItem (us-8004a24c) ---
// Reads a character id plus five optional slot ids (rolling omitted-index,
// defaults -1), then for each equip slot 0..4 syncs the character record and
// (for party characters 1-11) the inventory entry.
int equipItem(VMThread* vmThread) {
    int charId = vmArgIntGet(2, vmArgPtrGet(vmThread, 1));

    int idx = 2;
    int id0 = getOptInt(vmThread, idx, -1);
    int id1 = getOptInt(vmThread, idx, -1);
    int id2 = getOptInt(vmThread, idx, -1);
    int id3 = getOptInt(vmThread, idx, -1);
    int id4 = getOptInt(vmThread, idx, -1);

    if (CtrlRemote_TouchBitByArg(0x3508)) {
        return 0;
    }

    int slots[5];
    slots[0] = id0;
    slots[1] = id1;
    slots[2] = id2;
    slots[3] = id3;
    slots[4] = id4;

    cf::CtrlObjectParamEntry* charData = CtrlObjectParam_GetCharEntry(charId & 0xFFFF);
    cf::CtrlObjectParamSlots* mgrData = CtrlObjectParam_GetSlotTableBase();
    int inParty = mgrData->hasValue(charId);
    int changed = 0;

    for (int slot = 0; slot <= 4; slot++) {
        CItemData* slotRec = charData->equip.getItem(slot);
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
            bool keepCurrent = itemId < 0;
            if (keepCurrent) {
                // Negative id: read back the currently equipped id
                itemId = charData->field_02[(u16)slot];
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
                CItem_findOrCreateRec((u16)itemId, &outShort, 1, &outInt);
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
    int charId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int weaponId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));

    if (CtrlRemote_TouchBitByArg(0x3508)) {
        return 0;
    }

    cf::CtrlObjectParamEntry* charData = CtrlObjectParam_GetCharEntry((u16)charId);
    CItemData* weaponSlot = charData->equip.getItem(5);

    if (weaponSlot != NULL) {
        if (weaponId != (int)(weaponSlot->field_00 >> 20)) {
            CItem_initItemImplInstances(weaponSlot)->clear(weaponSlot);
            u32 created;
            s16 slotVal;
            CItem_findOrCreateRec((u16)weaponId, &slotVal, 1, &created);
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
    slotData = charData->equip.getItem(5);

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
    slotData = charData->equip.getItem(5);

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

    if (!cf::CfGameManager::isFieldTransitionReady()) {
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

    cf::CfGameManager::func_8008566C(frames & 0xFFFF, &color, 1);
    return 0;
}

// --- applyPcPrm (us-8004ab9c) ---
int applyPcPrm(VMThread* vmThread) {
    int charId;
    int param;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        charId = vmArgIntGet(2, arg);
    }

    {
        VMArg* arg = vmArgPtrGet(vmThread, 2);
        param = vmArgIntGet(3, arg);
    }

    if (CtrlRemote_TouchBitByArg(0x3508)) {
        return 0;
    }

    cf::CfGameManager::setupBattleCamera(charId, param);
    cf::CfGameManager::setResourceFlag(param, 0);
    return 0;
}

// --- setDispOffArea (us-8004ac34) ---
// Looks up the map object referenced by the script OC argument and pushes a
// display-offset area id onto it. The int->float conversion uses MWCC's
// 0x4330/xoris double-magic idiom from the builtin int->float cast.
int setDispOffArea(VMThread* vmThread) {
    VMArg* arg = vmArgPtrGet(vmThread, 1);
    VMArg* ocObj = static_cast<VMArg*>(vmArgOCGet(2, arg));
    arg = vmArgPtrGet(vmThread, 2);
    int areaId = vmArgFixedGet(3, arg);

    cf::CfObject* obj = ArtsSelect_Lookup(ArtsSelect_GetContainer(), ocObj->value.uintVal);

    if (obj != NULL) {
        // The getInstance() factory singleton is passed as the callee's self.
        // The int->float arg uses MWCC's builtin biased-conversion idiom
        // (xoris/lis 0x4330/stw/stw/lfd/fsubs); its magic pools as a TU-local
        // The compiler pools that magic once per TU (MWCC_CASES 7i/fsub-rule).
        UnkClass_805764CC* box = getInstance();
        box->setTrackedTarget(obj, 1, areaId);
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

    updateReloadFloat(weatherId);
    return 0;
}

// --- setWeatherArea (us-8004adb0) ---
int setWeatherArea(VMThread* vmThread) {
    int areaId;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        areaId = vmArgIntGet(2, arg);
    }

    seedReloadTmr(areaId);
    return 0;
}

// --- setGimmick (us-8004ade8) ---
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
    ret.value.intVal = cf::CfGameManager::getGlobalWord64184Dup();
    vmRetValSet(vmThread, &ret);
    return 1;
}

// --- clearGimmickJump (us-8004aff4) ---
int clearGimmickJump(VMThread* vmThread) {
    unsigned long flags = gmGameFlags;
    gmGameFlags = flags & ~0x80000;

    if (flags & 0x80) {
        cf::CfGameManager::resetPlayerEffectsA();
    }

    return 0;
}

// --- partyMember (us-8004b02c) ---
int partyMember(VMThread* vmThread) {
    int memberIdx;

    {
        VMArg* arg = vmArgPtrGet(vmThread, 1);
        memberIdx = vmArgIntGet(2, arg);
    }

    cf::CtrlObjectParamSlots* partyData = CtrlObjectParam_GetSlotTableBase();
    int memberVal = partyData->ids.arr1[memberIdx - 1];

    VMArg ret;
    ret.type = !memberVal + VM_TYPE_TRUE;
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
    int lang = Class_80296898::getInstance()->mConfigData[0x0C];

    VMArg ret;
    ret.type = (lang != 1) + VM_TYPE_TRUE;
    vmRetValSet(vmThread, &ret);
    return 1;
}

// ============================================================================
// Already-matched functions (kept as-is)
// ============================================================================

// cf::ItemImpl default bodies for the gem-slot count slots (0x30/0x34);
// retail keeps the copies emitted after getWeaponSlot / setWeaponSlot.
u16 cf::ItemImpl::getSlotNum(CItemData* item) {
    return 0;
}

void cf::ItemImpl::setSlotNum(CItemData* item, u32 num) {}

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

int clearItemLimit(VMThread* pThread) {
    CItemBlock_clearSlotCnt();
    return 0;
}

int clearEquipGem(VMThread* pThread) {
    CtrlObjectParam_RefreshAllEquipImpls();
    return 0;
}

int setFieldVision(VMThread* pThread) {
    gmPauseFlags |= 0x20000000;
    return 0;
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