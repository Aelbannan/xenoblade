// Auto-scaffolded catalog TU for kyoshin/cf/CfGimmickLock
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"
#include "monolib/coli/code_804B2FF0.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfGimmickLock.hpp"
#include "kyoshin/cf/CtrlMoveEne.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include <nw4r/math.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/CfGameManager.hpp"  // real static manager accessors
#include "kyoshin/cf/object/CfObjectMove.hpp"  // real battle-actor object type
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CtrlEnemy.hpp"

namespace cf {}
using namespace cf;

__attribute__((used)) const void* sGimmickLockIdColumns[2] = { "popID1", nullptr };

// Unregister the inner region (subA) from the collision manager.
inline void cf::CfGimmickLock::releaseInnerRegion() {
    if (testFlag(0x1)) {
        if (sEneColiProbe != 0) {
            sEneColiProbe->RemoveNode(&subA);
            field_74 &= ~0x801;
        }
    }
}

// Unregister the outer region (subB) and reset its radius scale.
inline void cf::CfGimmickLock::releaseOuterRegion() {
    if (testFlag(0x1000)) {
        if (sEneColiProbe != 0) {
            sEneColiProbe->RemoveNode(&subB);
        }
        field_74 &= ~0x1000;
        field_1F4 = 2.0f;
    }
}

// Drop the spawned lock effect object and the outer region.
inline void cf::CfGimmickLock::unbind() {
    if (testFlag(0x2)) {
        field_74 &= ~0x802;
        clearManagerBinding();
        releaseOuterRegion();
    }
}

// Constructor.  The CfGimmick base and both region nodes are constructed
// first, then the bdat row is loaded.
cf::CfGimmickLock::CfGimmickLock(int row) {
    field_82 = 2;

    void* bdat = Bdat_GetTable_AA34();
    BdatFileData* holder = cf::CfBdat::spCurFieldLockFileData;
    field_64 = row;

    LoadBdatAreaPos(&field_04.x, bdat, &holder);
    LoadBdatAreaExtents(&mCollider, bdat, &holder);
    LoadBdatAreaRotation(&field_10.x, bdat, &holder);

    // Bdat columns: min/max unlock bounds and the resource id (the cells are
    // string pointers; only the low 16 bits are used).
    // Byte offsets into the pointer table (cast through char* -- the label is
    // typed void*[], so bare +0x34 would scale by 4 -> lwz 0xD0).
    u8* colTab = (u8*)gGimmickBdatColumns;
    BdatValue vMin;
    vMin.w = getBdatStringColumnValue(holder, *(const char**)(colTab + 0x34), row);
    field_6C = vMin.h;
    BdatValue vMax;
    vMax.w = getBdatStringColumnValue(holder, *(const char**)(colTab + 0x38), row);
    field_6E = vMax.h;
    BdatValue vRes;
    vRes.w = getBdatStringColumnValue(holder, *(const char**)(colTab + 0x30), row);
    field_6A = vRes.h;

    // Four lock-id columns; the shared column-name buffer is patched in place
    // with the per-slot character (index + 0x31).
    for (int i = 0; i < 4; ++i) {
        u8* nameBuf = (u8*)sGimmickLockIdColumns[0];
        nameBuf[5] = (u8)(i + 0x31);
        u32 v = getBdatStringColumnValue(holder, (const char*)nameBuf, row);
        // Base+displacement store (offset last) so MWCC keeps the retail
        // scaled-offset induction instead of a strength-reduced pointer walk.
        *(u16*)((u8*)this + (u32)i * 2 + 0x84) = (u8)(*(u16*)&v);
    }

    BdatValue vCfg;
    vCfg.w = getBdatStringColumnValue(holder, "rockTYPE", row);
    field_66 = vCfg.b;

    CfGimmick_UpdateColliderMatrix();

    // Unbounded locks rebuild their geometry immediately.
    if (mCollider.kind != 0 && field_6E == 0 && field_6C == 0) {
        Refresh();
    }

    // Any populated lock id marks a key lock.
    if (lockId[0] != 0 || lockId[1] != 0 || lockId[2] != 0 || lockId[3] != 0) {
        field_66 |= 0x8000;
        field_74 |= 0x10;
    }

    field_74 |= 0x8;
    field_1F8 = 0x3c;
    field_1F4 = 2.0f;
}

