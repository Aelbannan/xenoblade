#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "nw4r/g3d/res/g3d_resanmchr.h"
#include "nw4r/g3d/res/g3d_resmdl.h"

class CScn;
class CScnItemAnim;
struct CScn80496B0C;
class CScnItemModelNw4r;
struct CScnChild80496B0C;
struct CScnNode80496B0C;
struct CScnChrAnmListener;
namespace nw4r { namespace g3d { class AnmObjChrBlend; class AnmObjChrRes; class ScnMdl; struct ChrAnmResult; } }

// Leaf node reached via child->field_0x84: one chr-animation binding record.
struct CScnNode80496B0C {
    CScnNode80496B0C() : field_0x2(0) {}

    nw4r::g3d::ResAnmChr GetResAnm() const { return mResAnm; }

    s16 field_0x0;                        // +0x00 bind index
    u16 field_0x2;                        // +0x02 flags
    f32 field_0x4;                        // +0x04
    f32 field_0x8;                        // +0x08
    f32 field_0xC;                        // +0x0C normalized weight
    nw4r::g3d::AnmObjChrRes* field_0x10;  // +0x10 animation object
    nw4r::g3d::ResAnmChr mResAnm;         // +0x14 animation being played
    CScnItemAnim* field_0x18;             // +0x18 owning item anim
    f32 field_0x1C;                       // +0x1C
    f32 field_0x20;                       // +0x20 anm scale factor
    f32 field_0x24;                       // +0x24
    u16 field_0x28;                       // +0x28 counter stamp
};

// Child object: node pointers at +0x84 / +0x88 / +0x8C plus anim/scale state.
struct CScnChild80496B0C {
    CScnChild80496B0C();
    ~CScnChild80496B0C(); // releases the bound nodes (inlined into ~CScn80496B0C)

    void RefreshTag(CScnItemAnim* tag);
    u32 BindChrAnim(nw4r::g3d::ResAnmChr chr, nw4r::g3d::AnmObjChrRes* pAnmObj, CScnItemAnim* tag,
                    u32 value, u32 flag);
    void StepBlendWeight(f32 rate);
    void AdvanceChrAnims(ml::CVec3* outDelta, ml::CVec3* vecB, ml::CVec3* vecC, u32 arg);
    inline void ReleaseNode(CScnChild80496B0C* walk, CScnNode80496B0C* node);

    bool HasHead() const { return field_0x84[0] != NULL; }
    // Bit 2 of the head node's flags: set once CrossfadeStep has bound it.
    u32 IsHeadStepped() const {
        const CScnNode80496B0C* head = field_0x84[0];
        return head != NULL ? (head->field_0x2 >> 2) & 1 : 0;
    }

    CScnNode80496B0C elems[3];            // +0x00 binding records
    CScnNode80496B0C* field_0x84[3];      // +0x84 (node-binding slots)
    s16 field_0x90;                       // +0x90
    s16 field_0x92;                       // +0x92
    s16 field_0x94;                       // +0x94
    s16 field_0x96;                       // +0x96
    nw4r::g3d::AnmObjChrBlend* field_0x98; // +0x98
    ml::CVec3 field_0x9C;                 // +0x9C
    nw4r::g3d::ResMdlData* field_0xA8;    // +0xA8
    CScn80496B0C* field_0xAC;             // +0xAC
};


// Root object: two embedded child objects at +0x10/+0xC0 whose addresses are
// cached in field_0x8/field_0xC, plus the ResMdl / animation handles.
struct CScn80496B0C {
    CScn80496B0C();
    ~CScn80496B0C();

    void SetFloat178(float val);
    f32 GetChild1V6();
    void CallChild1V5(f32 frame);
    float GetChild1Float();
    float GetChild2Float();
    f32 GetChild2V6();
    void RefreshBlendTag(CScnItemAnim* tag);
    bool HasChild1Node() const;
    u32 ChildIdsDiffer();
    u32 IsComplete();
    u32 HasChild2Node();
    void RefreshTRS(ml::CVec3* outA, ml::CVec3* outB, ml::CVec3* outC, u32 nodeIdx);
    void UpdateCrossfade();
    void ReleaseChildren();
    nw4r::g3d::ChrAnmResult* FindChrAnm(const char* name, f32 frame);
    u32 IsNodeFlagBit();
    u32 SetupChrAnim(CScnChild80496B0C* child, CScnItemAnim* anim, nw4r::g3d::ResAnmChr* anmRes,
                     u32 c, u32 e, int f);
    u32 BindChrAnmPack(CScnItemAnim* anim, int index, u32 c, u32 d, u32 e, u32 f);
    void SetNodeIdByName(const char* name);
    void SetupChildren(CScn* scn, CScnItemModelNw4r* model, u16 slot);
    u32 CrossfadeStep(CScnItemAnim* anim, int index, unsigned int frame, u32 g);

    CScn* field_0x0;                      // +0x00
    CScnItemModelNw4r* field_0x4;         // +0x04 owning model
    CScnChild80496B0C* field_0x8;         // +0x08
    CScnChild80496B0C* field_0xC;         // +0x0C
    CScnChild80496B0C field_0x10;         // +0x10
    CScnChild80496B0C field_0xC0;         // +0xC0
    f32 field_0x170;                      // +0x170
    f32 field_0x174;                      // +0x174
    f32 field_0x178;                      // +0x178
    u16 field_0x17C;                      // +0x17C
    u16 field_0x17E;                      // +0x17E
    char field_0x180[0x1CC - 0x180];      // +0x180
    nw4r::g3d::AnmObjChrBlend* field_0x1CC; // +0x1CC
    nw4r::g3d::ResMdl field_0x1D0;        // +0x1D0
    nw4r::g3d::ScnMdl* field_0x1D4;       // +0x1D4 model scene object
    s32 field_0x1D8;                      // +0x1D8
    CScnChrAnmListener* field_0x1DC[4];   // +0x1DC model listener slots
};
