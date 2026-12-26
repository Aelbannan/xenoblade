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

using namespace cf;

char* sGimmickLockIdColumns[2] = { "popID1", nullptr };

// Unregister the inner region (mInnerNode) from the collision manager.
inline void cf::CfGimmickLock::releaseInnerRegion() {
    if (testFlag(FLAG_INNER_ADDED)) {
        if (sColiManager != nullptr) {
            sColiManager->removeNode(&mInnerNode);
            mStateFlags &= ~(FLAG_INNER_ADDED | FLAG_CAMERA_INSIDE);
        }
    }
}

// Unregister the outer region (mOuterNode) and reset its radius scale.
inline void cf::CfGimmickLock::releaseOuterRegion() {
    if (testFlag(FLAG_OUTER_ADDED)) {
        if (sColiManager != nullptr) {
            sColiManager->removeNode(&mOuterNode);
        }
        mStateFlags &= ~FLAG_OUTER_ADDED;
        mOuterScale = 2.0f;
    }
}

// The player has left the area: removes the effect and the outer node.
inline void cf::CfGimmickLock::hideAreaEffect() {
    if (testFlag(FLAG_SHOWN)) {
        mStateFlags &= ~(FLAG_SHOWN | FLAG_CAMERA_INSIDE);
        releaseEffectObj();
        releaseOuterRegion();
    }
}

