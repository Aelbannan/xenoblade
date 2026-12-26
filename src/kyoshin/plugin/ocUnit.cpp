// Script class "unit" and its relatives obj, point, effect and attr: what scripts can do
// with an object of the field.

#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CScriptObjectTable.hpp"
#include "kyoshin/plugin/ocUnit.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/plugin/pluginArgs.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include <string.h>

// name-guess: the object that a script handle stands for.
static inline cf::CfObject* getOCObject(int handle) {
    return CScriptObjectTable::getInstance()->lookup(handle);
}

// name-guess: object argument `n`, or null when the script leaves it out.
static inline VMArg* getOCArg(VMThread* pThread, int n) {
    VMArg* value;
    if (vmArgOmitChk(pThread, n)) {
        value = nullptr;
    } else {
        value = vmArgOCGet(n + 1, vmArgPtrGet(pThread, n));
    }
    return value;
}

// name-guess: GAME_FLAG_EVENT_STARTED, on while an object is made.
static inline void setScriptSpawnFlag(int on) {
    if (on != 0) {
        gmGameFlags |= GAME_FLAG_EVENT_STARTED;
    } else {
        gmGameFlags &= ~GAME_FLAG_EVENT_STARTED;
    }
}

// name-guess: hands a new object to the script.
static inline int returnNewObject(VMThread* pThread, cf::CfObject* object, u16 retType) {
    u32 handle = CScriptObjectTable::getInstance()->insert(object);
    object->mObjectFlags |= cf::CfObject::OBJ_IN_SCRIPT;
    VMArg retVal;
    retVal.type = VM_TYPE_OC;
    retVal.aux = retType;
    retVal.value.uintVal = handle;
    vmRetValSet(pThread, &retVal);
    return 1;
}

// Whether a script may turn the character now. An npc that has just been walking is left alone. name-guess
bool isDirSettable(cf::CfObject* obj) {
    bool result = true;
    int hadModeChange;
    cf::CfObjectMove* cur = getMoveObject(obj);
    if (cur != nullptr && !(gmPauseFlags & PAUSE_FLAG_TIME_SKIP)) {
        hadModeChange = cur->mActBits.mModeChange != 0;
        cur->setModeChange(0);
        if (!(gmGameFlags & GAME_FLAG_EVENT) && (cur->mKindFlags & cf::CfObject::KIND_NPC)) {
            s32 moveMode = cur->getMoveMode();
            s32 prevMoveMode = cur->getPrevMoveMode();
            bool allowed = gmMapId == 4 && gmAreaId == 1;
            if (!allowed) {
                hadModeChange = 0;
            }
            s32 prevWalked = prevMoveMode == cf::CfObjectMove::MOVE_MODE_WALK || prevMoveMode == cf::CfObjectMove::MOVE_MODE_WALK_AND_STAND;
            if (prevWalked != 0 && (moveMode == cf::CfObjectMove::MOVE_MODE_LOOP_MOTION || moveMode == cf::CfObjectMove::MOVE_MODE_CORP_MOTION ||
                                    (hadModeChange != 0 && moveMode == cf::CfObjectMove::MOVE_MODE_POINTS))) {
                return true;
            }
            if (prevWalked != 0 || (prevMoveMode == cf::CfObjectMove::MOVE_MODE_POINTS &&
                                    (moveMode == cf::CfObjectMove::MOVE_MODE_WALK || moveMode == cf::CfObjectMove::MOVE_MODE_WALK_AND_STAND))) {
                result = false;
            }
        }
    }
    return result;
}

// Makes an object from a row of the NPC, enemy or player table, or takes one of the
// party.
int unit(VMThread* pThread, int handle, u16 retType) {
    const char* str = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    int argIdx = 2;
    int idx = getOptInt(pThread, argIdx, 0);
    int spawnFlag = getOptInt(pThread, argIdx, 0);
    cf::CfObject* found = nullptr;
    u32 savedFlag = gmTestGameFlags(GAME_FLAG_EVENT_STARTED);
    setScriptSpawnFlag(spawnFlag);
    if (strcmp(str, "FLD_npclist") == 0 || strcmp(str, "npc") == 0) {
        found = cf::CfGameManager::createNpcByName("FLD_npclist", (u16)idx);
        if (found != nullptr) {
            BdatHeader* file = CBdat::getInstance()->getFP("FLD_npclist");
            if (getBdatStringColumnValue(file, "remove", idx).b == 0) {
                found->mKindFlags |= cf::CfObject::KIND_AREA_NPC;
            }
        }
    } else if (strcmp(str, "BTL_enelist") == 0 || strcmp(str, "ene") == 0) {
        found = cf::CfGameManager::createEnemyByName("BTL_enelist", (u16)idx, 0, 0);
    } else if (strcmp(str, "BTL_pclist") == 0 || strcmp(str, "pc") == 0) {
        found = cf::CfGameManager::createPc("BTL_pclist", (u16)idx, 1, 0);
    } else if (strcmp(str, "player") == 0) {
        if (idx > 0) {
            idx--;
        }
        found = cf::CfGameManager::getPlayer(idx);
    }

    setScriptSpawnFlag(savedFlag);
    if (found == nullptr) {
        vmOCExceptionThrow(pThread);
        return 0;
    }
    u32 oc;
    if (strcmp(str, "player") == 0) {
        oc = CScriptObjectTable::getInstance()->cacheEntry(found);
    } else {
        oc = CScriptObjectTable::getInstance()->insert(found);
    }
    found->mObjectFlags |= cf::CfObject::OBJ_IN_SCRIPT;
    VMArg retVal;
    retVal.type = VM_TYPE_OC;
    retVal.aux = retType;
    retVal.value.uintVal = oc;
    vmRetValSet(pThread, &retVal);
    return 1;
}

int getPosX(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg retVal;
    retVal.type = VM_TYPE_FIXED;
    retVal.value.intVal = (int)(4096.0f * obj->getPosVector()->x);
    vmRetValSet(pThread, &retVal);
    return 1;
}

int getPosY(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg retVal;
    retVal.type = VM_TYPE_FIXED;
    retVal.value.intVal = (int)(4096.0f * obj->getPosVector()->y);
    vmRetValSet(pThread, &retVal);
    return 1;
}

int getPosZ(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg retVal;
    retVal.type = VM_TYPE_FIXED;
    retVal.value.intVal = (int)(4096.0f * obj->getPosVector()->z);
    vmRetValSet(pThread, &retVal);
    return 1;
}

int dir(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg retVal;
    retVal.type = VM_TYPE_INT;
    retVal.value.intVal = (int)obj->getRotYDeg();
    vmRetValSet(pThread, &retVal);
    return 1;
}

