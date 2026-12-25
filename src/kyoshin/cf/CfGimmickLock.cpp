#include "kyoshin/harness_catalog.hpp"
#include "monolib/coli/code_804B2FF0.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfGimmickLock.hpp"
#include "kyoshin/cf/CtrlMoveEne.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include <nw4r/math.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // real static manager accessors
#include "kyoshin/cf/object/CfObjectMove.hpp"  // real battle-actor object type
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CtrlEnemy.hpp"

namespace cf {}
using namespace cf;

const void* sGimmickLockIdColumns[2] = { "popID1", nullptr };

// Unregister the inner region (subA) from the collision manager.
inline void cf::CfGimmickLock::releaseInnerRegion() {
    if (testFlag(0x1)) {
        if (sEneColiProbe != 0) {
            sEneColiProbe->RemoveNode(&subA);
            mStateFlags &= ~0x801;
        }
    }
}

// Unregister the outer region (subB) and reset its radius scale.
inline void cf::CfGimmickLock::releaseOuterRegion() {
    if (testFlag(0x1000)) {
        if (sEneColiProbe != 0) {
            sEneColiProbe->RemoveNode(&subB);
        }
        mStateFlags &= ~0x1000;
        mOuterScale = 2.0f;
    }
}

// Release the effect and the outer region.
inline void cf::CfGimmickLock::unbind() {
    if (testFlag(0x2)) {
        mStateFlags &= ~0x802;
        releaseEffectObj();
        releaseOuterRegion();
    }
}

// Constructor.  The CfGimmick base and both region nodes are constructed
// first, then the bdat row is loaded.
cf::CfGimmickLock::CfGimmickLock(int row) {
    mGimmickType = GIMMICK_LOCK;

    CBdat* bdat = CBdat::getInstance();
    BdatHeader* holder = cf::CfBdat::spCurFieldLockFileData;
    mRowId = row;

    LoadBdatAreaPos(&mPos.x, bdat, &holder);
    LoadBdatAreaExtents(&mCollider, bdat, &holder);
    LoadBdatAreaRotation(&mRot.x, bdat, &holder);

    // Bdat columns: min/max unlock bounds and the resource id (the cells are
    // string pointers; only the low 16 bits are used).
    BdatValue vMin = getBdatStringColumnValue(holder, gGimmickBdatColumns[13], row);
    mStoryMin = vMin.h;
    BdatValue vMax = getBdatStringColumnValue(holder, gGimmickBdatColumns[14], row);
    mStoryMax = vMax.h;
    BdatValue vRes = getBdatStringColumnValue(holder, gGimmickBdatColumns[12], row);
    mMsgId = vRes.h;

    // Four lock-id columns; the shared column-name buffer is patched in place
    // with the per-slot character (index + 0x31).
    for (int i = 0; i < 4; ++i) {
        u8* nameBuf = (u8*)sGimmickLockIdColumns[0];
        nameBuf[5] = (u8)(i + 0x31);
        BdatValue v = getBdatStringColumnValue(holder, (const char*)nameBuf, row);
        // Base+displacement store (offset last) so MWCC keeps the retail
        // scaled-offset induction instead of a strength-reduced pointer walk.
        *(u16*)((u8*)this + (u32)i * 2 + 0x84) = (u8)(v.h);
    }

    BdatValue vCfg = getBdatStringColumnValue(holder, "rockTYPE", row);
    mRectype = vCfg.b;

    CfGimmick_UpdateColliderMatrix();

    // Without story bounds the area is closed from the start.
    if (mCollider.kind != 0 && mStoryMax == 0 && mStoryMin == 0) {
        Refresh();
    }

    // Closed only while an enemy group is alive.
    if (mPopIds[0] != 0 || mPopIds[1] != 0 || mPopIds[2] != 0 || mPopIds[3] != 0) {
        mRectype |= 0x8000;
        mStateFlags |= 0x10;
    }

    mStateFlags |= 0x8;
    mMsgTimer = 0x3c;
    mOuterScale = 2.0f;
}

