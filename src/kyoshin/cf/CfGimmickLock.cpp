// Auto-scaffolded catalog TU for kyoshin/cf/CfGimmickLock
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"
#include "monolib/coli/code_804B2FF0.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CfGimmickLock.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include <nw4r/math.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/CfGameManager.hpp"  // real static manager accessors
#include "kyoshin/cf/object/CfObjectMove.hpp"  // real battle-actor object type

namespace cf {}
using namespace cf;

__attribute__((used)) const void* sGimmickLockIdColumns[2] = { "popID1", nullptr };

// Constructor.  The CfGimmick base runs first (installing this class's
// vtable), then both region sub-objects are initialized and the bdat row is
// loaded.
cf::CfGimmickLock::CfGimmickLock(int row) {
    ColiNodeInit(&subA);
    ColiNodeInit(&subB);
    field_82 = 2;

    void* bdat = Bdat_GetTable_AA34();
    void* holder = cf::CfBdat::spCurFieldLockFileData;
    field_64 = row;

    CfGimmick_LoadBdatAreaPos(this, &field_04.x, bdat, &holder);
    CfGimmick_LoadBdatAreaExtents(this, &mCollider, bdat, &holder);
    CfGimmick_LoadBdatAreaRotation(this, &field_10.x, bdat, &holder);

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
        CfGimmickLock_Refresh(this);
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

// Destructor: detach the linked game-manager object, release both region
// sub-objects from the global registry (flag-gated), then destroy the
// region members; MWCC appends the CfGimmick base dtor and delete wrapper.
cf::CfGimmickLock::~CfGimmickLock() {
    CfGimmick_ClearManagerBinding(this);

    // Inner region (0x8C) was registered with the global manager.
    if (field_74 & 1) {
        if (sEneColiProbe != 0) {
            Coli_ListRemoveNode(sEneColiProbe, &subA);
            field_74 &= ~0x801;
        }
    }

    // Outer region (0x140) was registered; reset its radius timer.
    if (field_74 & 0x1000) {
        if (sEneColiProbe != 0) {
            Coli_ListRemoveNode(sEneColiProbe, &subB);
        }
        field_74 &= ~0x1000;
        field_1F4 = 2.0f;
    }

    __dt__804B095C(&subB, -1);
    __dt__804B095C(&subA, -1);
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
            if ((field_66 & 0x10) != 0) {
                if ((field_74 & 0x200) != 0) {
                    if (lockId[1] != 0) {
                        flag = 1;
                        if ((field_74 & 0x400) != 0) {
                            if (CfGimmick_CheckFightListPlayerAlive() == 0) {
                                field_74 &= ~0x600;
                                flag = 0;
                            }
                        } else if (CfGimmick_CheckFightListPlayerAlive() == 0) {
                            field_74 |= 0x400;
                        }
                    }
                } else if (lockId[0] != 0 && CfGimmick_CheckFightListPlayerAlive() == 0) {
                    field_74 = (field_74 & ~0x400) | 0x200;
                    flag = 1;
                }
            } else {
                flag = 0;
                for (int i = 0; i < 4; ++i) {
                    if (lockId[i] != 0 && CfGimmick_CheckFightListPlayerAlive() == 0) {
                        flag = 1;
                        break;
                    }
                }
            }
        }

        if (flag == 0) {
            goto cleanup;
        }

        CfGimmickLock_Refresh(this);
        if ((field_66 & 1) != 0) {
            int hit = jumptable_eu_80535830[mCollider.kind](
                &mCollider, &gGimmickAnchorPoint, &field_04);
            if (hit != 0) {
                CfGimmickLock_Activate(this);
                if ((field_74 & 0xF00) != 0) {
                    CfGimmickLock_MarkSlots(this, 0);
                    field_74 &= ~0x1E0;
                }
            } else {
                if ((field_74 & 2) != 0) {
                    field_74 &= ~0x803;
                    CfGimmick_ClearManagerBinding(this);
                    if ((field_74 & 0x1000) != 0) {
                        if (sEneColiProbe != 0) {
                            Coli_ListRemoveNode(sEneColiProbe, &subB);
                        }
                        field_74 &= ~0x1000;
                        field_1F4 = 2.0f;
                    }
                }
                if ((field_74 & 0x10) != 0 &&
                    ((field_74 & 0x20) == 0 || (field_74 & 0x40) == 0 ||
                     (field_74 & 0x80) == 0 || (field_74 & 0x100) == 0)) {
                    CfGimmickLock_MarkSlots(this, 1);
                }
            }
        }

        // Timed proximity probe: when the player stands inside the region long
        // enough, consume the key resource and open the lock.
        if ((field_66 & 0x4) == 0 && field_6A != 0) {
            cf::CfGimmickLockPlayer* player =
                (cf::CfGimmickLockPlayer*)cf::CfGameManager::getPlayer(0);
            if (player != 0) {
                if ((field_74 & 0x4) != 0) {
                    if (CfGimmick_IsMessageSystemBusy() == 0) {
                        field_74 &= ~0x4;
                    }
                } else if (field_1F8 <= 0) {
                    field_1F8 = 0;
                    player = (cf::CfGimmickLockPlayer*)cf::CfGameManager::getPlayer(0);
                    f32 f31 = player->field_63C;
                    CfGimmickLockGetTargetFn getTarget =
                        *(CfGimmickLockGetTargetFn*)(*(u32*)player + 0xac);
                    void* target = getTarget(player);
                    if (ColiCheckMoveRadius(&subA, target, 1, 0, 0.01f + f31) != 0) {
                        if ((field_74 & 0x8) == 0) {
                            CfGimmick_PostGimmickName(field_6A);
                            field_1F8 = 0x3c;
                            field_74 |= 0xc;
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
    if ((field_74 & 1) != 0) {
        if (sEneColiProbe != 0) {
            Coli_ListRemoveNode(sEneColiProbe, &subA);
        }
        field_74 &= ~0x802;
    }
    if ((field_74 & 0x1000) != 0) {
        if (sEneColiProbe != 0) {
            Coli_ListRemoveNode(sEneColiProbe, &subB);
        }
        field_74 &= ~0x1000;
        field_1F4 = 2.0f;
    }
    if ((field_74 & 2) != 0) {
        field_74 &= ~0x803;
        CfGimmick_ClearManagerBinding(this);
        if ((field_74 & 0x1000) != 0) {
            if (sEneColiProbe != 0) {
                Coli_ListRemoveNode(sEneColiProbe, &subB);
            }
            field_74 &= ~0x1000;
            field_1F4 = 2.0f;
        }
    }
    if ((field_74 & 0xF00) != 0) {
        CfGimmickLock_MarkSlots(this, 0);
        field_74 &= ~0x1E0;
    }
}

// Deactivate the lock: clear the active/linked flags, detach the manager,
// release the outer region if it was registered, and reset the radius.
void gimmickLockClearBinding(cf::CfGimmickLock* self) {
    if (self->field_74 & 2) {
        // volatile re-read forces the retail lwz (MWCC would otherwise CSE
        // the two adjacent flag reads into one register).
        *(volatile u32*)&self->field_74 &= ~0x802;
        CfGimmick_ClearManagerBinding(self);
        if (self->field_74 & 0x1000) {
            if (sEneColiProbe != 0) {
                Coli_ListRemoveNode(sEneColiProbe, &self->subB);
            }
            self->field_74 &= ~0x1000;
            self->field_1F4 = 2.0f;
        }
    }
}

// (Re)build the lock geometry: recompute the placement matrix, then place the
// inner region according to the placement kind (1/2 = door, 3/4 = lift shape)
// and restart the unlock timer/state.
void cf::CfGimmickLock::CfGimmick_UpdateColliderMatrix() {
    CfGimmick_BuildColliderMtx(&mCollider, &field_04.x, &field_10);

    // Branchy bool so MWCC keeps the retail li/beq shape (not a bit extract).
    int flag = 0;
    if (field_66 & 0x4) {
        flag = 1;
    }

    if (mCollider.kind - 3 <= 1) {
        f32 vec[3];
        vec[1] = (mCollider.extents[1] - mCollider.extents[2]) * 0.5f;
        vec[0] = mCollider.extents[0];
        vec[2] = mCollider.extents[3];
        ColiSetMoveVecFlagged(&subA, vec);
    } else if (mCollider.kind - 1 <= 1) {
        ColiSetMoveVec2(&subA, flag, mCollider.extents[0], mCollider.extents[1] - mCollider.extents[2]);
    }

    if (mCollider.kind - 3 <= 1) {
        f32 vec[3];
        vec[1] = ((field_04.y + mCollider.extents[1]) + (field_04.y + mCollider.extents[2])) * 0.5f;
        vec[0] = field_04.x;
        vec[2] = field_04.z;
        ColiSetAxisBlockRotInverse(&subA, vec, &field_10);
    } else if (mCollider.kind - 1 <= 1) {
        f32 vec[3];
        vec[0] = field_04.x;
        vec[1] = field_04.y + mCollider.extents[2];
        vec[2] = field_04.z;
        ColiSetAxisBlockInverse(&subA, vec);
    }

    subA.timer = 0x2710;
    // Branchy select matching the retail li/beq/li + word store.
    u32 initState = 1;
    if (field_66 & 1) {
        initState = 6;
    }
    subA.state = initState;
}

// Rebuild the lock geometry: register the inner region and place it per the
// placement kind, then run the timed unlock state machine on the outer region.
void CfGimmickLock_Refresh(cf::CfGimmickLock* self) {
    if ((self->field_74 & 1) == 0) {
        if (sEneColiProbe != 0) {
            ColiListAppend(sEneColiProbe, &self->subA);
        }
        self->field_74 |= 1;
        if (self->mCollider.kind - 3 <= 1) {
            f32 t = (self->field_04.y + self->mCollider.extents[1]) + (self->field_04.y + self->mCollider.extents[2]);
            f32 vec[3];
            vec[0] = self->field_04.x;
            vec[2] = self->field_04.z;
            vec[1] = t * 0.5f;
            ColiSetAxisBlockRotInverse(&self->subA, vec, &self->field_10);
        } else if (self->mCollider.kind - 1 <= 1) {
            f32 vec[3];
            vec[0] = self->field_04.x;
            vec[1] = self->field_04.y + self->mCollider.extents[2];
            vec[2] = self->field_04.z;
            ColiSetAxisBlockInverse(&self->subA, vec);
        }
    }

    if ((self->field_66 & 1) == 0) {
        return;
    }

    if ((self->field_74 & 0x800) != 0) {
        // Closed state: pause the inner timer.
        self->subA.state = 2;
        self->subA.timer = 0x2710;
        return;
    }

    self->subA.state = 6;
    if ((self->field_74 & 2) == 0) {
        self->subA.timer = 1;
        return;
    }
    self->subA.timer = 0x2710;

    // Probe the lock area; on success mark it open and release the outer
    // region if it was registered.
    void* scene = Scn_HasCamItem(gmScene, gmCurrentView);
    int hit = jumptable_eu_80535830[self->mCollider.kind](
        &self->mCollider, (const ml::CVec3*)((u8*)scene + 0x10c), &self->field_04);
    if (hit != 0) {
        self->field_74 |= 0x800;
        if ((self->field_74 & 0x1000) != 0) {
            if (sEneColiProbe != 0) {
                Coli_ListRemoveNode(sEneColiProbe, &self->subB);
            }
            self->field_74 &= ~0x1000;
            self->field_1F4 = 2.0f;
        }
        return;
    }

    // Open countdown: shrink the radius, then place the outer region.
    f32 f = self->field_1F4 - 0.05f * Scn_GetFrameDelta(gmScene);
    self->field_1F4 = f;
    if (f < 1.0f) {
        self->field_1F4 = 1.0f;
    }

    int flag = (self->field_66 & 4) != 0 ? 1 : 0;
    if (self->mCollider.kind - 3 <= 1) {
        f32 vec[3];
        vec[0] = self->mCollider.extents[0];
        vec[1] = (self->mCollider.extents[1] - self->mCollider.extents[2]) * 0.5f;
        vec[2] = self->mCollider.extents[3];
        VEC3Scale((nw4r::math::VEC3*)vec, (const nw4r::math::VEC3*)vec, self->field_1F4);
        ColiSetMoveVecFlagged(&self->subB, vec);

        f32 vec2[3];
        vec2[0] = self->field_04.x;
        vec2[1] = ((self->field_04.y + self->mCollider.extents[1]) + (self->field_04.y + self->mCollider.extents[2])) * 0.5f;
        vec2[2] = self->field_04.z;
        ColiSetAxisBlockRotInverse(&self->subB, vec2, &self->field_10);
    } else if (self->mCollider.kind - 1 <= 1) {
        ColiSetMoveVec2(&self->subB, flag, self->mCollider.extents[0] * self->field_1F4,
                      self->field_1F4 * (self->mCollider.extents[1] - self->mCollider.extents[2]));

        f32 vec[3];
        vec[0] = self->field_04.x;
        vec[1] = self->field_04.y + self->mCollider.extents[2];
        vec[2] = self->field_04.z;
        ColiSetAxisBlockInverse(&self->subB, vec);
    }

    self->subB.timer = 1;
    self->subB.state = 2;
    if ((self->field_74 & 0x1000) == 0) {
        self->field_74 |= 0x1000;
        if (sEneColiProbe != 0) {
            ColiListAppend(sEneColiProbe, &self->subB);
        }
    }
}

// Activate (or deactivate) the lock's linked game-manager object and its
// geometry.  The factory id depends on the placement kind.
void CfGimmickLock_Activate(cf::CfGimmickLock* self) {
    if ((self->field_74 & 2) == 0) {
        if (self->mCollider.kind - 3 <= 1) {
            self->field_78 = (cf::CfGameManager*)(cf::CfGameManager::createBattleActor(0x4d, 0));
        } else if (self->mCollider.kind - 1 <= 1) {
            self->field_78 = (cf::CfGameManager*)(cf::CfGameManager::createBattleActor(0x4c, 0));
        } else {
            return;
        }
        self->field_74 |= 2;
        // field_78 is re-read around every opaque call so MWCC keeps the
        // retail reload sequence instead of caching the pointer.
        if (self->actor() != 0) {
            self->actor()->mSubObjB0 = self;
            self->actor()->CfObject_setMoveHeadAngle(self->field_10.y);
            if (self->mCollider.kind - 3 <= 1) {
                f32 diff = self->mCollider.extents[1] - self->mCollider.extents[2];
                ml::CVec3 vec;
                vec.z = self->mCollider.extents[3] / 30.0f;
                vec.y = diff * 0.5f / 30.0f;
                vec.x = self->mCollider.extents[0] / 30.0f;
                self->actor()->CfObject_setMoveTargetVec(&vec);
                setChild34Sc_(self->actor(), &vec);
            } else {
                self->actor()->CfObject_setMoveTargetVec(&self->field_04);
                self->actor()->CfObject_setObjScale(self->mCollider.extents[0] / 30.0f);
            }
            // Touch the target of every fight-list entry.
            CfGimmickList* list = getReslistB48();
            CfGimmickListNode* node = list->head->next;
            while (node != list->head) {
                cf::CfObjectMove* entry = static_cast<cf::CfObjectMove*>(node->object);
                void* target = entry->CfObject_getCurrentTarget();
                if (target != 0) {
                    CtrlMoveEne_MarkActiveSteady((u8*)target + 0x84);
                }
                node = node->next;
            }
        }
    } else {
        cf::CfObjectMove* mgr = self->actor();
        if (mgr != 0) {
            if (self->mCollider.kind - 3 <= 1) {
                f32 diff = self->mCollider.extents[1] - self->mCollider.extents[2];
                f32 vec[3];
                vec[2] = self->mCollider.extents[3] / 30.0f;
                vec[1] = diff * 0.5f / 30.0f;
                vec[0] = self->mCollider.extents[0] / 30.0f;
                setChild34Sc_(mgr, vec);
            } else if (self->mCollider.kind - 1 <= 1) {
                mgr->CfObject_setObjScale(self->mCollider.extents[0] / 30.0f);
            } else {
                // Out-of-range placement: skip the tail update entirely.
                return;
            }
        }
    }
    CfGimmick_SetGlobalFlag8008();
}

// Mark the lock's four lock-id slots: unused slots get their presence bit in
// the flags word, then every fight-list player whose id matches a slot is
// flagged "locked" (or unflagged when the lock is released).
void CfGimmickLock_MarkSlots(cf::CfGimmickLock* self, int flag) {
    CfGimmickList* list;
    CfGimmickLockPlayer* base;
    u32 id;
    u32 mask = 0x20;
    CfGimmickListNode* node;

    // Tag every unused lock slot with its presence bit (retail unrolls this
    // constant-trip loop, keeping 0x20 << i as a shift).
    if (flag != 0) {
        for (int i = 0; i < 4; ++i) {
            if (self->lockId[i] == 0) {
                self->field_74 |= 0x20 << i;
            }
        }
    }

    list = getReslistB48();
    node = list->head->next;
    while (node != list->head) {
        base = (CfGimmickLockPlayer*)node->object;
        if (node->object != 0) {
            base = (CfGimmickLockPlayer*)((char*)node->object - 0x3E9C);
        }
        id = (u32)((s32)base->id456C >> 4);
        for (int i = 0; i < 4; ++i) {
            if (self->lockId[i] != 0 && id == self->lockId[i]) {
                if (flag != 0) {
                    base->flags3374 |= 0x800000;
                    self->field_74 |= mask << i;
                } else {
                    base->flags3374 &= ~0x800000;
                }
                break;
            }
        }
        node = node->next;
    }
}

// Active-lock probe: tail-call the placement checker for the lock's kind,
// passing the scale matrix, the caller's target and the position vector.
int gimmickLockDispatchState(cf::CfGimmickLock* self, void* target) {
    if (self->field_74 & 2) {
        return jumptable_eu_80535830[self->mCollider.kind](&self->mCollider, (const ml::CVec3*)target, &self->field_04);
    }
    return 0;
}
