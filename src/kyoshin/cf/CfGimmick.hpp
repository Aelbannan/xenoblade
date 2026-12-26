#pragma once

#include "kyoshin/CUIWindowManager.hpp"
#include <types.h>
#include "monolib/math/CMat34.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"

class CfObjectManager;
namespace cf { class CfObjectMove; class CActParamAnimGame; }

// Marker of a gimmick, a point with a name on it; it exists while the player is near. name-guess
struct CfGimmickMarker {
    cf::CfObjectPoint* mObject;

    void remove();
    // `msgId` and `column` choose the name, as in CfGimmick::lookupName; `kind` is that of the point object.
    void updateNearPlayer(const ml::CVec3* point, s32 msgId, f32 radius, s32 column, s32 kind);
};

namespace cf {

class CfGameManager;

// Area of a gimmick (0x48).
struct CfGimmickCollider {
    // name-guess: rows of gGimmickCheckers.
    enum Kind {
        KIND_EVERYWHERE = 0, // no size in the table: every point is in it
        KIND_CYLINDER = 1,
        KIND_TILTED_CYLINDER = 2,
        KIND_BOX = 3,
        KIND_ROTATED_BOX = 4
    };

    /* 0x00 */ ml::CMat34 matrix;  // from the world into the area
    /* 0x30 */ f32 extents[4];  // radius or half the width, height above the position, depth below it (negative),
                                // half the length (0 for a cylinder)
    /* 0x40 */ f32 distance;    // of the corner from the position, squared; used by the tilted and rotated kinds
    /* 0x44 */ u32 kind;        // Kind

    void BuildColliderMtx(const ml::CVec3* position, const ml::CVec3* rotation);
};

class CfGimmick : public IObjectInfo {
public:
    // One per derived class.
    enum GimmickType {
        GIMMICK_OBJECT = 1,
        GIMMICK_LOCK = 2,
        GIMMICK_ELV = 3,
        GIMMICK_WARP = 4,
        GIMMICK_JUMP = 5,
        GIMMICK_ITEM = 6,
        GIMMICK_ENE = 7,
        GIMMICK_SAVE_OFF = 8,
    };

    // name-guess: bits of mRectype (bdat "rectype"); the types add their own, named after their use.
    enum RectypeFlag {
        RECT_TOUCH = 0x1, // the player must touch the marker outside of battle
        RECT_FACING = 0x4, // the player must face the gimmick
        RECT_LEADER = 0x10, // of the party only the leader counts
        RECT_TOGGLE = 0x20, // touched as well, works again and again
        RECT_TRIGGER_TOUCH = 0x21,
        RECT_ENEMIES = 0x40, // an enemy in the area triggers it
        RECT_ENEMIES_AND_PARTY = 0x80, // an enemy or the party
        RECT_SET = 0x8000 // set by the code, not in the table: the area counts though no other bit is there
    };

    // name-guess: what a gimmick does with its LOD models (bdat "LODtype", "ct", "aType").
    enum LodAttr {
        LOD_PLAY = 0x1,
        LOD_PLAY_BACK = 0x2,
        LOD_JUMP = 0x4, // to the last frame, with PLAY_BACK to the first
        LOD_NO_LOOP = 0x8,
        LOD_STOP = 0x10,
        LOD_SCROLL = 0x20,
        LOD_WEATHER = 0x40 // changes the weather area, says nothing about the animation
    };

    // name-guess: bits of the bdat column "EFATR".
    enum EffectAttr {
        EFFECT_SHOW_MARKER = 0x1,
        EFFECT_HIDE_MARKER = 0x2,
        EFFECT_RELEASE = 0x4,
        EFFECT_AT_GIMMICK = 0x10, // placed at the gimmick
        EFFECT_STAYS = 0x20, // still there when the map is entered again
        EFFECT_FADE_OUT = 0x40,
        EFFECT_RESET_PARTY_MOVES = 0x80
    };

