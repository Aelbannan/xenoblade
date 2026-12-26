#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/ResToken.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// The impl of an NPC, with its effect table and its mouth scale.

// name-guess: files of the NPCs with a mouth scale of their own.
const char* NpcResNames[10] = {
    "np02030", "np63010", "np66010", "np67010", "np71010",
    "np73010", "np76010", "np77010", "np81010", "np45080",
};

// name-guess: the mouth scale for each name of NpcResNames.
static const f32 sNpcMouthScales[10] = {
    0.4f, 0.4f, 0.4f, 0.4f, 0.4f,
    0.4f, 0.4f, 0.4f, 0.4f, 0.1f,
};

// Human NPCs have a voice. The file of the NPC may be one with its own mouth scale.
void cf::CfObjectImplNpc::init()
{
    mMouthScaleIndex = -1;
    CfObjectImplMove::init();
    if ((mMoveObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) != 0) {
        mVoice.attachOwner(mMoveObject);
    }
    if (mMoveObject != nullptr) {
        const char* name = formatResToken((u32)mMoveObject->mResToken)->c_str();
        for (u32 i = 0; i < 10; i++) {
            if (strstr(name, NpcResNames[i]) != nullptr) {
                setFlags(cf::CfObjectImpl::FLAG_OWN_MOUTH_SCALE, true);
                mMouthScaleIndex = (s16)i;
                break;
            }
        }
    }
}

// Per-frame update: mouth scale and position of the voice.
void cf::CfObjectImplNpc::update()
{
    if (mMoveObject != nullptr) {
        updateTalkWindow();
        if (mMoveObject->mModelData != nullptr) {
            if (mMouthScaleIndex >= 0) {
                mMoveObject->mModel->setMouthScale(sNpcMouthScales[mMouthScaleIndex]);
            }
            if ((mMoveObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) != 0) {
                mVoice.updatePosition();
            }
        }
    }
}

void cf::CfObjectImplNpc::updateTalkWindow() {}

// From scenario 0x167 on, the model of Fiora as a Mechon has no node "core", as in
// CfObjectImplPc::onModelReady.
void cf::CfObjectImplNpc::onModelReady()
{
    CfObjectImplMove::onModelReady();
    u32 kind;
    u32 charaId;
    u32 variant;
    u32 part;
    unpackToken(mMoveObject->mResToken, &kind, &charaId, &variant, &part);
    if (kind == RES_KIND_MODEL_PC && charaId == cf::CHARA_FIORA_MECHON) {
        if (cf::CfGameManager::getStoryProgress() >= 0x167) {
            mMoveObject->mModel->setNodeVisible("core", 0);
        }
    }
}

cf::CfObjectImplNpc::~CfObjectImplNpc() {}

cf::CCharEffect* cf::CfObjectImplNpc::getCharEffect() { return &mEffect; }

void cf::CfObjectImplNpc::addModelCallback() {}

void cf::CfObjectImplNpc::release() {}

void cf::CfObjectImplNpc::vfuncA8(const ml::CVec3* vec) {}