int name(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg retVal;
    retVal.type = VM_TYPE_STRING;
    retVal.aux = strlen(obj->getObjectName());
    retVal.value.pointerVal = (void*)obj->getObjectName();
    vmRetValSet(pThread, &retVal);
    return 1;
}

int bdid(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg retVal;
    retVal.type = VM_TYPE_INT;
    retVal.value.uintVal = obj->mDataIndex;
    vmRetValSet(pThread, &retVal);
    return 1;
}

int ID(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg retVal;
    if (obj) {
        retVal.type = VM_TYPE_INT;
        retVal.value.uintVal = obj->mObjectId;
    } else {
        retVal.type = VM_TYPE_INT;
        retVal.value.uintVal = 0;
    }
    vmRetValSet(pThread, &retVal);
    return 1;
}

int HP(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    cf::CfObjectActor* actor = dynamic_cast<cf::CfObjectActor*>(obj);
    VMArg retVal;
    if (actor) {
        retVal.type = VM_TYPE_INT;
        retVal.value.intVal = (int)actor->getHp();
    } else {
        retVal.type = VM_TYPE_INT;
        retVal.value.intVal = 0;
    }
    vmRetValSet(pThread, &retVal);
    return 1;
}

float cf::CActorParam::getHp() { return mCurrentStats.hp; }

int setPosX(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg* prop = vmOCPropertyGet(pThread);
    ml::CVec3 vec = *obj->getPosVector();
    vec.x = prop->value.intVal / 4096.0f;
    obj->warp(&vec);
    return 0;
}

int setPosY(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg* prop = vmOCPropertyGet(pThread);
    ml::CVec3 vec = *obj->getPosVector();
    vec.y = prop->value.intVal / 4096.0f;
    obj->warp(&vec);
    return 0;
}

int setPosZ(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg* prop = vmOCPropertyGet(pThread);
    ml::CVec3 vec = *obj->getPosVector();
    vec.z = prop->value.intVal / 4096.0f;
    obj->warp(&vec);
    return 0;
}

int setObjYaw(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg* prop = vmOCPropertyGet(pThread);
    float f = prop->value.intVal * ml::deg2rad;
    obj->snapRotY(f);
    return 0;
}

int setObjName(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg* prop = vmOCPropertyGet(pThread);
    obj->setObjectName((const char*)prop->value.pointerVal);
    return 0;
}

bool isValid() { return false; }

int setGround(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    ml::CVec3 pos = *obj->getPosVector();
    obj->warpToGround(&pos, 1000.0f);
    if (!(gmGameFlags & GAME_MASK_BUSY) && (obj->mKindFlags & cf::CfObject::KIND_NPC)) {
        static_cast<cf::CfObjectMove*>(obj)->syncNpcColi();
    }
    if (obj != nullptr && obj == cf::CfGameManager::getPlayer(0) &&
        (gmGameFlags & GAME_FLAG_EVENT)) {
        cf::CfGameManager::markMapDirty();
    }
    return 0;
}

int dispOn(VMThread* pThread, int handle) {
    int flag = getIntArg(pThread, 1, 0);
    cf::CfObject* obj = getOCObject(handle);
    if (flag == 0) {
        obj->setVisible(1);
    } else {
        static_cast<cf::CfObjectMove*>(obj)->appear();
    }
    return 0;
}

int dispOff(VMThread* pThread, int handle) {
    int flag = getIntArg(pThread, 1, 0);
    cf::CfObject* obj = getOCObject(handle);
    // Not while the object is in a talk.
    cf::CfObject* disp = static_cast<cf::CfObjectMove*>(obj)->getNpc();
    if (disp != nullptr && !(disp->mKindFlags & cf::CfObject::KIND_EVENT)) {
        if (disp->checkObjState(cf::ACTOR_STATE_TALK) != 0 ||
            disp->checkObjFlags(cf::ACTOR_WANTS_TALK) != 0) {
            return 0;
        }
    }
    if (flag == 0) {
        obj->setVisible(0);
    } else {
        static_cast<cf::CfObjectMove*>(obj)->disappear();
    }
    return 0;
}

int forceDispOff(VMThread* pThread, int handle) {
    int useDisappear = getIntArg(pThread, 1, 0);
    cf::CfObject* obj = getOCObject(handle);
    if (useDisappear == 0) {
        obj->setVisible(0);
    } else {
        static_cast<cf::CfObjectMove*>(obj)->disappear();
    }
    return 0;
}

int dispWeapon(VMThread* pThread, int handle) {
    int b = vmArgBoolGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObject* obj = getOCObject(handle);
    cf::CfObjectMove* move = dynamic_cast<cf::CfObjectMove*>(obj);
    if (move) {
        move->setWeaponVisible(b != 0);
    }
    return 0;
}

// name-guess: the move modes by the number that scripts use.
static const u32 sNpcMoveModes[6] = {
    cf::CfObjectMove::MOVE_MODE_STAND, cf::CfObjectMove::MOVE_MODE_WALK_AND_STAND, cf::CfObjectMove::MOVE_MODE_POINTS,
    cf::CfObjectMove::MOVE_MODE_WALK, cf::CfObjectMove::MOVE_MODE_LOOP_MOTION, cf::CfObjectMove::MOVE_MODE_CORP_MOTION
};

int moveMode(VMThread* pThread, int handle) {
    int index = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObject* obj = getOCObject(handle);
    u32 args[6];
    const u32* src = sNpcMoveModes;
    args[0] = *src++;
    args[1] = *src++;
    args[2] = *src++;
    args[3] = *src++;
    args[4] = *src++;
    args[5] = *src++;
    if ((u32)index >= 6) {
        vmOCExceptionThrow(pThread);
        return 0;
    }
    obj->setMoveMode(args[index]);
    return 0;
}

int getMoveMode(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg retVal;
    retVal.type = VM_TYPE_INT;
    retVal.value.intVal = obj->getMoveMode();
    vmRetValSet(pThread, &retVal);
    return 1;
}

int isSetDir(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    bool r = isDirSettable(obj);
    VMArg retVal;
    retVal.type = !r + VM_TYPE_TRUE;
    vmRetValSet(pThread, &retVal);
    return 1;
}

int walkR(VMThread* pThread, int handle) {
    int fixed = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObject* obj = getOCObject(handle);
    static_cast<cf::CfObjectMove*>(obj)->setWalkRadius(fixed / 4096.0f);
    return 0;
}