// Destructor: detach the linked game-manager object and release both region
// nodes from the collision manager (flag-gated).
cf::CfGimmickLock::~CfGimmickLock() {
    clearManagerBinding();

    releaseInnerRegion();
    releaseOuterRegion();
}

// Per-frame lock update: eligibility gate, key-lock bookkeeping, geometry
// refresh, and the timed player probe that opens the lock.
void cf::CfGimmickLock::CfGimmick_Update() {
    int flag = 1;
    if ((gGimmickPartyFlags & 0x4) != 0 && (gmGameFlags & 0x10000000) == 0) {
        flag = 0;
    } else if (field_6E != 0) {
        u32 count = cf::CfGameManager::getQueuedFileEventCount();
        if (field_6C > count || count > field_6E) {
            flag = 0;
        } else {
            flag = 1;
        }
    }

    if (flag != 0) {
        // Key-lock presence bookkeeping: clear/set the per-lock bits
        // according to which key ids are still held by the party.
        if ((field_74 & 0x10) != 0) {
            flag = 0;
            if ((field_66 & 0x10) != 0) {
                if ((field_74 & 0x200) != 0) {
                    if (lockId[1] != 0) {
                        flag = 1;
                        if ((field_74 & 0x400) != 0) {
                            if (CfGimmick_CheckFightListPlayerAlive(lockId[1]) != 0) {
                                field_74 &= ~0x600;
                                flag = 0;
                            }
                        } else if (CfGimmick_CheckFightListPlayerAlive(lockId[1]) == 0) {
                            field_74 |= 0x400;
                        }
                    }
                } else if (lockId[0] != 0 && CfGimmick_CheckFightListPlayerAlive(lockId[0]) == 0) {
                    field_74 = (field_74 & ~0x400) | 0x200;
                    flag = 1;
                }
            } else {
                for (int i = 0; i < 4; ++i) {
                    if (lockId[i] != 0 && CfGimmick_CheckFightListPlayerAlive(lockId[i]) == 0) {
                        flag = 1;
                        break;
                    }
                }
            }
        }

        if (flag == 0) {
            goto cleanup;
        }

        Refresh();
        if ((field_66 & 1) != 0) {
            int hit = jumptable_eu_80535830[mCollider.kind](
                &mCollider, &gGimmickAnchorPoint, &field_04);
            if (hit != 0) {
                Activate();
                if ((field_74 & 0x1E0) != 0) {
                    MarkSlots(0);
                    field_74 &= ~0x1E0;
                }
            } else {
                unbind();
                if ((field_74 & 0x10) != 0 &&
                    ((field_74 & 0x20) == 0 || (field_74 & 0x40) == 0 ||
                     (field_74 & 0x80) == 0 || (field_74 & 0x100) == 0)) {
                    MarkSlots(1);
                }
            }
        }

        // Timed proximity probe: when the player stands inside the region long
        // enough, consume the key resource and open the lock.
        if ((field_66 & 0x4) == 0 && field_6A != 0) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
            if (player != 0) {
                if ((field_74 & 0x4) != 0) {
                    if (CfGimmick_IsMessageSystemBusy() == 0) {
                        field_74 &= ~0x4;
                    }
                } else if (field_1F8 <= 0) {
                    field_1F8 = 0;
                    player = cf::CfGameManager::getPlayer(0);
                    f32 f31 = player->mColi.mExtent.x;
                    ml::CVec3* target = player->CfObject_getPosVector();
                    if (subA.CheckMoveRadius(*target, 0.01f + f31, 1, 0) != 0) {
                        if ((field_74 & 0x8) == 0) {
                            CfGimmick_PostGimmickName(field_6A);
                            field_74 |= 0xc;
                            field_1F8 = 0x3c;
                        }
                    } else {
                        field_74 &= ~0x8;
                    }
                } else {
                    field_1F8 -= 1;
                }
            }
        }
        return;
    }

cleanup:
    // Deactivation path: release the registered regions.
    releaseInnerRegion();
    releaseOuterRegion();
    unbind();
    if ((field_74 & 0x1E0) != 0) {
        MarkSlots(0);
        field_74 &= ~0x1E0;
    }
}

// Deactivate the lock: clear the active/linked flags, detach the manager,
// release the outer region if it was registered, and reset the radius.
void gimmickLockClearBinding(cf::CfGimmickLock* lock) {
    lock->unbind();
}

