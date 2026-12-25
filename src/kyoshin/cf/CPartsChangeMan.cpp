#include "kyoshin/cf/CfAward.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "monolib/math/Random.hpp"
#include <nw4r/math/math_triangular.h>
#include <nw4r/db/db_assert.h>
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfWeather.hpp"

#include "kyoshin/cf/CPartsChange.hpp"
#include "kyoshin/cf/CfSpawnPose.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectTbox.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "monolib/util/reslist.hpp"
#include "kyoshin/util/fixvector.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/CPathUtil.hpp"
#include <string.h>
#include <algorithm>
#include "kyoshin/code_801F3BE0.hpp"
#include "monolib/math/FloatUtils.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/CfCam.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/code_800AA008.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "monolib/scn/code_804BD8E8.hpp"
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }

using cf::CfSpawnPose;
using cf::CfPartyInfo;
using cf::CfPartyInfoSortKey;

#include "kyoshin/cf/CfGameManagerData.hpp"

extern unsigned char sPartsChangeDropActive;
extern s16 sPartsChangeForcedBox;
extern s16 sPartsChangeLoadState;

void fireLvUpMode2(u32 actorId);

u32 CfRes_getAllocHandle();
void CPartsChange_UnlinkParty(reslist<CfPartyInfo*>* list, CfPartyInfo* const* key);

// The enemies of the point come back after the respawn time of the map, in minutes.
void CPartsChange_StartRespawnTimer(CfPopPoint* point) {
    point->mFlags &= (u16)~CfPopPoint::FLAG_SPAWNED;
    BdatValue val = getBdatStringColumnValue(cf::CfBdat::spFldMapListFileData, "e_repoptime",
                                       gCurFldMapRow);
    u8 minutes = val.b;
    if (minutes == 0) minutes = 1;
    f32 frames = 60.0f * (30.0f * (f32)minutes);
    point->mRespawnTimer = frames;
    point->mRefillTimer = 1800.0f;
    memset(point->mSpawned, 0, sizeof(point->mSpawned));
}

cf::CPartsChangeMan::CPartsChangeMan() {
    mDispRange = 1.0f;
    mScanRange = 1.0f;
    mNextSerial = 1;
    mStartDelay = 0xF;
    mIsScanRequested = 1;
    spPartsChangeManMap = this;
    spPartsChangeMan = this;
    sPartsChangeDropActive = 0;
    sPartsChangeLoadState = 0;
    memset(mParties, 0, sizeof(mParties));
    mPartyList.reserve(CfRes_getAllocHandle(), 16);
}

cf::CPartsChangeMan::~CPartsChangeMan() {
    spPartsChangeManMap = 0;
    spPartsChangeMan = 0;
    mPartyList.destroy();
}

cf::CPartsChangeMan* CPartsChange_GetManager() { return spPartsChangeMan; }

inline void cf::CPartsChangeMan::resetPoint(u32 row) {
    CfPopPoint* point = findPoint(row);
    if (point != 0) {
        point->reset();
    }
}

void CPartsChange_ResetPoint(u32 row) {
    cf::CPartsChangeMan* mgr = spPartsChangeMan;
    if (mgr == 0) return;
    mgr->resetPoint(row);
}

static inline cf::CfObjectActor* PcActorOf(u32 id) {
    return static_cast<cf::CfObjectActor*>(static_cast<cf::CfObjectMove*>(findObjectById((int)id)));
}

inline CfPopPoint* cf::CPartsChangeMan::findPointOfRow(u16 row) {
    if (row != 0) {
        for (u32 i = 0; i < mPoints.size(); i++) {
            if (row == mPoints[i].mRow) {
                return &mPoints[i];
            }
        }
    }
    return 0;
}

void CPartsChange_ResetPointOf(cf::CfObjectEne* ene) {
    cf::CPartsChangeMan* mgr = spPartsChangeMan;
    if (mgr == 0) return;
    if ((ene->mKindFlags & cf::CfObject::KIND_ENE) == 0) return;
    if (ene->mPopSerial == 0) return;
    int row = ene->mGroupId >> 4;
    ene->fillHpAndValue08(1);
    CfPopPoint* point = mgr->findPointOfRow(row);
    if (point == 0) return;
    point->reset();
}

cf::CPartsChangeMan* CPartsChange_GetManagerForMap() { return spPartsChangeManMap; }

void cf::CPartsChangeMan::release() { removeAll(); }

void cf::CPartsChangeMan::removeAll() {
    fixvector<cf::CfObjectMove*, 96> found;
    for (reslist<cf::CfPartyInfo*>::iterator it = mPartyList.begin(); it != mPartyList.end(); ++it) {
        cf::CfPartyInfo* party = *it;
        if ((party->mFlags & CfPartyInfo::FLAG_USED) != 0) {
            for (int i = 0; i < cf::CfPartyInfo::MEMBER_COUNT; i++) {
                cf::CfObjectActor* actor = PcActorOf(party->mMembers[i].mObjectId);
                if (actor != 0 && isLiveObject(actor) != 0) {
                    found.push_back(actor);
                }
            }
        }
    }
    for (cf::CfObjectMove** obj = found.begin(); obj != found.end(); obj++) {
        gmRemoveObject(*obj);
    }
    mPoints.clear();
    mNear.clear();
    mPartyList.clear();
    memset(mParties, 0, sizeof(mParties));
    mNearCursor = 0;
    mNextSerial = 1;
    mTimeOfDay = 5;
    sPartsChangeLoadState = 0;
}

void cf::CPartsChangeMan::addPoint(u32 row) {
    CBdat::getInstance();
    if (row == 0) return;
    CfPopPoint* point = mPoints.begin();
    CfPopPoint* end = mPoints.end();
    while (point != end) {
        if (row == point->mRow) return;
        point++;
    }
    CfPopPoint newPoint;
    newPoint.init(row, CfPopPoint::FLAG_IN_RANGE);
    mPoints.push_back(newPoint);
}

cf::CfPartyInfo* cf::CPartsChangeMan::findParty(u32 serial) {
    CfPartyInfo* result = 0;
    if (serial != 0) {
        for (u32 i = 0; i < 16; i++) {
            if (serial == mParties[i].getSerial()) {
                result = &mParties[i];
                break;
            }
        }
    }
    return result;
}

cf::CfPartyInfo* cf::CPartsChangeMan::createParty(u16 row) {
    cf::CfPartyInfo* party = 0;
    for (int i = 0; i < 16; i++) {
        if ((mParties[i].mFlags & CfPartyInfo::FLAG_USED) == 0) {
            party = &mParties[i];
            mParties[i].clear();
            mParties[i].mSerial = mNextSerial;
            mParties[i].mFlags |= CfPartyInfo::FLAG_USED;
            mParties[i].mPointRow = row;
            mNextSerial++;
            if (mNextSerial == 0) {
                mNextSerial++;
            }
            mPartyList.push_back(party);
            break;
        }
    }
    return party;
}

void cf::CfPartyInfo::clear() {
    memset(mMembers, 0, sizeof(mMembers));
    mMemberCount = 0;
    mFlags = 0;
    field_90 = 0.0f;
    mSerial = 0;
    mLeaderRow = 0;
    mDropRow = 0;
}

u16 cf::CfPartyInfo::getPointRow() { return mPointRow; }

cf::CfObjectActor* cf::CPartsChangeMan::findPartyLeader(CfObjectEne* obj) {
    _reslist_node<CfPartyInfo*>* sentinel;
    CfPartyInfo* party;
    _reslist_node<CfPartyInfo*>* node;
    cf::CfObjectActor* result = 0;
    u32 serial = obj->mPopSerial;
    if (serial != 0) {
        sentinel = mPartyList.mStartNodePtr;
        node = sentinel->mNext;
        while (node != sentinel) {
            party = node->mItem;
            if (serial == party->mSerial) {
                result = PcActorOf(party->mMembers[0].mObjectId);
                break;
            }
            node = node->mNext;
        }
    }
    return result;
}

