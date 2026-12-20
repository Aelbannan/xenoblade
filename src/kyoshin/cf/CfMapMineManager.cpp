// CfMapMineManager - mine-point management (field collection points)
#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/UnkClass_805764CC.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CfMapMineManager.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
// High-level C++ reconstruction from retail ASM (US, 0x8020785C..0x80209D20).
// All 20 TU functions carry placeholder retail symbol names; they are emitted
// with C linkage so the object exports the exact retail symbols.

#include <types.h>
#include "kyoshin/code_8025FB10.hpp"
#include <decomp.h>
#include <string.h>
#include <math.h>
#include "kyoshin/plugin/ocBdat.hpp"

// Mine* + CfMapMineManager full layouts live in CfMapMineManager.hpp (single source).

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------

// Types: cf::CfMapMineManager (+ MinePoint, MineMsgRing, MineSoundTimer) live in
// CfMapMineManager.hpp. Retail RTTI names reslist<cf::CfMapMineManager::MinePoint>.
typedef cf::CfMapMineManager::MinePoint MinePoint;
typedef _reslist_node<MinePoint> MineNode;
using cf::CfMapMineManager;

// MineSceneObjectIf was a fake vtable pad. Retail tables at
// __vt__Q22cf12CfObjectColl and __vt__Q22cf8CfObject (CfObject base)
// show setPosition at 0x9C = CfObject_setMoveTargetVec,
// unk0AC at 0xAC = CfObject_getPosVector, and unk158 at 0x158 =
// CfObject_UnkVirtualFunc66.  Use the real cf::CfObject hierarchy.

// ---------------------------------------------------------------------------
// Small helpers (high-level; inlined at -O4)
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// CfMapMineManager::CfMapMineManager
// ---------------------------------------------------------------------------
CfMapMineManager::CfMapMineManager() : mTime(0.0f) {
    sMineManagerInstance = this;
    mPoints.reserve(CfRes_getAllocHandle(), 150);
    reset();
}

// ---------------------------------------------------------------------------
// CfMapMineManager::~CfMapMineManager
// ---------------------------------------------------------------------------
CfMapMineManager::~CfMapMineManager() {
    mPoints.clearList();
    if (mPoints.unk1C == false && mPoints.mList != nullptr) {
        delete[] mPoints.mList;
        mPoints.mList = nullptr;
    }
    mPoints.mCapacity = 0;
    sMineManagerInstance = 0;
}

// ---------------------------------------------------------------------------
// mineResetAll - global reset via the singleton.
// ---------------------------------------------------------------------------
void mineResetAll() {
    if (sMineManagerInstance == nullptr) {
        return;
    }
    sMineManagerInstance->mPoints.clear();
    MineSoundTimer init;
    MineMsgRing* msgs = &sMineManagerInstance->mMsgs;
    msgs->mCount = init.mId;
    msgs->mReadIdx = init.mId;
    sMineManagerInstance->mTime = init.mTime;
    MineSoundTimer* s = sMineManagerInstance->mSnd;
    int n = 16;
    while (n--) {
        *s++ = init;
    }
}

// ---------------------------------------------------------------------------
// mineReleasePoints - release every point's scene objects and reset state.
// ---------------------------------------------------------------------------
extern "C" void mineReleasePoints(CfMapMineManager* self) {
    MineNode* n = self->mPoints.mStartNodePtr->mNext;
    while (n != self->mPoints.mStartNodePtr) {
        if (n->mItem.mObj0 != 0) {
            if (lookupWorkAtAddr(n->mItem.mObj0) != 0) {
                gmFileObject(n->mItem.mObj0);
                n->mItem.mObj0 = 0;
            }
        }
        if (n->mItem.mObj4 != 0) {
            if (lookupWorkAtAddr(n->mItem.mObj4) != 0) {
                gmFileObject(n->mItem.mObj4);
                n->mItem.mObj4 = 0;
            }
        }
        n->mItem.mObj0 = 0;
        n->mItem.mObj4 = 0;
        n = n->mNext;
    }

    MineSoundTimer t;

    self->mMsgs.mCount = 0;
    self->mMsgs.mReadIdx = 0;
    for (MineSoundTimer* snd = self->mSnd; snd != &self->mSnd[16]; snd++) {
        *snd = t;
    }
    self->mTime = 0.0f;
}

// ---------------------------------------------------------------------------
// mineFillPointFromRow - populate one MinePoint from the mine-list bdat row.
// Returns (rowValue18 != 0).
// ---------------------------------------------------------------------------