int walkIdleTime(VMThread* pThread, int handle) {
    int seconds = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObject* obj = getOCObject(handle);
    static_cast<cf::CfObjectMove*>(obj)->setWalkIdleTime(seconds * CDeviceVI::getTargetFramerate());
    return 0;
}

int initWalk(VMThread* pThread, int handle) {
    int x = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
    int y = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    int z = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    cf::CfObjectMove* obj = static_cast<cf::CfObjectMove*>(getOCObject(handle));
    ml::CVec3 pos(x / 4096.0f, y / 4096.0f, z / 4096.0f);
    obj->initWalk(&pos);
    return 0;
}

// Walks along up to nine points, given as an array of coordinates.
int movePoint(VMThread* pThread, int handle) {
    ml::CVec3 pts[10];
    ml::CVec3* out;

    int modeA = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int modeB = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    VMArg* arr = vmArgArrayGet(4, vmArgPtrGet(pThread, 3));
    int angle = getIntArg(pThread, 4, 360);
    cf::CfObject* obj = getOCObject(handle);
    u16 count = arr->aux;
    if (count % 3 != 0 || (u32)(count - 3) > 0x18) {
        vmOCExceptionThrow(pThread);
        return 0;
    }
    pts[0] = *obj->getPosVector();
    out = &pts[1];
    for (int i = 0; i < count; i += 3) {
        out->x = vmArrayGet(pThread, arr, i)->value.intVal / 4096.0f;
        out->y = vmArrayGet(pThread, arr, i + 1)->value.intVal / 4096.0f;
        out->z = vmArrayGet(pThread, arr, i + 2)->value.intVal / 4096.0f;
        out++;
    }
    static_cast<cf::CfObjectMove*>(obj)->movePoints(modeA, modeB, count / 3 + 1, pts, angle);
    return 0;
}

int isMoveEnd(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    int ended = static_cast<cf::CfObjectMove*>(obj)->isMoveEnd();
    VMArg retVal;
    retVal.type = ended ? 1 : 2;
    vmRetValSet(pThread, &retVal);
    return 1;
}

int waitMoveEnd(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    if (!static_cast<cf::CfObjectMove*>(obj)->isMoveEnd()) {
        vmWaitModeSet(pThread);
        return 0;
    }
    return 0;
}

// Moves to a point within a number of frames, with an optional direction at the end.
int moveTo(VMThread* pThread, int handle) {
    int frames = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int posX = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    int posY = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int posZ = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    cf::CfObjectMove* obj;
    int idx = 5;
    int angle = getOptInt(pThread, idx, 360);
    int flag = vmArgOmitChk(pThread, idx) ? 0 : vmArgBoolGet(idx, vmArgPtrGet(pThread, idx++));
    obj = static_cast<cf::CfObjectMove*>(CScriptObjectTable::getInstance()->lookup(handle));
    float time = frames * CDeviceVI::getSecPerFrame();
    ml::CVec3 pos(posX / 4096.0f, posY / 4096.0f, posZ / 4096.0f);
    obj->moveTo(&pos, time, angle, flag);
    return 0;
}

int loopMotion(VMThread* pThread, int handle) {
    int motion = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObject* obj = getOCObject(handle);
    static_cast<cf::CfObjectMove*>(obj)->loopMotion(motion);
    return 0;
}

int corpMotion(VMThread* pThread, int handle) {
    int animMain = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int animAlt1 = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int animAlt2 = vmArgIntGet(4, vmArgPtrGet(pThread, 3));
    cf::CfObjectMove* obj = static_cast<cf::CfObjectMove*>(getOCObject(handle));
    obj->corpMotion(animMain, animAlt1, animAlt2);
    return 0;
}

int isTalk(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    u32 flags = obj->mKindFlags;
    VMArg retVal;
    if ((flags & cf::CfObject::KIND_ENE) || (flags & cf::CfObject::KIND_PC)) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(obj);
        if (actor->hasActorStatus(cf::ACTOR_STATE_TALK)) {
            retVal.type = VM_TYPE_TRUE;
        } else {
            retVal.type = VM_TYPE_FALSE;
        }
    } else if (flags & cf::CfObject::KIND_NPC) {
        if (obj->checkObjState(cf::ACTOR_STATE_TALK) != 0) {
            retVal.type = VM_TYPE_TRUE;
        } else {
            retVal.type = VM_TYPE_FALSE;
        }
    } else {
        retVal.type = VM_TYPE_FALSE;
        vmOCExceptionThrow(pThread);
        return 0;
    }
    vmRetValSet(pThread, &retVal);
    return 1;
}

int onEvent(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    u32 flags = obj->mKindFlags;
    VMArg retVal;
    if ((flags & cf::CfObject::KIND_NPC) || (flags & cf::CfObject::KIND_PC) || (flags & cf::CfObject::KIND_POINT) || (flags & cf::CfObject::KIND_ATTR)) {
        if (obj->isObjStateChanged(cf::ACTOR_STATE_TALK, 1) || obj->isObjStateChanged(2, 1)) {
            if ((gmGameFlags & GAME_FLAG_PARTY_TALK) == 0) {
                retVal.type = VM_TYPE_TRUE;
            } else {
                retVal.type = VM_TYPE_FALSE;
            }
        } else {
            retVal.type = VM_TYPE_FALSE;
        }
    } else {
        retVal.type = VM_TYPE_FALSE;
        vmOCExceptionThrow(pThread);
        return 0;
    }
    vmRetValSet(pThread, &retVal);
    return 1;
}

// Whether the object starts a talk by itself.
int onEventAutoTalk(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg retVal;
    if (obj->mKindFlags & cf::CfObject::KIND_NPC) {
        if (obj->isObjStateChanged(cf::ACTOR_STATE_MUTTERS, 1)) {
            retVal.type = VM_TYPE_TRUE;
        } else {
            retVal.type = VM_TYPE_FALSE;
        }
    } else {
        retVal.type = VM_TYPE_FALSE;
        vmOCExceptionThrow(pThread);
        return 0;
    }
    vmRetValSet(pThread, &retVal);
    return 1;
}

// The object says a text.
static int winTalk(VMThread* pThread, int handle) {
    const char* str = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObject* obj = getOCObject(handle);
    cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    CUIWindowManager::createTalk(obj->mObjectId, str, 1);
    u32 flags = obj->mKindFlags;
    if (flags & cf::CfObject::KIND_NPC) {
        if (!obj->isObjStateChanged(cf::ACTOR_STATE_TALK, 1)) {
            obj->setObjFlags(cf::ACTOR_WANTS_TALK);
        }
        if (!isSimpleEvent()) {
            if (!player->hasActorStatus(cf::ACTOR_STATE_TALK)) {
                player->setObjFlags(cf::ACTOR_WANTS_TALK);
                player->setTargetId(obj->mObjectId);
            }
        }
    } else if ((flags & cf::CfObject::KIND_POINT) || (flags & cf::CfObject::KIND_ATTR)) {
        if (obj->checkObjState(cf::ACTOR_STATE_TALK) == 0) {
            obj->setObjFlags(cf::ACTOR_WANTS_TALK);
        }
        if (!player->hasActorStatus(cf::ACTOR_STATE_TALK)) {
            player->setObjFlags(cf::ACTOR_WANTS_TALK);
            player->setTargetId(obj->mObjectId);
        }
    }
    return 0;
}