// One point for every row of the map's "pop" sheet that has enemies. The files of the named kinds from 4 on are counted, each
// file once per point.
void cf::CPartsChangeMan::loadPoints() {
    // The '?' is replaced with the group number.
    static char* sIdCol = "ene?ID";
    static char* sNumCol = "ene?num";
    CBdat::getInstance();
    BdatHeader* bdat = CfGameManager::getPopSheet();
    BdatHeader* eneList = CfBdat::spBtlEneListFileData;
    BdatHeader* curEneList = CfBdat::spCurBtlEneListFileData;
    removeAll();
    if (bdat == 0) {
        return;
    }
    u32 rowBase = Bdat_GetRowBase_B41C(bdat);
    int rowCount = Bdat_GetMaxRow_B1EC(bdat);
    fixvector<u32, 9> files;
    for (int i = 0; i < rowCount; i++) {
        u32 row = i + rowBase;
        ml::CVec3 pos;
        pos.x = getBdatStringColumnValue(bdat, "posX", row).s;
        pos.y = getBdatStringColumnValue(bdat, "posY", row).s;
        pos.z = getBdatStringColumnValue(bdat, "posZ", row).s;
        f32 radius = getBdatStringColumnValue(bdat, "Radius", row).h;
        u32 popType = getBdatStringColumnValue(bdat, "pop_type", row).b;
        u32 eneType = getBdatStringColumnValue(bdat, "ene_type", row).b;
        getBdatStringColumnValue(bdat, "form", row);
        u8 posAttr = getBdatStringColumnValue(bdat, "posATR", row).b;
        if (posAttr == 1) {
            nw4r::math::VEC3Scale(pos, pos, 0.1f);
        } else if (posAttr == 2) {
            f32 centi = 0.01f;
            nw4r::math::VEC3Scale(pos, pos, centi);
        }
        bool hasEnemies = false;
        CfPopPoint point;
        point.init(row, 0);
        files.clear();
        for (u32 group = 1; group <= 5; group++) {
            sIdCol[3] = '0' + group;
            sNumCol[3] = '0' + group;
            f32 idValue = getBdatStringColumnValue(bdat, sIdCol, row).h;
            int id = idValue;
            f32 numValue = getBdatStringColumnValue(bdat, sNumCol, row).b;
            int num = numValue;
            point.mAlive[group] = 0;
            point.mSpawned[group] = 0;
            if ((u16)id == 0 || (u16)num == 0) {
                continue;
            }
            hasEnemies = true;
            u16 kind = getBdatStringColumnValue(curEneList, "named", (u16)id).b;
            if (kind >= 4) {
                point.mFlags |= CfPopPoint::FLAG_LARGE_FILES;
                u32 file = Tok_ParseFile(getBdatStringColumnValue(eneList, "resource", (u16)id).str);
                bool known = false;
                if (file == 0) {
                    continue;
                }
                // Retail starts at 1: the first file is not recognized.
                u32 fileCount = files.size();
                for (int k = 1; k < fileCount; k++) {
                    if (file == files[k]) {
                        known = true;
                        break;
                    }
                }
                if (known) {
                    continue;
                }
                int size = CfRes_getResFileSize(file);
                int blocks = size / 0xBD000;
                if (size % 0xBD000 != 0) {
                    blocks++;
                }
                point.mFileBlocks += blocks;
                if (point.mMaxFileBlocks < blocks) {
                    point.mMaxFileBlocks = blocks;
                }
                files.push_back(file);
            } else if (kind == 2 || kind == 3) {
                point.mFlags |= CfPopPoint::FLAG_NAMED_KIND;
            }
        }
        if (!hasEnemies) {
            continue;
        }
        ml::CVec3 pointPos;
        pointPos = pos;
        point.set(pointPos, radius, popType, eneType);
        if (eneType & CfPopPoint::ENE_PARTY) {
            point.mFlags |= CfPopPoint::FLAG_PARTY;
        }
        mPoints.push_back(point);
    }
}

// Moves pos out of the enemies closer than range. The average is taken when there are several. Whether there was one.
int CPartsChange_PushOutOfEnemies(ml::CVec3* out, const ml::CVec3* pos, f32 range) {
    *out = ml::CVec3::zero;
    ml::CVec3 pushed;
    s32 count = 0;
    reslist<cf::CfObject*>* list = getEneObjList();
    reslist<cf::CfObject*>::iterator it = list->begin();
    while (it != list->end()) {
        cf::CfObject* enemy = *it;
        ++it;
        f32 enemyRange = enemy->getObjScale();
        ml::CVec3* enemyPos = enemy->getPosVector();
        if (VecMath_PushApartCircles(*pos, *enemyPos, &pushed, range, enemyRange)) {
            nw4r::math::VEC3Add(*out, *out, pushed);
            count++;
        }
    }
    if (count > 0) {
        f32 s = 1.0f / (f32)count;
        nw4r::math::VEC3Scale(*out, *out, s);
    } else {
        *out = *pos;
    }
    return count > 0;
}

// Picks a random position around base, at most radius away. With onGround it is put on the ground and moved out of the
// enemies next to it; five tries are made to find ground. Returns the direction from base, in degrees.
int CPartsChange_PickSpawnPos(ml::CVec3* out, const ml::CVec3* base, bool onGround, f32 radius, f32 ownRadius) {
    int angle;
    f32 rad;
    // The first try may land at the full radius, each retry pulls in closer until
    // the last one sits on base.
    static f32 sSpawnScatterFalloff[5] = { 1.0f, 0.75f, 0.5f, 0.25f, 0.0f };
    for (int i = 0; i < 5; i++) {
        angle = ml::math::mtRand(360);
        f32 dist = radius * (sSpawnScatterFalloff[i] * (0.01f * ml::math::mtRand(100)));
        *out = *base;
        rad = (f32)angle * ml::deg2rad;
        out->x += dist * nw4r::math::CosRad(rad);
        out->z += dist * nw4r::math::SinRad(rad);
        if (!onGround) {
            return angle;
        }
        f32 maxSlope = 45.0f * ml::deg2rad;
        ml::CVec3 ground;
        if (VecMath_GroundProbeDown(out, &ground, 0x44A11, 40.0f, nw4r::math::SinRad(maxSlope))) {
            *out = ground;
            ml::CVec3 freePos;
            if (CPartsChange_PushOutOfEnemies(&freePos, out, 2.0f * ownRadius)) {
                *out = freePos;
            }
            return angle;
        }
    }
    return angle;
}

