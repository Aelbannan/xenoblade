#pragma once

#include <types.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_resanmchr.h>
#include <monolib/scn/CScnItem.hpp>
#include <monolib/util/FixStr.hpp>

// Name embedded in a character animation.
inline const char* ResAnmChrName(const nw4r::g3d::ResAnmChr chr) {
    return chr.ofs_to_ptr<char>(chr.ref().name);
}

/**
 * CScnItemAnim - scene animation item (kind 2, 0x58 bytes): binds an nw4r
 * ResFile holding character animations and is named after its first chr-anm
 * entry.
 */
class CScnItemAnim : public CScnItem {
public:
    CScnItemAnim(CScn* pScn, nw4r::g3d::ResFileData* data)
        : CScnItem(pScn, 2), mResFile(data), mName(true), mResData(data) {
        mName = ResAnmChrName(mResFile.GetResAnmChr(0));
    }
    // Creates the item of a file with character animations; null when it has none (name-guess).
    static CScnItemAnim* create(CScn* pScn, nw4r::g3d::ResFileData* data, const char* name);
    virtual ~CScnItemAnim();

    virtual const char* getName();   // 0x18
    virtual void* getResData();      // 0x1C

    int findChrIndex(const char* name);
    nw4r::g3d::ResAnmChr getChr(int index);
    int getChrNum() const { return mResFile.GetResAnmChrNumEntries(); }

    nw4r::g3d::ResFile mResFile;     // 0x0C
    ml::FixStr<64> mName;            // 0x10
    nw4r::g3d::ResFileData* mResData; // 0x54
}; // 0x58





// Runtime throw helper (NMWException.h is not included: it drags in
// __ppc_eabi_linker.h which conflicts with __ppc_eabi_init.h's _stack_addr).
// noreturn: MWCC elides the __end__catch epilogue of a catch handler that
// ends in a terminal call (retail catch-all handlers end with `bl __throw`).
extern "C" __declspec(noreturn) void __throw(char* throwtype, void* location,
                                             void* dtor);
