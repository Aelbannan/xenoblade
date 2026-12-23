// Decompiled unit for kyoshin/cf/CfMapEffectManager (retail .text
// 0x80170104-0x80171264).

#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"  // cf::CfObjectEff definition
#include "kyoshin/cf/CfResReloadImpl.hpp"  // getReloadParam0 (owner)
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfMapMineManager.hpp" // extern "C" lookupWorkAtAddr/800B9404/8003B1EC/8003B41C
#include "monolib/device/CDeviceSC.hpp"   // CDeviceSC::getLanguage
#include <string.h>

// name-guess: sdata float written by setGlobalFloat() and used as the clamped
// first argument of setChildScl__() in pushFlash().
float gMapEffectFlashScale = 10.0f;
// name-guess: sdata pointer initialised to "signal1"; byte 6 is rewritten with
// '0'+i to form the per-frame BDAT column name signal1..signal8.
char* gMapEffectColumnName = "signal1";

#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

using namespace cf;

CfMapEffectManager* CfMapEffectManager::sInstance;

CfMapEffectManager::CfMapEffectManager()
    : field_0x4(-1), field_0x6(-1), field_0x8(-1), field_0xA(0xF) {
    memset(field_0x0C, 0, sizeof(field_0x0C));
    memset(field_0x9C, 0, sizeof(field_0x9C));
    memset(field_0xE4, 0, sizeof(field_0xE4));
    field_0x12C = -1;
    field_0x12E = -1;
    field_0x130 = -1;
    field_0x134 = 0;
    field_0x138 = 1;
    sInstance = this;
}

CfMapEffectManager::~CfMapEffectManager() {
    resetSlots();
    CfObjectEff* obj = field_0x134;
    field_0x12C = -1;
    field_0x12E = -1;
    field_0x130 = -1;
    if (obj != 0) {
        if (lookupWorkAtAddr(obj) != 0) {
            field_0x134->mFieldB0 = 0;
            gmFileObject(field_0x134);
            field_0x134 = 0;
        }
        field_0x134 = 0;
    }
    sInstance = 0;
}

void CfMapEffectManager::releaseHandle() {
    CfMapEffectManager* pSelf = this;
    resetSlots();
    CfObjectEff* obj = pSelf->field_0x134;
    pSelf->field_0x12C = -1;
    pSelf->field_0x12E = -1;
    pSelf->field_0x130 = -1;
    if (obj != 0) {
        if (lookupWorkAtAddr(obj) != 0) {
            pSelf->field_0x134->mFieldB0 = 0;
            gmFileObject(pSelf->field_0x134);
            pSelf->field_0x134 = 0;
        }
        pSelf->field_0x134 = 0;
    }
}

// Reset the effect-object slots and the two per-slot s16 counter banks.
void CfMapEffectManager::resetSlots() {
    field_0x4 = -1;
    field_0x6 = -1;
    field_0xA = 0xF;
    for (int i = 0; i < 0x24; i++) {
        if (field_0x0C[i] != 0) {
            if (lookupWorkAtAddr(field_0x0C[i]) != 0) {
                field_0x0C[i]->mFieldB0 = 0;
                gmFileObject(field_0x0C[i]);
                field_0x0C[i] = 0;
            }
            field_0x0C[i] = 0;
        }
        field_0x9C[i] = 0;
        field_0xE4[i] = 0;
    }
}

// BDAT range check against the current chapter/event counters reported by
// CfGameManager.
int CfMapEffectManager::checkRowRange(int index) {
    BdatHeader* bdat = ::cf::CfBdat::spCurMapEffListFileData;
    BdatValue questId;
    questId.w = getBdatStringColumnValue(bdat, "questID", index);
    if (questId.h != 0) {
        u16 cur = cf::CfGameManager::getResourceFromTable(questId.h);
        BdatValue questStart;
        questStart.w = getBdatStringColumnValue(bdat, "qst_sflg", index);
        BdatValue questEnd;
        questEnd.w = getBdatStringColumnValue(bdat, "qst_eflg", index);
        u16 first = questStart.b;
        u16 last = questEnd.b;
        if (cur < first || cur > last) {
            return 0;
        }
    }
    u16 cur2 = cf::CfGameManager::getQueuedFileEventCount();
    BdatValue start1;
    start1.w = getBdatStringColumnValue(bdat, "sflg1", index);
    BdatValue end1;
    end1.w = getBdatStringColumnValue(bdat, "eflg1", index);
    BdatValue start2;
    start2.w = getBdatStringColumnValue(bdat, "sflg2", index);
    BdatValue end2;
    end2.w = getBdatStringColumnValue(bdat, "eflg2", index);
    if ((cur2 >= start1.h && cur2 <= end1.h && end1.h != 0) ||
        (cur2 >= start2.h && cur2 <= end2.h && end2.h != 0)) {
        return 1;
    }
    return 0;
}

