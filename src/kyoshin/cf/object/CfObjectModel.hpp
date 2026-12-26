#pragma once

#include <types.h>
#include "kyoshin/cf/object/CfObject.hpp"
class CScnItemModelNw4r;
class CScnItemAnim;
struct ActParamStream;
#include "monolib/math/CVec3.hpp"

namespace nw4r {
namespace g3d {
struct ResMdlData;  // forward decl (full type in nw4r/g3d/res/g3d_resmdl.h)
struct ResFileData;
class ScnMdlSimple; // owner of the world-matrix array at +0xEC
}
}

#include "libs/monolib/src/scn/CScnEffectActNw4r.hpp"

namespace cf { class CfResImpl; class CfObjectEff; }

namespace cf {
    //min size: 0xbe
    class CfObjectModel : public CfObject {
    public:
        virtual ~CfObjectModel();
        // Slots of its own, 0x178..0x1C4. Names are name-guesses from the
        // bodies and the script functions (plugin/ocUnit.cpp).
        virtual void releaseModel();  //0x178
        virtual void releaseMotion();  //0x17C (empty here)
        virtual const char* getModelName();  //0x180
        // Motion data (.mca) used while a weapon is drawn, and of the weapon.
        virtual ActParamStream* getBattleMotionData();  //0x184
        virtual ActParamStream* getWeaponMotionData();  //0x188
        // Ask for the model with this packed id; what CfResImpl::requestModel
        // answers. CfObjectMap loads a map here.
        virtual int requestModel(u32 id);  //0x18C
        virtual void setMono(u32 enable);  //0x190
        virtual bool isMono();   //0x194
        // Two more factors on the opacity: near the camera, far from the player.
        virtual float getCameraAlpha();  //0x198
        virtual void setCameraAlpha(float alpha); //0x19C
        virtual float getRangeAlpha(); //0x1A0
        virtual void setRangeAlpha(float alpha); //0x1A4
        // Turn the head to a position, or to a node of another object. With
        // keepLookAtNode the target stays until it is taken back with null.
        virtual void lookAt(const ml::CVec3* pos); //0x1A8
        virtual void lookAtNode(cf::CfObject* other, const char* node); //0x1AC
        virtual void keepLookAtNode(cf::CfObject* other, const char* node); //0x1B0
        virtual void setLookAtTurn(int flag) { mLookAtTurn = flag; } //0x1B4 (script lookAt, last argument)
        virtual CfObjectModel* getLookAtObject(); //0x1B8
        virtual void removeEffect(CfObjectEff* effect); //0x1BC
        virtual void setWeaponVisible(int visible); //0x1C0 (script dispWeapon)
        virtual bool isWeaponVisible(); //0x1C4

        // name-guess: ambient light colour of the model with full alpha, the tint of the effects spawned for it.
        inline void getAmbientColor(ml::CCol4& color) const;

        nw4r::g3d::ResFileData* mModelData; // 0x90 model file
        ActParamStream* mMotionData; // 0x94 .mca file
        CScnItemModelNw4r* mModel;   // 0x98
        CScnItemAnim* mMotion;       // 0x9C motions of the .mca file (initMcaFile)
        float mTransparency;         // 0xA0 0 opaque .. 1 gone
        // Factors on the opacity (updateTransparency multiplies all of them).
        float mAppearAlpha;          // 0xA4 appear and disappear
        float mCameraAlpha;          // 0xA8 near the camera
        float mRangeAlpha;           // 0xAC far from the player
        cf::CfResImpl* mRes;         // 0xB0 loads the files (CfResObjImpl/CfResPcImpl/CfResReloadImpl/CfResTboxImpl)
        cf::CfObjectModel* mLookAtObject; // 0xB4 looked at: object and node
        const char* mLookAtNode;     // 0xB8
        u8 mKeepLookAt;       // 0xBC
        u8 mLookAtTurn;       // 0xBD
        IEffectAct* mSavedEffectActs; // 0xC0 effects kept while the model changes (detachEffects)
    CfObjectModel();
    int initialize(CfObjectImpl* impl);
    void release();
    void setImpl(CfObjectImpl* impl);
    virtual u32 getKindFlags() override;
    ml::CVec3* getPosVector();

    void setPos(const ml::CVec3* vec);

    void setRot(const ml::CVec3* vec);
    void snapRotY(float value);
    void setRotYDeg(float deg);
    void snapRotYDeg(float amount);
    void setRotY(float value);

    float getRotYDeg();
    const char* getObjectName();
    void setVisible(int flag); //0x158
    void warp(const ml::CVec3* vec);
    void setTransparency(float value);
    bool isVisible() override;
    float getRotY();
    // Overrides of CfObject.
    void setPosXZ(float a, float b);           //0xA0
    ml::CVec3* getModelPos();                  //0xB0
    ml::CVec3* getRot();              //0xC0
    void setObjScale(float value);        //0xDC
    float getObjScale();                  //0xE0
    ml::CMat34* findNodeMatrix(const char* name) const;  //0x120
    ml::CMat34* getNodeMatrix(u32 idx) const;     //0x124
    ml::CMat34* getMoveNodeMatrix();     //0x128
    ml::CMat34* getEffectPointMatrix(int pointId) const;           //0x12C
    float getHeight() const;                     //0x130
    void setDrawEnabled(int flag);           //0x15C
    bool isModelShown();                    //0x164
    float getTransparency();                    //0x16C
    void setAppearAlpha(float value);         //0x170
    float getAppearAlpha();                   //0x174
    void showModel(u32 flag);
    bool isLookingAt();
    void setModel(CScnItemModelNw4r* model);
    void resetAmbientColor();
    void setAmbientColor(const f32* rgb);
    IEffectAct* getEffectAct();
    void detachEffects();
    void releaseModelAndMotion();
    CScnItemModelNw4r* getSubModel() { return mModel; }
    };
}

// Nodes a weapon can hang on (CfBdat string table): number of a node name,
// 0 or less when there is none, and the name for a number.
int findWeaponMount(const char* name);
const char* getWeaponMountName(u16 index);

// The object as one that can move, or null.
namespace cf { class CfObjectMove; }
cf::CfObjectMove* getMoveObject(cf::CfObject* object);

inline bool cf::CfObjectModel::isWeaponVisible() { return (mObjectFlags & OBJ_WEAPON_VISIBLE) != 0; }
inline cf::CfObjectModel* cf::CfObjectModel::getLookAtObject() { return this->mLookAtObject; }
inline float cf::CfObjectModel::getRangeAlpha() { return this->mRangeAlpha; }
inline float cf::CfObjectModel::getCameraAlpha() { return this->mCameraAlpha; }