int mineFillPointFromRow(CfMapMineManager* self, u32 rowId, MinePoint* pt,
                             int isNew) {
    BdatFilePointer* file = (BdatFilePointer*)::cf::CfBdat::spCurMineListFileData;
    const char* cols = lbl_eu_80508424;

    // Row scratch: retail keeps every bdat-derived value memory-resident.
    struct MineRow {
        f32 posX;
        f32 posY;
        f32 posZ;
        u16 val26;
        u16 val2D;
        u8 val34;
    } row;

    // Coordinates are stored as scaled bdat ints: value * 1.0e-4. The signed
    // int->double conversion is what retail emits as the 0x4330/xoris pair
    // with the shared 2^52+2^31 fixup double.
    // Coordinates are stored as scaled bdat ints: value * 1.0e-4. The signed
    // int->double conversion is emitted by MWCC as the 0x4330/xoris pair with
    // the shared 2^52+2^31 fixup double.
    row.posX =
        (f32)(s32)getBdatStringColumnValue(file, cols + 0x10, rowId) *
        0.0001f;
    row.posY =
        (f32)(s32)getBdatStringColumnValue(file, cols + 0x15, rowId) *
        0.0001f;
    row.posZ =
        (f32)(s32)getBdatStringColumnValue(file, cols + 0x1A, rowId) *
        0.0001f;
    row.val26 = (u16)getBdatStringColumnValue(file, cols + 0x1F, rowId);
    row.val2D = (u16)getBdatStringColumnValue(file, cols + 0x26, rowId);
    row.val34 = (u8)getBdatStringColumnValue(file, cols + 0x2D, rowId);

    if (row.val26 != 0) {
        // Flags: bits 22-31 = row id, bits 12-14 cleared,
        // bit 15 = "kind byte != 2".
        u32 fl = pt->mFlags;
        fl = (fl & ~(0x3FFu << 22)) | ((rowId & 0x3FF) << 22);
        fl &= ~(0x7u << 12);
        fl = (fl & ~(1u << 15)) | ((u32)(row.val34 != 2) << 15);
        pt->mPosX = row.posX;
        pt->mPosY = row.posY;
        pt->mPosZ = row.posZ;
        pt->mId18 = row.val26;
        pt->mPointId1C = row.val2D;
        pt->mObj0 = 0;
        pt->mObj4 = 0;
        pt->mFlags = fl;
        pt->mArea1E = (u8)gmGlobalFlag42;
        pt->mAreaSub1F = (u8)gmGlobalFlag44;
        pt->mCounter1A = 0;
        if (isNew != 0) {
            // Retail re-reads the bdat handle global into a fresh local here.
            BdatFilePointer* file2 = (BdatFilePointer*)::cf::CfBdat::spCurMineListFileData;
            u8 lo = (u8)getBdatStringColumnValue(file2, cols + 0x00, rowId);
            u8 hi = (u8)getBdatStringColumnValue(file2, cols + 0x08, rowId);
            int r = ml::math::mtRand((hi - lo) + 1);
            pt->mTimer14 = 0.0f;
            u32 fl2 = pt->mFlags;
            fl2 = (fl2 & ~(0xFFu << 8)) | (((lo + r) & 0xFF) << 8);
            pt->mFlags = fl2;
        }
    }
    return row.val26 != 0;
}

// ---------------------------------------------------------------------------
// mineRespawnPoint - (re)spawn the scene object for a mine point.
// ---------------------------------------------------------------------------
struct MineNameBuf {
    char mText[0x40];
    u32 mLen;
};

int mineRespawnPoint(CfMapMineManager* self, MinePoint* pt) {
    if (pt->mArea1E != (u8)gmGlobalFlag42 ||
        pt->mAreaSub1F != (u8)gmGlobalFlag44) {
        return 0;
    }
    if (pt->mObj4 != 0) {
        return 1;
    }

    MineNameBuf name;
    void* obj = getInstance()->spawnMaskedObject(0x4000, 0, 0);
    if (obj != 0) {
        pt->mObj4 = obj;

        const char* cols = lbl_eu_80508424;
        void* fp = getFP(cols + 0x37);
        u32 id = pt->mFlags >> 22;
        u32 resId = getBdatStringColumnValue(
            ::cf::CfBdat::spCurMineListFileData, cols + 0x45, id);
        name.mText[0] = 0;
        const char* nm = (const char*)getBdatStringColumnValue(
            (BdatFilePointer*)fp, cols + 0x4E, (u16)resId);
        name.mLen = strlen(nm);
        strcpy(name.mText, nm);
        ObjPoint_SetName_13FC(obj, &name, 0xC);
        ((cf::CfObject*)obj)->setPointEnabled(1);
        ((cf::CfObject*)obj)->CfObject_setMoveTargetVec((const ml::CVec3*)&pt->mPosX);
        static_cast<cf::CfObjectPoint*>(obj)->mFlag90 = 0;
    }

    return pt->mObj4 != 0;
}

// ---------------------------------------------------------------------------
// mineHasNoActivePoint - true when no active point matches (id, area, sub).
// ---------------------------------------------------------------------------
int mineHasNoActivePoint(u32 pointId, int area, int sub) {
    if (sMineManagerInstance == 0 || pointId == 0) {
        return 1;
    }
    MineNode* head = sMineManagerInstance->mPoints.mStartNodePtr;
    MineNode* n = head->mNext;
    while (n != head) {
        if (n->mItem.mId18 != 0 && (n->mItem.mFlagKind & 1) != 0 &&
            area == n->mItem.mArea1E && sub == n->mItem.mAreaSub1F &&
            pointId == n->mItem.mPointId1C &&
            (*(volatile u32*)&n->mItem.mFlags >> 8 & 0xFF) != 0) {
            return 0;
        }
        n = n->mNext;
    }
    return 1;
}