void CfMapEffectManager::forwardReload() { reloadFromBdat(); }

// Scene-attached effect. When
// the chapter/event counters change, release the current scene handle and
// create the one matching the new state (BGM/ambient effect ids are
// language-dependent). The 0x16/1 area-id pair disables the feature entirely.
void CfMapEffectManager::updateSceneFx() {
    cf::CfGameManager::getCurrentSlotIndex();
    u16 cur0 = (u16)cf::CfGameManager::getControllerWordA33C();
    u16 cur1 = (u16)cf::CfGameManager::getControllerWordA37C();
    int type = 0;
    if (gmGlobalFlag42 != 0x16 || gmGlobalFlag44 != 1) {
        cf::CfGameManager::getGlobalPtr640A8();
        cf::CfGameManager::getGlobalWord64184Dup();
        if (field_0x12E != cur0 || field_0x130 != cur1) {
            if ((int)cur0 == 4 && (int)cur1 == 0x3b) {
                type = 0xb6;
                if (CDeviceSC::getLanguage() >= 1) {
                    type = (CDeviceSC::getLanguage() - 1) * 2 + 0xcf;
                }
                u16 bgm = gCfTCalendarDay;
                if (bgm != cf::CfGameManager::getEventValue40(0x6f)) {
                    u32 next = cf::CfGameManager::getEventValue40(0x81) + 1;
                    cf::CfGameManager::setEventManagerValue(0x81, next);
                    if (next == 0x16e) {
                        cf::CfGameManager::queueEventId(0x81);
                    }
                    cf::CfGameManager::setEventManagerValue(0x6f, gCfTCalendarDay);
                }
            } else if ((int)cur0 == 0x12 && (int)cur1 == 0x3b) {
                type = 0xb7;
                if (CDeviceSC::getLanguage() >= 1) {
                    type = (CDeviceSC::getLanguage() - 1) * 2 + 0xd0;
                }
            }
        }
        if (type != 0 && cf::CfGameManager::isTimerActive() == 0) {
            CfObjectEff* obj = field_0x134;
            field_0x12C = -1;
            field_0x12E = -1;
            field_0x130 = -1;
            if (obj != 0) {
                if (lookupWorkAtAddr(obj) != 0) {
                    field_0x134->mFieldB0 = 0;
                    gmFileObject(field_0x134);
                    field_0x134 = 0;
                }
                field_0x134 = 0;
            }
            CfObjectEff* h = static_cast<CfObjectEff*>(cf::CfGameManager::createNpcActor(type));
            field_0x134 = h;
            h->mFieldB0 = this;
        }
        field_0x12E = cur0;
        field_0x130 = cur1;
    }
}

// Per-row map-effect update driven by
// bdat columns: reconcile the effect object at field_0x0C[index] with the
// current event state, rebuild it when the state is "active" and the slot is
// empty, then push the per-frame column data through the effect virtuals.