cf::CfGimmickLock::CfGimmickLock(int row) {
    mGimmickType = GIMMICK_LOCK;

    CBdat* bdat = CBdat::getInstance();
    BdatHeader* holder = cf::CfBdat::spCurFieldLockFileData;
    mRowId = row;

    LoadBdatAreaPos(&mPos.x, bdat, &holder);
    LoadBdatAreaExtents(&mCollider, bdat, &holder);
    LoadBdatAreaRotation(&mRot.x, bdat, &holder);

    BdatValue storyMin = getBdatStringColumnValue(holder, gGimmickBdatColumns[13], row);
    mStoryMin = storyMin.h;
    BdatValue storyMax = getBdatStringColumnValue(holder, gGimmickBdatColumns[14], row);
    mStoryMax = storyMax.h;
    BdatValue msgId = getBdatStringColumnValue(holder, gGimmickBdatColumns[12], row);
    mMsgId = msgId.h;

    for (int i = 0; i < 4; ++i) {
        char* nameBuf = sGimmickLockIdColumns[0];
        nameBuf[5] = (u8)(i + '1');
        BdatValue v = getBdatStringColumnValue(holder, nameBuf, row);
        mPopIds[i] = (u8)v.h;
    }

    BdatValue rockType = getBdatStringColumnValue(holder, "rockTYPE", row);
    mRectype = rockType.b;

    updateColliderMatrix();

    // Without story bounds the area is closed from the start.
    if (mCollider.kind != CfGimmickCollider::KIND_EVERYWHERE && mStoryMax == 0 && mStoryMin == 0) {
        closeArea();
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
    int closed = 1;
    if ((gGimmickPartyFlags & GIMMICK_PARTY_EVENT) != 0 && (gmGameFlags & GAME_FLAG_VOICE_EVENT) == 0) {
        closed = 0;
    } else if (mStoryMax != 0) {
        u32 progress = cf::CfGameManager::getStoryProgress();
        if (mStoryMin > progress || progress > mStoryMax) {
            closed = 0;
        } else {
            closed = 1;
        }
    }

    if (closed != 0) {
        // Is an enemy group alive?
        if ((mStateFlags & FLAG_HAS_GROUPS) != 0) {
            closed = 0;
            if ((mRectype & RECT_TWO_WAVES) != 0) {
                if ((mStateFlags & FLAG_WAVE1_SEEN) != 0) {
                    if (mPopIds[1] != 0) {
                        closed = 1;
                        if ((mStateFlags & FLAG_WAVE2_SEEN) != 0) {
                            if (CfGimmick::isEnemyGroupDead(mPopIds[1])) {
                                mStateFlags &= ~(FLAG_WAVE1_SEEN | FLAG_WAVE2_SEEN);
                                closed = 0;
                            }
                        } else if (!CfGimmick::isEnemyGroupDead(mPopIds[1])) {
                            mStateFlags |= FLAG_WAVE2_SEEN;
                        }
                    }
                } else if (mPopIds[0] != 0 && !CfGimmick::isEnemyGroupDead(mPopIds[0])) {
                    mStateFlags = (mStateFlags & ~FLAG_WAVE2_SEEN) | FLAG_WAVE1_SEEN;
                    closed = 1;
                }
            } else {
                for (int i = 0; i < 4; ++i) {
                    if (mPopIds[i] != 0 && !CfGimmick::isEnemyGroupDead(mPopIds[i])) {
                        closed = 1;
                        break;
                    }
                }
            }
        }

        if (closed != 0) {
            closeArea();
            if ((mRectype & RECT_ONCE_INSIDE) != 0) {
                int isInside = gGimmickCheckers[mCollider.kind](
                    &mCollider, &gGimmickPlayerPos, &mPos);
                if (isInside != 0) {
                    showArea();
                    if ((mStateFlags & FLAG_GROUPS_ALL) != 0) {
                        markEnemies(0);
                        mStateFlags &= ~FLAG_GROUPS_ALL;
                    }
                } else {
                    hideAreaEffect();
                    if ((mStateFlags & FLAG_HAS_GROUPS) != 0 &&
                        ((mStateFlags & FLAG_GROUP1_MARKED) == 0 || (mStateFlags & FLAG_GROUP2_MARKED) == 0 ||
                         (mStateFlags & FLAG_GROUP3_MARKED) == 0 || (mStateFlags & FLAG_GROUP4_MARKED) == 0)) {
                        markEnemies(1);
                    }
                }
            }

            // Post the message when the player runs into the border, at most once a second.
            if ((mRectype & RECT_KEEPS_IN) == 0 && mMsgId != 0) {
                cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
                if (player != nullptr) {
                    if ((mStateFlags & FLAG_MESSAGE) != 0) {
                        if (!CfGimmick::isMessageSystemBusy()) {
                            mStateFlags &= ~FLAG_MESSAGE;
                        }
                    } else if (mMsgTimer <= 0) {
                        mMsgTimer = 0;
                        player = cf::CfGameManager::getPlayer(0);
                        f32 radius = player->mColi.mBodySize.x;
                        ml::CVec3* pos = player->getPosVector();
                        if (mInnerNode.hitSphere(*pos, 0.01f + radius, 1, nullptr)) {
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
    hideAreaEffect();
    if ((mStateFlags & FLAG_GROUPS_ALL) != 0) {
        markEnemies(0);
        mStateFlags &= ~FLAG_GROUPS_ALL;
    }
}

void cf::CfGimmickLock::hideArea() {
    hideAreaEffect();
}

// Place a node at the area. The position of a box is its centre, that of a cylinder its bottom.
inline void cf::CfGimmickLock::placeRegion(CColiNode* node) {
    if (mCollider.kind == CfGimmickCollider::KIND_BOX || mCollider.kind == CfGimmickCollider::KIND_ROTATED_BOX) {
        ml::CVec3 vec(mPos.x,
                      0.5f * ((mPos.y + mCollider.extents[1]) + (mPos.y + mCollider.extents[2])),
                      mPos.z);
        node->setPosRot(&vec, &mRot);
    } else if (mCollider.kind == CfGimmickCollider::KIND_CYLINDER || mCollider.kind == CfGimmickCollider::KIND_TILTED_CYLINDER) {
        ml::CVec3 vec(mPos.x, mPos.y + mCollider.extents[2], mPos.z);
        node->setPos(&vec);
    }
}

// Gives the inner node the shape of the area.
void cf::CfGimmickLock::updateColliderMatrix() {
    mCollider.BuildColliderMtx(&mPos, &mRot);

    // Written as a branch: `(mRectype & RECT_KEEPS_IN) != 0` changes the code.
    int keepsIn = 0;
    if (mRectype & RECT_KEEPS_IN) {
        keepsIn = 1;
    }

    if (mCollider.kind == CfGimmickCollider::KIND_BOX || mCollider.kind == CfGimmickCollider::KIND_ROTATED_BOX) {
        ml::CVec3 vec(mCollider.extents[0], 0.5f * (mCollider.extents[1] - mCollider.extents[2]),
                      mCollider.extents[3]);
        mInnerNode.setBodyBox(&vec, keepsIn);
    } else if (mCollider.kind == CfGimmickCollider::KIND_CYLINDER || mCollider.kind == CfGimmickCollider::KIND_TILTED_CYLINDER) {
        mInnerNode.setBodyColumn(keepsIn, mCollider.extents[0], mCollider.extents[1] - mCollider.extents[2]);
    }

    placeRegion(&mInnerNode);

    mInnerNode.mLevel = 0x2710;
    if (mRectype & RECT_ONCE_INSIDE) {
        mInnerNode.mFilter = 6;
    } else {
        mInnerNode.mFilter = 1;
    }
}

// The area is closed: registers the inner region and, with rectype 1, runs the outer one.
void cf::CfGimmickLock::closeArea() {
    if ((mStateFlags & FLAG_INNER_ADDED) == 0) {
        if (sColiManager != nullptr) {
            sColiManager->addNode(&mInnerNode);
            mStateFlags |= FLAG_INNER_ADDED;
            placeRegion(&mInnerNode);
        }
    }

    if ((mRectype & RECT_ONCE_INSIDE) == 0) {
        return;
    }

    if ((mStateFlags & FLAG_CAMERA_INSIDE) != 0) {
        // The camera has been inside.
        mInnerNode.mFilter = 2;
        mInnerNode.mLevel = 0x2710;
    } else {
        mInnerNode.mFilter = 6;
        if ((mStateFlags & FLAG_SHOWN) != 0) {
            mInnerNode.mLevel = 0x2710;

            CView* view = gmCurrentView;
            CScnItemCamera* camera = gmScene->findViewCamera(view);
            if (gGimmickCheckers[mCollider.kind](&mCollider, &camera->mTransform.mPrevPos,
                                                     &mPos) != 0) {
                mStateFlags |= FLAG_CAMERA_INSIDE;
                if ((mStateFlags & FLAG_OUTER_ADDED) != 0) {
                    if (sColiManager != nullptr) {
                        sColiManager->removeNode(&mOuterNode);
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

                int keepsIn = 0;
                if (mRectype & RECT_KEEPS_IN) {
                    keepsIn = 1;
                }
                if (mCollider.kind == CfGimmickCollider::KIND_BOX || mCollider.kind == CfGimmickCollider::KIND_ROTATED_BOX) {
                    ml::CVec3 vec(mCollider.extents[0],
                                  0.5f * (mCollider.extents[1] - mCollider.extents[2]),
                                  mCollider.extents[3]);
                    nw4r::math::VEC3Scale(vec, vec, mOuterScale);
                    mOuterNode.setBodyBox(&vec, keepsIn);

                    ml::CVec3 pos(mPos.x,
                                  0.5f * ((mPos.y + mCollider.extents[1]) +
                                          (mPos.y + mCollider.extents[2])),
                                  mPos.z);
                    mOuterNode.setPosRot(&pos, &mRot);
                } else if (mCollider.kind == CfGimmickCollider::KIND_CYLINDER || mCollider.kind == CfGimmickCollider::KIND_TILTED_CYLINDER) {
                    mOuterNode.setBodyColumn(keepsIn, mCollider.extents[0] * mOuterScale,
                                     mOuterScale * (mCollider.extents[1] - mCollider.extents[2]));

                    ml::CVec3 pos(mPos.x, mPos.y + mCollider.extents[2], mPos.z);
                    mOuterNode.setPos(&pos);
                }

                mOuterNode.mLevel = 1;
                mOuterNode.mFilter = 2;
                if (!testFlag(FLAG_OUTER_ADDED)) {
                    mStateFlags |= FLAG_OUTER_ADDED;
                    if (sColiManager != nullptr) {
                        sColiManager->addNode(&mOuterNode);
                    }
                }
            }
        } else {
            mInnerNode.mLevel = 1;
        }
    }
}

// Shows the effect that marks the area (0x4d box, 0x4c cylinder) and keeps its size up to date.
void cf::CfGimmickLock::showArea() {
    if ((mStateFlags & FLAG_SHOWN) == 0) {
        if (mCollider.kind == CfGimmickCollider::KIND_BOX || mCollider.kind == CfGimmickCollider::KIND_ROTATED_BOX) {
            mEffectObj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(0x4d, 0));
        } else if (mCollider.kind == CfGimmickCollider::KIND_CYLINDER || mCollider.kind == CfGimmickCollider::KIND_TILTED_CYLINDER) {
            mEffectObj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(0x4c, 0));
        } else {
            return;
        }
        mStateFlags |= FLAG_SHOWN;
        // mEffectObj is read again for each call, a local changes the code.
        if (mEffectObj != nullptr) {
            mEffectObj->mListener = this;
            mEffectObj->setRotY(mRot.y);
            if (mCollider.kind == CfGimmickCollider::KIND_BOX || mCollider.kind == CfGimmickCollider::KIND_ROTATED_BOX) {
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
        cf::CfObjectEff* eff = mEffectObj;
        if (eff != nullptr) {
            if (mCollider.kind == CfGimmickCollider::KIND_BOX || mCollider.kind == CfGimmickCollider::KIND_ROTATED_BOX) {
                ml::CVec3 vec(
                    mCollider.extents[0] / 30.0f,
                    (0.5f * (mCollider.extents[1] - mCollider.extents[2])) / 30.0f,
                    mCollider.extents[3] / 30.0f);
                eff->setScale(&vec);
            } else {
                eff->setObjScale(mCollider.extents[0] / 30.0f);
            }
        }
    }
    CfGimmick::setLockActive();
}

// Sets (or clears) ACTOR_FLAG_OF_LOCK on the enemies of the groups in mPopIds; FLAG_GROUP1_MARKED << i tells which
// groups have been marked.
void cf::CfGimmickLock::markEnemies(int isLocked) {
    u32 groupId;
    u16 popId;
    u32 mask = FLAG_GROUP1_MARKED;

    // Groups that are not given count as marked.
    if (isLocked != 0) {
        for (int i = 0; i < 4; ++i) {
            if (mPopIds[i] == 0) {
                mStateFlags |= FLAG_GROUP1_MARKED << i;
            }
        }
    }

    reslist<cf::CfObject*>* list = getEneObjList();
    for (_reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext; node != list->mStartNodePtr; node = node->mNext) {
        cf::CfObjectActor* enemy = static_cast<cf::CfObjectActor*>(node->mItem);
        groupId = (u32)((s32)enemy->mGroupId >> 4);
        for (int i = 0; i < 4; ++i) {
            popId = mPopIds[i];
            if (popId != 0 && groupId == popId) {
                if (isLocked != 0) {
                    enemy->mActorFlags |= cf::CActorParam::ACTOR_FLAG_OF_LOCK;
                    mStateFlags |= mask << i;
                } else {
                    enemy->mActorFlags &= ~cf::CActorParam::ACTOR_FLAG_OF_LOCK;
                }
                break;
            }
        }
    }
}

// Whether `target` is inside the area while its effect is shown.
bool cf::CfGimmickLock::isInActiveArea(const ml::CVec3* target) {
    if (mStateFlags & FLAG_SHOWN) {
        return gGimmickCheckers[mCollider.kind](&mCollider, target, &mPos);
    }
    return false;
}