cf::CfGimmickLock::~CfGimmickLock() {
    releaseEffectObj();

    releaseInnerRegion();
    releaseOuterRegion();
}

void cf::CfGimmickLock::CfGimmick_Update() {
    int flag = 1;
    if ((gGimmickPartyFlags & 0x4) != 0 && (gmGameFlags & 0x10000000) == 0) {
        flag = 0;
    } else if (mStoryMax != 0) {
        u32 count = cf::CfGameManager::getStoryProgress();
        if (mStoryMin > count || count > mStoryMax) {
            flag = 0;
        } else {
            flag = 1;
        }
    }

    if (flag != 0) {
        // Is an enemy group alive?
        if ((mStateFlags & 0x10) != 0) {
            flag = 0;
            if ((mRectype & 0x10) != 0) {
                if ((mStateFlags & 0x200) != 0) {
                    if (mPopIds[1] != 0) {
                        flag = 1;
                        if ((mStateFlags & 0x400) != 0) {
                            if (CfGimmick_IsEneGroupDead(mPopIds[1]) != 0) {
                                mStateFlags &= ~0x600;
                                flag = 0;
                            }
                        } else if (CfGimmick_IsEneGroupDead(mPopIds[1]) == 0) {
                            mStateFlags |= 0x400;
                        }
                    }
                } else if (mPopIds[0] != 0 && CfGimmick_IsEneGroupDead(mPopIds[0]) == 0) {
                    mStateFlags = (mStateFlags & ~0x400) | 0x200;
                    flag = 1;
                }
            } else {
                for (int i = 0; i < 4; ++i) {
                    if (mPopIds[i] != 0 && CfGimmick_IsEneGroupDead(mPopIds[i]) == 0) {
                        flag = 1;
                        break;
                    }
                }
            }
        }

        if (flag != 0) {
            Refresh();
            if ((mRectype & 1) != 0) {
                int hit = gGimmickCheckers[mCollider.kind](
                    &mCollider, &gGimmickPlayerPos, &mPos);
                if (hit != 0) {
                    Activate();
                    if ((mStateFlags & 0x1E0) != 0) {
                        MarkSlots(0);
                        mStateFlags &= ~0x1E0;
                    }
                } else {
                    unbind();
                    if ((mStateFlags & 0x10) != 0 &&
                        ((mStateFlags & 0x20) == 0 || (mStateFlags & 0x40) == 0 ||
                         (mStateFlags & 0x80) == 0 || (mStateFlags & 0x100) == 0)) {
                        MarkSlots(1);
                    }
                }
            }

            // Post the message when the player runs into the border, at most once a second.
            if ((mRectype & 0x4) == 0 && mMsgId != 0) {
                cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
                if (player != 0) {
                    if ((mStateFlags & 0x4) != 0) {
                        if (CfGimmick_IsMessageSystemBusy() == 0) {
                            mStateFlags &= ~0x4;
                        }
                    } else if (mMsgTimer <= 0) {
                        mMsgTimer = 0;
                        player = cf::CfGameManager::getPlayer(0);
                        f32 radius = player->mColi.mExtent.x;
                        ml::CVec3* target = player->getPosVector();
                        if (subA.CheckMoveRadius(*target, 0.01f + radius, 1, 0) != 0) {
                            if ((mStateFlags & 0x8) == 0) {
                                CfGimmick_PostGimmickName(mMsgId);
                                mStateFlags |= 0xc;
                                mMsgTimer = 0x3c;
                            }
                        } else {
                            mStateFlags &= ~0x8;
                        }
                    } else {
                        mMsgTimer -= 1;
                    }
                }
            }
            return;
        }
    }

    // The area is open.
    releaseInnerRegion();
    releaseOuterRegion();
    unbind();
    if ((mStateFlags & 0x1E0) != 0) {
        MarkSlots(0);
        mStateFlags &= ~0x1E0;
    }
}