// Keeps an NPC in its talk, or lets it go.
int holdTalk(VMThread* pThread, int handle) {
    int boolVal = getBoolArg(pThread, 1, true);
    cf::CfObject* obj = getOCObject(handle);
    if (obj->mKindFlags & cf::CfObject::KIND_NPC) {
        if (boolVal) {
            obj->setObjFlags(cf::ACTOR_KEEPS_TALK);
        } else {
            obj->clearObjFlags(cf::ACTOR_KEEPS_TALK);
        }
    }
    return 0;
}

// The object says a text without going into the talk state.
int winAutoTalk(VMThread* pThread, int handle) {
    const char* str = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObject* obj = getOCObject(handle);
    CUIWindowManager::createTalk(obj->mObjectId, str, 1);
    return 0;
}

// The line picked in the talk window.
int winTalkSelect(VMThread* pThread, int handle) {
    VMArg retVal;
    retVal.type = VM_TYPE_INT;
    retVal.value.uintVal = CUIWindowManager::getSelectNum();
    vmRetValSet(pThread, &retVal);
    return 1;
}

// The object says a text of a simple event.
int winTalkToSimpleEve(VMThread* pThread, int handle) {
    const char* str = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObject* obj = getOCObject(handle);
    CUIWindowManager::createEveTalk(obj->mObjectId, str);
    if (obj->mKindFlags & cf::CfObject::KIND_NPC) {
        if (!obj->isObjStateChanged(cf::ACTOR_STATE_TALK, 1)) {
            obj->setObjFlags(cf::ACTOR_WANTS_TALK);
        }
    } else if ((obj->mKindFlags & cf::CfObject::KIND_POINT) || (obj->mKindFlags & cf::CfObject::KIND_ATTR)) {
        if (!obj->checkObjState(cf::ACTOR_STATE_TALK)) {
            obj->setObjFlags(cf::ACTOR_WANTS_TALK);
        }
    }
    return 0;
}

// Starts an action, at an optional speed.
int setAct(VMThread* pThread, int handle) {
    int actionId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int fixedParam = getFixedArg(pThread, 2, 1);
    cf::CfObjectMove* obj = static_cast<cf::CfObjectMove*>(getOCObject(handle));
    obj->startAct(actionId, 0, -1, 1);
    if (fixedParam != 1) {
        obj->setActSpeed(fixedParam / 4096.0f);
    }
    return 0;
}

int setActSpd(VMThread* pThread, int handle) {
    int fixedVal = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObjectMove* obj = static_cast<cf::CfObjectMove*>(getOCObject(handle));
    obj->setActSpeed(fixedVal / 4096.0f);
    return 0;
}

// Looks at the head of another object, at the object itself, or straight ahead.
int lookAt(VMThread* pThread, int handle) {
    int snap;
    cf::CfObjectMove* mover;
    int idx = 1;
    VMArg* targetOC;
    if (vmArgOmitChk(pThread, 1)) {
        targetOC = nullptr;
        idx = 2;
    } else {
        VMArg* ptr = vmArgPtrGet(pThread, idx++);
        targetOC = vmArgOCGet(idx, ptr);
    }
    if (vmArgOmitChk(pThread, idx)) {
        snap = 0;
        idx++;
    } else {
        VMArg* ptr = vmArgPtrGet(pThread, idx++);
        snap = vmArgBoolGet(idx, ptr);
    }
    int rotate = vmArgOmitChk(pThread, idx) ? 1 : vmArgBoolGet(idx, vmArgPtrGet(pThread, idx++));
    mover = static_cast<cf::CfObjectMove*>(getOCObject(handle));
    if (targetOC != nullptr) {
        cf::CfObject* target = getOCObject(targetOC->value.uintVal);
        cf::CfObjectModel* actor = dynamic_cast<cf::CfObjectModel*>(target);
        if (actor != nullptr) {
            if ((actor->mKindFlags & cf::CfObject::KIND_PC) || (actor->mKindFlags & cf::CfObject::KIND_NPC)) {
                if (mover->mTarget[0] != nullptr) {
                    if (actor->findNodeMatrix("JUhead")) {
                        if (snap) {
                            mover->keepLookAtNode(actor, "JUhead");
                        } else {
                            mover->lookAtNode(actor, "JUhead");
                        }
                    } else if (actor->findNodeMatrix("JUheadA")) {
                        if (snap) {
                            mover->keepLookAtNode(actor, "JUheadA");
                        } else {
                            mover->lookAtNode(actor, "JUheadA");
                        }
                    } else if (actor->findNodeMatrix("move")) {
                        if (snap) {
                            mover->keepLookAtNode(actor, "move");
                        } else {
                            mover->lookAtNode(actor, "move");
                        }
                    }
                }
            } else {
                if (snap) {
                    mover->keepLookAtNode(actor, "move");
                } else {
                    mover->lookAtNode(actor, "move");
                }
            }
        } else {
            mover->lookAt(target->getPosVector());
        }
        mover->setLookAtTurn(rotate != 0);
    } else {
        mover->keepLookAtNode(nullptr, "JUhead");
    }
    return 0;
}

// Turns to an angle in degrees.
int turn(VMThread* pThread, int handle) {
    int angle = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObjectMove* obj = static_cast<cf::CfObjectMove*>(getOCObject(handle));
    obj->setRotY(angle * ml::deg2rad);
    obj->startAct(cf::ACTION_TURN, 0, -1, 1);
    return 0;
}

// A player character shown as NPC takes its first weapon along.
int setPcNpcWeapon(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    if (obj && (obj->mKindFlags & cf::CfObject::KIND_HUMAN_NPC)) {
        obj->mLoadFlags |= cf::CfObject::LOAD_PC_NPC_WEAPON0;
    }
    return 0;
}

// The same for the second weapon.
int setPcNpcWeapon2(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    if (obj && (obj->mKindFlags & cf::CfObject::KIND_HUMAN_NPC)) {
        obj->mLoadFlags |= cf::CfObject::LOAD_PC_NPC_WEAPON1;
    }
    return 0;
}

