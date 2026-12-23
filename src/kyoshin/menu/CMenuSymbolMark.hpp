#pragma once

#include <types.h>
#include <nw4r/lyt.h>
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/IUICf.hpp"
#include "kyoshin/plugin/ocBdat.hpp"  // BdatHeader, getFP (owner)
#include "kyoshin/cf/object/CfObject.hpp"

class CProcess;
class CArrow3D;

struct SymbolMarkEntry {
    SymbolMarkEntry() {
        kindId = 0;
        nameId = 0;
        layout = nullptr;
        visible = false;
        trackObject = false;
        scaleByDistance = false;
        pos = ml::CVec3();
        posSample = nullptr;
    }

    // Releases the mark; the layout and its texture stay for the next one.
    void clear();

    u32 kindId;                 // 0x00 row of SYS_iconlist (icon texture)
    u32 nameId;                 // 0x04 object handle, landmark id or marker row the mark stands for
    nw4r::lyt::Layout* layout;  // 0x08
    bool visible;               // 0x0C drawn by cbRenderBefore
    bool trackObject;           // 0x0D nameId is an object handle: follow the object
    u8 scaleByDistance;         // 0x0E placed in the world and scaled, else slid along the screen
    ml::CVec3 pos;              // 0x10
    ml::CMat34* posSample;      // 0x1C actor pose (CfObject_getPosSample), null: use pos
};

class CMenuSymbolMark : public IUICf, public IWorkEvent, public IScnRender {
public:
    CMenuSymbolMark(CScn* scn);
    virtual ~CMenuSymbolMark();

    static CMenuSymbolMark* create(CProcess* parent, CScn* scene);

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuSymbolMark* sInstance;

    void SymMark_RebuildEntryBuf();
    void SymMark_RebuildIdsA();
    void SymMark_RebuildIdsB();
    void SymMark_AddTouchMark();
    void SymMark_Refresh();
    void SymMark_AddKindMarks();
    void SymMark_SyncBufMarks();
    void SymMark_AddRangeMarks();
    void SymMark_Store(u32 id, const ml::CVec3& pos, ml::CMat34* posSample, bool trackObject, bool raised);
    void SymMark_Place(SymbolMarkEntry* entry, const ml::CVec3& worldIn, ml::CMat34* posSrc, bool raised);

private:
    // False when a mark already stands for this id.
    bool isNewMark(u32 nameId) {
        for (u8 i = 0; i < mEntryCount; i++) {
            SymbolMarkEntry& entry = mEntries[i];
            if (entry.nameId == nameId) {
                return false;
            }
        }
        return true;
    }

    // Stores the mark only while the player is within 30 units.
    void storeNear(u32 id, const ml::CVec3& pos, ml::CMat34* posSample, bool trackObject);

    // Is the point inside the camera's view cone?
    int isInView(const ml::CVec3& pos) const;

    void addMapIconMarks();
    void addShopMarks();
    void addTargetMarks();

    void clearEntries() {
        mEntryCount = 0;
        for (u8 i = 0; i < 16; i++) {
            mEntries[i].clear();
        }
    }

    /* 0x60 */ CScn* mScn; // owning scene
    UnkClass_8045F564 mUnkClass; // 0x64 (size 0x10)

    SymbolMarkEntry mEntries[16]; // 0x74-0x273

    u8 mInitialized; // 0x274 (name-guess: cleared by ctor, set by Init after layouts are built)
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
    u32 mArray4A0[0x80]; // 0x4A0 handles of the getReslistB68 objects
    u32 mIdsACount; // 0x6A0 (entries used in mArray4A0)
    float mIdsATimer; // 0x6A4 frames since the last rebuild
    u32 mArray6A8[0x80]; // 0x6A8 handles of the getReslistBC8 points in view
    u32 mIdsBCount; // 0x8A8 (entries used in mArray6A8)
    float mIdsBTimer; // 0x8AC frames since the last rebuild
    CArrow3D* mRenderItem; // 0x8B0
};