// ---------------------------------------------------------------------------
// mineSnapshotActivePoints - snapshot active points into a 6-byte record array.
// ---------------------------------------------------------------------------
struct MineSnapshot {
    s16 mTimer;
    u8 mCount;
    u8 mKind;
    u8 mArea;
    u8 mSub;
};

void mineSnapshotActivePoints(u8* out) {
    memset(out, 0, 0x384);
    MineNode* n = sMineManagerInstance->mPoints.mStartNodePtr->mNext;
    while (n != sMineManagerInstance->mPoints.mStartNodePtr) {
        MineSnapshot* snapshot = (MineSnapshot*)out;
        snapshot->mTimer = (s16)n->mItem.mTimer14;
        snapshot->mCount = (u8)((n->mItem.mFlags >> 8) & 0xFF);
        snapshot->mKind = (u8)DECOMP_PPC_RLWINM(n->mItem.mFlags, 10, 24, 31);
        snapshot->mArea = n->mItem.mArea1E;
        snapshot->mSub = n->mItem.mAreaSub1F;
        out += 6;
        n = n->mNext;
    }
}

// ---------------------------------------------------------------------------
// minePlayCollectSfx - play a collection sound effect based on drop kind.
// ---------------------------------------------------------------------------
void minePlayCollectSfx(CfMapMineManager* mgr, u32 kind, void* pos) {
    int sfx = 0;
    if (kind == 4) sfx = 0xB;
    else if (kind == 5) sfx = 0xC;
    else if (kind == 6) sfx = 0xD;
    else if (kind == 7) sfx = 0xE;
    else if (kind == 8) sfx = 0xF;
    else if (kind == 9) sfx = 0x10;

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == 0) return;
    cf::CfObjectEff* obj =
        static_cast<cf::CfObjectEff*>(cf::CfGameManager::createNpcActor(sfx));
    if (obj == 0) return;
    obj->bindPartnerO_(player, NULL);
    ((cf::CfObject*)obj)->CfObject_setMoveTargetVec((const ml::CVec3*)pos);
}

// ---------------------------------------------------------------------------
// mineUpdatePoint - per-point update: timers, respawn, LOD registration.
// ---------------------------------------------------------------------------
void mineUpdatePoint(CfMapMineManager* self, MinePoint* pt) {
    // Read the current area/sub ids before taking the frame delta, as in
    // the original update routine.
    u32 sub = gmGlobalFlag44;
    u32 area = gmGlobalFlag42;
    f32 dt = CfRes_getScene()->getFrameDelta();

    if (pt->mTimer14 > 0.0f) {
        // Duplicate active point: let time advance (retail branches out
        // with beq when the scan returns zero).
        if (mineHasNoActivePoint(pt->mPointId1C, pt->mArea1E, pt->mAreaSub1F) != 0) {
            pt->mTimer14 = pt->mTimer14 - dt;
        }
        return;
    }

    u32 fl = pt->mFlags;
    pt->mTimer14 = 0.0f;
    if (((fl >> 8) & 0xFF) != 0) return;
    if (area != pt->mArea1E) return;
    if (sub != pt->mAreaSub1F) return;

    BdatFilePointer* file = (BdatFilePointer*)::cf::CfBdat::spCurMineListFileData;
    const char* cols = lbl_eu_80508424;
    u32 id = fl >> 22;
    u8 lo = (u8)getBdatStringColumnValue(file, cols, id);
    u8 hi = (u8)getBdatStringColumnValue(file, cols + 8, id);
    int r = ml::math::mtRand((hi - lo) + 1);
    u32 f2 = pt->mFlags;
    f2 = (f2 & 0xFFFF00FF) | ((lo + r) << 8);
    pt->mFlags = f2;

    if (((f2 >> 8) & 0xFF) != 0) {
        if (((f2 >> 15) & 1) != 0) {
            // (double)(0xA0 & ~bit): the int->f64 conversion leaves the
            // 0x4330 magic in fp0 and subtracts it in the callee's fp1.
            CTaskLOD::setLODParam(
                pt->mPointId1C, 1,
                (f32)(0xA0 & ~(u32)-(s32)((gmGameFlags >> 20) & 1)));
        } else {
            void* v = cf::CfMapObjList::getEntry(pt->mPointId1C);
            if (v != 0) {
                // Retail reuses the ArtsSelect_GetEntry result register as the
                // id argument (r3 flows straight through).
                ((cf::CfObjectObj*)v)->setMoveId(1);
            }
        }
    }
    mineRespawnPoint(self, pt);
}