// Spawns one enemy of a group, null when the player is too far away.
extern f32 sCurEneReleaseH;
u32 isInRangeFullY(f32 scale, const ml::CVec3* posA, const ml::CVec3* posB, int modeNear, int modeScale, f32* outDist, u8* outHit);
cf::CfObjectEne* cf::CPartsChangeMan::spawnEnemy(u16 id, u16 row, u16 group, CfPopPoint* point) {
    f32 dist;
    bool isScattered;
    BdatHeader* bdat = CfGameManager::getPopSheet();
    BdatValue snapValue = getBdatStringColumnValue(bdat, "snap", row);
    ml::CVec3 pos;
    pos.set(point->mPos);
    isScattered = true;
    int snap = snapValue.b;
    if (point->mPopType != 0) {
        bool isAnywhere = (point->mPopType & CfPopPoint::POP_SCATTER) && !(point->mPopType & CfPopPoint::POP_APPEAR);
        if (!isAnywhere) {
            isScattered = false;
        }
    }
    int angle;
    if (isScattered) {
        f32 radius = point->mRadius;
        if (radius <= ml::epsilon && group > 1) {
            radius = 2.0f;
        }
        angle = CPartsChange_PickSpawnPos(&pos, &point->mPos, snap != 0, radius, 1.0f);
    } else {
        BdatValue dir = getBdatStringColumnValue(bdat, "Dir", row);
        angle = dir.h;
    }
    CfObjectMove* player = CfGameManager::getPlayer(0);
    u8 blocked;
    u32 inRange = isInRangeFullY(10.0f + mDispRange, player->getPosVector(), &pos, 1,
                                point->isFlag(CfPopPoint::FLAG_FAR), &dist, &blocked);
    u16 eneType = point->mEneType;
    if (eneType & CfPopPoint::ENE_ANY_DISTANCE) {
        inRange = true;
    } else if (eneType & CfPopPoint::ENE_SAME_HEIGHT) {
        f32 limit = 0.75f * sCurEneReleaseH;
        inRange = ml::math::abs(player->getPosVector()->y - pos.y) < limit;
    }
    if (!inRange) {
        return 0;
    }
    CfObjectEne* ene = static_cast<CfObjectEne*>(
        CfGameManager::createEnemyByName("BTL_enelist", id, row, group));
    if (ene != 0) {
        if (snap) {
            ene->warpToGround(&pos, 1000.0f);
        } else {
            ene->mKindFlags |= 0x08000000;
            ene->setGravityOff(1);
            ene->warp(&pos);
        }
        if (!isScattered) {
            if ((point->mPopType & CfPopPoint::POP_APPEAR) && !(point->mFlags & CfPopPoint::FLAG_FORCED)) {
                ene->startAct(0x1C, 0, -1, 1);
                ene->mSpawnFlags |= 2;
            } else if (point->mPopType & CfPopPoint::POP_ACT_1) {
                ene->startAct(1, 1, 0, 1);
                ene->mSpawnFlags |= 4;
            } else if (point->mPopType & CfPopPoint::POP_ACT_1_LOOP) {
                ene->startAct(1, 1, 1, 1);
                ene->mSpawnFlags |= 8;
            }
            if (point->mPopType & CfPopPoint::POP_OWN_RANGE_DELAYED) {
                ene->setLoadDelay(5.0f);
            }
        }
        if (point->mPopType & CfPopPoint::POP_FLAG_4) {
            ene->mObjectFlags |= 0x08000000;
            ene->mKindFlags |= 0x02000000;
        }
        if (!isScattered) {
            ene->mObjectFlags |= cf::CfObject::OBJ_LOAD_FIRST;
        }
        ene->setRotYDeg(angle);
        ene->mGroupId = (row << 4) + group;
        BdatValue route = getBdatStringColumnValue(bdat, "routeID", row);
        ene->field_0x45c2 = route.h;
    }
    return ene;
}

// The weather bits are 0x40 (normal), 0x10 and 0x20 (weather 1 and 2 of the map), the lower four are the times of day; none of
// those means any time.
int CPartsChange_IsPopTime(s32 timeOfDay, u32 popTime) {
    if (popTime == 0) return 1;
    u32 weather = CfWeather_getArea();
    int ok = 0;
    if ((popTime & 0x40) != 0 && (u16)weather == 0) {
        ok = 1;
    } else if ((popTime & 0x10) != 0 && (u16)weather == 1) {
        ok = 1;
    } else if ((popTime & 0x20) != 0 && (u16)weather == 2) {
        ok = 1;
    }
    if (!ok) return 0;
    if ((popTime & 0xF) == 0) return 1;
    if ((popTime & 1) != 0 && timeOfDay == 1) return 1;
    if ((popTime & 2) != 0 && timeOfDay == 2) return 1;
    if ((popTime & 4) != 0 && timeOfDay == 3) return 1;
    if ((popTime & 8) != 0 && timeOfDay == 4) return 1;
    return 0;
}

// Whether the story is in the part the row is for.
static inline bool inScenarioWindow(BdatHeader* bdat, int row) {
    u16 now = cf::CfGameManager::getStoryProgress();
    u16 lo = getBdatStringColumnValue(bdat, "S_FLG_MIN", row).h;
    u16 hi = getBdatStringColumnValue(bdat, "S_FLG_MAX", row).h;
    return lo <= now && now <= hi;
}

// Whether the quest of the row is running, and at the step the row asks for if it does.
static inline bool isQuestActive(BdatHeader* bdat, int row) {
    BdatValue quest = getBdatStringColumnValue(bdat, "questID", row);
    u16 first = 1;
    u16 last = 0xFC;
    u32 step = cf::CfGameManager::getQuestProgress(quest.h);
    if (step != 0) {
        u16 state = getBdatStringColumnValue(bdat, "quest_STFLG", row).b;
        if (state != 0) {
            last = state;
            first = state;
        }
    }
    if (quest.h != 0 && (first > step || step > last)) {
        return false;
    }
    return true;
}

static inline bool isRowActive(BdatHeader* bdat, int row) {
    if (!isQuestActive(bdat, row)) {
        return false;
    }
    return inScenarioWindow(bdat, row);
}

// Outside the story part the enemies go at once. When only the quest is over they fade out, unless they fight or are dead.
int cf::CPartsChangeMan::removeInactiveEnemies() {
    reslist<cf::CfObject*>* list = getEneObjList();
    if (list->empty()) {
        return 0;
    }
    BdatHeader* bdat = cf::CfGameManager::getPopSheet();
    int changed = 0;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectMove* obj = static_cast<cf::CfObjectMove*>(*it);
        const u16 group = obj->mGroupId >> 4;
        if (group == 0) {
            continue;
        }
        u16 row = group;
        if (isRowActive(bdat, row)) {
            continue;
        }
        u16 windowRow = group;
        if (!inScenarioWindow(bdat, windowRow)) {
            obj->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
        } else if ((obj->mObjectFlags & cf::CfObject::OBJ_FADE_REMOVE) == 0) {
            cf::CfObjectActor* owner = MapFx_ResolveOwner(obj);
            if (!owner->hasActorStatus(0x803) && !owner->isDead()) {
                obj->mObjectFlags |= cf::CfObject::OBJ_FADE_REMOVE | cf::CfObject::OBJ_REMOVE;
            }
        }
        changed = 1;
    }
    return changed;
}