// The target of the object as a script object. The player without a target gives the
// object that is selected.
int getTargetOC(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    u32 ocHandle = obj->getTargetId();
    if (!ocHandle && obj == cf::CfGameManager::getPlayer(0)) {
        ocHandle = cf::CfObjectSelectorData::getInstance()->mPrimary.mResult;
    }
    VMArg retVal;
    if (ocHandle) {
        cf::CfObject* target = getOCObject(ocHandle);
        const char* typeName;
        if (target->mKindFlags & cf::CfObject::KIND_OBJ) {
            typeName = "obj";
        } else if (target->mKindFlags & cf::CfObject::KIND_POINT) {
            typeName = "point";
        } else if (target->mKindFlags & cf::CfObject::KIND_EFFECT) {
            typeName = "effect";
        } else if (target->mKindFlags & cf::CfObject::KIND_ATTR) {
            typeName = "attr";
        } else {
            typeName = "unit";
        }
        retVal.type = VM_TYPE_OC;
        retVal.aux = vmOCSearch(typeName);
        retVal.value.uintVal = target->mObjectId;
    } else {
        vmOCExceptionThrow(pThread);
        return 0;
    }
    vmRetValSet(pThread, &retVal);
    return 1;
}

// Table row of the target.
int getTargetID(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg retVal;
    if (obj->getTargetId()) {
        u32 id = obj->getTargetId();
        cf::CfObject* target = getOCObject(id);
        retVal.type = VM_TYPE_INT;
        retVal.value.uintVal = target->mDataIndex;
    }
    vmRetValSet(pThread, &retVal);
    return 1;
}

int isPC(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg retVal;
    retVal.type = (obj->mKindFlags & cf::CfObject::KIND_PC) ? 1 : 2;
    vmRetValSet(pThread, &retVal);
    return 1;
}

int isNPC(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg retVal;
    retVal.type = (obj->mKindFlags & cf::CfObject::KIND_NPC) ? 1 : 2;
    vmRetValSet(pThread, &retVal);
    return 1;
}

int isENE(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg retVal;
    retVal.type = (obj->mKindFlags & cf::CfObject::KIND_ENE) ? 1 : 2;
    vmRetValSet(pThread, &retVal);
    return 1;
}

int isPT(VMThread* pThread, int handle) {
    cf::CfObject* obj = getOCObject(handle);
    VMArg retVal;
    if ((obj->mKindFlags & cf::CfObject::KIND_POINT) || (obj->mKindFlags & cf::CfObject::KIND_ATTR)) {
        retVal.type = VM_TYPE_TRUE;
    } else {
        retVal.type = VM_TYPE_FALSE;
    }
    vmRetValSet(pThread, &retVal);
    return 1;
}

// Makes an actor invincible, or ends that.
int invin(VMThread* pThread, int handle) {
    int enable = getBoolArg(pThread, 1, true);
    cf::CfObjectActor* actor = dynamic_cast<cf::CfObjectActor*>(getOCObject(handle));
    if (actor) {
        if (enable) {
            cf::CBattleManager::getInstance()->giveEndlessStatus(actor, cf::BATTLE_STATUS_NO_DAMAGE);
        } else {
            cf::CBattleManager::getInstance()->clearActorStatus(actor, cf::BATTLE_STATUS_NO_DAMAGE);
        }
    }
    return 0;
}

// Gives an actor a status effect: id, time left, value, second value, interval.
int setBtlState(VMThread* pThread, int handle) {
    int idx = 2;
    int statusId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));

    int time = getOptInt(pThread, idx, 0);

    int value;
    if (vmArgOmitChk(pThread, idx)) {
        value = 0;
        idx++;
    } else {
        VMArg* p = vmArgPtrGet(pThread, idx++);
        value = vmArgIntGet(idx, p);
    }

    int value2;
    if (vmArgOmitChk(pThread, idx)) {
        value2 = 0;
        idx++;
    } else {
        VMArg* p = vmArgPtrGet(pThread, idx++);
        value2 = vmArgIntGet(idx, p);
    }

    int interval = vmArgOmitChk(pThread, idx) ? 0 : vmArgIntGet(idx, vmArgPtrGet(pThread, idx++));

    CScriptObjectTable* ctx = CScriptObjectTable::getInstance();
    cf::CfObjectActor* actor =
        dynamic_cast<cf::CfObjectActor*>(ctx->lookup(handle));
    if (actor) {
        cf::CBattleStateEntry data;
        memset(&data, 0, sizeof(data));
        data.mGiverId = actor->getObjectId();
        data.mSourceKey = 0;
        data.mId = statusId;
        data.mValue = value;
        data.mValue2 = value2;
        data.mTimeLeft = time;
        data.mInterval = interval;
        cf::CBattleManager::getInstance()->runBattleEvent(actor, &data, nullptr);
    }
    return 0;
}

int clearBtlState(VMThread* pThread, int handle) {
    int index = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObjectActor* actor = dynamic_cast<cf::CfObjectActor*>(getOCObject(handle));
    if (actor) {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        bm->clearActorStatus(actor, index);
    }
    return 0;
}

int setColi(VMThread* pThread, int handle) {
    int enable = vmArgBoolGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObject* obj = getOCObject(handle);
    cf::CfObjectMove* actor = dynamic_cast<cf::CfObjectMove*>(obj);
    if (actor) {
        actor->setColiEnabled(enable != 0);
    }
    return 0;
}

int setEye(VMThread* pThread, int handle) {
    int target = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObject* obj = getOCObject(handle);
    if (obj) {
        static_cast<cf::CfObjectMove*>(obj)->setEye(target);
    }
    return 0;
}

int setGravity(VMThread* pThread, int handle) {
    int enable = vmArgBoolGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObjectMove* obj = static_cast<cf::CfObjectMove*>(getOCObject(handle));
    if (obj) {
        obj->setGravityOff(enable == 0);
    }
    return 0;
}

// Keeps the swinging parts of the model from being reset.
int setDyRstOff(VMThread* pThread, int handle) {
    int enable = vmArgBoolGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObject* obj = getOCObject(handle);
    if (obj) {
        if (enable) {
            obj->mObjectFlags |= cf::CfObject::OBJ_DYNAMICS_RESET_OFF;
        } else {
            obj->mObjectFlags &= ~cf::CfObject::OBJ_DYNAMICS_RESET_OFF;
        }
        CScnItemModelNw4r* model = static_cast<cf::CfObjectModel*>(obj)->mModel;
        if (model) {
            if (enable) {
                model->mFlags2.set(SCN_MODEL2_KEEP_DYNAMICS);
            } else {
                model->mFlags2.reset(SCN_MODEL2_KEEP_DYNAMICS);
            }
        }
    }
    return 0;
}

