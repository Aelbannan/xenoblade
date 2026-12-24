#pragma once

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/KyoshinHeap.hpp"

#include <types.h>
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/util/FixStr.hpp"  // ml::FixStr<64> for Tok_FormatStr (matches IResInfo.hpp)
#include "monolib/mpfsys/code_8047BB54.hpp"
#include "monolib/scn/UnkClass_8047CD0C.hpp"
#include "kyoshin/cf/CfResInstPtr.hpp"
#include "kyoshin/cf/CfRes.hpp"
namespace cf { class IResInfo; }
class IScnEnvCtl;  // env-light controller interface (libs/monolib/src/scn/IScnEnvCtl.hpp)

class CScn;
class CScnItemId;
class CView;

// External imports used by CfObjectMap.cpp: retail Fv/unmangled symbols
// are declared with their verbatim mangled names (PLAN.md §17.6).
// ---------------------------------------------------------------------------




#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"

namespace cf {
    class CfObjectMap;
}

namespace cf {
class CfMapEffectManager;
}

extern "C" {
    int Tok_FormatStr(ml::FixStr<64>& buf, u32 packed, int prefixFlag, int suffixFlag);

    // getBdatStringColumnValue: canonical decl in plugin/ocBdat.hpp.




}
u32 getReloadParam2();
u32 getReloadParam1();

// Real C++ declaration from monolib/scn/CScnTimeApi.hpp.

// ---- data symbols
extern CView* gmCurrentView;     // global scene object (secondary)

namespace cf {
    //size: 0x2F50
    class CfObjectMap : public CfObjectModel {
    public:
        u8 field_0xC4[0xDC - 0xC4];        // 0xC4-0xDB (0x0-0xC3: CfObjectModel)
        // Resource data of the loaded map; the memory belongs to KyoshinHeap or the resource cache.
        void* mIdData;                     // 0xDC
        void* mMpfData;                    // 0xE0
        void* mLodData;                    // 0xE4
        void* mLgtEnvData;                 // 0xE8
        CScnItemId* mIdItem;            // 0xEC map collision item (CScn::createItemId)
        UnkClass_8047BB54 mMpf;      // 0xF0-0x2F2B
        UnkClass_8047CD0C mNodePool;    // 0x2F2C-0x2F37 node-pool owner
        u32 mMapId;                  // 0x2F38 packed map id
        IScnEnvCtl* mEnvLgtCtrl;          // 0x2F3C map env-light controller
        u8 mHasLod;                   // 0x2F40
        bool mDimLight;                    // 0x2F41 darker light written while game flag 0x2000000 is set (name-guess)
        u8 field_0x2F42[2];                // 0x2F42-0x2F43
        u32 mSettleFrames;                 // 0x2F44 frames after loading in which LOD and light apply at once (name-guess)
        float mPlaySpeed;                  // 0x2F48 factor on the frame time (name-guess)
        u8 field_0x2F4C[0x2F50 - 0x2F4C];  // 0x2F4C-0x2F4F

        // Inline ctor (retail inlines it into spawnMaskedObject's 0x200 case).
        CfObjectMap()
            : mIdData(0), mMpfData(0), mLodData(0), mLgtEnvData(0), mIdItem(0),
              mMapId(0), mEnvLgtCtrl(0), mHasLod(0), mPlaySpeed(1.0f) {}

        // Key function: the out-of-line dtor puts __vt__Q22cf11CfObjectMap in
        // this TU (retail .data 0x80529128). It re-runs the 0x68 teardown
        // (cleanup) through the vtable before the members and base go.
        virtual ~CfObjectMap();

        // CfObject / CfObjectModel slot overrides (base slot names).
        virtual int CfObject_initialize(CfObjectImpl* impl);            //0x58 resolve the bound map id
        virtual void CfObject_UnkVirtualFunc3();                        //0x5C clear map state
        virtual void CfObject_UnkVirtualFunc4();                        //0x60 dispatch map state
        virtual void CfObject_releaseMoveTargets();                     //0x68 release map resources
        virtual void CfObject_UnkVirtualFunc7(const ml::CVec3* vec);                        //0x6C
        virtual int CfObject_isMoveActiveNow();                        //0x74 map ready (CfGameManager.cpp)
        virtual void CfObject_pushRefreshValue(float f);                //0x88
        virtual void setPointEnabled(int flag);                         //0x158 map visibility
        virtual void* CfObjectModel_checkTargetNode(void* packedId);    //0x18C load map by packed id
        virtual void CfObjectModel_setMono(u32 enable); //0x190 red-mono flag (also map effect / LOD filter)

        void refreshRegion();
        void updateNone();
        int resolveResource(u32 a, u32 b);
        void updateEvents();
        void updateFrame();
    };
} // namespace cf
