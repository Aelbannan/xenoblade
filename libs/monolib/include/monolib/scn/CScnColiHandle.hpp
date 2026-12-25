#pragma once

#include <harness_catalog.h>
#include "monolib/coli/ColiQueryState.hpp"
#include "monolib/coli/CColiMoverState.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CMat44.hpp"

// Access to the collision data of the map for the rest of the game: loads it and passes
// calls on to sColiMoverState.
class CScnColiHandle {
public:
    CScnColiHandle() {
        field_0x00 = 0;
        sColiMoverState.initColiMover();
    }
    ~CScnColiHandle() {
        field_0x00 = 0;
        sColiMoverState.initColiMover();
    }

    // Load an 'IDDE' file, bare or inside a 'WPOI' file. Returns 1 when it was one.
    int parseChunks(void* data);
    u32 hasTriTree();
    void reset();
    // Turn the collision with a volume or mover on and off, by its id.
    void enableVolume(int id);
    void disableVolume(int id);
    // Movers, by their index; findMover gives the index for an id.
    void setMoverMatrix(int index, const CColiMtx* mtx);
    CColiMtx* getMoverMatrix(int index);
    void clearMoverMoved(int index);
    int findMover(int id);
    // Debug view: draws what is near the camera.
    void render(const ml::CMat34& viewMtx, const ml::CMat44& projMtx);

    u32 field_0x00;
    u32 field_0x04;
};

extern CScnColiHandle sScnHandleObj;

CScnColiHandle* getScnHandle();