// Marks the points the player is near enough to, and lists those inside range. A point has its own range or the general
// one, which starts at the edge of its radius.
extern f32 sCurEneReleaseH;
u32 isInRangeLowY(f32 scale, const ml::CVec3* posA, const ml::CVec3* posB, int modeNear, int modeScale, f32* outDist, u8* outHit);
void cf::CPartsChangeMan::collectNearPoints(const ml::CVec3* pos, f32 scanRange) {
    int paused;
    u32 timeOfDay = CfT_GetTimeOfDay();
    BdatHeader* bdat = CfGameManager::getPopSheet();
    CfGameManager::getPlayer(0);
    paused = (gmPauseFlags >> 4) & 1;
    f32 scanRangeSq = ml::math::square(scanRange);
    mTimeOfDay = timeOfDay;
    mNear.clear();
    for (CfPopPoint* point = mPoints.begin(); point != mPoints.end(); point++) {
        f32 range = scanRange;
        bool isScattered = point->mPopType == 0 || ((point->mPopType & CfPopPoint::POP_SCATTER) &&
                                                    !(point->mPopType & CfPopPoint::POP_APPEAR));
        point->mFlags &= ~CfPopPoint::FLAG_IN_RANGE;
        bool hasOwnRange = (point->mPopType & (CfPopPoint::POP_OWN_RANGE | CfPopPoint::POP_OWN_RANGE_DELAYED)) != 0;
        if (hasOwnRange) {
            range = point->mRadius;
        } else if (isScattered) {
            range = ml::math::abs(scanRange - point->mRadius);
        } else if ((point->mPopType & CfPopPoint::POP_FORMATION) && (point->mEneType & CfPopPoint::ENE_PARTY) &&
                   scanRange > 5.0f) {
            range = scanRange - 5.0f;
        }
        u16 eneType = point->mEneType;
        bool isFar = false;
        if ((eneType & CfPopPoint::ENE_FAR) && paused == 0) {
            isFar = true;
            if (hasOwnRange) {
                isFar = false;
            }
        }
        if (isFar) {
            point->mFlags |= CfPopPoint::FLAG_FAR;
        } else {
            point->mFlags &= ~CfPopPoint::FLAG_FAR;
        }
        point->mScanRange = range;
        f32 dist;
        u8 blocked;
        u32 hit = isInRangeLowY(range, pos, &point->mPos, 1, isFar, &dist, &blocked);
        bool inRange = hit & (blocked == 0);
        if (eneType & CfPopPoint::ENE_ANY_DISTANCE) {
            dist = 1.0f;
            inRange = true;
        } else if (eneType & CfPopPoint::ENE_SAME_HEIGHT) {
            dist = 1.0f;
            f32 limit = 0.75f * sCurEneReleaseH;
            inRange = ml::math::abs(pos->y - point->mPos.y) < limit;
        }
        if (inRange && isRowActive(bdat, point->mRow)) {
            BdatValue popTime = getBdatStringColumnValue(bdat, "POP_TIME", point->mRow);
            if (CPartsChange_IsPopTime(timeOfDay, popTime.b)) {
                if (isFar) {
                    dist *= (1.0f / 3.0f);
                }
                CfPartyInfoSortKey entry;
                entry.mPoint = point;
                point->mFlags |= CfPopPoint::FLAG_IN_RANGE;
                entry.mDistSq = ml::math::square(dist);
                if (entry.mDistSq < scanRangeSq) {
                    mNear.push_back(entry);
                }
            }
        }
    }
}

CScn* CfRes_getScene();

// The refill time starts when the last enemy of the point is gone, the respawn time runs while none is there.
void cf::CPartsChangeMan::updateTimers() {
    CScn* scene = CfRes_getScene();
    f32 step = scene->getFrameDelta();
    for (CfPopPoint* point = mPoints.begin(); point != mPoints.end(); point++) {
        if (point->hasAlive()) {
            point->mRefillTimer = 1800.0f;
        } else if (point->mRefillTimer > 0.0f) {
            point->mRefillTimer -= step;
            if (point->mRefillTimer < 0.0f) point->mRefillTimer = 0.0f;
        }
        if ((point->mFlags & CfPopPoint::FLAG_SPAWNED) != 0) continue;
        if (!(point->mRespawnTimer > 0.0f)) continue;
        if (point->isFlag(CfPopPoint::FLAG_NO_RESPAWN)) continue;
        point->mRespawnTimer -= step;
        if (!(point->mRespawnTimer > 0.0f)) {
            point->mRespawnTimer = 0.0f;
            if ((point->mFlags & CfPopPoint::FLAG_LARGE_FILES) != 0 &&
                (point->mFlags & CfPopPoint::FLAG_DEFEATED) != 0) {
                point->mFlags |= CfPopPoint::FLAG_RESPAWN;
            }
            memset(point->mDefeated, 0, sizeof(point->mDefeated));
        }
    }
}

#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/ObjListAccess.hpp"

// Whether the named enemy with this flag has not been beaten yet. Flag 0 is for no named enemy.
int CPartsChange_IsNamedAlive(u32 flag) {
    if (flag == 0) return 0;
    return getGameFlag(flag + FLAG_NAMED) == 0;
}

// A named enemy was beaten: sets its flag and counts it for the awards. One on the list of isNamedId also raises the arts
// counter of every character and plays the level-up effect for the party.
void CPartsChange_SetNamedDefeated(u32 id) {
    if (id == 0) return;
    if ((gmGameFlags & 0x400000u) != 0) return;
    setGameFlag(id + FLAG_NAMED, 1);
    awardNamedCount(id);
    if (isNamedId(id) == 0) return;
    for (s32 i = 1; i <= 8; i++) {
        if (cf::CfGameManager::isCharJoined((u32)i) != 0) {
            CtrlObjectParam_GetCharEntry((u16)i)->addLinkPoints(1);
        }
    }
    for (s32 j = 0; j < 3; j++) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(j);
        if (player != 0) {
            fireLvUpMode2(player->mObjectId);
        }
    }
}

// Whether the enemy may come back after the respawn time: those of the named kinds from 4 on do not.
int CPartsChange_CanSpawnAgain(u16 eneId, u16 row, u16 group, CfPopPoint* point) {
    int canSpawn = 1;
    if ((point->mFlags & CfPopPoint::FLAG_RESPAWN) != 0) {
        BdatValue named = getBdatStringColumnValue(cf::CfBdat::spCurBtlEneListFileData, "named",
                                           (s32)eneId);
        u8 kind = named.b;
        if (kind > 3) canSpawn = 0;
    }
    return canSpawn;
}

// Columns of the enemy groups; the '?' is replaced with the group number.
char sSpawnIdKey[] = "ene?ID";
char sSpawnPerKey[] = "ene?Per";
char sSpawnNumKey[] = "ene?num";