void CfMapEffectManager::updateRow(int index, BdatHeader* bdat) {
    // While effects are suppressed, only switch off an existing effect whose
    // row asks to be erased.
    if (gmGameFlags & 0x2000400) {
        BdatValue erase;
        erase.w = getBdatStringColumnValue(bdat, "erase", index);
        if (erase.b != 0) {
            CfObjectEff* obj = field_0x0C[index];
            if (obj != 0) {
                obj->setPointEnabled(0);
                return;
            }
        }
    }

    int timeOk;
    u32 phase = cf::CfGameManager::getCurrentSlotIndex();
    u16 area = (u16)cf::CfGameManager::getControllerWordA33C();
    cf::CfGameManager::getControllerWordA37C(); // result discarded (retail calls it)
    u16 secs = getReloadParam0();

    BdatValue packNo;
    packNo.w = getBdatStringColumnValue(bdat, "pack_no", index);
    BdatValue weatherCell;
    weatherCell.w = getBdatStringColumnValue(bdat, "weather", index);
    u32 weather = weatherCell.b;
    BdatValue loopCell;
    loopCell.w = getBdatStringColumnValue(bdat, "loop", index);
    u32 loop = loopCell.b;

    CfObjectEff** slot = &field_0x0C[index];
    if (*slot != 0 && lookupWorkAtAddr(*slot) == 0) {
        // Stale handle: drop the object and clear both counter banks.
        *slot = 0;
        field_0xE4[index] = 0;
        field_0x9C[index] = 0;
    }

    BdatValue flag;
    flag.w = getBdatStringColumnValue(bdat, "flg_eff", index);
    if (flag.h == 0 ? false : CtrlRemote_TouchBitByArg(flag.h + 0x278a) == 0) {
        // Gated off: force idle state (1) unless already applied.
        if (*slot != 0 && field_0xE4[index] != 1) {
            (*slot)->setChildB59__(1);
            field_0xE4[index] = 1;
            field_0x9C[index] = 0;
        }
        return;
    }

    int inRange = checkRowRange(index);
    timeOk = 1;
    if (weather != 0 && weather != secs) {
        timeOk = 0;
    }

    int anySub = 0;
    u16 subs[3];
    BdatValue time1;
    time1.w = getBdatStringColumnValue(bdat, "playtime1", index);
    subs[0] = time1.b;
    BdatValue time2;
    time2.w = getBdatStringColumnValue(bdat, "playtime2", index);
    subs[1] = time2.b;
    BdatValue time3;
    time3.w = getBdatStringColumnValue(bdat, "playtime3", index);
    subs[2] = time3.b;
    CfT_DispatchFrameCounts();
    for (int i = 0; i < 3; i++) {
        if (i != 0 && subs[i] == 0) {
            continue;
        }
        int r =
            (subs[i] == 0) ? 1 : matchKind((int)phase, (int)area, (int)subs[i]);
        anySub = (anySub | r) != 0;
    }

    int spawn = 0;
    if (inRange != 0 && timeOk != 0 && anySub != 0) {
        spawn = 1;
    }
    if (spawn == 0) {
        if (*slot != 0 && field_0xE4[index] != 1) {
            (*slot)->setChildB59__(1);
            field_0xE4[index] = 1;
            field_0x9C[index] = 0;
        }
        if (loop == 0) {
            field_0x9C[index] = 0;
        }
        return;
    }

    // Active path: bounce a live object to state 2, then (re)create it.
    if (*slot != 0 && field_0xE4[index] == 1) {
        (*slot)->setChildB59__(2);
        field_0xE4[index] = 2;
    }
    if (loop == 0 && field_0x9C[index] != 0) {
        spawn = 0;
    }

    if (*slot == 0 && spawn != 0) {
        BdatValue progFrame;
        progFrame.w = getBdatStringColumnValue(bdat, "progframe", index);
        u8 caster = BdatValue::toU8(getBdatStringColumnValue(bdat, "caster", index));
        CfObject* extra = 0;
        if (caster != 0) {
            extra = cf::CfMapObjList::getEntry(caster);
            if (extra == 0) {
                return;
            }
        }
        float flashArg = 1.0f;
        CfObjectEff* newObj =
            static_cast<CfObjectEff*>(cf::CfGameManager::createBattleActor(packNo.h, 0));
        if (newObj != 0) {
            *slot = newObj;
            if (loop != 0) {
                field_0x9C[index] = area;
            } else {
                field_0x9C[index] = 1;
            }
            newObj->mFieldB0 = this;

            ml::CVec3 pos;
            pos.x = 0.0001f * (s32)getBdatStringColumnValue(bdat, "posX", index);
            pos.y = 0.0001f * (s32)getBdatStringColumnValue(bdat, "posY", index);
            pos.z = 0.0001f * (s32)getBdatStringColumnValue(bdat, "posZ", index);

            // Rotation in hundredths of a degree.
            ml::CVec3 degrees;
            degrees.x = 0.01f * BdatValue::toS16(getBdatStringColumnValue(bdat, "rotX", index));
            degrees.y = 0.01f * BdatValue::toS16(getBdatStringColumnValue(bdat, "rotY", index));
            degrees.z = 0.01f * BdatValue::toS16(getBdatStringColumnValue(bdat, "rotZ", index));
            ml::CVec3 rot;
            rot.x = ml::math::degToRad(degrees.x);
            rot.y = ml::math::degToRad(degrees.y);
            rot.z = ml::math::degToRad(degrees.z);
            newObj->CfObject_setMoveTargetVec(&pos);
            newObj->CfObject_setRotVec(&rot);
            if (extra != 0) {
                newObj->bindPartnerO_(static_cast<cf::CfObjectModel*>(extra), NULL);
            }
            int camFlag = cf::CfGameManager::getGameSubManager()->CfObjectModel_getSubFlag04();
            newObj->setChild5CFl_(camFlag);
            newObj->setPointEnabled(field_0x138);

            if (progFrame.h != 0) {
                if (BdatValue::toU8(getBdatStringColumnValue(bdat, "skip", index)) != 0) {
                    flashArg = (float)BdatValue::toU16(
                        getBdatStringColumnValue(bdat, "calc_frame", index));
                }
                newObj->setChildScl__((float)progFrame.h, flashArg);
            }
        }
    }

    // Per-frame column push (columns 0x30+i in the scratch-name buffer)
    // while the slot is live. Counter compare is signed in retail.
    if (*slot != 0) {
        for (int i = 1; i <= 8; i++) {
            char* column = gMapEffectColumnName;
            column[6] = '0' + i;
            u8 kind = BdatValue::toU8(
                getBdatStringColumnValue(bdat, column, index));
            int r;
            if (kind == 0) {
                r = 0;
            } else {
                r = matchKind((int)phase, (int)area, kind);
            }
            if (r != 0 && i != field_0xE4[index]) {
                field_0x0C[index]->setChildB59__(i);
                field_0xE4[index] = i;
            }
        }
    }
}