// ---------------------------------------------------------------------------
// mineUpdateMsgRing - advance message-ring timers, pop the oldest when expired.
// ---------------------------------------------------------------------------
void mineUpdateMsgRing(CfMapMineManager* mgr) {
    f32 dt = CfRes_getScene()->getFrameDelta();

    int changed = 0;
    s32 cnt = mgr->mMsgs.mCount;
    for (s32 i = 0; i < cnt; i++) {
        MineMsg* slot =
            &mgr->mMsgs.mBase[(mgr->mMsgs.mReadIdx + i) % mgr->mMsgs.mCapacity];
        if (slot->mTime >= 0.0f) {
            slot->mTime -= dt;
            if (slot->mTime < sMineZeroD) {
                slot->mTime = 0.0f;
                changed = 1;
            }
        }
    }

    if (changed != 0) {
        // Pop the oldest entry: the read cursor selects the slot to hand
        // back, then advances by one modulo the ring capacity.
        MineMsg* oldSlot =
            &mgr->mMsgs.mBase[mgr->mMsgs.mReadIdx % mgr->mMsgs.mCapacity];
        CUICfManager_queueGetItemMenuById((u32)(uintptr_t)oldSlot);
        // The expiring slot is addressed from a fresh read of the cursor.
        s32 cap = mgr->mMsgs.mCapacity;
        s32 count = mgr->mMsgs.mCount;
        s32 rd = mgr->mMsgs.mReadIdx;
        s32 next = rd + 1;
        s32 rem = next % cap;
        mgr->mMsgs.mCount = count - 1;
        mgr->mMsgs.mReadIdx = rem;
        MineMsg* msg = &mgr->mMsgs.mBase[rd];
        MineMsg old(*msg);
    }
}

// ---------------------------------------------------------------------------
// mineFindNearestPoint - find the nearest activatable point to a position.
// ---------------------------------------------------------------------------
// For each point: refresh timers via mineUpdatePoint, gate on the player-id
// bdat range, then compare horizontal distance (X/Z only; Y is only used as
// an absolute threshold of 50).
void mineFindNearestPoint(MineNode** out, CfMapMineManager* mgr,
                              reslist<MinePoint>* list, f32* pos) {
    BdatFilePointer* file = (BdatFilePointer*)::cf::CfBdat::spCurMineListFileData;
    u16 area = gmGlobalFlag42;
    u16 sub = gmGlobalFlag44;
    u32 playerId = cf::CfGameManager::getQueuedFileEventCount();
    *out = 0;
    playerId &= 0xFFFF;

    u32 marker;
    if (Selector_GetInstance() != 0) {
        marker = Selector_GetInstance()->mPrimary.mResult;
    } else {
        marker = 0;
    }

    const char* cols = lbl_eu_80508424;
    cf::CfObjectEff* released = 0;
    MineNode* n = list->mStartNodePtr->mNext;
    // Retail re-reads the sentinel from the list object on every iteration.
    while (n != list->mStartNodePtr) {
        n->mItem.mFlags &= ~0x00060000u;
        if (n->mItem.mTimer14 > 0.0f ||
            ((n->mItem.mFlags >> 8) & 0xFF) == 0) {
            mineUpdatePoint(mgr, &n->mItem);
        } else if (area != n->mItem.mArea1E || sub != n->mItem.mAreaSub1F) {
            ;
        } else {
            u16 lo = (u16)getBdatStringColumnValue(file, cols + 0x60,
                                                   n->mItem.mFlags >> 22);
            u16 hi = (u16)getBdatStringColumnValue(file, cols + 0x66,
                                                   n->mItem.mFlags >> 22);
            if (playerId < lo || playerId > hi) {
                if (n->mItem.mObj0 != 0) {
                    n->mItem.mObj0->setChildB59__(1);
                    n->mItem.mObj0 = released;
                }
            } else {
                n->mItem.mFlags |= 0x00040000;
                f32 diff[3];
                diff[0] = n->mItem.mPosX - pos[0];
                diff[1] = n->mItem.mPosY - pos[1];
                diff[2] = n->mItem.mPosZ - pos[2];
                f32 dx = diff[0];
                f32 dy = diff[1];
                f32 dz = diff[2];
                f32 ady = (f32)__fabs((f64)dy);
                f32 dist2 = dx * dx + dz * dz;
                if (ady > 50.0f || dist2 > 40000.0f) {
                    if (n->mItem.mObj0 != 0) {
                        n->mItem.mObj0->mFlags68 |= 0x40;
                        n->mItem.mObj0 = released;
                    }
                } else {
                    if (n->mItem.mObj0 != 0 && n->mItem.mCounter1A > 0) {
                        n->mItem.mCounter1A -= 1;
                    }
                    if (n->mItem.mCounter1A <= 0 && ady < 2.5f &&
                        dist2 < 6.25f && n->mItem.mObj4 != 0) {
                        n->mItem.mFlags |= 0x00020000;
                        if (*(u32*)((u8*)n->mItem.mObj4 + 0x74) == marker) {
                            *out = n;
                        }
                    }
                }
            }
        }
        n = n->mNext;
    }
}

