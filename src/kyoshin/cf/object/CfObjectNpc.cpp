// Decompiled TU for kyoshin/cf/object/CfObjectNpc
// NPC object implementation.
//
// CfObjectNpc represents an NPC in the game world. It extends CfObjectMove
// and adds NPC-specific fields and behavior: icon type (from BDAT icon_type),
// relationship meet value (rlt_meet), and a timer for dialogue triggers.
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/object/CfObjectNpc.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/code_800F42AC.hpp"   // exported ScMain_* / CfCode_* declarations
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include <string.h>

// Singleton manager import via its real owner header.
#include "kyoshin/cf/CfGameManager.hpp"

#include "kyoshin/plugin/ocBdat.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"


// The eight float constants are written at their use sites; MWCC pools them in
// first-use order, then appends the 2^52 double used by the u8->float conversion
// in CObjectParam_UnkVirtualFunc4, matching the retail .sdata2 layout.

namespace cf {

class CfResReloadImpl;  // pointer type only; its ctor decl stays in the reserved header

// 0x800BFD48
// heapFlag selects which resource-impl child is allocated into +0xB0 (0x44
// bytes of CfResPcImpl when spawning with full PC resources, 0x20 bytes of
// CfResReloadImpl otherwise).
CfObjectNpc::CfObjectNpc(int heapFlag) {
    if (heapFlag != 0) {
        cf::CfResPcImpl* mem = (cf::CfResPcImpl*)mtl::MemManager::allocate(0x44, CfRes_getAllocHandle());
        if (mem != NULL) {
            mem = __ct__cf_CfResPcImpl(mem, this);
        }
        mSubObjB0 = mem;
    } else {
        CfResReloadImpl* mem = (CfResReloadImpl*)mtl::MemManager::allocate(0x20, CfRes_getAllocHandle());
        if (mem != NULL) {
            mem = (CfResReloadImpl*)__ct__cf_CfResReloadImpl(mem, this);
        }
        mSubObjB0 = mem;
    }

    // The 0x34 word is an unnamed CObjectParam gap word (cf. CfObjectModel
    // ctor Gap34); the header's unk34 lands at +0x24, so it cannot be used here.
    struct Gap34 { u8 _p00[0x34]; u32 w34; };   // 0x34 (unnamed gap word)
    f32 timerInit = 0.0f;
    int zero = 0;
    s16 invalid = -1;
    reinterpret_cast<Gap34*>(this)->w34 = (u32)zero;
    mIconType = (u8)zero;
    mRltMeet = invalid;
    mTimer = timerInit;
}

// 0x800BFE00
CfObjectNpc::~CfObjectNpc() {
    // Run the model-side cleanup via virtual dispatch (retail vtable slot 0x68).
    this->CfObject_releaseMoveTargets();
}

// 0x800BFE74
int CfObjectNpc::CfObject_initialize(CfObjectImpl* impl) {
    this->CfObjectModel::CfObject_initialize(impl);
    mFlags68 |= 0x100000;
    ((cf::CfObjectMove*)this)->setModelDisplayFlag(1);
    CfObjectMove_setRegionAttached(this, 1);
    ColiSetMoveVec2(_60C_region, 0, 0.6f, 1.8f);
    *(u16*)&_60C_region[0xB2] = 0x15E;
    return 1;
}

// 0x800BFEE4
// Per-frame NPC update: decides whether to show the NPC's dialogue bubble
// and advances the trigger timer.
void CfObjectNpc::CfObject_UnkVirtualFunc4() {
    this->setStateBitMask3();

    bool resetTimer = true;

    // Nothing pending if the global mask is clear AND the NPC is not already
    // in its "meet" state: skip straight to the timer reset below.
    if ((gmGameFlags & 0x9840000) == 0 &&
        this->checkStateFlags8(1) == 0) {
        // fall through to timer reset (resetTimer stays true)
    } else {
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x40000) == 0 &&
            this->checkStateFlags8(1) == 0 &&
            this->checkStateFlags(1) == 0 &&
            this->checkStateFlags(0x10) == 0) {
            // Fast path: flag the model and reset the trigger timer.
            CScnItemModelNw4r* model = this->mSubObj98;
            if (model != nullptr) {
                model->flags7A4 |= 0x80000000;
            }
            this->CfObject_refreshSubB0();
            this->CfObject_updateMoveRate();
            this->mTimer = 0.0f;
            return;   // retail b .L_800C014C (skips the vfunc4 hook)
        }