// Every missing enemy appears with the chance of its group. A named enemy that was not beaten yet always does; once it is
// beaten, a failed roll starts the respawn time again.
//
// Retail expands nothing in this function, although findParty, hasMembers and the getters are expanded in their other
// callers and the code is far too small to exceed the inline budget. The pragma spelling is inferred.
#pragma dont_inline on
cf::CfPartyInfo* cf::CPartsChangeMan::spawnPoint(CfPopPoint* point, u8* outSpawned, int needsRange) {
    CfPartyInfo* party = 0;
    BdatHeader* bdat = CfGameManager::getPopSheet();
    CfT_GetTimeOfDay();
    *outSpawned = 0;
    bool spawned = false;
    if (point->mFlags & CfPopPoint::FLAG_SPAWNED) {
        return 0;
    }
    if ((point->mFlags & CfPopPoint::FLAG_IN_RANGE) || needsRange == 0) {
        u16 row = point->mRow;
        getBdatStringColumnValue(bdat, "move_type", row);
        if (point->isParty()) {
            if (point->mRespawnTimer > 0.0f) {
                return 0;
            }
            BdatValue formValue = getBdatStringColumnValue(bdat, "form", row);
            int formation = formValue.b;
            BdatValue rangeValue = getBdatStringColumnValue(bdat, "form_range", row);
            f32 formationRange = rangeValue.b;
            if (0.0f == formationRange) {
                formationRange = 2.0f;
            }
            if (point->mPartySerial != 0) {
                party = findParty(point->mPartySerial);
            } else {
                party = createParty(row);
            }
            if (party == 0) {
                return party;
            }
            point->mPartySerial = party->getSerial();
            if (point->mRefillTimer <= 0.0f) {
                if (point->hasAlive()) {
                    point->mRefillTimer = 1800.0f;
                } else {
                    memset(point->mDefeated, 0, sizeof(point->mDefeated));
                }
            }
            for (int group = 1; group <= 5u; group++) {
                sSpawnIdKey[3] = '0' + group;
                BdatValue idValue = getBdatStringColumnValue(bdat, sSpawnIdKey, row);
                if (idValue.h == 0) {
                    continue;
                }
                sSpawnNumKey[3] = '0' + group;
                BdatValue numValue = getBdatStringColumnValue(bdat, sSpawnNumKey, row);
                int missing = numValue.b - (point->mAlive[group] + point->mDefeated[group]);
                for (int n = 0; n < missing; n++) {
                    sSpawnPerKey[3] = '0' + group;
                    BdatValue chance = getBdatStringColumnValue(bdat, sSpawnPerKey, row);
                    int percent = chance.b;
                    bool isBeaten = false;
                    int namedFlag = 0;
                    if (group == 1) {
                        BdatValue flagValue = getBdatStringColumnValue(bdat, "NAMED_FLG", row);
                        u32 flag = flagValue.b;
                        if (flag != 0) {
                            if (CPartsChange_IsNamedAlive(flag)) {
                                namedFlag = flag;
                                percent = 100;
                            } else {
                                isBeaten = true;
                            }
                        }
                    }
                    if (ml::math::mtRand(100) >= percent) {
                        if (isBeaten) {
                            CPartsChange_StartRespawnTimer(point);
                        }
                        continue;
                    }
                    if (!CPartsChange_CanSpawnAgain(idValue.h, row, group, point)) {
                        continue;
                    }
                    CfObjectEne* ene = spawnEnemy(idValue.h, row, group, point);
                    if (ene == 0) {
                        continue;
                    }
                    spawned = true;
                    party->addMember(ene, row, (u16)group);
                    party->setFormationRange(formationRange);
                    ene->SetField45C4(formation);
                    ene->SetField45C8(namedFlag);
                    point->mAlive[group]++;
                    point->setHasAlive(1);
                    point->mSpawned[group] = point->mAlive[group];
                    if (point->mPending[group] != 0) {
                        point->mPending[group]--;
                    }
                    if (!(point->mPopType & CfPopPoint::POP_FORMATION) && formation == 0) {
                        continue;
                    }
                    if (group <= 1) {
                        continue;
                    }
                    CfSpawnPose pose(ml::CVec3(*ene->getPosVector()), ene->getRotY(),
                                     formation, ene->GetField45C6(), formationRange,
                                     ene->getColi()->getBodySize()->x + ene->getColi()->getBodySize()->x);
                    if (static_cast<CfObjectMove&>(*ene).testKindBit27()) {
                        pose.SetField2D(0);
                    }
                    ml::CVec3 formationPos;
                    if (pose.ComputeSpawnPose(&formationPos)) {
                        if (static_cast<CfObjectMove&>(*ene).testKindBit27()) {
                            ene->setPos(&formationPos);
                        } else {
                            ene->warpToGround(&formationPos, 50.0f);
                        }
                    }
                }
            }
            if (party->hasMembers()) {
                point->mFlags |= CfPopPoint::FLAG_SPAWNED;
                party->updateLeader();
            } else {
                releaseParty(point->mPartySerial);
            }
        } else {
            if (point->mRespawnTimer > 0.0f) {
                return 0;
            }
            for (int group = 1; group <= 5u; group++) {
                sSpawnIdKey[3] = '0' + group;
                BdatValue idValue = getBdatStringColumnValue(bdat, sSpawnIdKey, row);
                if (idValue.h == 0) {
                    continue;
                }
                u8 alive = point->mAlive[group];
                sSpawnNumKey[3] = '0' + group;
                BdatValue numValue = getBdatStringColumnValue(bdat, sSpawnNumKey, row);
                int target = numValue.b - point->mDefeated[group];
                for (int n = 0; n < target; n++) {
                    if (alive >= target) {
                        continue;
                    }
                    int roll = ml::math::mtRand(100);
                    sSpawnPerKey[3] = '0' + group;
                    BdatValue chance = getBdatStringColumnValue(bdat, sSpawnPerKey, row);
                    int percent = chance.b;
                    bool isBeaten = false;
                    int namedFlag = 0;
                    if (group == 1) {
                        BdatValue flagValue = getBdatStringColumnValue(bdat, "NAMED_FLG", row);
                        u32 flag = flagValue.b;
                        if (flag != 0) {
                            if (CPartsChange_IsNamedAlive(flag)) {
                                namedFlag = flag;
                                percent = 100;
                            } else {
                                isBeaten = true;
                            }
                        }
                    }
                    if (roll >= percent) {
                        if (isBeaten) {
                            CPartsChange_StartRespawnTimer(point);
                        }
                        continue;
                    }
                    if (!CPartsChange_CanSpawnAgain(idValue.h, row, group, point)) {
                        continue;
                    }
                    CfObjectEne* ene = spawnEnemy(idValue.h, row, group, point);
                    if (ene == 0) {
                        continue;
                    }
                    ene->SetField45C8(namedFlag);
                    point->mAlive[group]++;
                    point->setHasAlive(1);
                    point->mSpawned[group] = point->mAlive[group];
                    if (point->mPending[group] != 0) {
                        point->mPending[group]--;
                    }
                    spawned = true;
                }
            }
            if (spawned) {
                point->mFlags |= CfPopPoint::FLAG_SPAWNED;
            }
        }
        *outSpawned = spawned;
    }
    return party;
}
#pragma dont_inline reset

int CPartsChange_SpawnById(u32 row) {
    cf::CPartsChangeMan* mgr = spPartsChangeMan;
    CfPopPoint* point = mgr->findPointOfRow(row);
    u8 hasSpawned = 0;
    if (point != 0) {
        point->mFlags |= CfPopPoint::FLAG_IN_RANGE;
        point->mRespawnTimer = 0.0f;
        point->mRefillTimer = 0.0f;
        mgr->spawnPoint(point, &hasSpawned, 0);
        point->mEneType &= (u16)~CfPopPoint::ENE_BY_CHILD_ONLY;
        point->mFlags |= CfPopPoint::FLAG_NO_RESPAWN | CfPopPoint::FLAG_FORCED;
    }
    return point != 0;
}

// Whether an enemy of the point is there.
static inline bool hasEnemies(const CfPopPoint* point) {
    bool any = false;
    for (s16 k = 1; k <= 8; k++) {
        if (point->mAlive[k] != 0) {
            any = true;
            break;
        }
    }
    return any;
}

// Every row names the next one in its column "child_ID". A point without enemies is reset first.
s32 CPartsChange_SpawnChildren(u32 row, u16 link) {
    int count = 0;
    BdatHeader* bdat = cf::CfGameManager::getPopSheet();
    cf::CPartsChangeMan* mgr = spPartsChangeMan;
    if (gmGameFlags & 0x4000000) return 0;
    for (u32 i = 1; i <= 8; i++) {
        BdatValue child = getBdatStringColumnValue(bdat, "child_ID", row);
        row = child.h;
        if (row == 0) break;
        if (link != 0 && (int)i != link) continue;
        CfPopPoint* point = mgr->findPoint(row);
        if (point == 0) break;
        if (!hasEnemies(point)) {
            mgr->resetPoint(row);
            point->mFlags &= (u16)~CfPopPoint::FLAG_HAS_ALIVE;
        }
        point->mRespawnTimer = 0.0f;
        point->mRefillTimer = 0.0f;
        u8 hasSpawned;
        if (mgr->spawnPoint(point, &hasSpawned, 0)) {
            count++;
            if (link != 0) break;
        } else {
            return 0;
        }
    }
    return count != 0;
}

// name-guess: expanded into its only caller, no symbol survives.
inline void cf::CPartsChangeMan::releaseEmptyParties() {
    CfPopPoint* point;
    u16 row;
    for (int i = 0; i < 16; i++) {
        if ((mParties[i].mFlags & CfPartyInfo::FLAG_USED) && mParties[i].mMemberCount == 0) {
            row = mParties[i].mPointRow;
            point = spPartsChangeMan->findPoint(row);
            if (point != 0 && point->mPartySerial != 0) {
                point->mPartySerial = 0;
            }
            mParties[i].mSerial = 0;
            mParties[i].mFlags &= ~CfPartyInfo::FLAG_USED;
        }
    }
}

// Near-list order: closest first.
inline bool CompareSortKey(const CfPartyInfoSortKey& a, const CfPartyInfoSortKey& b) {
    return a.mDistSq < b.mDistSq;
}