void CfMapEffectManager::reloadFromBdat() {
    CfMapEffectManager* pSelf = this;
    BdatHeader* bdat = ::cf::CfBdat::spCurMapEffListFileData;
    u32 v = cf::CfGameManager::getCurrentSlotIndex();
    u16 a = (u16)cf::CfGameManager::getControllerWordA33C();
    u16 b = (u16)cf::CfGameManager::getControllerWordA37C();
    u16 c = getReloadParam0();
    int end;
    int i = (int)Bdat_GetRowBase_B41C(bdat);
    end = i + (int)Bdat_GetMaxRow_B1EC(bdat);
    for (; i < end; i++) {
        pSelf->updateRow(i, bdat);
    }
    pSelf->field_0x4 = v;
    pSelf->field_0x6 = a;
    pSelf->field_0x8 = b;
    pSelf->field_0xA = c;
}

int CfMapEffectManager::matchKind(int b, int c, int d) {
    int ret = 0;
    if (d == 1 && b == 1) {
        ret = 1;
    } else if (d == 2 && b == 2) {
        ret = 1;
    } else if (d == 3 && b == 3) {
        ret = 1;
    } else if (d == 4 && b == 4) {
        ret = 1;
    } else if (d == 5 && (unsigned int)c <= 2) {
        ret = 1;
    } else if (d == 6 && (unsigned int)(c - 3) <= 2) {
        ret = 1;
    } else if (d == 7 && (unsigned int)(c - 6) <= 2) {
        ret = 1;
    } else if (d == 8 && (unsigned int)(c - 9) <= 2) {
        ret = 1;
    } else if (d == 9 && (unsigned int)(c - 0xc) <= 2) {
        ret = 1;
    } else if (d == 0xa && (unsigned int)(c - 0xf) <= 2) {
        ret = 1;
    } else if (d == 0xb && (unsigned int)(c - 0x12) <= 2) {
        ret = 1;
    } else if (d == 0xc && (unsigned int)(c - 0x15) <= 2) {
        ret = 1;
    }
    return ret;
}

void CfMapEffectManager::setSlotFlag(int flag) {
    CfMapEffectManager* pSelf = this;
    for (int i = 0; i < 0x24; i++) {
        CfObjectEff* obj = pSelf->field_0x0C[i];
        if (obj != 0) {
            obj->setChild5CFl_(flag);
        }
    }
}

void CfMapEffectManager::setPointEnabled(int arg) {
    if (sInstance == 0) return;
    for (int i = 0; i < 0x24; i++) {
        CfObjectEff* obj = sInstance->field_0x0C[i];
        if (obj != 0) {
            obj->setPointEnabled(arg);
        }
    }
    sInstance->field_0x138 = arg;
}

// Release a registered effect object (or the scene handle at 0x134) by
// pointer identity.
void CfMapEffectManager::releaseEffect(CfObjectEff* target) {
    if (target == field_0x134) {
        field_0x134->mFieldB0 = 0;
        field_0x134 = 0;
    }
    for (int i = 0; i < 0x24; i++) {
        if (field_0x0C[i] == target) {
            field_0x0C[i]->mFieldB0 = 0;
            field_0x0C[i] = 0;
        }
    }
}

// Push a clamped flash value to every active effect object.
void CfMapEffectManager::pushFlash(float first, float second) {
    if (sInstance != 0) {
        float scl = first > 0.0f ? gMapEffectFlashScale : first;
        for (int i = 0; i < 0x24; i++) {
            CfObjectEff* obj = sInstance->field_0x0C[i];
            if (obj != 0) {
                obj->setChildScl__(scl, second);
            }
        }
    }
}
void CfMapEffectManager::setGlobalFloat(float val) { gMapEffectFlashScale = val; }

cf::CfObjectActor* MapFx_ResolveOwner(void* obj) {
    cf::CfObjectMove* move = static_cast<cf::CfObjectMove*>(obj);
    if (move != 0) {
        u32 flags = move->unk64;
        if ((flags & 0x2) != 0 || (flags & 0x4) != 0) {
            return static_cast<cf::CfObjectActor*>(move);
        }
    }
    return 0;
}
