#pragma once

#include <types.h>
#include <nw4r/lyt.h>
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/IUICf.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/object/CfObject.hpp"

class CProcess;
class CArrow3D;
namespace cf {
class CfObjectPoint;
}

struct SymbolMarkEntry {
    SymbolMarkEntry() {
        icon = 0;
        targetId = 0;
        layout = nullptr;
        visible = false;
        trackObject = false;
        scaleByDistance = false;
        pos = ml::CVec3();
        anchorMtx = nullptr;
    }

    // Releases the mark; the layout and its texture stay for the next one.
    void clear();

    u32 icon;                 // 0x00 a CMenuSymbolMark::Icon
    u32 targetId;                 // 0x04 object handle, row of the enemy or row of the marker
    nw4r::lyt::Layout* layout;  // 0x08
    bool visible;               // 0x0C drawn by cbRenderBefore
    bool trackObject;           // 0x0D targetId is an object handle: follow the object
    u8 scaleByDistance;         // 0x0E placed in the world and scaled, else slid along the screen
    ml::CVec3 pos;              // 0x10
    ml::CMat34* anchorMtx;      // 0x1C the point of the object above which it stands, null: use pos
};

class CMenuSymbolMark : public IUICf, public IWorkEvent, public IScnRender {
public:
    // Rows of SYS_iconlist, after what they are used for. name-guess
    enum Icon {
        ICON_PLAYER = 1, // this one and the others without a use here are of CMiniMap
        ICON_CAMERA = 2,
        ICON_MAP_JUMP = 3,
        ICON_STORY_QUEST = 5,
        ICON_STORY_TARGET = 7,
        ICON_ACTIVE_QUEST = 8,
        ICON_QUEST = 9,
        ICON_NEW_QUEST = 10, // one that can be taken
        ICON_SHOP = 12,
        ICON_LANDMARK = 14,
        ICON_MAP = 15,
        ICON_TARGET = 16,
        ICON_NPC_17 = 17, // CfObjectNpc::getIconType 9 and 13, and KIND_HUMAN_NPC
        ICON_NPC_18 = 18, // getIconType 2
        ICON_ENEMY = 20,
        ICON_POINT_10 = 21, // CfObjectPoint::CF_OBJECT_POINT_KIND_10, and so on
        ICON_POINT_11 = 22,
        ICON_POINT_SYMBOL_MARK = 23,
        ICON_POINT_15 = 24
    };

    CMenuSymbolMark(CScn* scn);
    virtual ~CMenuSymbolMark();

    static CMenuSymbolMark* create(CProcess* parent, CScn* scene);

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuSymbolMark* sInstance;

    void collectMarkerRows();
    void collectNpcs();
    void collectPoints();
    void addStoryTargetMark();
    void addStoryNpcMark(u16 marker);
    void addStoryMark(cf::CfObject* object, bool trackObject);
    void refresh();
    void addPointMarks();
    void addMarkerRowMarks();
    void addQuestGiverMarks();
    void store(u32 icon, const ml::CVec3& pos, ml::CMat34* anchorMtx, bool trackObject, bool raised);
    void place(SymbolMarkEntry* entry, const ml::CVec3& worldIn, ml::CMat34* anchorMtx, bool raised);

private:
    // False when a mark already stands for this id.
    bool isNewMark(u32 targetId) {
        for (u8 i = 0; i < mEntryCount; i++) {
            SymbolMarkEntry& entry = mEntries[i];
            if (entry.targetId == targetId) {
                return false;
            }
        }
        return true;
    }

    // Stores the mark only while the player is within 30 units.
    void storeNear(u32 icon, const ml::CVec3& pos, ml::CMat34* anchorMtx, bool trackObject);

    // The same for a place that is no object and has no matrix. Two steps, each fills in one argument: inferred
    // from the inline depth of the four calls in addMarkerRowMarks. What each step fills in is a guess.
    void storeNear(u32 icon, const ml::CVec3& pos, bool trackObject) {
        storeNear(icon, pos, nullptr, trackObject);
    }
    void storeNear(u32 icon, const ml::CVec3& pos) {
        storeNear(icon, pos, false);
    }

    // The objects of the two id lists; null when the object is gone.
    cf::CfObject* getNpc(u32 i) const;
    cf::CfObject* getPoint(u32 i) const;

    // Is the point inside the camera's view cone?
    bool isInView(const ml::CVec3& pos) const;

    void addMapIconMark(cf::CfObjectPoint* object);
    void addShopMarks();
    void addTargetMarks();

    void clearEntries() {
        mEntryCount = 0;
        for (u8 i = 0; i < 16; i++) {
            mEntries[i].clear();
        }
    }

    /* 0x60 */ CScn* mScn; // owning scene
    CLayoutRegion mMemRegion; // 0x64 (size 0x10)

    SymbolMarkEntry mEntries[16]; // 0x74-0x273

    u8 mInitialized; // 0x274 the layouts are built (name-guess)
    u8 mEntryCount; // 0x275
    float mTimer; // 0x278
    BdatHeader* mMarkerFP; // 0x27C this map's markerlistNNNN
    BdatHeader* mScMarkerFP; // 0x280 scmarkerlist
    BdatHeader* mIconFP; // 0x284 SYS_iconlist
    BdatHeader* mQuestFP; // 0x288 this map's quest table
    u32 mMarkerMaxRow; // 0x28C last row of mMarkerFP
    u32 mQuestFirstRow; // 0x290
    u32 mQuestEndRow; // 0x294
    u32 mMarkerRows[0x80]; // 0x298 rows of mMarkerFP whose conditions hold
    u32 mMarkerRowCount; // 0x498
    float mMarkerTimer; // 0x49C frames since the last rebuild
    u32 mNpcIds[0x80]; // 0x4A0 handles of the people
    u32 mNpcCount; // 0x6A0 (entries used in mNpcIds)
    float mNpcTimer; // 0x6A4 frames since the last rebuild
    u32 mPointIds[0x80]; // 0x6A8 handles of the points and areas in view
    u32 mPointCount; // 0x8A8 (entries used in mPointIds)
    float mPointTimer; // 0x8AC frames since the last rebuild
    CArrow3D* mArrow; // 0x8B0
};