// Scans the points every fourth frame and when something changed, then spawns the enemies of the near ones: those of one point
// per frame, or of several in a pause mode or after an event.
void cf::CPartsChangeMan::update(f32 range) {
    CBdat::getInstance();
    BdatHeader* bdat = CfGameManager::getPopSheet();
    BdatHeader* routeList = CfGameManager::getCurRouteList();
    CfObjectMove* player = CfGameManager::getPlayer(0);
    mDispRange = range;
    if (bdat == 0) {
        return;
    }
    if (routeList == 0) {
        return;
    }
    if ((gmPauseFlags & 0x20) && mStartDelay > 0) {
        mStartDelay = 0;
    }
    if (mStartDelay > 0) {
        mStartDelay--;
        mIsScanRequested = 1;
        return;
    }
    if (CfGameManager::isFieldBlockedByFlag() || gmGameFlags.test(0x02000400)) {
        return;
    }
    if (gmGameFlags.test(0x00400000) && !(gmPauseFlags & 0x30)) {
        return;
    }
    if (CfGameManager::isSceneLoading()) {
        return;
    }
    if (player == 0) {
        return;
    }
    updateTimers();
    bool isPaused = gmPauseFlags.test(0x30);
    bool isAfterEvent = gEventSequenceFlags.test(0x100);
    int timeOfDay = CfT_GetTimeOfDay();
    u32 eventFrame = gCfTEventFrameCounter;
    bool pause10 = gmPauseFlags.test(0x10);
    bool pause40 = gmPauseFlags.test(0x40);
    int isGimmickRange = getGimmickGlobal() ? (getGimmickGlobal()->mFlags >> 15) & 1 : 0;
    bool isShortRange = gmShortRangeTimer > ml::epsilon;
    bool pause20 = gmPauseFlags.test(0x20);
    if (pause10 && pause40) {
        range = 10.0f;
    } else if (isShortRange) {
        range = 30.0f;
    } else if (isGimmickRange) {
        range *= 0.5f;
    } else if (pause10) {
        range *= 0.5f;
    } else if (pause20 && pause40) {
        range = 30.0f;
    } else if (pause20) {
        range *= 0.5f;
    }
    bool hasRangeChanged = mScanRange != range;
    mScanRange = range;
    if (mIsScanRequested != 0 || (eventFrame & 3) == 0 || timeOfDay != mTimeOfDay || isPaused || isAfterEvent || hasRangeChanged) {
        releaseEmptyParties();
        collectNearPoints(player->getPosVector(), range);
        if (!isPaused && !isAfterEvent && mIsScanRequested == 0) {
            return;
        }
        mIsScanRequested = 0;
    }
    removeInactiveEnemies();
    if (timeOfDay != mTimeOfDay && !isAfterEvent) {
        return;
    }
    if (getEneObjList()->size() >= 0x20) {
        return;
    }
    std::sort(mNear.begin(), mNear.end(), CompareSortKey);
    spawnPending(range);
    int spawned = 0;
    u32 count = mNear.size();
    int limit = 16;
    if (isAfterEvent) {
        mNearCursor = 0;
        limit = count;
        gEventSequenceFlags.reset(0x100);
    } else if (isPaused) {
        int half = count >> 1;
        if (half > 16) {
            limit = half;
        }
    }
    CfPopPoint* point;
    for (u32 i = 0; i < count && (int)i < limit; i++) {
        mNearCursor++;
        if (mNearCursor >= count) {
            mNearCursor = 0;
        }
        point = mNear[mNearCursor].mPoint;
        if (isRowActive(bdat, point->mRow) && !(point->mEneType & CfPopPoint::ENE_BY_CHILD_ONLY) &&
            (!isAfterEvent || (point->mFlags & CfPopPoint::FLAG_LARGE_FILES))) {
            u8 hasSpawned;
            spawnPoint(point, &hasSpawned, 1);
            if (hasSpawned) {
                spawned++;
                if (!isPaused) {
                    return;
                }
                if (spawned > 8) {
                    return;
                }
            }
        }
    }
}


// The '?' is replaced with the group number.
char sEneIdKey[] = "ene?ID";

// Once both times of a point are over, its beaten enemies are pending again.
void cf::CPartsChangeMan::spawnPending(f32 range) {
    BdatHeader* bdat = CfGameManager::getPopSheet();
    CfT_GetTimeOfDay();
    u32 count = mNear.size();
    for (int i = 0; i < count && i < 16; i++) {
        CfPartyInfoSortKey& key = mNear[i];
        CfPopPoint* point = key.mPoint;
        CfPartyInfo* party = 0;
        if (!(point->mFlags & CfPopPoint::FLAG_IN_RANGE)) {
            continue;
        }
        u16 row = point->mRow;
        BdatValue formValue = getBdatStringColumnValue(bdat, "form", row);
        int formation = formValue.b;
        BdatValue rangeValue = getBdatStringColumnValue(bdat, "form_range", row);
        f32 formationRange = rangeValue.b;
        if (0.0f == formationRange) {
            formationRange = 2.0f;
        }
        if ((point->mFlags & CfPopPoint::FLAG_IN_RANGE) && point->mRefillTimer <= 0.0f &&
            point->mRespawnTimer <= 0.0f && !(point->mFlags & CfPopPoint::FLAG_HAS_ALIVE)) {
            for (int group = 1; group <= 8; group++) {
                if (point->mDefeated[group] != 0) {
                    point->mPending[group] += point->mDefeated[group];
                    point->mDefeated[group] = 0;
                }
            }
        }
        bool spawned = false;
        for (int group = 1; group <= 8; group++) {
            int remaining = point->getPending(group);
            if (remaining <= 0) {
                continue;
            }
            sEneIdKey[3] = '0' + group;
            BdatValue idValue = getBdatStringColumnValue(bdat, sEneIdKey, row);
            u8 namedFlag = 0;
            if (group == 1) {
                BdatValue flagValue = getBdatStringColumnValue(bdat, "NAMED_FLG", row);
                namedFlag = flagValue.b;
                if (namedFlag != 0) {
                    bool isUnbeaten = getGameFlag(namedFlag + FLAG_NAMED) == 0;
                    if (!isUnbeaten) {
                        namedFlag = 0;
                    }
                }
            }
            for (int n = 0; n < remaining; n++) {
                CfObjectEne* ene = spawnEnemy(idValue.h, row, group, point);
                if (ene == 0) {
                    continue;
                }
                if ((point->mFlags & CfPopPoint::FLAG_PARTY) && party == 0) {
                    if (point->mPartySerial == 0) {
                        party = createParty(row);
                        point->mPartySerial = party->mSerial;
                    } else {
                        party = findParty(point->mPartySerial);
                    }
                    if (party == 0) {
                        break;
                    }
                }
                ene->field_0x45c8 = namedFlag;
                spawned = true;
                point->mAlive[group]++;
                point->mFlags |= CfPopPoint::FLAG_HAS_ALIVE;
                point->mPending[group]--;
                if (!(point->mFlags & CfPopPoint::FLAG_PARTY)) {
                    continue;
                }
                party = findParty(point->mPartySerial);
                party->addMember(ene, row, (u16)group);
                party->mFormationRange = formationRange;
                ene->mFormation = formation;
                if (!(point->mPopType & CfPopPoint::POP_FORMATION) && formation == 0) {
                    continue;
                }
                if (group <= 1) {
                    continue;
                }
                ml::CVec3 formationPos;
                CfSpawnPose pose(ml::CVec3(*ene->getPosVector()), ene->getRotY(),
                                 formation, ene->GetField45C6(), formationRange, ene->mColi.mBodySize.x + ene->mColi.mBodySize.x);
                if (ene->mKindFlags & 0x08000000) {
                    pose.field_2D = 0;
                }
                if (pose.ComputeSpawnPose(&formationPos)) {
                    if (ene->mKindFlags & 0x08000000) {
                        ene->setPos(&formationPos);
                    } else {
                        ene->warpToGround(&formationPos, 50.0f);
                    }
                }
            }
        }
        if (!spawned) {
            continue;
        }
        if (!(point->mFlags & CfPopPoint::FLAG_PARTY)) {
            return;
        }
        if (point->mPartySerial == 0) {
            party = createParty(row);
        } else {
            party = findParty(point->mPartySerial);
        }
        if (party == 0) {
            return;
        }
        point->mPartySerial = party->mSerial;
        if (party->hasMembers()) {
            party->updateLeader();
            point->mFlags |= CfPopPoint::FLAG_SPAWNED;
        }
        return;
    }
}