void cf::CfGimmickLock::clearBinding() {
    unbind();
}

// Place a region node at the lock area: box kinds (3/4) at the vertical
// centre with the area rotation, cylinder kinds (1/2) at the base height.
inline void cf::CfGimmickLock::placeRegion(CColiNode* node) {
    if (mCollider.kind - 3 <= 1) {
        ml::CVec3 vec(mPos.x,
                      0.5f * ((mPos.y + mCollider.extents[1]) + (mPos.y + mCollider.extents[2])),
                      mPos.z);
        node->SetPosRot(&vec, &mRot);
    } else if (mCollider.kind - 1 <= 1) {
        ml::CVec3 vec(mPos.x, mPos.y + mCollider.extents[2], mPos.z);
        node->SetPos(&vec);
    }
}

// (Re)build the lock geometry: recompute the placement matrix, then place the
// inner region according to the placement kind (1/2 = door, 3/4 = lift shape)
// and reset its filter.
void cf::CfGimmickLock::CfGimmick_UpdateColliderMatrix() {
    mCollider.BuildColliderMtx(&mPos.x, &mRot);

    // Branchy bool so MWCC keeps the retail li/beq shape (not a bit extract).
    int flag = 0;
    if (mRectype & 0x4) {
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
    if (mRectype & 1) {
        subA.mFilter = 6;
    } else {
        subA.mFilter = 1;
    }
}

// The area is closed: registers the inner region and, with rectype 1, runs the outer one.
void cf::CfGimmickLock::Refresh() {
    if ((mStateFlags & 1) == 0) {
        if (sEneColiProbe != 0) {
            sEneColiProbe->AppendNode(&subA);
            mStateFlags |= 1;
            placeRegion(&subA);
        }
    }

    if ((mRectype & 1) == 0) {
        return;
    }

    if ((mStateFlags & 0x800) != 0) {
        // The camera has been inside.
        subA.mFilter = 2;
        subA.mLevel = 0x2710;
    } else {
        subA.mFilter = 6;
        if ((mStateFlags & 2) != 0) {
            subA.mLevel = 0x2710;

            CView* view = gmCurrentView;
            CScnItemCamera* camera = gmScene->findViewCamera(view);
            if (gGimmickCheckers[mCollider.kind](&mCollider, &camera->mTransform.mPrevPos,
                                                     &mPos) != 0) {
                mStateFlags |= 0x800;
                if ((mStateFlags & 0x1000) != 0) {
                    if (sEneColiProbe != 0) {
                        sEneColiProbe->RemoveNode(&subB);
                    }
                    mStateFlags &= ~0x1000;
                    mOuterScale = 2.0f;
                }
            } else {
                // The outer region shrinks onto the area.
                mOuterScale = mOuterScale - 0.05f * gmScene->getFrameDelta();
                if (mOuterScale < 1.0f) {
                    mOuterScale = 1.0f;
                }

                int flag = 0;
                if (mRectype & 4) {
                    flag = 1;
                }
                if (mCollider.kind - 3 <= 1) {
                    ml::CVec3 vec(mCollider.extents[0],
                                  0.5f * (mCollider.extents[1] - mCollider.extents[2]),
                                  mCollider.extents[3]);
                    nw4r::math::VEC3Scale(vec, vec, mOuterScale);
                    subB.SetMoveVecFlagged(&vec, flag);

                    ml::CVec3 pos(mPos.x,
                                  0.5f * ((mPos.y + mCollider.extents[1]) +
                                          (mPos.y + mCollider.extents[2])),
                                  mPos.z);
                    subB.SetPosRot(&pos, &mRot);
                } else if (mCollider.kind - 1 <= 1) {
                    subB.SetMoveVec2(flag, mCollider.extents[0] * mOuterScale,
                                     mOuterScale * (mCollider.extents[1] - mCollider.extents[2]));

                    ml::CVec3 pos(mPos.x, mPos.y + mCollider.extents[2], mPos.z);
                    subB.SetPos(&pos);
                }

                subB.mLevel = 1;
                subB.mFilter = 2;
                if (!testFlag(0x1000)) {
                    mStateFlags |= 0x1000;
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

// Shows the effect that marks the area (0x4d box, 0x4c cylinder) and keeps its size up to date.
void cf::CfGimmickLock::Activate() {
    if ((mStateFlags & 2) == 0) {
        if (mCollider.kind - 3 <= 1) {
            mEffectObj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(0x4d, 0));
        } else if (mCollider.kind - 1 <= 1) {
            mEffectObj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(0x4c, 0));
        } else {
            return;
        }
        mStateFlags |= 2;
        // mEffectObj is re-read around every opaque call so MWCC keeps the
        // retail reload sequence instead of caching the pointer.
        if (mEffectObj != 0) {
            mEffectObj->mListener = this;
            mEffectObj->setRotY(mRot.y);
            if (mCollider.kind - 3 <= 1) {
                ml::CVec3 vec(
                    mCollider.extents[0] / 30.0f,
                    (0.5f * (mCollider.extents[1] - mCollider.extents[2])) / 30.0f,
                    mCollider.extents[3] / 30.0f);
                mEffectObj->setPos(&mPos);
                mEffectObj->setScale(&vec);
            } else {
                mEffectObj->setPos(&mPos);
                mEffectObj->setObjScale(mCollider.extents[0] / 30.0f);
            }
            reslist<cf::CfObject*>* list = getReslistB48();
            for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                cf::CfObjectMove* entry = static_cast<cf::CfObjectMove*>(*it);
                void* target = entry->getController();
                if (target != 0) {
                    static_cast<cf::CtrlEnemy*>(target)->mMove.markActiveSteady();
                }
            }
        }
    } else {
        cf::CfObjectEff* mgr = mEffectObj;
        if (mgr != 0) {
            if (mCollider.kind - 3 <= 1) {
                ml::CVec3 vec(
                    mCollider.extents[0] / 30.0f,
                    (0.5f * (mCollider.extents[1] - mCollider.extents[2])) / 30.0f,
                    mCollider.extents[3] / 30.0f);
                mgr->setScale(&vec);
            } else {
                mgr->setObjScale(mCollider.extents[0] / 30.0f);
            }
        }
    }
    CfGimmick_SetLockActive();
}

// Sets (or clears) actor flag 0x800000 on the enemies of the groups in mPopIds; state bits 0x20 << i tell which groups
// have been marked.
void cf::CfGimmickLock::MarkSlots(int flag) {
    u32 id;
    reslist<cf::CfObject*>* list;
    cf::CfObjectActor* base;
    u16 slot;
    u32 mask = 0x20;

    // Unused slots count as marked.
    if (flag != 0) {
        for (int i = 0; i < 4; ++i) {
            if (mPopIds[i] == 0) {
                mStateFlags |= 0x20 << i;
            }
        }
    }

    list = getReslistB48();
    for (_reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext; node != list->mStartNodePtr; node = node->mNext) {
        base = static_cast<cf::CfObjectActor*>(node->mItem);
        id = (u32)((s32)base->mGroupId >> 4);
        for (int i = 0; i < 4; ++i) {
            slot = mPopIds[i];
            if (slot != 0 && id == slot) {
                if (flag != 0) {
                    base->mActorFlags |= 0x800000;
                    mStateFlags |= mask << i;
                } else {
                    base->mActorFlags &= ~0x800000;
                }
                break;
            }
        }
    }
}

// Whether `target` is inside the area while its effect is shown.
int cf::CfGimmickLock::dispatchState(void* target) {
    if (mStateFlags & 2) {
        return gGimmickCheckers[mCollider.kind](&mCollider, (const ml::CVec3*)target, &mPos);
    }
    return 0;
}