        // Dialogue-decided path.
        if (gmScene->getFrameDelta() > 0.0f &&
            this->checkStateFlags8(1) != 0 &&
            this->checkStateFlags(1) == 0 &&
            this->checkStateFlags(0x10) == 0 &&
            UIWin_HasPendingUpdate(1) == 0) {
            if (this->mTimer > 0.1f) {
                this->applyStateFlags(3);
                static_cast<cf::CObjectParam*>(this)->CObjectParam_signalActionEnd(0);
                static_cast<cf::CfObjectModel*>(this)->CfObjectModel_bindModelTo(nullptr, "JUhead");
                this->mTimer = 0.0f;
            } else {
                // Local forces the scene-pointer load before the slot call,
                // matching retail's r31 hoist.
                CScn* scene = gmScene;
                this->mTimer += scene->getFrameDelta() *
                                static_cast<cf::CfObject*>(this)->CfObject_getMoveSpeedRate() / 30.0f;            }
            resetTimer = false;
        }
    }

    if (resetTimer) {
        this->mTimer = 0.0f;
    }
    // Direct (non-virtual) base call, matching retail's bl.
    this->CfObjectMove::CfObject_UnkVirtualFunc4();
}

// 0x800C016C
// Loads the NPC's display parameters from its BDAT row and pushes them into
// the model through a series of virtual setters. Columns come from the shared
// BDAT column-name table; numeric columns are converted with the classic
// 0x4330 integer-to-double bias constant.
void CfObjectNpc::CObjectParam_UnkVirtualFunc4() {
    Bdat_GetTable_AA34();
    u8* fp = (u8*)getFP(mObjectName);

    // Length-probe the name column: if it exceeds 0x1F chars, fall back to
    // the fixed string baked into the column-name table at +0xC.
    if (strlen((const char*)getBdatStringColumnValue(
            fp, "name", unk8C_3)) > 0x1F) {
        static_cast<cf::CObjectParam*>(this)->CObjectParam_setObjectName("OVER");
    } else {
        static_cast<cf::CObjectParam*>(this)->CObjectParam_setObjectName((const char*)getBdatStringColumnValue(fp, "name", unk8C_3));
    }

    static_cast<cf::CfObject*>(this)->CfObject_setMoveValue(25.0f);
    static_cast<cf::CfObjectMove*>(this)->CfObjectMove_recordMoveValue(12.5f);

    // Speed column (+0x11): byte payload scaled by the model's current scale.
    // (f32) on the byte is MWCC's builtin u8->float conversion: it subtracts
    // the TU's 2^52 pool double, emitted after the eight float literals above.
    u32 col11 = getBdatStringColumnValue(
        fp, "move_speed", unk8C_3);
    static_cast<cf::CfObject*>(this)->CfObject_setMoveScale(
        (f32)*(u8*)&col11 /
        *(f32*)static_cast<cf::CfObject*>(this)->CfObject_getMoveRateScale());

    // Fade column (+0x1C): halfword payload divided by the fade-scale factor.
    u32 col1c = getBdatStringColumnValue(
        fp, "scale", unk8C_3);
    static_cast<cf::CfObject*>(this)->CfObject_setObjScale(
        (f32)*(u16*)&col1c / 100.0f);

    loadIconType();
}

// 0x800C0314
void CfObjectNpc::loadIconType() {
    Bdat_GetTable_AA34();
    u8* fp = (u8*)getFP(mObjectName);
    u16 row = unk8C_3;
    // Read the icon_type column value (return value's low byte holds it).
    const char* v = (const char*)getBdatStringColumnValue(fp, "icon_type", row);
    mIconType = *(const u8*)&v;
}

// 0x800C0368
s16 CfObjectNpc::getRltMeet() {
    if (mRltMeet == -1) {
        Bdat_GetTable_AA34();
        u8* fp = (u8*)getFP(mObjectName);
        u16 row = unk8C_3;
        // Lazily load the rlt_meet value from the BDAT column on first access.
        const char* v = (const char*)getBdatStringColumnValue(fp, "rlt_meet", row);
        // Pointer's low halfword holds the rlt_meet id (deref form, not a
        // cast: MWCC emits the retail stw+lha memory round-trip; a (s16)
        // cast folds to a direct sth).
        mRltMeet = *(const s16*)&v;
    }
    return mRltMeet;
}

/**
 * Returns the NPC icon type byte.
 * This value comes from the icon_type BDAT column and is stored at offset 0x71C.
 */
int CfObjectNpc::getIconType() {
    return mIconType;
}

} // namespace cf