// Place a region node at the lock area: box kinds (3/4) at the vertical
// centre with the area rotation, cylinder kinds (1/2) at the base height.
inline void cf::CfGimmickLock::placeRegion(CColiNode* node) {
    if (mCollider.kind - 3 <= 1) {
        ml::CVec3 vec(field_04.x,
                      0.5f * ((field_04.y + mCollider.extents[1]) + (field_04.y + mCollider.extents[2])),
                      field_04.z);
        node->SetPosRot(&vec, &field_10);
    } else if (mCollider.kind - 1 <= 1) {
        ml::CVec3 vec(field_04.x, field_04.y + mCollider.extents[2], field_04.z);
        node->SetPos(&vec);
    }
}

// (Re)build the lock geometry: recompute the placement matrix, then place the
// inner region according to the placement kind (1/2 = door, 3/4 = lift shape)
// and restart the unlock timer/state.
void cf::CfGimmickLock::CfGimmick_UpdateColliderMatrix() {
    mCollider.BuildColliderMtx(&field_04.x, &field_10);

    // Branchy bool so MWCC keeps the retail li/beq shape (not a bit extract).
    int flag = 0;
    if (field_66 & 0x4) {
        flag = 1;
    }

    if (mCollider.kind - 3 <= 1) {
        ml::CVec3 vec(mCollider.extents[0], 0.5f * (mCollider.extents[1] - mCollider.extents[2]),
                      mCollider.extents[3]);
        subA.SetMoveVecFlagged(&vec, flag);
    } else if (mCollider.kind - 1 <= 1) {
        subA.SetMoveVec2(flag, mCollider.extents[0], mCollider.extents[1] - mCollider.extents[2]);
    }

    placeRegion(&subA);

    subA.mLevel = 0x2710;
    if (field_66 & 1) {
        subA.mFilter = 6;
    } else {
        subA.mFilter = 1;
    }
}

// Rebuild the lock geometry: register the inner region and place it per the
// placement kind, then run the timed unlock state machine on the outer region.
void cf::CfGimmickLock::Refresh() {
    if ((field_74 & 1) == 0) {
        if (sEneColiProbe != 0) {
            sEneColiProbe->AppendNode(&subA);
        }
        field_74 |= 1;
        placeRegion(&subA);
    }

    if ((field_66 & 1) == 0) {
        return;
    }

    if ((field_74 & 0x800) != 0) {
        // Opened: the inner region stops blocking.
        subA.mFilter = 2;
        subA.mLevel = 0x2710;
    } else {
        subA.mFilter = 6;
        if ((field_74 & 2) != 0) {
            subA.mLevel = 0x2710;

            // Probe the lock area from the camera; on success mark it open
            // and release the outer region if it was registered.
            CScnItemCamera* camera = gmScene->findViewCamera(gmCurrentView);
            if (jumptable_eu_80535830[mCollider.kind](&mCollider, &camera->mTransform.mPrevPos,
                                                     &field_04) != 0) {
                field_74 |= 0x800;
                if ((field_74 & 0x1000) != 0) {
                    if (sEneColiProbe != 0) {
                        sEneColiProbe->RemoveNode(&subB);
                    }
                    field_74 &= ~0x1000;
                    field_1F4 = 2.0f;
                }
            } else {
                // Open countdown: shrink the radius, then place the outer region.
                field_1F4 = field_1F4 - 0.05f * gmScene->getFrameDelta();
                if (field_1F4 < 1.0f) {
                    field_1F4 = 1.0f;
                }

                int flag = 0;
                if (field_66 & 4) {
                    flag = 1;
                }
                if (mCollider.kind - 3 <= 1) {
                    ml::CVec3 vec(mCollider.extents[0],
                                  0.5f * (mCollider.extents[1] - mCollider.extents[2]),
                                  mCollider.extents[3]);
                    nw4r::math::VEC3Scale(vec, vec, field_1F4);
                    subB.SetMoveVecFlagged(&vec, flag);

                    ml::CVec3 pos(field_04.x,
                                  0.5f * ((field_04.y + mCollider.extents[1]) +
                                          (field_04.y + mCollider.extents[2])),
                                  field_04.z);
                    subB.SetPosRot(&pos, &field_10);
                } else if (mCollider.kind - 1 <= 1) {
                    subB.SetMoveVec2(flag, mCollider.extents[0] * field_1F4,
                                     field_1F4 * (mCollider.extents[1] - mCollider.extents[2]));

                    ml::CVec3 pos(field_04.x, field_04.y + mCollider.extents[2], field_04.z);
                    subB.SetPos(&pos);
                }

                subB.mLevel = 1;
                subB.mFilter = 2;
                if (!testFlag(0x1000)) {
                    field_74 |= 0x1000;
                    if (sEneColiProbe != 0) {
                        sEneColiProbe->AppendNode(&subB);
                    }
                }
            }
        } else {
            subA.mLevel = 1;
        }
    }
}