CfPopPoint* cf::CPartsChangeMan::findPoint(u32 row) {
    if (row != 0) {
        for (u32 i = 0; i < mPoints.size(); i++) {
            if (row == mPoints[i].mRow) {
                return &mPoints[i];
            }
        }
    }
    return 0;
}

// Point the enemy was spawned from: its group id is the row and the group number (4 bits).
CfPopPoint* cf::CPartsChangeMan::findPointOf(CfObjectActor* obj) {
    if ((obj->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
        u32 pointRow = obj->mGroupId >> 4;
        if (pointRow != 0) {
            CfPopPoint* point = mPoints.begin();
            u32 row = (u32)(u16)pointRow;
            for (u32 i = 0; i < mPoints.size(); i++) {
                if (row == point->mRow) {
                    return &mPoints[i];
                }
                point++;
            }
        }
        return 0;
    }
    return 0;
}

// Whether the enemy is dead, or an event or the end of a battle counts it as such (load flag 0x8000000).
static inline bool isActorDefeated(cf::CfObjectActor* actor) {
    return actor->isDead() || (actor->mLoadFlags & 0x08000000) != 0;
}

// Takes one enemy out of the point. A beaten one stays away for some time, any other is spawned again.
inline void CfPopPoint::releaseMember(cf::CfObjectActor* actor, bool isDefeated) {
    u32 number = actor->mGroupId & 0xF;
    u16 group = number > 8 ? 8 : number;
    if (mAlive[group] != 0) {
        mAlive[group]--;
        if (isDefeated) {
            mDefeated[group]++;
        } else {
            mPending[group]++;
        }
    }
}

// Takes the enemy out of its point. A leader that goes unbeaten takes its party along, except those that fight. The respawn
// time starts when all enemies of the point are beaten.
void cf::CPartsChangeMan::removeFromPoint(cf::CfObjectActor* obj) {
    if ((obj->mKindFlags & cf::CfObject::KIND_ENE) == 0) return;
    bool isDefeated = isActorDefeated(obj);
    if ((obj->mKindFlags & 0x04000000) != 0) {
        CBattleManager* battle = CBattleManager::getInstance();
        if (!isDefeated) {
            CfPartyInfo* party = findParty(static_cast<CfObjectEne*>(obj)->mPopSerial);
            if (party != 0) {
                for (int i = 0; i < 16; i++) {
                    cf::CfObjectActor* member = PcActorOf(party->mMembers[i].mObjectId);
                    if (member == 0) continue;
                    if (battle != 0 && battle->listHasValue(member) && obj != member) continue;
                    bool isMemberDefeated = isActorDefeated(member);
                    CfPopPoint* point = findPointOf(member);
                    if (point != 0) {
                        point->releaseMember(member, isMemberDefeated);
                    }
                    member->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
                    if (member != obj) {
                        party->removeMember(member);
                    }
                }
            }
        }
    }
    bool isObjDefeated = isActorDefeated(obj);
    CfPopPoint* point = findPointOf(obj);
    if (point != 0) {
        point->releaseMember(obj, isObjDefeated);
    }
    if (point != 0 && isDefeated) {
        bool areAllDefeated = true;
        for (u32 group = 1; group < 9; group++) {
            if (point->mDefeated[group] < point->mSpawned[group]) {
                areAllDefeated = false;
                break;
            }
        }
        if (areAllDefeated) {
            CPartsChange_StartRespawnTimer(point);
        } else {
            point->mRefillTimer = 1800.0f;
        }
    }
    if (point != 0) {
        bool hasEnemy = false;
        for (u32 group = 1; group < 9; group++) {
            if (point->mAlive[group] != 0) {
                hasEnemy = true;
                break;
            }
        }
        if (!hasEnemy) {
            point->mFlags &= (u16)~CfPopPoint::FLAG_HAS_ALIVE;
        }
    }
}

// Retail expands nothing here either (34 instructions; findPoint, clear and the rest are expanded in their other callers). The
// pragma spelling is inferred.
#pragma dont_inline on
void cf::CPartsChangeMan::releaseParty(u32 serial) {
    CfPartyInfo* party = findParty(serial);
    if (party != 0) {
        u16 row = party->getPointRow();
        CfPopPoint* point = findPoint(row);
        if (point != 0) point->mPartySerial = 0;
        party->clear();
        if (mPartyList.size() != 0) {
            CPartsChange_UnlinkParty(&mPartyList, &party);
        }
    }
}
#pragma dont_inline reset

void CPartsChange_RemoveEnemy(cf::CfObjectEne* ene, int flags) {
    if (ene == 0) return;
    if (spPartsChangeMan == 0) return;
    spPartsChangeMan->removeFromPoint(ene);
    spPartsChangeMan->removeFromParty(ene, 0, 0);
}

void CPartsChange_DefeatEnemy(cf::CfObjectEne* ene, u32 isSilent, u32 canDrop) {
    if (ene == 0) return;
    if (spPartsChangeMan == 0) return;
    if (isActorDefeated(ene)) {
        u16 namedFlag = ene->field_0x45c8;
        if (namedFlag != 0) {
            CPartsChange_SetNamedDefeated(namedFlag);
            ene->field_0x45c8 = 0;
        }
    }
    spPartsChangeMan->removeFromPoint(ene);
    spPartsChangeMan->removeFromParty(ene, (int)isSilent, (int)canDrop);
}

s32 CItem_rollBoxContents(u32 row, u32 flag);
void removeOldestTbox();
// Sound played for each box roll result (name-guess).
u16 sPartsChangeDropSoundIds[4] = {0, 0x1CC, 0x1CD, 0x1CE};

// Whether the enemy left its box already.
// name-guess: isDropBoxSpawned. Retail leaves the search with a bool (set to 1
// or 0 and then tested), so it was an inlined helper; in place it differs.
static inline bool isDropBoxSpawned(u32 id) {
    reslist<cf::CfObject*>* list = getTboxObjList();
    _reslist_node<cf::CfObject*>* node;
    _reslist_node<cf::CfObject*>* sentinel = list->mStartNodePtr;
    node = sentinel->mNext;
    while (node != sentinel) {
        if (static_cast<cf::CfObjectTbox*>(node->mItem)->field_73C == id) {
            return true;
        }
        node = node->mNext;
    }
    return false;
}

// Puts down the box of a beaten enemy: its kind is drawn from the enemy list row, unless sPartsChangeForcedBox sets it.
void CPartsChange_SpawnItemDrop(u32 id, u32 row, ml::CVec3* pos, u32 isParty, f32 angle) {
    f32 ang = angle;
    if (isDropBoxSpawned(id)) return;
    if ((gmGameFlags & 0x04000000) != 0) return;
    s32 kind;
    u16 forcedKind = sPartsChangeForcedBox;
    if (forcedKind != 0) {
        kind = forcedKind;
    } else {
        kind = CItem_rollBoxContents(row, isParty);
    }
    sPartsChangeDropActive = 0;
    if (kind == 0) return;
    removeOldestTbox();
    cf::CfObjectTbox* box = gmCreateTbox(kind, row, pos, ang);
    ml::CVec3 boxPos = *pos;
    boxPos.y += 0.1f;
    box->setPos(&boxPos);
    box->setRotY(ang);
    box->setObjScale(1.5f);
    box->field_73C = id;
    addTboxInfo(box);
    cf::CfSoundMan::playActorSound(0, sPartsChangeDropSoundIds[kind], 0, 0, 1.0f);
}

// The box comes with the last enemy of a party, or with an enemy that is in none.
void cf::CPartsChangeMan::removeFromParty(cf::CfObjectActor* obj, int isSilent, int canDrop) {
    bool isDefeated = isActorDefeated(obj);
    u16 serial = static_cast<CfObjectEne*>(obj)->mPopSerial;
    CfPartyInfo* party = findParty(serial);
    if (party != 0) {
        if (party->removeMember(obj) == 0) {
            return;
        }
        if ((party->mFlags & CfPartyInfo::FLAG_USED) == 0) {
            CfPopPoint* point = findPointOf(obj);
            if (point != 0) {
                point->mPartySerial = 0;
                if (isDefeated && (point->mFlags & CfPopPoint::FLAG_LARGE_FILES) != 0) {
                    point->mFlags |= CfPopPoint::FLAG_DEFEATED;
                }
            }
            mPartyList.remove(party);
            if (isDefeated && isSilent == 0 && canDrop != 0) {
                u16 row = party->mDropRow;
                u32 objectId = obj->mObjectId;
                CPartsChange_SpawnItemDrop(objectId, row, obj->getPosVector(), 1, obj->getRotY());
            }
        }
    } else if (serial == 0 && isDefeated && isSilent == 0 && canDrop != 0) {
        u16 row = obj->getDataIndex();
        u32 objectId = obj->mObjectId;
        CPartsChange_SpawnItemDrop(objectId, row, obj->getPosVector(), 0, obj->getRotY());
    }
    if (party == 0) {
        CfPopPoint* point = findPointOf(obj);
        if (point != 0 && isDefeated && (point->mFlags & CfPopPoint::FLAG_LARGE_FILES) != 0) {
            point->mFlags |= CfPopPoint::FLAG_DEFEATED;
        }
    }
}

cf::CPartsChangeMan* spPartsChangeManMap;
cf::CPartsChangeMan* spPartsChangeMan;
unsigned char sPartsChangeDropActive;
short sPartsChangeForcedBox; // kind of box, 0 to draw it
short sPartsChangeLoadState;

void CPartsChange_RequestScan(int isRequested) {
    if (spPartsChangeMan == 0) return;
    spPartsChangeMan->mIsScanRequested = (u16)isRequested;
    if (isRequested == 0) return;
    spPartsChangeMan->mStartDelay = 0;
}

int cf::CfPartyInfo::addMember(CfObjectEne* obj, u32 row, u32 group) {
    s32 slot = -1;
    for (u32 i = 0; i < 16; i++) {
        if (mMembers[i].mObjectId == 0) {
            slot = (s32)i;
            break;
        }
    }
    if (slot >= 0) {
        if (slot > 0 && group == 1) {
            // The leader takes the first place.
            u32 last = (u32)slot;
            mMembers[last].mObjectId = mMembers[0].mObjectId;
            slot = 0;
            mMembers[last].field_4 = mMembers[0].field_4;
        }
        u32 idx = (u32)slot;
        mMembers[idx].mObjectId = obj->mObjectId;
        mMembers[idx].field_4 = 0;
        obj->mPopSerial = (u16)mSerial;
        obj->mGroupSlot = (u16)slot;
        mMemberCount = (s16)(mMemberCount + 1);
        return 1;
    }
    return 0;
}

int cf::CfPartyInfo::removeMember(CfObjectActor* obj) {
    if (obj != 0 && obj->mObjectId != 0) {
        Member* member = mMembers;
        for (u32 i = 0; i < 16; i++) {
            // Retail reads the id again for every member: through the const accessor.
            if (member->mObjectId == obj->getObjectId()) {
                mMembers[i].mObjectId = 0;
                mMembers[i].field_4 = 0;
                s16 count = mMemberCount - 1;
                mMemberCount = count;
                if (count <= 0) {
                    mMemberCount = 0;
                    mSerial = 0;
                    mFlags &= ~FLAG_USED;
                }
                return 1;
            }
            member++;
        }
    }
    return 0;
}

cf::CfObjectActor* cf::CfPartyInfo::getLeader() {
    return PcActorOf(mMembers[0].mObjectId);
}

int cf::CfPartyInfo::hasMembers() {
    for (s32 i = 0; i < 16; i++) {
        if (mMembers[i].mObjectId != 0) return 1;
    }
    return 0;
}

int cf::CfPartyInfo::findMemberId(u32 objectId) {
    if (objectId != 0) {
        for (s32 i = 0; i < 16; i++) {
            if (mMembers[i].mObjectId == objectId) return i;
        }
    }
    return -1;
}

u32 cf::CfPartyInfo::getMemberId(unsigned long idx) {
    return mMembers[idx].mObjectId;
}

cf::CfObjectActor* cf::CfPartyInfo::getMember(u32 idx) {
    return PcActorOf(mMembers[idx].mObjectId);
}

// No member is the leader any more.
// name-guess. Retail numbers this loop's counter like a local of an inlined call.
inline void cf::CfPartyInfo::cleanMembers() {
    for (s32 i = 0; i < 16; i++) {
        cf::CfObjectActor* member = PcActorOf(mMembers[i].mObjectId);
        if (member != 0) {
            member->mKindFlags &= ~0x04000000u;
        } else if (PcActorOf(mMembers[i].mObjectId) != 0) {
            mMembers[i].mObjectId = 0;
        }
    }
}

// Marks the first member as leader and picks the enemy the box is drawn from: one of the named kind 2 if there is one, else
// the leader or, with a chance, another member.
void cf::CfPartyInfo::updateLeader() {
    cleanMembers();
    cf::CfObjectActor* leader = PcActorOf(mMembers[0].mObjectId);
    if (leader != 0) {
        leader->mKindFlags |= 0x04000000u;
        mLeaderRow = leader->mDataIndex;
        if ((mFlags & FLAG_NAMED_DROP) == 0 || mDropRow == 0) {
            mDropRow = leader->mDataIndex;
        }
    } else {
        mLeaderRow = 0;
    }
    BdatHeader* bdat = CfBdat::spCurBtlEneListFileData;
    for (s32 i = 0; i < 16; i++) {
        cf::CfObjectActor* member = PcActorOf(mMembers[i].mObjectId);
        if (member != 0) {
            u16 row = member->getDataIndex();
            BdatValue named = getBdatStringColumnValue(bdat, "named", (s32)row);
            u8 kind = named.b;
            if (kind == 2) {
                mDropRow = row;
                mFlags |= FLAG_NAMED_DROP;
                break;
            }
            if (ml::math::mtRand(100) <= 30) {
                if ((mFlags & FLAG_NAMED_DROP) == 0 || mDropRow == 0) {
                    mDropRow = row;
                }
            }
        } else if (mMembers[i].mObjectId != 0) {
            mMembers[i].mObjectId = 0;
        }
    }
}

void CPartsChange_UnlinkParty(reslist<CfPartyInfo*>* list, CfPartyInfo* const* key) {
    _reslist_node<CfPartyInfo*>* sentinel = list->mStartNodePtr;
    _reslist_node<CfPartyInfo*>* next;
    _reslist_node<CfPartyInfo*>* cur = sentinel->mNext;
    while (cur != sentinel) {
        next = cur->mNext;
        if (cur->mItem == *key) {
            _reslist_node<CfPartyInfo*>* prev = cur->mPrev;
            prev->mNext = next;
            next->mPrev = prev;
            cur->mNext = nullptr;
        }
        cur = next;
    }
}