int dispShadow(VMThread* pThread, int handle) {
    int enable = vmArgBoolGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObject* obj = getOCObject(handle);
    if (obj) {
        static_cast<cf::CfObjectMove*>(obj)->setShadowVisible(enable != 0);
    }
    return 0;
}

int setModeChange(VMThread* pThread, int handle) {
    int enable = vmArgBoolGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObjectMove* gameObj = getMoveObject(getOCObject(handle));
    if (gameObj) {
        gameObj->setModeChange(enable);
    }
    return 0;
}

// name-guess: the property, selector and class tables of the unit, obj, point, effect and attr classes.
OCProperty sUnitProperties[] = {
    { "x", (OCGetSetFunc)getPosX, (OCGetSetFunc)setPosX, 0 },
    { "y", (OCGetSetFunc)getPosY, (OCGetSetFunc)setPosY, 0 },
    { "z", (OCGetSetFunc)getPosZ, (OCGetSetFunc)setPosZ, 0 },
    { "dir", (OCGetSetFunc)dir, (OCGetSetFunc)setObjYaw, 0 },
    { "name", (OCGetSetFunc)name, (OCGetSetFunc)setObjName, 0 },
    { "bdid", (OCGetSetFunc)bdid, nullptr, 0 },
    { "ID", (OCGetSetFunc)ID, nullptr, 0 },
    { "HP", (OCGetSetFunc)HP, nullptr, 0 },
    { nullptr, nullptr, nullptr, 0 },
};

OCSelector sUnitSelectors[] = {
    { "isValid", (OCSelectorFunc)isValid, 0 },
    { "setGround", setGround, 0 },
    { "dispOn", dispOn, 0 },
    { "dispOff", dispOff, 0 },
    { "forceDispOff", forceDispOff, 0 },
    { "dispWeapon", dispWeapon, 0 },
    { "moveMode", moveMode, 0 },
    { "getMoveMode", getMoveMode, 0 },
    { "isSetDir", isSetDir, 0 },
    { "setModeChange", setModeChange, 0 },
    { "walkR", walkR, 0 },
    { "walkIdleTime", walkIdleTime, 0 },
    { "initWalk", initWalk, 0 },
    { "movePoint", movePoint, 0 },
    { "isMoveEnd", isMoveEnd, 0 },
    { "waitMoveEnd", waitMoveEnd, 0 },
    { "moveTo", moveTo, 0 },
    { "loopMotion", loopMotion, 0 },
    { "corpMotion", corpMotion, 0 },
    { "isTalk", isTalk, 0 },
    { "winTalk", winTalk, 0 },
    { "holdTalk", holdTalk, 0 },
    { "winAutoTalk", winAutoTalk, 0 },
    { "onEvent", onEvent, 0 },
    { "onEventAutoTalk", onEventAutoTalk, 0 },
    { "winTalkSelect", winTalkSelect, 0 },
    { "winTalkToSimpleEve", winTalkToSimpleEve, 0 },
    { "setAct", setAct, 0 },
    { "setActSpd", setActSpd, 0 },
    { "lookAt", lookAt, 0 },
    { "turn", turn, 0 },
    { "setPcNpcWeapon", setPcNpcWeapon, 0 },
    { "setPcNpcWeapon2", setPcNpcWeapon2, 0 },
    { "getTargetOC", getTargetOC, 0 },
    { "getTargetID", getTargetID, 0 },
    { "isPC", isPC, 0 },
    { "isNPC", isNPC, 0 },
    { "isENE", isENE, 0 },
    { "isPT", isPT, 0 },
    { "invin", invin, 0 },
    { "setBtlState", setBtlState, 0 },
    { "clearBtlState", clearBtlState, 0 },
    { "setColi", setColi, 0 },
    { "setEye", setEye, 0 },
    { "setGravity", setGravity, 0 },
    { "setDyRstOff", setDyRstOff, 0 },
    { "dispShadow", dispShadow, 0 },
    { nullptr, nullptr, 0 },
};

OCData sUnitData = { "unit", (OCCtorFunc)unit, sUnitProperties, sUnitSelectors };

// Makes a map object.
int obj(VMThread* pThread, int handle, int retType) {
    int idx = 2;
    int partyId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int index = getOptInt(pThread, idx, 0);
    int spawnFlag = getOptInt(pThread, idx, 0);
    u32 savedFlag = gmTestGameFlags(GAME_FLAG_EVENT_STARTED);
    setScriptSpawnFlag(spawnFlag);
    cf::CfObject* obj = cf::CfGameManager::createObjByKey((u16)partyId, (u16)index);
    setScriptSpawnFlag(savedFlag);
    if (!obj) {
        vmOCExceptionThrow(pThread);
        return 0;
    }
    return returnNewObject(pThread, obj, retType);
}

// Three angles in degrees.
int setRot(VMThread* pThread, int handle) {
    int rotX = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
    int rotY = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    int rotZ = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    cf::CfObject* obj = getOCObject(handle);
    f32 radX = (rotX / 4096.0f) * ml::deg2rad;
    f32 radY = (rotY / 4096.0f) * ml::deg2rad;
    f32 radZ = (rotZ / 4096.0f) * ml::deg2rad;
    ml::CVec3 vec(radX, radY, radZ);
    obj->setRot(&vec);
    return 0;
}

int gravity(VMThread* pThread, int handle) {
    int enable = vmArgBoolGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObject* obj = getOCObject(handle);
    obj->setGravityOff(enable == 0);
    return 0;
}

OCProperty sObjProperties[] = {
    { "x", (OCGetSetFunc)getPosX, (OCGetSetFunc)setPosX, 0 },
    { "y", (OCGetSetFunc)getPosY, (OCGetSetFunc)setPosY, 0 },
    { "z", (OCGetSetFunc)getPosZ, (OCGetSetFunc)setPosZ, 0 },
    { nullptr, nullptr, nullptr, 0 },
};

OCSelector sObjSelectors[] = {
    { "isValid", (OCSelectorFunc)isValid, 0 },
    { "setGround", setGround, 0 },
    { "dispOn", dispOn, 0 },
    { "dispOff", dispOff, 0 },
    { "moveMode", moveMode, 0 },
    { "isSetDir", isSetDir, 0 },
    { "setAct", setAct, 0 },
    { "setRot", setRot, 0 },
    { "gravity", gravity, 0 },
    { nullptr, nullptr, 0 },
};