// Activate (or deactivate) the lock's linked game-manager object and its
// geometry.  The factory id depends on the placement kind.
void cf::CfGimmickLock::Activate() {
    if ((field_74 & 2) == 0) {
        if (mCollider.kind - 3 <= 1) {
            field_78 = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createBattleActor(0x4d, 0));
        } else if (mCollider.kind - 1 <= 1) {
            field_78 = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createBattleActor(0x4c, 0));
        } else {
            return;
        }
        field_74 |= 2;
        // field_78 is re-read around every opaque call so MWCC keeps the
        // retail reload sequence instead of caching the pointer.
        if (field_78 != 0) {
            field_78->mFieldB0 = this;
            field_78->CfObject_setMoveHeadAngle(field_10.y);
            if (mCollider.kind - 3 <= 1) {
                ml::CVec3 vec(
                    mCollider.extents[0] / 30.0f,
                    (0.5f * (mCollider.extents[1] - mCollider.extents[2])) / 30.0f,
                    mCollider.extents[3] / 30.0f);
                field_78->CfObject_setMoveTargetVec(&field_04);
                field_78->setChild34Sc_(&vec);
            } else {
                field_78->CfObject_setMoveTargetVec(&field_04);
                field_78->CfObject_setObjScale(mCollider.extents[0] / 30.0f);
            }
            // Touch the target of every fight-list entry.
            reslist<cf::CfObject*>* list = getReslistB48();
            for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                cf::CfObjectMove* entry = static_cast<cf::CfObjectMove*>(*it);
                void* target = entry->CfObject_getCurrentTarget();
                if (target != 0) {
                    static_cast<cf::CtrlEnemy*>(target)->mMove.markActiveSteady();
                }
            }
        }
    } else {
        cf::CfObjectEff* mgr = field_78;
        if (mgr != 0) {
            if (mCollider.kind - 3 <= 1) {
                ml::CVec3 vec(
                    mCollider.extents[0] / 30.0f,
                    (0.5f * (mCollider.extents[1] - mCollider.extents[2])) / 30.0f,
                    mCollider.extents[3] / 30.0f);
                mgr->setChild34Sc_(&vec);
            } else {
                mgr->CfObject_setObjScale(mCollider.extents[0] / 30.0f);
            }
        }
    }
    CfGimmick_SetGlobalFlag8008();
}

// Mark the lock's four lock-id slots: unused slots get their presence bit in
// the flags word, then every fight-list player whose id matches a slot is
// flagged "locked" (or unflagged when the lock is released).
void cf::CfGimmickLock::MarkSlots(int flag) {
    u32 id;
    reslist<cf::CfObject*>* list;
    cf::CfObjectActor* base;
    u16 slot;
    u32 mask = 0x20;

    // Tag every unused lock slot with its presence bit (retail unrolls this
    // constant-trip loop, keeping 0x20 << i as a shift).
    if (flag != 0) {
        for (int i = 0; i < 4; ++i) {
            if (lockId[i] == 0) {
                field_74 |= 0x20 << i;
            }
        }
    }

    list = getReslistB48();
    for (_reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext; node != list->mStartNodePtr; node = node->mNext) {
        base = static_cast<cf::CfObjectActor*>(node->mItem);
        id = (u32)((s32)base->mGroupId >> 4);
        for (int i = 0; i < 4; ++i) {
            slot = lockId[i];
            if (slot != 0 && id == slot) {
                if (flag != 0) {
                    base->unk3374 |= 0x800000;
                    field_74 |= mask << i;
                } else {
                    base->unk3374 &= ~0x800000;
                }
                break;
            }
        }
    }
}

// Active-lock probe: tail-call the placement checker for the lock's kind,
// passing the scale matrix, the caller's target and the position vector.
int gimmickLockDispatchState(cf::CfGimmickLock* lock, void* target) {
    if (lock->field_74 & 2) {
        return jumptable_eu_80535830[lock->mCollider.kind](&lock->mCollider, (const ml::CVec3*)target, &lock->field_04);
    }
    return 0;
}
