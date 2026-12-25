// Decompiled TU for kyoshin/cf/object/CfObjectNpc
// NPC object implementation.
//
// CfObjectNpc represents an NPC in the game world. It extends CfObjectMove
// and adds NPC-specific fields and behavior: icon type (from BDAT icon_type),
// relationship meet value (rlt_meet), and a timer for dialogue triggers.
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/object/CfObjectNpc.hpp"
#include "kyoshin/cf/CfResPcImpl.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/code_800F42AC.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include <string.h>

// Singleton manager import via its real owner header.
#include "kyoshin/cf/CfGameManager.hpp"

#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"


// The eight float constants are written at their use sites; MWCC pools them in
// first-use order, then appends the 2^52 double used by the u8->float conversion
// in CObjectParam_loadRow, matching the retail .sdata2 layout.

namespace cf {

class CfResReloadImpl;  // pointer type only; its ctor decl stays in the reserved header

// 0x800BFD48
// heapFlag selects which resource-impl child is allocated into +0xB0 (0x44
// bytes of CfResPcImpl when spawning with full PC resources, 0x20 bytes of
// CfResReloadImpl otherwise).
CfObjectNpc::CfObjectNpc(int heapFlag) {
    if (heapFlag != 0) {
        mRes = new (CfRes_getAllocHandle()) cf::CfResPcImpl(this);
    } else {
        mRes = new (CfRes_getAllocHandle()) cf::CfResReloadImpl(this);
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
    this->release();
}

// 0x800BFE74
int CfObjectNpc::initialize(CfObjectImpl* impl) {
    this->CfObjectModel::initialize(impl);
    mObjectFlags |= OBJ_VISIBLE;
    ((cf::CfObjectMove*)this)->setShadowVisible(1);
    setColiEnabled(1);
    mColi.setBodyColumn(0, 0.6f, 1.8f);
    mColi.mLevel = 0x15E;
    return 1;
}

// 0x800BFEE4
// Per-frame NPC update: decides whether to show the NPC's dialogue bubble
// and advances the trigger timer.
void CfObjectNpc::update() {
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
            CScnItemModelNw4r* model = this->mModel;
            if (model != nullptr) {
                model->mFlags.set(SCN_MODEL_STOP_ONE_FRAME);
            }
            this->updateResource();
            this->updateFade();
            this->mTimer = 0.0f;
            return;   // retail b .L_800C014C (skips the vfunc4 hook)
        }

        // Dialogue-decided path.
        if (gmScene->getFrameDelta() > 0.0f &&
            this->checkStateFlags8(1) != 0 &&
            this->checkStateFlags(1) == 0 &&
            this->checkStateFlags(0x10) == 0 &&
            CUIWindowManager::isBlocking(1) == 0) {
            if (this->mTimer > 0.1f) {
                this->applyStateFlags(3);
                static_cast<cf::CObjectParam*>(this)->CObjectParam_setTargetId(0);
                static_cast<cf::CfObjectModel*>(this)->lookAtNode(nullptr, "JUhead");
                this->mTimer = 0.0f;
            } else {
                // Local forces the scene-pointer load before the slot call,
                // matching retail's r31 hoist.
                CScn* scene = gmScene;
                this->mTimer += scene->getFrameDelta() *
                                static_cast<cf::CfObject*>(this)->getActSpeed() / 30.0f;            }
            resetTimer = false;
        }
    }

    if (resetTimer) {
        this->mTimer = 0.0f;
    }
    // Direct (non-virtual) base call, matching retail's bl.
    this->CfObjectMove::update();
}

// 0x800C016C
// Loads the NPC's display parameters from its BDAT row and pushes them into
// the model through a series of virtual setters. Columns come from the shared
// BDAT column-name table; numeric columns are converted with the classic
// 0x4330 integer-to-double bias constant.
void CfObjectNpc::CObjectParam_loadRow() {
    BdatHeader* fp = CBdat::getInstance()->getFP(mObjectName);

    // Length-probe the name column: if it exceeds 0x1F chars, fall back to
    // the fixed string baked into the column-name table at +0xC.
    if (strlen(getBdatStringColumnValue(
            fp, "name", mDataIndex).str) > 0x1F) {
        static_cast<cf::CObjectParam*>(this)->CObjectParam_setObjectName("OVER");
    } else {
        static_cast<cf::CObjectParam*>(this)->CObjectParam_setObjectName(getBdatStringColumnValue(fp, "name", mDataIndex).str);
    }

    static_cast<cf::CfObject*>(this)->setRunSpeed(25.0f);
    static_cast<cf::CfObjectMove*>(this)->setWalkSpeed(12.5f);

    // Speed column (+0x11): byte payload scaled by the model's current scale.
    // (f32) on the byte is MWCC's builtin u8->float conversion: it subtracts
    // the TU's 2^52 pool double, emitted after the eight float literals above.
    BdatValue col11 = getBdatStringColumnValue(
        fp, "move_speed", mDataIndex);
    static_cast<cf::CfObject*>(this)->setMoveSpeedRate(
        (f32)col11.b /
        *static_cast<cf::CfObject*>(this)->getRunSpeed());

    // Fade column (+0x1C): halfword payload divided by the fade-scale factor.
    BdatValue col1c = getBdatStringColumnValue(
        fp, "scale", mDataIndex);
    static_cast<cf::CfObject*>(this)->setObjScale(
        (f32)col1c.h / 100.0f);

    loadIconType();
}

// 0x800C0314
void CfObjectNpc::loadIconType() {
    BdatHeader* fp = CBdat::getInstance()->getFP(mObjectName);
    u16 row = mDataIndex;
    mIconType = getBdatStringColumnValue(fp, "icon_type", row).b;
}

// 0x800C0368
int CfObjectNpc::getRltMeet() {
    if (mRltMeet == -1) {
        BdatHeader* fp = CBdat::getInstance()->getFP(mObjectName);
        u16 row = mDataIndex;
        // Lazily load the rlt_meet value from the BDAT column on first access.
        const char* v = getBdatStringColumnValue(fp, "rlt_meet", row).str;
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