    CfGimmick();
    virtual ~CfGimmick();                                        // +0x08
    virtual void releaseEffect(CfObjectEff* eff);                // +0x0C
    virtual void update();                             // +0x10 (per-frame update; base no-op)
    virtual void scriptStart();                                  // +0x14, script setGimmick(id, 0)
    virtual void scriptStop();                                   // +0x18, script setGimmick(id, 1)
    virtual void scriptFinish();                                 // +0x1C, script setGimmick(id, 2)
    virtual void updateColliderMatrix();               // +0x20

    /* 0x04 */ ml::CVec3 mPos;  // bdat area position (LoadBdatAreaPos)
    /* 0x10 */ ml::CVec3 mRot;  // bdat area rotation (LoadBdatAreaRotation)
    /* 0x1C */ CfGimmickCollider mCollider;  // area collider (updateColliderMatrix)
    /* 0x64 */ u16 mRowId;       // row in the bdat table; also the gimmick's save flag (FLAG_GIMMICK + id)
    /* 0x66 */ u16 mRectype;     // RectypeFlag
    /* 0x68 */ u16 mMapObjId;    // mapOBJ
    /* 0x6A */ u16 mMsgId;       // MSGID
    /* 0x6C */ u16 mStoryMin;    // S_FLG_MIN: story progress from which the gimmick works
    /* 0x6E */ u16 mStoryMax;    // S_FLG_MAX: and up to which it does
    /* 0x70 */ u8 mLod[4];       // LOD model ids (meaning per gimmick type)
    /* 0x74 */ u32 mStateFlags;  // StateFlag of the gimmick type
    /* 0x78 */ CfObjectEff* mEffectObj;  // name-guess: running effect; its mListener points back here
    /* 0x7C */ CfGimmickMarker mMarker;     // name-guess
    /* 0x80 */ u16 mSoundHandle;
    /* 0x82 */ u16 mGimmickType;  // GimmickType

    // True when the player has touched the marker `obj`. name-guess
    bool isTouched(const CfObjectPoint* obj);
    void StopManagedSound();
    // Bdat area loaders: read this gimmick's row (mRowId) from the file
    // data in *holder. The second argument is not used.
    void LoadBdatAreaPos(f32* out, CBdat* bdat, BdatHeader** holder);
    void LoadBdatAreaExtents(CfGimmickCollider* out, CBdat* bdat, BdatHeader** holder);
    void LoadBdatClAreaExtents(CfGimmickCollider* out, CBdat* bdat, BdatHeader** holder);
    void LoadBdatAreaRotation(f32* out, CBdat* bdat, BdatHeader** holder);
    // Indexed variants: stamp the area letter ('A' + index) into the shared
    // column names first.
    void LoadBdatAreaPosIndexed(f32* out, CBdat* bdat, BdatHeader** holder, int index);
    void LoadBdatAreaExtentsIndexed(CfGimmickCollider* out, CBdat* bdat, BdatHeader** holder, int index);
    void LoadBdatAreaRotationIndexed(f32* out, CBdat* bdat, BdatHeader** holder, int index);
    void releaseEffectObj(); // name-guess
    void setEffectSpeed(float speed);

    // Make the map use the weather of `area` instead of its own while `enable` is set. name-guess
    void setWeatherArea(int enable, u32 area);

    bool testFlag(u32 mask) const { return (mStateFlags & mask) != 0; }