OCData sObjData = { "obj", (OCCtorFunc)obj, sObjProperties, sObjSelectors };

// Makes a point of the point table, or an empty one.
int point(VMThread* pThread, int handle, int retType) {
    const char* name = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    int pointId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int spawnFlag = getIntArg(pThread, 3, 0);
    cf::CfObject* result = nullptr;
    int hadFlag = gmTestGameFlags(GAME_FLAG_EVENT_STARTED);
    setScriptSpawnFlag(spawnFlag);
    if (strcmp(name, "FLD_pointlist") == 0 || strcmp(name, "point") == 0) {
        result = cf::CfGameManager::createPointByName("FLD_pointlist", pointId);
    } else if (strcmp(name, "pointDirect") == 0) {
        result = cf::CfGameManager::createCollisionArea();
    }
    if (!result) {
        vmOCExceptionThrow(pThread);
        return 0;
    }
    setScriptSpawnFlag(hadFlag);
    return returnNewObject(pThread, result, retType);
}

// The optional argument is read but not used.
int pointOnA(VMThread* pThread, int handle) {
    if (!vmArgOmitChk(pThread, 1)) {
        vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    }
    cf::CfObject* obj = getOCObject(handle);
    obj->setVisible(1);
    return 0;
}

int pointOffA(VMThread* pThread, int handle) {
    if (!vmArgOmitChk(pThread, 1)) {
        vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    }
    cf::CfObject* obj = getOCObject(handle);
    obj->setVisible(0);
    return 0;
}

OCProperty sPointProperties[] = {
    { "x", (OCGetSetFunc)getPosX, (OCGetSetFunc)setPosX, 0 },
    { "y", (OCGetSetFunc)getPosY, (OCGetSetFunc)setPosY, 0 },
    { "z", (OCGetSetFunc)getPosZ, (OCGetSetFunc)setPosZ, 0 },
    { "bdid", (OCGetSetFunc)bdid, nullptr, 0 },
    { nullptr, nullptr, nullptr, 0 },
};

OCSelector sPointSelectors[] = {
    { "isValid", (OCSelectorFunc)isValid, 0 },
    { "setGround", setGround, 0 },
    { "dispOn", pointOnA, 0 },
    { "dispOff", pointOffA, 0 },
    { "moveMode", moveMode, 0 },
    { "isSetDir", isSetDir, 0 },
    { "isTalk", isTalk, 0 },
    { "winTalk", winTalk, 0 },
    { "onEvent", onEvent, 0 },
    { "winTalkSelect", winTalkSelect, 0 },
    { "winTalkToSimpleEve", winTalkToSimpleEve, 0 },
    { nullptr, nullptr, 0 },
};

OCData sPointData = { "point", (OCCtorFunc)point, sPointProperties, sPointSelectors };

// Makes an effect of the map or a common one.
int effect(VMThread* pThread, int handle, int retType) {
    const char* name = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    int index = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int spawnFlag = getIntArg(pThread, 3, 0);
    int hadFlag = gmTestGameFlags(GAME_FLAG_EVENT_STARTED);
    setScriptSpawnFlag(spawnFlag);
    cf::CfObject* result = nullptr;
    if (strcmp(name, "map") == 0 || strcmp(name, "em") == 0) {
        result = cf::CfGameManager::createMapEffect(index, 0);
    } else if (strcmp(name, "common") == 0 || strcmp(name, "er") == 0) {
        result = cf::CfGameManager::createCommonEffect(index);
    }
    if (!result) {
        vmOCExceptionThrow(pThread);
        return 0;
    }
    cf::CfGameManager::getInstance();
    if ((gmGameFlags & GAME_FLAG_EVENT_STARTED) != 0) {
        result->mKindFlags |= cf::CfObject::KIND_EVENT;
    }
    setScriptSpawnFlag(hadFlag);
    return returnNewObject(pThread, result, retType);
}

int pointOnB(VMThread* pThread, int handle) {
    if (!vmArgOmitChk(pThread, 1)) {
        vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    }
    cf::CfObject* obj = getOCObject(handle);
    obj->setVisible(1);
    return 0;
}

int pointOffB(VMThread* pThread, int handle) {
    if (!vmArgOmitChk(pThread, 1)) {
        vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    }
    cf::CfObject* obj = getOCObject(handle);
    obj->setVisible(0);
    return 0;
}

int signal(VMThread* pThread, int handle) {
    int value = getIntArg(pThread, 1, 1);
    cf::CfObjectEff* obj = static_cast<cf::CfObjectEff*>(getOCObject(handle));
    obj->setSignal((s8)value);
    return 0;
}

// The object the effect hangs on.
int setCas(VMThread* pThread, int handle) {
    VMArg* targetOC = getOCArg(pThread, 1);
    cf::CfObject* obj = getOCObject(handle);
    cf::CfObject* target = nullptr;
    if (targetOC) {
        target = getOCObject(targetOC->value.uintVal);
    }
    static_cast<cf::CfObjectEff*>(obj)->setCaster(static_cast<cf::CfObjectModel*>(target), nullptr);
    return 0;
}

// The effect hangs on a weapon of the object.
int setWeaponCas(VMThread* pThread, int handle) {
    VMArg* targetOC = getOCArg(pThread, 1);
    cf::CfObject* obj = getOCObject(handle);
    cf::CfObjectMove* parent = nullptr;
    IEffectAct* child = nullptr;
    if (targetOC) {
        parent = static_cast<cf::CfObjectMove*>(getOCObject(targetOC->value.uintVal));
        if (parent) {
            CScnItemModel* followTarget = nullptr;
            if (parent->mTarget[1] != nullptr) {
                followTarget = parent->mWeaponModels[0];
            } else if (parent->mTarget[2] != nullptr) {
                followTarget = parent->mWeaponModels[1];
            }
            if (followTarget) {
                child = followTarget->getEffectAct();
            }
        }
    }
    static_cast<cf::CfObjectEff*>(obj)->setCaster(parent, child);
    return 0;
}

// The object the effect goes to.
int setTgt(VMThread* pThread, int handle) {
    VMArg* targetOC = getOCArg(pThread, 1);
    cf::CfObject* obj = getOCObject(handle);
    cf::CfObject* target = nullptr;
    if (targetOC) {
        target = getOCObject(targetOC->value.uintVal);
    }
    static_cast<cf::CfObjectEff*>(obj)->setTargetObject(static_cast<cf::CfObjectModel*>(target));
    return 0;
}

