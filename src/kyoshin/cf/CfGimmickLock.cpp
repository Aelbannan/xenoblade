#include "kyoshin/harness_catalog.hpp"
#include "monolib/coli/ColiShape.hpp"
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

char* sGimmickLockIdColumns[2] = { "popID1", nullptr };

// Unregister the inner region (subA) from the collision manager.
inline void cf::CfGimmickLock::releaseInnerRegion() {
    if (testFlag(FLAG_INNER_ADDED)) {
        if (sColiManager != nullptr) {
            sColiManager->removeNode(&subA);
            mStateFlags &= ~(FLAG_INNER_ADDED | FLAG_CAMERA_INSIDE);
        }
    }
}

// Unregister the outer region (subB) and reset its radius scale.
inline void cf::CfGimmickLock::releaseOuterRegion() {
    if (testFlag(FLAG_OUTER_ADDED)) {
        if (sColiManager != nullptr) {
            sColiManager->removeNode(&subB);
        }
        mStateFlags &= ~FLAG_OUTER_ADDED;
        mOuterScale = 2.0f;
    }
}

// Release the effect and the outer region.
inline void cf::CfGimmickLock::unbind() {
    if (testFlag(FLAG_ACTIVE)) {
        mStateFlags &= ~(FLAG_ACTIVE | FLAG_CAMERA_INSIDE);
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
        char* nameBuf = sGimmickLockIdColumns[0];
        nameBuf[5] = (u8)(i + 0x31);
        BdatValue v = getBdatStringColumnValue(holder, nameBuf, row);
        mPopIds[i] = (u8)v.h;
    }

    BdatValue vCfg = getBdatStringColumnValue(holder, "rockTYPE", row);
    mRectype = vCfg.b;

    updateColliderMatrix();

    // Without story bounds the area is closed from the start.
    if (mCollider.kind != 0 && mStoryMax == 0 && mStoryMin == 0) {
        Refresh();
    }

    // Closed only while an enemy group is alive.
    if (mPopIds[0] != 0 || mPopIds[1] != 0 || mPopIds[2] != 0 || mPopIds[3] != 0) {
        mRectype |= RECT_SET;
        mStateFlags |= FLAG_HAS_GROUPS;
    }

    mStateFlags |= FLAG_TOUCHES_BORDER;
    mMsgTimer = 0x3c;
    mOuterScale = 2.0f;
}

cf::CfGimmickLock::~CfGimmickLock() {
    releaseEffectObj();

    releaseInnerRegion();
    releaseOuterRegion();
}