    static u32 playSoundAtPos(u16 id, const ml::CVec3* pos);
    static u32 playSoundAtPosInRange(u16 id, const ml::CVec3* pos, f32 range);
    static void updatePartyState(const CfObjectPoint* touched, s32 skipPc1, s32 skipPc2);
    static void initPartyGlobals();
    static void setRowOffset(u32 value);
    static bool isNamedDefeated(u16 flag);
    static bool isFlagSet(u16 flag);
    static void setFlag(u32 id, u32 value);
    static int checkTriggerGated(u32 mask, CfGimmickCollider* collider, const ml::CVec3* point,
                                 const f32* rot, const CfObjectPoint* marker);
    static int queryTrigger(u32 mask, CfGimmickCollider* collider, const ml::CVec3* point, const f32* rot,
                            const CfObjectPoint* marker);
    // Set flags of CGimmickGlobal for this frame. name-guess
    static void freezeActors();      // no control, menu or map jump; enemies and party stand still
    static void forbidControl();     // nor menu or map jump
    static void setLockActive();
    static void forbidArtsAndMenu(); // nor map jump
    static void forbidMapJump();
    static void forbidMenu();
    static void setNaviOff();
    static void forbidSave();
    static void hidePartyInCamEvent();
    // Fade the three players out or in over `frames`; 0 at once. name-guess
    static void fadeOutParty(float frames);
    static void fadeInParty(float frames);
    // Whether every enemy of the group is dead (or absent). name-guess, as is updatePartyState.
    static bool isEnemyGroupDead(u32 groupId);
    static CfObjectPoint* spawnNamedObject(const char* name, int kind, const ml::CVec3* point);
    // Opens a window with the text of row `msgId`; returns 0 while another window is open.
    static int postName(int msgId);
    static bool isMessageSystemBusy();
    // Text of row `msgId`, column "name1" + `column`.
    static const char* lookupName(int msgId, int column);
    static bool checkAlways(CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center);
    static bool checkCylinderXZ(CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center);
    static bool checkCylinderLocal(CfGimmickCollider* collider, const ml::CVec3* point,
                                  const ml::CVec3* center);
    static bool checkBoxExtent(CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center);
    static bool checkBoxLocal(CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center);
};

} // namespace cf

#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"


class CfObjectManager;
#include "kyoshin/cf/CfObjectManager.hpp"

// Small-data globals accessed by CfGimmick-region helpers (@sda21 loads/stores).
// Marker object the player has touched this frame.
extern const cf::CfObjectPoint* gGimmickTouchedObject;
// name-guess: bits of gGimmickPartyFlags; GIMMICK_PARTY_SKIP_PC1 and _PC2 are the arguments of updatePartyState,
// GIMMICK_PARTY_SKIP_LEADER is never set.
enum GimmickPartyFlag {
    GIMMICK_PARTY_NOT_IN_BATTLE = 0x1,
    GIMMICK_PARTY_PLAYER_READY = 0x2,
    GIMMICK_PARTY_EVENT = 0x4,
    GIMMICK_PARTY_SCREEN_FADED = 0x8,
    GIMMICK_PARTY_SKIP_LEADER = 0x10,
    GIMMICK_PARTY_SKIP_PC1 = 0x20, // party member 1 does not count for triggers
    GIMMICK_PARTY_SKIP_PC2 = 0x40
};
// Set every frame by CfGimmick::updatePartyState.
extern u32 gGimmickPartyFlags;
// First row of the object gimmick table minus 1; written only. name-guess
extern u32 gGimmickRowOffset;
extern float gGimmickMoveRateScale;
// Handle of the ambient sound that belongs to a gimmick's weather area.
extern u16 gGimmickEnvSound;
// LOD models the player collides with (all but the lifts); swapped into the collision query. name-guess
extern int gGimmickLodSeenBits[10];

// Position of the leading player.
extern ml::CVec3 gGimmickPlayerPos;

// How far the screen is faded in (1 minus the alpha of the fade colour).
extern f32 gGimmickFadeRate;

// Column names that several gimmick tables share.
extern char* gGimmickBdatColumns[];
// Shown in place of a text that is not in the table.
extern const char* gGimmickFallbackName[2];

// Whether `point` is in the area; one function per CfGimmickCollider::Kind.
typedef bool (*CfGimmickChecker)(cf::CfGimmickCollider*, const ml::CVec3*, const ml::CVec3*);
extern CfGimmickChecker gGimmickCheckers[];
// Facing of the leading player.
extern f32 gGimmickPlayerRotY;


// Buffer for the messages of the gimmicks.
extern char gGimmickMessageBuffer[128];