OCProperty sEffectProperties[] = {
    { "x", (OCGetSetFunc)getPosX, (OCGetSetFunc)setPosX, 0 },
    { "y", (OCGetSetFunc)getPosY, (OCGetSetFunc)setPosY, 0 },
    { "z", (OCGetSetFunc)getPosZ, (OCGetSetFunc)setPosZ, 0 },
    { "bdid", (OCGetSetFunc)bdid, nullptr, 0 },
    { nullptr, nullptr, nullptr, 0 },
};

OCSelector sEffectSelectors[] = {
    { "isValid", (OCSelectorFunc)isValid, 0 },
    { "setGround", setGround, 0 },
    { "isSetDir", isSetDir, 0 },
    { "dispOn", pointOnB, 0 },
    { "dispOff", pointOffB, 0 },
    { "signal", signal, 0 },
    { "setCas", setCas, 0 },
    { "setTgt", setTgt, 0 },
    { "setWeaponCas", setWeaponCas, 0 },
    { nullptr, nullptr, 0 },
};

OCData sEffectData = { "effect", (OCCtorFunc)effect, sEffectProperties, sEffectSelectors };

// Makes an area with an attribute id.
int attr(VMThread* pThread, int handle, int retType) {
    const char* name = vmArgStringGet(2, vmArgPtrGet(pThread, 1)); // not used
    int attrId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    cf::CfObjectColl* area = cf::CfGameManager::createCollisionArea();
    if (area) {
        area->mAreaType = cf::CfObjectColl::AREA_ATTR;
        area->setAttrId((u16)attrId);
        area->setVisible(0);
    }
    if (!area) {
        vmOCExceptionThrow(pThread);
        return 0;
    }
    return returnNewObject(pThread, area, retType);
}

int pointOnC(VMThread* pThread, int handle) {
    if (!vmArgOmitChk(pThread, 1)) {
        vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    }
    cf::CfObject* obj = getOCObject(handle);
    obj->setVisible(1);
    return 0;
}

int pointOffC(VMThread* pThread, int handle) {
    if (!vmArgOmitChk(pThread, 1)) {
        vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    }
    cf::CfObject* obj = getOCObject(handle);
    obj->setVisible(0);
    return 0;
}

// The area becomes a cylinder with this radius and height.
int setSize(VMThread* pThread, int handle) {
    int radius = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
    int height = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    cf::CfObject* obj = getOCObject(handle);
    float radiusValue = radius / 4096.0f;
    float heightValue = height / 4096.0f;
    if (obj) {
        ml::CVec3* pos = obj->getPosVector();
        ml::CVec3 top;
        top = *pos;
        top.y += heightValue;
        static_cast<cf::CfObjectColl*>(obj)->setupAttr(pos, &top, radiusValue);
    }
    return 0;
}

// The area becomes a box with this size and angle in degrees.
int setBox(VMThread* pThread, int handle) {
    int x = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
    int y = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    int z = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int angle = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));

    cf::CfObject* obj = getOCObject(handle);

    float fx = x / 4096.0f;
    float fy = y / 4096.0f;
    float fz = z / 4096.0f;
    float fAngle = angle / 4096.0f;

    if (obj != nullptr) {
        ml::CVec3* origin = obj->getPosVector();
        ml::CVec3 size(fx, fy, fz);
        static_cast<cf::CfObjectColl*>(obj)->setupAttrBox(origin, &size, fAngle * ml::deg2rad);
    }
    return 0;
}

// Whether an object is in the area, by default the leader, who must also be free to act.
int inside(VMThread* pThread, int handle) {
    VMArg* targetOC = getOCArg(pThread, 1);
    cf::CfObject* target;
    if (targetOC != nullptr) {
        target = getOCObject(targetOC->value.uintVal);
    } else {
        target = cf::CfGameManager::getLeader();
    }
    cf::CfObjectColl* coll = static_cast<cf::CfObjectColl*>(getOCObject(handle));
    int ok = 0;
    if (target != nullptr) {
        ok = coll->hitTest(target, nullptr,
                           0.0f);
        if (ok != 0 && (target->mKindFlags & cf::CfObject::KIND_PC)) {
            if (!cf::CfGameManager::isLeaderFree(0)) {
                ok = 0;
            }
        }
        if (gmPauseFlags & PAUSE_FLAG_FIELD_VISION) {
            ok = 0;
        }
    }
    VMArg retVal;
    retVal.type = !ok + VM_TYPE_TRUE;
    vmRetValSet(pThread, &retVal);
    return 1;
}

// Whether a player character is in the area, by default the first player.
int insideNormal(VMThread* pThread, int handle) {
    VMArg* targetOC = getOCArg(pThread, 1);
    cf::CfObject* target;
    if (targetOC != nullptr) {
        target = getOCObject(targetOC->value.uintVal);
    } else {
        target = cf::CfGameManager::getPlayer(0);
    }
    cf::CfObjectColl* coll = static_cast<cf::CfObjectColl*>(getOCObject(handle));
    int ok = 0;
    if (target != nullptr) {
        ok = coll->hitTest(target, nullptr,
                           0.0f);
        if (!(target->mKindFlags & cf::CfObject::KIND_PC)) {
            ok = 0;
        }
    }
    VMArg retVal;
    retVal.type = !ok + VM_TYPE_TRUE;
    vmRetValSet(pThread, &retVal);
    return 1;
}

OCProperty sAttrProperties[] = {
    { "x", (OCGetSetFunc)getPosX, (OCGetSetFunc)setPosX, 0 },
    { "y", (OCGetSetFunc)getPosY, (OCGetSetFunc)setPosY, 0 },
    { "z", (OCGetSetFunc)getPosZ, (OCGetSetFunc)setPosZ, 0 },
    { "bdid", (OCGetSetFunc)bdid, nullptr, 0 },
    { nullptr, nullptr, nullptr, 0 },
};

OCSelector sAttrSelectors[] = {
    { "isValid", (OCSelectorFunc)isValid, 0 },
    { "setGround", setGround, 0 },
    { "isSetDir", isSetDir, 0 },
    { "dispOn", pointOnC, 0 },
    { "dispOff", pointOffC, 0 },
    { "setSize", setSize, 0 },
    { "setBox", setBox, 0 },
    { "inside", inside, 0 },
    { "insideNormal", insideNormal, 0 },
    { nullptr, nullptr, 0 },
};

OCData sAttrData = { "attr", (OCCtorFunc)attr, sAttrProperties, sAttrSelectors };

void ocUnitRegist() {
    CScriptObjectTable::getInstance()->clear();
    vmOCRegist(&sUnitData);
    vmOCRegist(&sObjData);
    vmOCRegist(&sPointData);
    vmOCRegist(&sEffectData);
    vmOCRegist(&sAttrData);
}