void cf::CfGimmickLock::update() {
    int flag = 1;
    if ((gGimmickPartyFlags & GIMMICK_PARTY_EVENT) != 0 && (gmGameFlags & GAME_FLAG_VOICE_EVENT) == 0) {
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
        if ((mStateFlags & FLAG_HAS_GROUPS) != 0) {
            flag = 0;
            if ((mRectype & RECT_TWO_WAVES) != 0) {
                if ((mStateFlags & FLAG_WAVE1_SEEN) != 0) {
                    if (mPopIds[1] != 0) {
                        flag = 1;
                        if ((mStateFlags & FLAG_WAVE2_SEEN) != 0) {
                            if (CfGimmick::isEnemyGroupDead(mPopIds[1]) != 0) {
                                mStateFlags &= ~(FLAG_WAVE1_SEEN | FLAG_WAVE2_SEEN);
                                flag = 0;
                            }
                        } else if (CfGimmick::isEnemyGroupDead(mPopIds[1]) == 0) {
                            mStateFlags |= FLAG_WAVE2_SEEN;
                        }
                    }
                } else if (mPopIds[0] != 0 && CfGimmick::isEnemyGroupDead(mPopIds[0]) == 0) {
                    mStateFlags = (mStateFlags & ~FLAG_WAVE2_SEEN) | FLAG_WAVE1_SEEN;
                    flag = 1;
                }
            } else {
                for (int i = 0; i < 4; ++i) {
                    if (mPopIds[i] != 0 && CfGimmick::isEnemyGroupDead(mPopIds[i]) == 0) {
                        flag = 1;
                        break;
                    }
                }
            }
        }

        if (flag != 0) {
            Refresh();
            if ((mRectype & RECT_ONCE_INSIDE) != 0) {
                int hit = gGimmickCheckers[mCollider.kind](
                    &mCollider, &gGimmickPlayerPos, &mPos);
                if (hit != 0) {
                    Activate();
                    if ((mStateFlags & FLAG_GROUPS_ALL) != 0) {
                        MarkSlots(0);
                        mStateFlags &= ~FLAG_GROUPS_ALL;
                    }
                } else {
                    unbind();
                    if ((mStateFlags & FLAG_HAS_GROUPS) != 0 &&
                        ((mStateFlags & FLAG_GROUP1_MARKED) == 0 || (mStateFlags & FLAG_GROUP2_MARKED) == 0 ||
                         (mStateFlags & FLAG_GROUP3_MARKED) == 0 || (mStateFlags & FLAG_GROUP4_MARKED) == 0)) {
                        MarkSlots(1);
                    }
                }
            }

            // Post the message when the player runs into the border, at most once a second.
            if ((mRectype & RECT_KEEPS_IN) == 0 && mMsgId != 0) {
                cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
                if (player != nullptr) {
                    if ((mStateFlags & FLAG_MESSAGE) != 0) {
                        if (CfGimmick::isMessageSystemBusy() == 0) {
                            mStateFlags &= ~FLAG_MESSAGE;
                        }
                    } else if (mMsgTimer <= 0) {
                        mMsgTimer = 0;
                        player = cf::CfGameManager::getPlayer(0);
                        f32 radius = player->mColi.mBodySize.x;
                        ml::CVec3* target = player->getPosVector();
                        if (subA.hitSphere(*target, 0.01f + radius, 1, nullptr) != 0) {
                            if ((mStateFlags & FLAG_TOUCHES_BORDER) == 0) {
                                CfGimmick::postName(mMsgId);
                                mStateFlags |= FLAG_MESSAGE | FLAG_TOUCHES_BORDER;
                                mMsgTimer = 0x3c;
                            }
                        } else {
                            mStateFlags &= ~FLAG_TOUCHES_BORDER;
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
    if ((mStateFlags & FLAG_GROUPS_ALL) != 0) {
        MarkSlots(0);
        mStateFlags &= ~FLAG_GROUPS_ALL;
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
        node->setPosRot(&vec, &mRot);
    } else if (mCollider.kind - 1 <= 1) {
        ml::CVec3 vec(mPos.x, mPos.y + mCollider.extents[2], mPos.z);
        node->setPos(&vec);
    }
}

// (Re)build the lock geometry: recompute the placement matrix, then place the
// inner region according to the placement kind (1/2 = door, 3/4 = lift shape)
// and reset its filter.
void cf::CfGimmickLock::updateColliderMatrix() {
    mCollider.BuildColliderMtx(&mPos, &mRot);

    // Written as a branch: `(mRectype & RECT_KEEPS_IN) != 0` changes the code.
    int flag = 0;
    if (mRectype & RECT_KEEPS_IN) {
        flag = 1;
    }

    if (mCollider.kind - 3 <= 1) {
        ml::CVec3 vec(mCollider.extents[0], 0.5f * (mCollider.extents[1] - mCollider.extents[2]),
                      mCollider.extents[3]);
        subA.setBodyBox(&vec, flag);
    } else if (mCollider.kind - 1 <= 1) {
        subA.setBodyColumn(flag, mCollider.extents[0], mCollider.extents[1] - mCollider.extents[2]);
    }

    placeRegion(&subA);

    subA.mLevel = 0x2710;
    if (mRectype & RECT_ONCE_INSIDE) {
        subA.mFilter = 6;
    } else {
        subA.mFilter = 1;
    }
}

// The area is closed: registers the inner region and, with rectype 1, runs the outer one.
void cf::CfGimmickLock::Refresh() {
    if ((mStateFlags & FLAG_INNER_ADDED) == 0) {
        if (sColiManager != nullptr) {
            sColiManager->addNode(&subA);
            mStateFlags |= FLAG_INNER_ADDED;
            placeRegion(&subA);
        }
    }

    if ((mRectype & RECT_ONCE_INSIDE) == 0) {
        return;
    }

    if ((mStateFlags & FLAG_CAMERA_INSIDE) != 0) {
        // The camera has been inside.
        subA.mFilter = 2;
        subA.mLevel = 0x2710;
    } else {
        subA.mFilter = 6;
        if ((mStateFlags & FLAG_ACTIVE) != 0) {
            subA.mLevel = 0x2710;

            CView* view = gmCurrentView;
            CScnItemCamera* camera = gmScene->findViewCamera(view);
            if (gGimmickCheckers[mCollider.kind](&mCollider, &camera->mTransform.mPrevPos,
                                                     &mPos) != 0) {
                mStateFlags |= FLAG_CAMERA_INSIDE;
                if ((mStateFlags & FLAG_OUTER_ADDED) != 0) {
                    if (sColiManager != nullptr) {
                        sColiManager->removeNode(&subB);
                    }
                    mStateFlags &= ~FLAG_OUTER_ADDED;
                    mOuterScale = 2.0f;
                }
            } else {
                // The outer region shrinks onto the area.
                mOuterScale = mOuterScale - 0.05f * gmScene->getFrameDelta();
                if (mOuterScale < 1.0f) {
                    mOuterScale = 1.0f;
                }

                int flag = 0;
                if (mRectype & RECT_KEEPS_IN) {
                    flag = 1;
                }
                if (mCollider.kind - 3 <= 1) {
                    ml::CVec3 vec(mCollider.extents[0],
                                  0.5f * (mCollider.extents[1] - mCollider.extents[2]),
                                  mCollider.extents[3]);
                    nw4r::math::VEC3Scale(vec, vec, mOuterScale);
                    subB.setBodyBox(&vec, flag);

                    ml::CVec3 pos(mPos.x,
                                  0.5f * ((mPos.y + mCollider.extents[1]) +
                                          (mPos.y + mCollider.extents[2])),
                                  mPos.z);
                    subB.setPosRot(&pos, &mRot);
                } else if (mCollider.kind - 1 <= 1) {
                    subB.setBodyColumn(flag, mCollider.extents[0] * mOuterScale,
                                     mOuterScale * (mCollider.extents[1] - mCollider.extents[2]));

                    ml::CVec3 pos(mPos.x, mPos.y + mCollider.extents[2], mPos.z);
                    subB.setPos(&pos);
                }

                subB.mLevel = 1;
                subB.mFilter = 2;
                if (!testFlag(FLAG_OUTER_ADDED)) {
                    mStateFlags |= FLAG_OUTER_ADDED;
                    if (sColiManager != nullptr) {
                        sColiManager->addNode(&subB);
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
    if ((mStateFlags & FLAG_ACTIVE) == 0) {
        if (mCollider.kind - 3 <= 1) {
            mEffectObj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(0x4d, 0));
        } else if (mCollider.kind - 1 <= 1) {
            mEffectObj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(0x4c, 0));
        } else {
            return;
        }
        mStateFlags |= FLAG_ACTIVE;
        // mEffectObj is read again for each call, a local changes the code.
        if (mEffectObj != nullptr) {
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
            reslist<cf::CfObject*>* list = getEneObjList();
            for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                cf::CfObjectMove* entry = static_cast<cf::CfObjectMove*>(*it);
                cf::CtrlEnemy* ctrl = static_cast<cf::CtrlEnemy*>(entry->getController());
                if (ctrl != nullptr) {
                    ctrl->mMove.requestLeaveBattle();
                }
            }
        }
    } else {
        cf::CfObjectEff* mgr = mEffectObj;
        if (mgr != nullptr) {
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
    CfGimmick::setLockActive();
}

// Sets (or clears) ACTOR_FLAG_OF_LOCK on the enemies of the groups in mPopIds; FLAG_GROUP1_MARKED << i tells which
// groups have been marked.
void cf::CfGimmickLock::MarkSlots(int flag) {
    u32 id;
    u16 slot;
    u32 mask = FLAG_GROUP1_MARKED;

    // Unused slots count as marked.
    if (flag != 0) {
        for (int i = 0; i < 4; ++i) {
            if (mPopIds[i] == 0) {
                mStateFlags |= FLAG_GROUP1_MARKED << i;
            }
        }
    }

    reslist<cf::CfObject*>* list = getEneObjList();
    for (_reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext; node != list->mStartNodePtr; node = node->mNext) {
        cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>(node->mItem);
        id = (u32)((s32)base->mGroupId >> 4);
        for (int i = 0; i < 4; ++i) {
            slot = mPopIds[i];
            if (slot != 0 && id == slot) {
                if (flag != 0) {
                    base->mActorFlags |= cf::CActorParam::ACTOR_FLAG_OF_LOCK;
                    mStateFlags |= mask << i;
                } else {
                    base->mActorFlags &= ~cf::CActorParam::ACTOR_FLAG_OF_LOCK;
                }
                break;
            }
        }
    }
}

// Whether `target` is inside the area while its effect is shown.
int cf::CfGimmickLock::isInActiveArea(const ml::CVec3* target) {
    if (mStateFlags & FLAG_ACTIVE) {
        return gGimmickCheckers[mCollider.kind](&mCollider, target, &mPos);
    }
    return 0;
}