// ---------------------------------------------------------------------------
// mineScanPoints - main per-frame point scan: spawn/despawn and insert new.
// ---------------------------------------------------------------------------
void CfMapMineManager::ScanPoints() {
    BdatFilePointer* file = (BdatFilePointer*)::cf::CfBdat::spCurMineListFileData;
    u32 rowBegin = Bdat_GetRowBase_B41C(file);
    u32 rowEnd = rowBegin + Bdat_GetMaxRow_B1EC(file);
    u16 area = gmGlobalFlag42;
    u16 sub = gmGlobalFlag44;

    MineNode* start = this->mPoints.mStartNodePtr;
    MineNode* n = start->mNext;
    while (n != start) {
        if (n->mItem.mObj0 != 0) {
            if (lookupWorkAtAddr(n->mItem.mObj0) != 0) {
                gmFileObject(n->mItem.mObj0);
            }
            n->mItem.mObj0 = 0;
        }
        if (n->mItem.mObj4 != 0) {
            if (lookupWorkAtAddr(n->mItem.mObj4) != 0) {
                gmFileObject(n->mItem.mObj4);
            }
            n->mItem.mObj4 = 0;
        }
        n->mItem.mObj0 = 0;
        n->mItem.mObj4 = 0;
        n = n->mNext;
    }

    this->mMsgs.mCount = 0;
    this->mMsgs.mReadIdx = 0;
    for (int i = 0; i < 16; i++) {
        this->mSnd[i].mId = 0;
        this->mSnd[i].mTime = 0.0f;
    }
    this->mTime = 0.0f;

    MinePoint tmp;
    for (u32 row = rowBegin; row < rowEnd; row++) {
        MineNode* found = 0;
        MineNode* s2 = this->mPoints.mStartNodePtr;
        MineNode* m = s2->mNext;
        while (m != s2) {
            if ((m->mItem.mFlags >> 22) == (row & 0xFFFF) &&
                (u8)area == m->mItem.mArea1E &&
                (u8)sub == m->mItem.mAreaSub1F) {
                found = m;
                break;
            }
            m = m->mNext;
        }

        if (found != 0) {
            mineFillPointFromRow(this, row, &found->mItem, 0);
            if (found->mItem.mTimer14 < ml::epsilon) {
                mineRespawnPoint(this, &found->mItem);
                if ((found->mItem.mFlags & 0x00010000) != 0) {
                    u32 g = gmGameFlags;
                    CTaskLOD::setLODParam(
                        found->mItem.mPointId1C, 1,
                        (f32)(0xA0 & ~(u32)-(s32)((g >> 20) & 1)));
                } else {
                    cf::CfObjectObj* obj = (cf::CfObjectObj*)cf::CfMapObjList::getEntry(found->mItem.mPointId1C);
                    if (obj != 0) {
                        obj->setMoveId(1);
                    }
                }
            } else if (found->mItem.mArea1E == (u8)area &&
                       found->mItem.mAreaSub1F == (u8)sub) {
                if (mineHasNoActivePoint(found->mItem.mPointId1C,
                                  found->mItem.mArea1E,
                                  found->mItem.mAreaSub1F) != 0) {
                    if ((found->mItem.mFlags & 0x00010000) != 0) {
                        u32 g = gmGameFlags;
                        CTaskLOD::setLODParam(
                            found->mItem.mPointId1C, 0,
                            (f32)(0xA0 & ~(u32)-(s32)((g >> 20) & 1)));
                    } else {
                        cf::CfObjectObj* obj = (cf::CfObjectObj*)cf::CfMapObjList::getEntry(found->mItem.mPointId1C);
                        if (obj != 0) {
                            obj->setMoveId(2);
                        }
                    }
                }
            }
        } else {
            if (mineFillPointFromRow(this, row, &tmp, 1) != 0) {
                mineRespawnPoint(this, &tmp);
                mPoints.push_back(tmp);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// mineDropItem - generate a collectible item drop for a mine point.
// ---------------------------------------------------------------------------
// Drop payload built into the caller's buffer (0x34 bytes initialized).
struct MineDrop {
    u32 mHead00;           // 0x00
    u16 mField04;          // 0x04
    u8 mByte06;            // 0x06
    u8 mKind07;            // 0x07 (low 6 bits = drop sfx kind)
    u8 mPad08[0x16 - 0x08];
    u8 mState16;           // 1 = normal drop, 2 = rare drop
    u8 mPad17[0x34 - 0x17];
};

int mineDropItem(CfMapMineManager* self, MinePoint* pt,
                             MineDrop* item, u8* outFlag) {
    if (sMineNameInitialized == 0) {
        sMineNameLength = strlen(sMineItemNameScratch) - 1;
        sMineNameInitialized = 1;
    }

    BdatFilePointer* file = (BdatFilePointer*)::cf::CfBdat::spCurMineListFileData;
    *outFlag = 0;
    memset(item, 0, 0x34);
    const char* cols = lbl_eu_80508424;

    // Resolve the bdat row id for this mine point's flag id.
    u16 rowVal = getBdatStringColumnValue(file, cols + 0x1F, pt->mFlags >> 22);
    if (rowVal == 0) {
        return 0;
    }

    CItemData_enableFamFlag(item);
    CItemImpl* impl = CItem_initItemImplInstances((CItemData*)item);
    impl->setup((CItemData*)item);

    u8 colA;
    u8 colB;
    CItem_resolveFamilyBdat(rowVal, &colA, &colB);
    u8 kind = getBdatStringColumnValue(file, cols + 0x53, colB);

    // Sum the lottery weights (status 0x91) of the party members (ids 1-8,
    // battle then reserve).
    int* entry = CtrlObjectParam_GetSlotTableBase()->ids.arr1;
    u32 total = 0;
    for (int i = 0; i < 9; i++, entry++) {
        u32 v = *entry;
        if (1 <= v && v <= 8) {
            cf::CActorParamStatusTable* data = &CtrlObjectParam_GetCharEntry((u16)v)->mStatusTable;
            if (data != NULL && Counter_TestBit(data, 0x91) != 0) {
                total += IdTable_SumValues(data, 0x91);
            }
        }
    }

    // Rare-drop gate: (weighted ^ rnd) sign trick on the top bit.
    int rnd = ml::math::mtRand(10000);
    u32 weighted = (total + sMineLotteryBias[(pt->mFlags >> 16) & 1]) * 100;
    u32 x = weighted ^ rnd;
    u32 q = ((s32)x >> 1) - (x & weighted);
    *outFlag = q >> 31;
    if (*outFlag != 0) {
        item->mState16 = 2;
    } else {
        item->mState16 = 1;
    }

    // Area 4 raises the drop kind to a global cap.
    u16 cap = CtrlRemote_TouchBitByArg(0x800);
    if (cap > kind && gmGlobalFlag42 == 4) {
        kind = cap;
    }
    CItemData_callVf0C(item, kind);

    int rangeIdx = ((pt->mFlags >> 16) & 1) * 2 + *outFlag;
    u8 lo = sMineRangeBounds[rangeIdx * 2];
    u8 hi = sMineRangeBounds[rangeIdx * 2 + 1];

    for (int k = 0; k < 4; k++) {
        CItemImpl* im = CItem_initItemImplInstances((CItemData*)item);
        im->setSlotSkill((CItemData*)item, k, 0);
        CItemImpl* im2 = CItem_initItemImplInstances((CItemData*)item);
        im2->setSlotSkillValue((CItemData*)item, k, 0);
    }

    // Rare drops allow up to 4 items, normal drops only 2 (need at least 1).
    int need, limit;
    if ((pt->mFlags & 0x00010000) != 0) {
        need = 2;
        limit = 4;
    } else {
        need = 1;
        limit = 2;
    }

    u16 picked[4];
    memset(picked, 0, sizeof(picked));
    u16* dst = picked;
    int attempts = 0;
    int got = 0;
    int nameLen = sMineNameLength;

    // Lottery: per-attempt column names are formed by patching one character
    // of the scratch name buffers ('1'..'4'); roll against the rate column.
    for (;;) {
        sMineItemNameScratch[nameLen] = attempts + '1';
        sMineItemNameScratch2[nameLen] = attempts + '1';
        u16 itemId = getBdatStringColumnValue(file, sMineItemNameScratch,
                                              pt->mFlags >> 22);
        u8 rateRaw = getBdatStringColumnValue(file, sMineItemNameScratch2,
                                              pt->mFlags >> 22);
        u16 effRate = rateRaw;
        if (*outFlag != 0 && rateRaw != 0) {
            effRate = rateRaw + 100;
        }
        int roll = ml::math::mtRand(100);
        if (itemId != 0 && roll < effRate) {
            int dup = 0;
            for (int j = 0; j < got; j++) {
                if (itemId == picked[j]) {
                    dup = 1;
                    break;
                }
            }
            if (dup == 0) {
                u16 qty = ml::math::mtRand(lo, hi);
                CItemImpl* im = CItem_initItemImplInstances((CItemData*)item);
                im->setSlotSkill((CItemData*)item, got, itemId);
                CItemImpl* im2 = CItem_initItemImplInstances((CItemData*)item);
                im2->setSlotSkillValue((CItemData*)item, got, qty);
                *dst++ = itemId;
                got++;
                if (got >= limit) {
                    return 1;
                }
            }
        }
        attempts++;
        if (attempts < limit) continue;
        attempts %= limit;
        if (got < need) continue;
        return 1;
    }
}

// ---------------------------------------------------------------------------
// mineUpdateAll - top-level update: timers, nearest point, collection input.
// ---------------------------------------------------------------------------
extern "C" void mineUpdateAll(CfMapMineManager* self) {
    MineNode* nearest;
    CfMapMineManager* mgr = self;
    void* player = cf::CfGameManager::getPlayer(0);
    if (player == 0) return;

    mineUpdateMsgRing(mgr);
    f32 dt = CfRes_getScene()->getFrameDelta();
    const f32 zero = 0.0f;
    const f64 zeroD = sMineZeroD;

    // Sound-timer countdown over the 16 fixed slots.
    MineSoundTimer* snd = mgr->mSnd;
    MineSoundTimer* sndEnd = &mgr->mSnd[16];
    for (; snd != sndEnd; ++snd) {
        if (snd->mId != 0) {
            snd->mTime -= dt;
            if (snd->mTime <= zeroD) {
                cf::CfSoundMan::playActorSound(0, snd->mId, 0, 0, 0.6f);
                snd->mId = 0;
                snd->mTime = zero;
            }
        }
    }

    // Player position (virtual getter at vtable+0xAC); Y gets a small offset.
    f32 pos[3];
    {
        void* pv = (void*)((cf::CfObject*)player)->CfObject_getPosVector();
        pos[0] = ((f32*)pv)[0];
        pos[1] = ((f32*)pv)[1] + 1.0f;
        pos[2] = ((f32*)pv)[2];
    }

    if (mgr->mTime > zero) {
        mgr->mTime -= CfRes_getScene()->getFrameDelta();
        if (mgr->mTime < zero) {
            mgr->mTime = zero;
        }
        return;
    }

    // Scan window open: clear the collected flag and find the nearest point.
    gmGameFlags &= ~0x80000000u;
    mineFindNearestPoint(&nearest, mgr, &mgr->mPoints, pos);
    if (nearest == 0) return;
    if (cf::CfGameManager::isTimerActive() != 0) return;

    u32 fl = nearest->mItem.mFlags;
    int ready = 0;
    if ((fl & 0x00020000) != 0) {
        if (((fl >> 8) & 0xFF) != 0) {
            ready = 1;
        }
    }
    if (ready == 0) return;
    if (UIWin_HasPendingUpdate(1) != 0) return;
    if (CMainMenu_IsOpen() != 0) return;
    if ((gmGameFlags & 0xAFA40000) != 0) return;
    if (cf::CfGameManager::isAnyFieldFlagSet() != 0) return;
    cf::CfCam* unk = cf::CfGameManager::getCameraDataBlock();
    if (unk != 0) {
        if ((unk->field_0x04 & 0x01000000) != 0) return;
    }
    if (cf::CfGameManager::isSceneReadyForInput() == 0) return;
    if ((gmGameFlags & 0x00002000) != 0) return;
    CPad* pad = cf::CfGameManager::getCurrentPad();
    if ((pad->mPressedButtonFlags & 0x00000010) == 0) return;

    // Generate the drop payload for this mine point.
    MineDrop drop;
    u8 dropFlag = 0;
    drop.mField04 = 0;
    drop.mHead00 = 0;
    if (mineDropItem(mgr, &nearest->mItem, &drop, &dropFlag) == 0) return;

    if (CItemData_lookupOrAlloc(&drop, 0) == 0) {
        const char* cols = lbl_eu_80508424;
        u32 msg = getBdatStringColumnValue(
            (BdatFilePointer*)getFP(cols + 0x77), cols + 0x4E, 0x1B);
        UIWin_CreateSysWin0((const char*)msg, 0, 0);
        return;
    }

    // Collection accepted: consume one unit from the point's counter.
    u32 fl2 = nearest->mItem.mFlags;
    u32 cnt = (fl2 >> 8) & 0xFF;
    if (cnt != 0) {
        cnt--;
        fl2 = (fl2 & 0xFFFF00FF) | (cnt << 8);
        nearest->mItem.mFlags = fl2;
        if (cnt == 0) {
            if (nearest->mItem.mObj4 != 0) {
                if (lookupWorkAtAddr(nearest->mItem.mObj4) != 0) {
                    gmFileObject(nearest->mItem.mObj4);
                    nearest->mItem.mObj4 = 0;
                }
                nearest->mItem.mObj4 = 0;
            }
            // Rare points only despawn when no duplicate remains active.
            if ((fl2 & 0x00010000) == 0 ||
                mineHasNoActivePoint(nearest->mItem.mPointId1C, nearest->mItem.mArea1E,
                              nearest->mItem.mAreaSub1F) != 0) {
                // Dispatcher re-reads the flags fresh from memory.
                fl2 = nearest->mItem.mFlags;
                if ((fl2 & 0x00010000) != 0) {
                    u32 bit = (gmGameFlags >> 20) & 1;
                    CTaskLOD::setLODParam(
                        nearest->mItem.mPointId1C, 0,
                        (f32)(0xA0 & ~(u32)-(s32)bit));
                } else {
                    void* v = cf::CfMapObjList::getEntry(nearest->mItem.mPointId1C);
                    if (v != 0) {
                        ((cf::CfObjectObj*)v)->setMoveId(2);
                    }
                }
            }
            // Respawn delay derived from the bdat kind byte.
            u32 id3 = nearest->mItem.mFlags >> 22;
            const char* colsb = lbl_eu_80508424;
            u8 kindCh = (u8)getBdatStringColumnValue(::cf::CfBdat::spCurMineListFileData,
                                                     colsb + 0x6C, id3);
            f32 delay = 60.0f *
                        (30.0f *
                         ((f32)((f64)kindCh)));
            nearest->mItem.mTimer14 = delay;
        }
    }

    mgr->mTime = 60.0f;
    minePlayCollectSfx(mgr, drop.mKind07 & 0x3F, &nearest->mItem.mPosX);
    cf::CfSoundMan::playActorSound(0, 0x3C, 0, 0, 0.6f);

    // Register a one-shot sound timer in the first free slot.
    u16 sndId = 0x46 + (u16)(dropFlag != 0 ? 1 : 0);
    for (MineSoundTimer* p = mgr->mSnd; p != &mgr->mSnd[16]; ++p) {
        if (p->mId == 0) {
            p->mId = sndId;
            p->mTime = 25.0f;
            break;
        }
    }

    // Push a message into the ring buffer (evicting the oldest when full).
    char msgText[0x40];
    msgText[0] = 0;
    CItemImpl* im = CItem_initItemImplInstances((CItemData*)&drop);
    const char* nm = im->getName((CItemData*)&drop);
    u32 msgLen = strlen(nm);
    strcpy(msgText, nm);
    f32 msgTime = 22.0f;

    MineMsgRing* ring = &mgr->mMsgs;
    if (ring->mCount == 16) {
        u32 old = ring->mReadIdx;
        MineMsg* oldest = &ring->mBase[old];
        u32 oldLen = strlen(oldest->mText);
        char oldBuf[0x40];
        strcpy(oldBuf, oldest->mText);
        f32 oldTime = oldest->mTime;
        ring->mCount -= 1;
        ring->mReadIdx = (old + 1) % ring->mCapacity;
        (void)oldLen;
        (void)oldBuf;
        (void)oldTime;
    }
    u32 widx = (ring->mReadIdx + ring->mCount) % ring->mCapacity;
    MineMsg* slot = &ring->mBase[widx];
    slot->mLen = strlen(msgText);
    strcpy(slot->mText, msgText);
    slot->mTime = msgTime;
    ring->mCount += 1;

    u32 cid = cf::CfGameManager::getEventValue40(0x70);
    u32 cval = cid + 1;
    cf::CfGameManager::setEventManagerValue(0x70, cval);
    if (cval == 1) cf::CfGameManager::queueEventId(0x70);
    else if (cval == 0x32) cf::CfGameManager::queueEventId(0x71);
    else if (cval == 0x1F4) cf::CfGameManager::queueEventId(0x72);

    CItemImpl* im2 = CItem_initItemImplInstances((CItemData*)&drop);
    u32 rarity = im2->getRank((CItemData*)&drop);
    if ((rarity & 0xFFFF) >= 5) {
        cf::CfGameManager::queueEventId(0x76);
    }

    if (dropFlag != 0) {
        u32 sid = cf::CfGameManager::getEventValue40(0x73);
        u32 sval = sid + 1;
        cf::CfGameManager::setEventManagerValue(0x73, sval);
        if (sval == 1) cf::CfGameManager::queueEventId(0x73);
        else if (sval == 7) cf::CfGameManager::queueEventId(0x74);
        else if (sval == 0x4D) cf::CfGameManager::queueEventId(0x75);
    }

    gmGameFlags |= 0x80000000;
}

// ---------------------------------------------------------------------------
// mineLoadFromSave - rebuild point list from a 150-entry save record.
// Each 6-byte record: u16 id, u8 count, u8 hi(id)/stop-flag, u8 area, u8 sub.
// A record with byte 3 == 0 terminates the stream.  The rebuilt point's
// timer is (float)id - 160.0 and X/Y/Z are left uninitialized (retail does
// not touch them either).
// ---------------------------------------------------------------------------
void mineLoadFromSave(u8* rec) {
    CfMapMineManager::reset();

    // Scratch point template; position/timer fields are overwritten per
    // record below (timer) or left as garbage (position), matching retail.
    // Flag masks mirror the inlined reslist element ctor (mineNodeCtorClear)
    // plus one extra bits-10..12 clear.
    MinePoint tmp;
    tmp.mObj0 = 0;
    tmp.mObj4 = 0;
    tmp.mTimer14 = 0.0f;
    tmp.mId18 = 0;
    tmp.mPointId1C = 0;
    tmp.mCounter1A = 0;
    u32 fl0 = tmp.mFlags;
    fl0 &= 0x003FFFFF;
    fl0 &= 0xFFFF00FF;
    fl0 &= 0xFFFFE3FF;
    tmp.mFlags = fl0;

    for (int i = 0; i < 150; i++) {
        if (rec[3] == 0) break;
        u16 pid = *(u16*)(rec + 0);
        u8 area = rec[4];
        u8 sub = rec[5];
        u8 count = rec[2];
        u8 pidHi = rec[3];

        tmp.mTimer14 = (f32)((f64)(u32)pid);
        u32 fl = tmp.mFlags;
        fl = (fl & 0xFF00FFFF) | ((u32)count << 8);
        fl = (fl & 0xFFC00FFF) | ((u32)pidHi << 22);
        tmp.mFlags = fl;

        // Singleton is re-read from the global every iteration.
        CfMapMineManager* m = sMineManagerInstance;
        MineNode* head = m->mPoints.mStartNodePtr;
        tmp.mArea1E = area;
        tmp.mAreaSub1F = sub;

        // First free slot (mNext == NULL), appends at mCapacity.
        u32 cap = m->mPoints.mCapacity;
        u32 idx = 0;
        while ((int)idx < (int)cap) {
            if (m->mPoints.mList[idx].mNext == 0) break;
            idx++;
        }
        MineNode* node = &m->mPoints.mList[idx];
        MinePoint* dst = &node->mItem;
        if (dst != 0) {
            dst->mObj0 = tmp.mObj0;
            dst->mObj4 = tmp.mObj4;
            dst->mPosX = tmp.mPosX;
            dst->mPosY = tmp.mPosY;
            dst->mPosZ = tmp.mPosZ;
            dst->mTimer14 = tmp.mTimer14;
            dst->mId18 = tmp.mId18;
            dst->mCounter1A = tmp.mCounter1A;
            dst->mPointId1C = tmp.mPointId1C;
            dst->mArea1E = tmp.mArea1E;
            dst->mAreaSub1F = tmp.mAreaSub1F;
            dst->mFlags = tmp.mFlags;
        }
        // push_back onto the intrusive list.
        node->mNext = head;
        node->mPrev = head->mPrev;
        head->mPrev->mNext = node;
        head->mPrev = node;
        rec += 6;
    }
}
