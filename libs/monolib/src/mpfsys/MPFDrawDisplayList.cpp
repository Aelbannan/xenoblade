// Scatter billboards (grass and the like) of an MPF map resource: places them on the ground
// around the viewpoint, a few grid squares a frame, and writes them out as display lists.

#include "monolib/mpfsys/MPFDrawDisplayList.hpp"
#include "monolib/mpfsys/MpfDrawState.hpp"
#include "monolib/coli/ColiQueryState.hpp"  // the passes and corner tables borrow its work area
#include "monolib/math/Utility.hpp"

#include <nw4r/math/math_types.h>
#include <nw4r/math/math_arithmetic.h>
#include <nw4r/ut/ut_Color.h>
#include <revolution/GX.h>
#include <revolution/os/OSCache.h>
#include <revolution/os/OSFastCast.h>

#include <stdlib.h>
#include <string.h>

namespace mpfsys {

MPFDrawDisplayList* MPFDrawDisplayList::getInstance() {
    static MPFDrawDisplayList sInstance;
    return &sInstance;
}

// Ages the slots: blocks that went out of use are freed (and merged with a free block in
// front), once their billboards have faded out.
void MPFDrawDisplayList::updateSlotChain(u32 mask) {
    MPFDrawSlot* slot = MpfSlotChainHead;
    MPFDrawSlot* prev = nullptr;
    while (slot != nullptr) {
        u8 flags = slot->flags;
        if (flags & MPFDrawSlot::FLAG_1) {
            if (flags & MPFDrawSlot::FLAG_FADE_OUT) {
                if (!(flags & MPFDrawSlot::FLAG_FADING) || mInitialFade != 0) {
                    slot->flags = 0;
                    if (prev && !(prev->flags & MPFDrawSlot::FLAG_USED)) {
                        prev->next = slot->next;
                        prev->size += slot->size;
                        slot = prev;
                    }
                } else {
                    slot->flags = flags & (u8)~MPFDrawSlot::FLAG_FADING;
                }
            } else {
                if (flags & MPFDrawSlot::FLAG_USED) {
                    if (mask & (1 << slot->item)) {
                        slot->flags = flags & (u8)~(MPFDrawSlot::FLAG_FADE_OUT | MPFDrawSlot::FLAG_FADING);
                    } else {
                        slot->flags = flags | MPFDrawSlot::FLAG_FADE_OUT;
                    }
                } else {
                    slot->flags = flags | MPFDrawSlot::FLAG_FADE_OUT;
                }
            }
        } else {
            if (flags & MPFDrawSlot::FLAG_USED) {
                slot->flags = flags & (u8)~(MPFDrawSlot::FLAG_FADE_OUT | MPFDrawSlot::FLAG_FADING);
            }
            slot->flags |= MPFDrawSlot::FLAG_1;
        }
        prev = slot;
        slot = slot->next;
    }
}

// Chains the used, non-empty slots, sorted by item.
void MPFDrawDisplayList::collectActiveSlots() {
    MPFDrawSlot* heads[16];
    MPFDrawSlot* tails[16];
    MPFDrawSlot* slot = MpfSlotChainHead;
    memset(heads, 0, sizeof(heads));

    while (slot != nullptr) {
        if ((slot->flags & MPFDrawSlot::FLAG_USED) != 0 && slot->count != 0) {
            u32 item = slot->item;
            if (heads[item] == nullptr) {
                heads[item] = slot;
            } else {
                tails[item]->chainNext = slot;
            }
            tails[item] = slot;
        }
        slot = slot->next;
    }

    mSlotHead = nullptr;
    MPFDrawSlot* prev = nullptr;
    for (u32 i = 0; i < 16; i++) {
        if (heads[i] != nullptr) {
            if (mSlotHead == nullptr) {
                mSlotHead = heads[i];
            }
            if (prev != nullptr) {
                prev->chainNext = heads[i];
            }
            prev = tails[i];
            prev->chainNext = nullptr;
        }
    }
}

// Takes the first free block with room for count billboards; remembers the smallest free
// block when none is large enough.
MPFDrawSlot* MPFDrawDisplayList::allocateDrawSlot(u32 count, s32 item, s32 part, const s32 gridX,
                                                  const s32 gridZ, f32 x, f32 z) {
    u32 size;
    MPFDrawSlot* best;
    MPFDrawSlot* slot;
    u32 needed;

    mBestSlot = nullptr;
    needed = (count << 4) + 0x2c;
    slot = MpfSlotChainHead;
    while (slot != nullptr) {
        if ((slot->flags & MPFDrawSlot::FLAG_USED) == 0) {
            size = slot->size;
            if (size >= needed) {
                slot->count = 0;
                slot->item = item;
                slot->part = part;
                slot->gridX = gridX;
                slot->gridZ = gridZ;
                slot->pos.x = x;
                slot->pos.z = z;
                slot->pos.y = 1e+05f;
                slot->maxY = -1e+05f;
                slot->capacity = count + ((slot->size - needed) >> 4);
                return slot;
            }
            best = mBestSlot;
            if (best == nullptr) {
                mBestSlot = slot;
            } else if (best->size > size) {
                mBestSlot = slot;
            }
        }
        slot = slot->next;
    }
    return nullptr;
}

// Closes a filled slot: what its billboards left over becomes a free block of its own.
void MPFDrawDisplayList::createSlotFromPool(MPFDrawSlot* slot) {
    u32 used = (slot->count << 4) + 0x2c;
    if (slot->size >= used + 0x12c) {
        MPFDrawSlot* rest = (MPFDrawSlot*)((u8*)slot + used);
        memset(rest, 0, 0x2c);
        rest->size = slot->size - used;
        if (slot->next != nullptr) {
            rest->next = slot->next;
        } else {
            rest->next = nullptr;
        }
        slot->next = rest;
        slot->size = used;
    }
    slot->flags = MPFDrawSlot::FLAG_USED;
    if (MpfTevZModeFlags & MPF_STATE_SQUARES_20) {
        slot->flags |= MPFDrawSlot::FLAG_RADIUS_20;
    } else if (MpfTevZModeFlags & MPF_STATE_SQUARES_40) {
        slot->flags |= MPFDrawSlot::FLAG_RADIUS_40;
    }
}

inline void MPFDrawDisplayList::setProbeColor(const MPFDrawCol* color) {
    mProbe->color.r = color->r;
    mProbe->color.g = color->g;
    mProbe->color.b = color->b;
}

inline void MPFDrawDisplayList::setProbeColor(const ml::CVec3& color) {
    mProbe->color.r = (u8)color.x;
    mProbe->color.g = (u8)color.y;
    mProbe->color.b = (u8)color.z;
}

// Whether the current billboard stands on a ground triangle; sets its height and the ground
// colour under it.
bool MPFDrawDisplayList::testDrawEntry(const MPFDrawEntry* entry) {
    if (!(entry->itemMask & mItemMask)) {
        return false;
    }

    const MPFDrawVert* v0 = &mVerts[entry->vertex0];
    const MPFDrawVert* v1 = &mVerts[entry->vertex1];
    const MPFDrawVert* v2 = &mVerts[entry->vertex2];

    f32 x0 = v0->x - mProbe->pos.x;
    f32 z0 = v0->z - mProbe->pos.z;
    f32 x1 = v1->x - mProbe->pos.x;
    f32 z1 = v1->z - mProbe->pos.z;
    f32 x2 = v2->x - mProbe->pos.x;
    f32 z2 = v2->z - mProbe->pos.z;

    f32 cross0 = z0 * x1 - x0 * z1;
    f32 cross1 = z1 * x2 - x1 * z2;
    f32 cross2 = z2 * x0 - x2 * z0;

    if (cross0 * cross1 >= 0.0f && cross0 * cross2 >= 0.0f && cross2 * cross1 >= 0.0f) {
        MPFDrawTri* plane = &mTris[entry->plane];
        f32 slopeX;
        f32 slopeZ;
        OSs16tof32(&plane->slopeX, &slopeX);
        OSs16tof32(&plane->slopeZ, &slopeZ);
        mProbe->pos.y = slopeZ * z0 + (slopeX * x0 + plane->height);

        const MPFDrawCol* col0 = &mCols[entry->color0];
        const MPFDrawCol* col1 = &mCols[entry->color1];
        const MPFDrawCol* col2 = &mCols[entry->color2];
        // Its elements are cast for VEC3Scale like in CVec3's own members: retail passes them
        // without the call that the conversion operator would add.
        ml::CVec3 crossColor[2];
        ml::CVec3 color0(col0->r, col0->g, col0->b);
        ml::CVec3 color1(col1->r, col1->g, col1->b);
        ml::CVec3 color2(col2->r, col2->g, col2->b);

        // The line through the billboard along z crosses two edges: take the colours there
        // and mix those. An end point straight below or above settles it at once.
        ml::CVec3 part;
        ml::CVec3 color;
        color = ml::CVec3::zero;
        f32 crossZ[2];
        s32 crossings = 0;

        if (x0 * x1 <= 0.0f) {
            if (x0 * x1 >= -0.001f) {
                f32 dist0 = ml::math::abs(z0);
                f32 dist1 = ml::math::abs(z1);
                f32 sum = dist0 + dist1;
                if (sum) {
                    f32 scale = 1.0f / sum;
                    nw4r::math::VEC3Scale(color, color0, 1.0f - dist0 * scale);
                    nw4r::math::VEC3Scale(part, color1, 1.0f - dist1 * scale);
                    nw4r::math::VEC3Add(color, color, part);
                    setProbeColor(color);
                } else {
                    setProbeColor(col0);
                }
                return true;
            }
            f32 dist0 = ml::math::abs(x0);
            f32 dist1 = ml::math::abs(x1);
            f32 scale = 1.0f / (dist0 + dist1);
            nw4r::math::VEC3Scale((nw4r::math::VEC3*)&crossColor[crossings], color0, 1.0f - dist0 * scale);
            nw4r::math::VEC3Scale(part, color1, 1.0f - dist1 * scale);
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&crossColor[crossings], (const nw4r::math::VEC3*)&crossColor[crossings], part);
            crossZ[crossings] = dist0 * scale * (v1->z - v0->z) + v0->z;
            crossings++;
        }

        if (x1 * x2 < 0.0f) {
            if (x1 * x2 >= -0.001f) {
                f32 dist1 = ml::math::abs(z1);
                f32 dist2 = ml::math::abs(z2);
                f32 sum = dist1 + dist2;
                if (sum) {
                    f32 scale = 1.0f / sum;
                    nw4r::math::VEC3Scale(color, color1, 1.0f - dist1 * scale);
                    nw4r::math::VEC3Scale(part, color2, 1.0f - dist2 * scale);
                    nw4r::math::VEC3Add(color, color, part);
                    setProbeColor(color);
                } else {
                    setProbeColor(col1);
                }
                return true;
            }
            f32 dist1 = ml::math::abs(x1);
            f32 dist2 = ml::math::abs(x2);
            f32 scale = 1.0f / (dist1 + dist2);
            nw4r::math::VEC3Scale((nw4r::math::VEC3*)&crossColor[crossings], color1, 1.0f - dist1 * scale);
            nw4r::math::VEC3Scale(part, color2, 1.0f - dist2 * scale);
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&crossColor[crossings], (const nw4r::math::VEC3*)&crossColor[crossings], part);
            crossZ[crossings] = dist1 * scale * (v2->z - v1->z) + v1->z;
            crossings++;
        }

        if (crossings < 2) {
            if (x1 * x2 <= 0.001f && x1 * x2 >= -0.001f) {
                f32 dist2 = ml::math::abs(z2);
                f32 dist0 = ml::math::abs(z0);
                f32 sum = dist2 + dist0;
                if (sum) {
                    f32 scale = 1.0f / sum;
                    nw4r::math::VEC3Scale(color, color2, 1.0f - dist2 * scale);
                    nw4r::math::VEC3Scale(part, color0, 1.0f - dist0 * scale);
                    nw4r::math::VEC3Add(color, color, part);
                    setProbeColor(color);
                } else {
                    setProbeColor(col2);
                }
                return true;
            }
            f32 dist2 = ml::math::abs(x2);
            f32 dist0 = ml::math::abs(x0);
            f32 scale = 1.0f / (dist2 + dist0);
            nw4r::math::VEC3Scale((nw4r::math::VEC3*)&crossColor[crossings], color2, 1.0f - dist2 * scale);
            nw4r::math::VEC3Scale(part, color0, 1.0f - dist0 * scale);
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&crossColor[crossings], (const nw4r::math::VEC3*)&crossColor[crossings], part);
            crossZ[crossings] = dist2 * scale * (v0->z - v2->z) + v2->z;
            crossings++;
        }

        f32 dist0 = ml::math::abs(crossZ[0] - mProbe->pos.z);
        f32 dist1 = ml::math::abs(crossZ[1] - mProbe->pos.z);
        f32 scale = 1.0f / (dist0 + dist1);
        nw4r::math::VEC3Scale(color, crossColor[0], 1.0f - dist0 * scale);
        nw4r::math::VEC3Scale(part, crossColor[1], 1.0f - dist1 * scale);
        nw4r::math::VEC3Add(color, color, part);
        setProbeColor(color);
        return true;
    }
    return false;
}

// Finds the ground under the current billboard through the cell tree.
bool MPFDrawDisplayList::walkDrawCells() {
    MPFDrawNode* node;
    MPFDrawProbe* probe = mProbe;
    node = mNode;

    if (node->minX > probe->pos.x || node->maxX < probe->pos.x) return false;
    if (node->minZ > probe->pos.z || node->maxZ < probe->pos.z) return false;

    MPFDrawCell* cell = mCells;
    while (true) {
        if (!(cell->itemMask & mItemMask)) break;
        s32 ix = (s32)((probe->pos.x - mCellVerts[cell->origin].x) * mCellVerts[cell->scale].x);
        s32 iz = (s32)((probe->pos.z - mCellVerts[cell->origin].z) * mCellVerts[cell->scale].z);
        if (ix < 0 || ix >= cell->countX) return false;
        if (iz < 0 || iz >= cell->countZ) return false;

        u32 value = mCellGrid[cell->gridOffset + ix * cell->countZ + iz];
        if (value != 0) {
            if (value & MPFDrawCell::GRID_LEAF) {
                s32 count = mCellIndex[value];
                const u16* index = &mCellIndex[value];
                index++;
                s32 i = 0;
                while (i < count) {
                    if (testDrawEntry(&mEntries[*index])) {
                        if (shiftDrawSlot()) return true;
                    }
                    i++;
                    index++;
                }
                return false;
            }
            cell = &mCells[value];
            continue;
        }
        return false;
    }
    return false;
}

// Whether any ground lies in the current bounds.
bool MPFDrawDisplayList::probeDrawCell(MPFDrawCell* cell) {
    if (!(cell->itemMask & mItemMask)) {
        return false;
    }

    const MPFDrawVert* origin = &mCellVerts[cell->origin];
    const MPFDrawVert* scale = &mCellVerts[cell->scale];
    s32 countZ = cell->countZ;
    s32 lastX = cell->countX - 1;
    s32 lastZ = countZ - 1;

    // The start cell also counts when the bounds only touch it.
    f32 pos = scale->x * (mBoundsMinX - origin->x);
    s32 startX = (s32)pos;
    if (pos - (f32)startX <= 0.2f) startX--;
    if (startX > lastX) return false;
    if (startX < 0) startX = 0;

    pos = scale->z * (mBoundsMinZ - origin->z);
    s32 startZ = (s32)pos;
    if (pos - (f32)startZ <= 0.2f) startZ--;
    if (startZ > lastZ) return false;
    if (startZ < 0) startZ = 0;

    pos = scale->x * (mBoundsMaxX - origin->x);
    s32 endX = (s32)pos;
    if (pos - (f32)endX >= 0.8f) endX++;
    if (endX < 0) return false;
    if (endX > lastX) endX = lastX;

    pos = scale->z * (mBoundsMaxZ - origin->z);
    s32 endZ = (s32)pos;
    if (pos - (f32)endZ >= 0.8f) endZ++;
    if (endZ < 0) return false;
    if (endZ > lastZ) endZ = lastZ;

    for (s32 x = startX; x <= endX; x++) {
        for (s32 z = startZ; z <= endZ; z++) {
            u32 value = mCellGrid[cell->gridOffset + (z + x * countZ)];
            if (value != 0) {
                if (value & MPFDrawCell::GRID_LEAF) return true;
                if (probeDrawCell(&mCells[value])) return true;
            }
        }
    }
    return false;
}

// Finishes the current billboard and moves on to the next one of the slot, or to a
// continuation slot when it is full. Returns true when there is no room left.
bool MPFDrawDisplayList::shiftDrawSlot() {
    s32 n;
    s32 rnd;
    s32 off;
    s32 r;
    s32 g;
    s32 b;
    f32 range;

    mProbe->fade = (u8)mInitialFade;

    if (mItem->colorJitter != 0) {
        n = mItem->colorJitter;
        rnd = n << 1;
        off = n << 2;
        r = mProbe->color.r + (rand() % rnd) * 4 - off;
        g = mProbe->color.g + (rand() % rnd) * 4 - off;
        b = mProbe->color.b + (rand() % rnd) * 4 - off;
        if (r > 0xff) r = 0xff;
        else if (r < 0) r = 0;
        if (g > 0xff) g = 0xff;
        else if (g < 0) g = 0;
        if (b > 0xff) b = 0xff;
        else if (b < 0) b = 0;
        mProbe->color.r = (u8)r;
        mProbe->color.g = (u8)g;
        mProbe->color.b = (u8)b;
    }

    if (mCurSlot->pos.y >= mProbe->pos.y) mCurSlot->pos.y = mProbe->pos.y;
    if (mCurSlot->maxY <= mProbe->pos.y) mCurSlot->maxY = mProbe->pos.y;

    mCurSlot->count++;
    if ((u32)mCurSlot->capacity <= (u32)mCurSlot->count) {
        createSlotFromPool(mCurSlot);
        range = mCurSlot->range;
        off = mCurSlot->item;
        MPFDrawSlot* slot = allocateDrawSlot(0x20, off, mCurSlot->part + 1, mCurSlot->gridX, mCurSlot->gridZ,
                                             mCurSlot->pos.x, mCurSlot->pos.z);
        mCurSlot = slot;
        if (slot != nullptr) {
            f32 x = mProbe->pos.x;
            f32 z = mProbe->pos.z;
            mProbe = &slot->probes[0];
            slot->item = (u8)off;
            mCurSlot->range = range;
            mProbe->pos.x = x;
            mProbe->pos.z = z;
        } else {
            return true;
        }
    } else {
        mProbe[1].pos.x = mProbe->pos.x;
        mProbe[1].pos.z = mProbe->pos.z;
        mProbe = &mProbe[1];
    }
    return false;
}

// The items are placed in turn, one a frame.
inline void MPFDrawDisplayList::nextItem() {
    s32 next = sMpfsysDrawState->mCellIndex;
    next++;
    if (mNode->itemCount <= next) {
        next = 0;
    }
    sMpfsysDrawState->mCellIndex = next;
}

// Whether there is ground in a grid square.
inline bool MPFDrawDisplayList::probeSquare(f32 x, f32 z, f32 size) {
    if (mNode->minX > x + size) return false;
    if (mNode->maxX < x) return false;
    if (mNode->minZ > z + size) return false;
    if (mNode->maxZ < z) return false;
    mBoundsMinX = x;
    mBoundsMinZ = z;
    mBoundsMaxX = x + size;
    mBoundsMaxZ = z + size;
    return probeDrawCell(mCells);
}

// Moves an empty slot to the smallest free block.
inline void MPFDrawDisplayList::useBestSlot() {
    if (mBestSlot != nullptr) {
        mBestSlot->count = 0;
        mBestSlot->capacity = 0;
        mBestSlot->item = mCurSlot->item;
        mBestSlot->part = mCurSlot->part;
        mBestSlot->gridX = mCurSlot->gridX;
        mBestSlot->gridZ = mCurSlot->gridZ;
        mBestSlot->pos.x = mCurSlot->pos.x;
        mBestSlot->pos.z = mCurSlot->pos.z;
        mBestSlot->pos.y = mCurSlot->pos.y;
        mBestSlot->maxY = mCurSlot->maxY;
        mBestSlot->range = mCurSlot->range;
        mCurSlot = mBestSlot;
    }
}

// Places an item on the grid squares that came into range. Returns true when the viewpoint
// is still on the same square, so that nothing has changed.
bool MPFDrawDisplayList::trackGridStep(s32 index, s32 density, f32 range) {
    Vec* viewPos = &sMpfsysDrawState->mItemViewPos[index];
    s32 x = (s32)sMpfProbeRefVec3.x;
    s32 z = (s32)sMpfProbeRefVec3.z;
    s32 oldX = (s32)viewPos->x;
    s32 oldZ = (s32)viewPos->z;
    viewPos->x = sMpfProbeRefVec3.x;
    viewPos->z = sMpfProbeRefVec3.z;

    // Sparse items use larger squares.
    s32 gridX;
    s32 gridZ;
    s32 squareSize;
    s32 step = 1;
    MpfTevZModeFlags &= ~(MPF_STATE_SQUARES_20 | MPF_STATE_SQUARES_40);
    if (density < 3) {
        density = density + 1;
        MpfTevZModeFlags |= MPF_STATE_SQUARES_40;
        step = 4;
        squareSize = 40;
    } else if (density < 6) {
        density = (density - 2) * 2;
        MpfTevZModeFlags |= MPF_STATE_SQUARES_20;
        step = 2;
        squareSize = 20;
    } else {
        density -= 2;
        squareSize = 10;
    }

    x -= x % squareSize;
    z -= z % squareSize;
    oldX -= oldX % squareSize;
    oldZ -= oldZ % squareSize;
    if (x == oldX && z == oldZ) {
        nextItem();
        return true;
    }

    f32 size = squareSize;
    f32 diagonal = nw4r::math::FSqrt(size * size + size * size);
    diagonal *= 2.0f;
    s32 count = density * density;
    s32 squares = ((s32)(range / size) + 4) * 2;
    f32 limit = (range + diagonal) * (range + diagonal);
    f32 baseX = x - squareSize * (squares >> 1);
    f32 baseZ = z - squareSize * (squares >> 1);
    gridX = x / 10 + 10000;
    gridZ = z / 10 + 10000;
    gridX -= (squares * step) >> 1;
    gridZ -= (squares * step) >> 1;

    // Mark the squares that are placed already.
    u32* placed = Coli_GetWorkArea();
    DCZeroRange(placed, (((squares * squares) >> 5) + 1) * 4);
    for (MPFDrawSlot* slot = MpfSlotChainHead; slot != nullptr; slot = slot->next) {
        if ((slot->flags & MPFDrawSlot::FLAG_USED) && slot->item == index) {
            f32 reachSq = (slot->range + diagonal) * (slot->range + diagonal);
            f32 dx = slot->pos.x - sMpfProbeRefVec3.x;
            f32 dz = slot->pos.z - sMpfProbeRefVec3.z;
            if (dx * dx + dz * dz <= reachSq) {
                slot->flags &= ~MPFDrawSlot::FLAG_1;
                s32 bit = (slot->gridX - gridX) / step * squares + (slot->gridZ - gridZ) / step;
                placed[bit >> 5] |= 1 << (bit & 31);
            }
        }
    }

    f32 interval = size / density;
    f32 offset = size - 0.5f * interval;
    s32 made = 0;
    for (s32 i = 0; i < squares; i++) {
        f32 squareX = i * size + baseX;
        f32 centerX = 0.5f * size + squareX - sMpfProbeRefVec3.x;
        for (s32 j = 0; j < squares; j++) {
            s32 bit = j + i * squares;
            if (placed[bit >> 5] & (1 << (bit & 31))) {
                continue;
            }
            f32 squareZ = j * size + baseZ;
            f32 centerZ = 0.5f * size + squareZ - sMpfProbeRefVec3.z;
            if (centerX * centerX + centerZ * centerZ > limit) {
                continue;
            }

            mCurSlot = allocateDrawSlot(count, index, 0, gridX + i * step, gridZ + j * step, squareX, squareZ);
            if (mCurSlot != nullptr) {
                mProbe = &mCurSlot->probes[0];
                mCurSlot->range = range;
                if (!probeSquare(squareX, squareZ, size)) {
                    useBestSlot();
                    createSlotFromPool(mCurSlot);
                    made++;
                    if (made > 20 && mInitialFade == 0) {
                        viewPos->x = -10000.0f;
                        viewPos->z = -10000.0f;
                        return false;
                    }
                } else {
                    switch (mItem->scatter) {
                    case MPFDrawItem::SCATTER_GRID:
                    default:
                        for (s32 k = 0; k < count; k++) {
                            mProbe->pos.x = interval * (k % density) + squareX - offset;
                            mProbe->pos.z = interval * (k / density) + squareZ - offset;
                            if (walkDrawCells()) break;
                        }
                        break;
                    case MPFDrawItem::SCATTER_JITTER:
                        for (s32 k = 0; k < count; k++) {
                            mProbe->pos.x = interval * (k % density) + squareX - offset - 0.25f * interval +
                                            0.01f * (0.5f * interval) * (rand() % 100);
                            mProbe->pos.z = interval * (k / density) + squareZ - offset - 0.25f * interval +
                                            0.01f * (0.5f * interval) * (rand() % 100);
                            if (walkDrawCells()) break;
                        }
                        break;
                    case MPFDrawItem::SCATTER_RANDOM:
                        for (s32 k = 0; k < count; k++) {
                            mProbe->pos.x = 0.01f * interval * (rand() % (density * 100)) + squareX - offset;
                            mProbe->pos.z = 0.01f * interval * (rand() % (density * 100)) + squareZ - offset;
                            if (walkDrawCells()) break;
                        }
                        break;
                    }

                    if (mCurSlot != nullptr) {
                        if (mCurSlot->count == 0) {
                            if (mCurSlot->part % 10 == 0) {
                                useBestSlot();
                                createSlotFromPool(mCurSlot);
                            }
                        } else {
                            createSlotFromPool(mCurSlot);
                        }
                        made++;
                    } else {
                        viewPos->x = -10000.0f;
                        viewPos->z = -10000.0f;
                        nextItem();
                        return false;
                    }
                    if (made > 20 && mInitialFade == 0) {
                        viewPos->x = -10000.0f;
                        viewPos->z = -10000.0f;
                        return false;
                    }
                }
            } else {
                viewPos->x = -10000.0f;
                viewPos->z = -10000.0f;
                nextItem();
                return false;
            }
        }
    }
    nextItem();
    return false;
}

// Same for dense items: every square is split into levels, and the farther a square is the
// fewer of them are placed.
bool MPFDrawDisplayList::buildDrawItem(s32 index, s32 density, f32 range) {
    Vec* viewPos = &sMpfsysDrawState->mItemViewPos[index];
    s32 x = (s32)sMpfProbeRefVec3.x;
    s32 z = (s32)sMpfProbeRefVec3.z;
    s32 oldX = (s32)viewPos->x;
    s32 oldZ = (s32)viewPos->z;
    viewPos->x = sMpfProbeRefVec3.x;
    viewPos->z = sMpfProbeRefVec3.z;

    f32 dx;
    f32 dz;
    f32 size = 10.0f;
    f32 diagonal = nw4r::math::FSqrt(10.0f * 10.0f + 10.0f * 10.0f);
    x -= x % 10;
    z -= z % 10;
    oldX -= oldX % 10;
    oldZ -= oldZ % 10;
    if (x == oldX && z == oldZ) {
        nextItem();
        return true;
    }

    MpfTevZModeFlags &= ~(MPF_STATE_SQUARES_20 | MPF_STATE_SQUARES_40);
    s32 first;
    s32 count = density * density;
    s32 squares = ((s32)(range / size) + 1) * 2;
    f32 viewX = x;
    f32 viewZ = z;
    f32 baseX = 0.5f * size + (f32)(x - (squares >> 1) * 10);
    f32 baseZ = 0.5f * size + (f32)(z - (squares >> 1) * 10);
    s32 gridX = x / 10 + 10000;
    s32 gridZ = z / 10 + 10000;
    f32 interval = size / density;
    f32 offset = size - 0.5f * interval;
    gridX -= squares >> 1;
    gridZ -= squares >> 1;
    f32 excess = range - 30.0f;

    s32 levels;
    if (excess <= 30.0f) {
        levels = 2;
    } else if (excess <= 70.0f) {
        if (density > 8) {
            levels = 4;
        } else {
            levels = 3;
        }
    } else if (range <= 100.0f) {
        if (density > 8) {
            levels = 5;
        } else {
            levels = 4;
        }
    } else {
        levels = density > 6 ? 5 : 4;
    }
    f32 levelStep = 0.0f;
    if (levels >= 3) {
        levelStep = 0.5f * excess / (levels - 2);
    }

    // Mark the levels that are placed already.
    u32* placed = Coli_GetWorkArea();
    DCZeroRange(placed, (((squares * squares * levels) >> 5) + 1) * 4);
    for (MPFDrawSlot* slot = MpfSlotChainHead; slot != nullptr; slot = slot->next) {
        if ((slot->flags & MPFDrawSlot::FLAG_USED) && slot->item == index) {
            s32 col = slot->gridX - gridX;
            s32 row = slot->gridZ - gridZ;
            if (col >= 0 && row >= 0 && col < squares && row < squares) {
                if (slot->flags & MPFDrawSlot::FLAG_ALL_LEVELS) {
                    s32 square = row + col * squares;
                    for (s32 level = 0; level < levels; level++) {
                        s32 bit = square + squares * (level * squares);
                        placed[bit >> 5] |= 1 << (bit & 31);
                    }
                } else {
                    s32 line = (col + slot->part / 10 * squares) * squares;
                    s32 bit = line + row;
                    placed[bit >> 5] |= 1 << (bit & 31);
                }
                f32 reachSq = (slot->range + diagonal) * (slot->range + diagonal);
                dx = slot->pos.x - viewX;
                dz = slot->pos.z - viewZ;
                if (dx * dx + dz * dz <= reachSq) {
                    slot->flags &= ~MPFDrawSlot::FLAG_1;
                }
            }
        }
    }

    s32 made = 0;
    for (s32 i = 0; i < squares; i++) {
        f32 squareX = i * size + baseX;
        dx = squareX - viewX;
        for (s32 j = 0; j < squares; j++) {
            f32 squareZ = j * size + baseZ;
            dz = squareZ - viewZ;
            for (s32 level = 0; level < levels; level++) {
                s32 line = (i + level * squares) * squares;
                s32 bit = line + j;
                if (placed[bit >> 5] & (1 << (bit & 31))) {
                    continue;
                }

                f32 levelRange;
                if (level == 0) {
                    levelRange = range;
                } else if (level == levels - 1) {
                    levelRange = 30.0f;
                } else {
                    levelRange = range - 0.5f * excess - levelStep * (level - 1);
                }
                f32 reachSq = (levelRange + diagonal) * (levelRange + diagonal);
                if (dx * dx + dz * dz > reachSq) {
                    break;
                }

                // Every level takes half of what the one below left.
                s32 num = count;
                if (level == levels - 1) {
                    s32 part = count >> 1;
                    for (s32 k = 1; k < levels; k++) {
                        part >>= 1;
                        num -= part;
                    }
                    first = count - num;
                } else {
                    first = 0;
                    for (s32 k = level; k < levels; k++) {
                        num >>= 1;
                        first += num;
                    }
                    first -= num + (count >> 1);
                }

                mCurSlot = allocateDrawSlot(num, index, level * 10, gridX + i, gridZ + j, squareX, squareZ);
                if (mCurSlot != nullptr) {
                    mCurSlot->range = levelRange;
                    if (level == 0 && !probeSquare(squareX, squareZ, size)) {
                        useBestSlot();
                        createSlotFromPool(mCurSlot);
                        made++;
                        mCurSlot->flags |= MPFDrawSlot::FLAG_ALL_LEVELS;
                        if (made > 20 && mInitialFade == 0) {
                            viewPos->x = -10000.0f;
                            viewPos->z = -10000.0f;
                            return false;
                        }
                        break;
                    }

                    mProbe = &mCurSlot->probes[0];
                    switch (mItem->scatter) {
                    case MPFDrawItem::SCATTER_GRID:
                    default:
                        for (s32 k = 0; k < num; k++) {
                            s32 step = density * ((density >> 1) + 1) + 1;
                            s32 spot = (gridX + i + gridZ + j + step * (k + first)) % count;
                            mProbe->pos.x = interval * (spot % density) + squareX - offset;
                            mProbe->pos.z = interval * (spot / density) + squareZ - offset;
                            if (walkDrawCells()) break;
                        }
                        break;
                    case MPFDrawItem::SCATTER_JITTER:
                        for (s32 k = 0; k < num; k++) {
                            s32 step = density * ((density >> 1) + 1) + 1;
                            s32 spot = (gridX + i + gridZ + j + step * (k + first)) % count;
                            mProbe->pos.x = interval * (spot % density) + squareX - offset - 0.25f * interval +
                                            0.01f * (0.5f * interval) * (rand() % 100);
                            mProbe->pos.z = interval * (spot / density) + squareZ - offset - 0.25f * interval +
                                            0.01f * (0.5f * interval) * (rand() % 100);
                            if (walkDrawCells()) break;
                        }
                        break;
                    case MPFDrawItem::SCATTER_RANDOM:
                        for (s32 k = 0; k < num; k++) {
                            mProbe->pos.x = 0.01f * interval * (rand() % (density * 100)) + squareX - offset;
                            mProbe->pos.z = 0.01f * interval * (rand() % (density * 100)) + squareZ - offset;
                            if (walkDrawCells()) break;
                        }
                        break;
                    }

                    if (mCurSlot != nullptr) {
                        if (mCurSlot->count == 0) {
                            if (mCurSlot->part % 10 == 0) {
                                useBestSlot();
                                createSlotFromPool(mCurSlot);
                            }
                        } else {
                            createSlotFromPool(mCurSlot);
                        }
                        made++;
                    } else {
                        viewPos->x = -10000.0f;
                        viewPos->z = -10000.0f;
                        nextItem();
                        return false;
                    }
                }
            }
            if (made > 20 && mInitialFade == 0) {
                viewPos->x = -10000.0f;
                viewPos->z = -10000.0f;
                return false;
            }
        }
    }
    nextItem();
    return false;
}

// Places what is due this frame and rebuilds the display lists. updateAll handles every item
// at once and skips the fades; without place, everything stays as it is.
void MPFDrawDisplayList::paintDrawNode(MPFDrawNode* node, s32 updateAll, s32 place) {
    mNode = node;
    if (node->itemCount == 0) {
        return;
    }

    s32 count = 1;
    mCols = sMpfDrawDataBase->getData<MPFDrawCol>(node->colorOffset);
    mCellVerts = sMpfDrawDataBase->getData<MPFDrawVert>(node->cellVertexOffset);
    mCellGrid = sMpfDrawDataBase->getData<u32>(node->gridOffset);
    mCellIndex = sMpfDrawDataBase->getData<u16>(node->cellIndexOffset);
    mEntries = sMpfDrawDataBase->getData<MPFDrawEntry>(node->entryOffset);
    mCells = sMpfDrawDataBase->getData<MPFDrawCell>(node->cellOffset);
    mVerts = sMpfDrawDataBase->getData<MPFDrawVert>(node->vertexOffset);
    mTris = sMpfDrawDataBase->getData<MPFDrawTri>(node->planeOffset);
    mItem = sMpfDrawDataBase->getData<MPFDrawItem>(node->itemOffset);

    if (updateAll != 0) {
        mInitialFade = 15;
        count = node->itemCount;
    } else {
        mInitialFade = 0;
    }

    OSSetGQR5(OS_GQR_TYPE_S16, 14);
    for (s32 i = 0; i < count; i++) {
        s32 current = sMpfsysDrawState->mCellIndex;
        u32 keepMask = 0;
        for (s32 k = 0; k < mNode->itemCount; k++) {
            if (current == k || updateAll != 0) {
                if (sMpfDispListBitMaskTable[mItem->layerFlag >> 5] & (1 << (mItem->layerFlag & 31))) {
                    nextItem();
                    keepMask |= 1 << k;
                } else if (place != 0) {
                    mItemMask = 1 << k;
                    if (mItem->density >= 6 && mItem->range >= 40.0f) {
                        if (buildDrawItem(k, mItem->density - 2, mItem->range)) {
                            keepMask |= 1 << k;
                        }
                    } else {
                        if (trackGridStep(k, mItem->density, mItem->range)) {
                            keepMask |= 1 << k;
                        }
                    }
                } else {
                    keepMask |= 1 << k;
                }
            } else {
                keepMask |= 1 << k;
            }
            mItem++;
        }
        updateSlotChain(keepMask);
        collectActiveSlots();
    }
    OSSetGQR5(OS_GQR_TYPE_S16, 0);

    MPFDrawCfg* cfg = (MPFDrawCfg*)MpfDrawWalkConfig;
    MPFDispEntry* entries = cfg->entries;
    mSrcArena = cfg->displayLists;
    if (cfg->flags & MPFDrawCfg::FLAG_FIRST) {
        cfg->flags &= ~MPFDrawCfg::FLAG_FIRST;
        cfg->flags |= MPFDrawCfg::FLAG_SECOND;
        entries += cfg->capacity;
        cfg->secondCount = 0;
        mDstArena = mSrcArena + mNode->itemCount * 0x300;
        writeDispList(entries, &cfg->secondCount, cfg->capacity);
        DCStoreRange(entries, cfg->secondCount * sizeof(MPFDispEntry));
    } else {
        cfg->flags |= 3;
        cfg->firstCount = 0;
        mDstArena = mSrcArena + mNode->itemCount * 0x900;
        writeDispList(entries, &cfg->firstCount, cfg->capacity);
        DCStoreRange(entries, cfg->firstCount * sizeof(MPFDispEntry));
    }
    DCStoreRange(mDstArena, mNode->itemCount * 0x600);
}

// Picks the display list of a finished entry: the item's template when it is full, or else a
// copy cut to its vertex count.
void MPFDrawDisplayList::setupDrawCmds(MPFDispEntry* entry) {
    if (entry->vertexCount == MPFDispEntry::VERTEX_MAX) {
        u16 item = entry->item;
        u32 size = 0x300;
        u32 offset = item * size;
        u8* lists = mSrcArena;
        entry->displayListSize = size;
        entry->displayList = lists + offset;
    } else {
        if (entry->flags & MPFDispEntry::FLAG_TRANSLUCENT) {
            entry->displayList = &mDstArena[entry->item * 0x600 + 0x300];
        } else {
            entry->displayList = &mDstArena[entry->item * 0x600];
        }
        s32 size = (entry->vertexCount + 1) * 3;
        if (size & 0x1f) {
            entry->displayListSize = size + (0x20 - (size & 0x1f));
        } else {
            entry->displayListSize = size;
        }
        memcpy(entry->displayList, &mSrcArena[entry->item * 0x300], entry->displayListSize);
        while (size < entry->displayListSize) {
            entry->displayList[size] = 0;
            size++;
        }
        entry->displayList[2] = (u8)entry->vertexCount;
    }
}

// Corner offsets of an item facing the view: the two at the ground, then a pair per top
// variant (swaying layers or spread heights).
void MPFDrawDisplayList::scanBillboard(MPFDrawItem* item, ml::CVec3* corners, s32* countOut, s32* maskOut) {
    ml::CVec3 right;
    ml::CVec3 left;
    ml::CVec3* top;

    if (item->flags & MPFDrawItem::FLAG_LAYERED) {
        corners[0].set(-item->halfWidth, 0.0f, 0.0f);
        corners[1].set(item->halfWidth, 0.0f, 0.0f);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, corners[0], corners[0]);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, corners[1], corners[1]);

        MpfsysLayerRec* layer = sMpfsysDrawState->getLayerRecord(item->layerIndex);
        top = &corners[2];
        if (item->heightSpread) {
            for (int i = 0; i < getBillboardCount(); i++) {
                f32 y = item->height *
                        (i * (2.0f * item->heightSpread) * getBillboardInvCount() + 1.0f - item->heightSpread);
                left.set(-item->halfWidth, y, 0.0f);
                right.set(item->halfWidth, y, 0.0f);
                PSMTXMultVec(sMpfCameraRotMatrix.mtx, left, left);
                PSMTXMultVec(sMpfCameraRotMatrix.mtx, right, right);
                PSMTXMultVec(layer->mMtxA.mtx, left, top[0]);
                PSMTXMultVec(layer->mMtxA.mtx, right, top[1]);
                top += 2;
                layer++;
            }
            *countOut = getBillboardCount();
            if (item->flags & MPFDrawItem::FLAG_FLIP) {
                top = &corners[2];
                for (int i = 0; i < getBillboardCount(); i++) {
                    top[0].y = -top[0].y;
                    top[1].y = -top[1].y;
                    top += 2;
                }
            }
        } else {
            left.set(-item->halfWidth, item->height, 0.0f);
            right.set(item->halfWidth, item->height, 0.0f);
            PSMTXMultVec(sMpfCameraRotMatrix.mtx, left, left);
            PSMTXMultVec(sMpfCameraRotMatrix.mtx, right, right);
            for (int i = 0; i < getBillboardCount(); i++) {
                PSMTXMultVec(layer->mMtxA.mtx, left, top[0]);
                PSMTXMultVec(layer->mMtxA.mtx, right, top[1]);
                top += 2;
                layer++;
            }
            *countOut = getBillboardCount();
            if (item->flags & MPFDrawItem::FLAG_FLIP) {
                top = &corners[2];
                for (int i = 0; i < getBillboardCount(); i++) {
                    top[0].y = -top[0].y;
                    top[1].y = -top[1].y;
                    top += 2;
                }
            }
        }
        *maskOut = -1;
    } else if (item->heightSpread) {
        corners[0].set(-item->halfWidth, 0.0f, 0.0f);
        corners[1].set(item->halfWidth, 0.0f, 0.0f);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, corners[0], corners[0]);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, corners[1], corners[1]);
        top = &corners[2];
        for (int i = 0; i < 10; i++) {
            f32 y = item->height * (0.1f * (i % 10 * (2.0f * item->heightSpread)) + 1.0f - item->heightSpread);
            left.set(-item->halfWidth, y, 0.0f);
            right.set(item->halfWidth, y, 0.0f);
            PSMTXMultVec(sMpfCameraRotMatrix.mtx, left, top[0]);
            PSMTXMultVec(sMpfCameraRotMatrix.mtx, right, top[1]);
            top += 2;
        }
        *countOut = 10;
        *maskOut = -1;
        if (item->flags & MPFDrawItem::FLAG_FLIP) {
            for (int i = 0; i < 20; i++) {
                corners[2 + i].y = -corners[2 + i].y;
            }
        }
    } else {
        *maskOut = 0;
        corners[0].set(-item->halfWidth, 0.0f, 0.0f);
        corners[1].set(item->halfWidth, 0.0f, 0.0f);
        corners[2].set(-item->halfWidth, item->height, 0.0f);
        corners[3].set(item->halfWidth, item->height, 0.0f);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, corners[0], corners[0]);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, corners[1], corners[1]);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, corners[2], corners[2]);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, corners[3], corners[3]);
        if (item->flags & MPFDrawItem::FLAG_FLIP) {
            corners[0].y = -corners[0].y;
            corners[1].y = -corners[1].y;
        }
    }
}

} // namespace mpfsys

// Whether any of the slot can be in front of the viewpoint.
bool MPFDrawSlot::checkProbeRange() {
    ml::CVec3 diff;
    nw4r::math::VEC3Sub(diff, pos, sMpfProbeRefVec3);
    f32 depth = sColiProbeCoefVec.x * diff.x + sColiProbeCoefVec.z * diff.z;
    if (depth <= 0.0f) {
        f32 distSq = diff.x * diff.x + diff.z * diff.z;
        f32 radius;
        if (flags & FLAG_RADIUS_40) {
            radius = 40.0f;
        } else if (flags & FLAG_RADIUS_20) {
            radius = 20.0f;
        } else {
            radius = 10.0f;
        }
        radius *= 2.0f;
        if (distSq > radius * radius) {
            return false;
        }
    }
    return true;
}

namespace mpfsys {

// Starts a display-list entry for a slot's item.
static inline void startEntry(MPFDispEntry* entry, const MPFDrawSlot* slot) {
    entry->vertexCount = 0;
    entry->flags = 0;
    entry->nextPosition = entry->positions;
    entry->nextColor = entry->colors;
    entry->byteCount = 3;
    entry->item = slot->item;
}

// Writes the billboards in view as quads, one opaque and one translucent entry at a time.
void MPFDrawDisplayList::writeDispList(MPFDispEntry* entries, s32* counter, s32 limit) {
    // Not through getData: the parameters are then saved in another order.
    MPFDrawItem* items = (MPFDrawItem*)((u8*)sMpfDrawDataBase + mNode->itemOffset);
    s32 currentItem = -1;
    ml::CVec3* corners = (ml::CVec3*)Coli_GetWorkArea();
    s32 variantMask = 0;
    s32 variantCount = 8;
    MPFDispEntry* opaque = nullptr;
    MPFDispEntry* translucent = nullptr;
    f32 distSq;
    f32 minFadeEnd = sMpfsysDrawState->getLayerScale();
    MPFDrawSlot* slot = mSlotHead;
    f32 minFadeStart = sMpfsysDrawState->mFoldedLayerScale;
    BOOL canBeOpaque;
    while (slot != nullptr) {
        if (slot->checkProbeRange()) {
            u8 itemIndex = slot->item;
            MPFDrawItem* item = &items[itemIndex];
            if (sMpfDispListBitMaskTable[item->layerFlag >> 5] & (1 << (item->layerFlag & 31))) {
                slot = slot->chainNext;
                continue;
            }

            f32 fadeEnd = item->fadeEnd;
            f32 fadeStart;
            if (minFadeEnd > fadeEnd) {
                fadeEnd = minFadeEnd;
                fadeStart = minFadeStart;
            } else {
                fadeStart = item->fadeStart;
            }
            f32 fadeScale = 1.0f / (fadeEnd - fadeStart);
            f32 fadeEndSq = fadeEnd * fadeEnd;
            f32 fadeStartSq = fadeStart * fadeStart;

            if (currentItem != itemIndex) {
                if (opaque != nullptr) {
                    setupDrawCmds(opaque);
                    opaque = nullptr;
                }
                if (translucent != nullptr) {
                    setupDrawCmds(translucent);
                    translucent = nullptr;
                }
                if (limit <= *counter && opaque == nullptr && translucent == nullptr) {
                    return;
                }
                scanBillboard(item, corners, &variantCount, &variantMask);
                currentItem = slot->item;
                canBeOpaque = !(item->flags & MPFDrawItem::FLAG_TRANSLUCENT);
            }

            f32 rangeSq = slot->range * slot->range;
            f32 nearRange = item->nearRange;
            s32 count = slot->count;
            MPFDrawProbe* probe = &slot->probes[0];
            for (s32 i = 0; i < count; i++, probe++) {
                ml::CVec3 diff;
                ml::CVec3 side;
                s32 alpha;
                if (slot->flags & MPFDrawSlot::FLAG_FADE_OUT) {
                    if (probe->fade == 0) {
                        continue;
                    }
                    nw4r::math::VEC3Sub(diff, probe->pos, sMpfProbeRefVec3);
                    f32 depth = sColiProbeCoefVec.dot(diff);
                    if (depth <= 0.0f) {
                        probe->fade = 0;
                        continue;
                    }
                    depth *= sBillboardProbeScaleA;
                    f32 radius = depth * sBillboardProbeScaleB + nearRange;
                    nw4r::math::VEC3Scale(side, sColiProbeCoefVec, depth);
                    nw4r::math::VEC3Sub(side, diff, side);
                    if (ml::CVec3::dot(side, side) >= radius * radius) {
                        probe->fade = 0;
                        continue;
                    }
                    probe->fade--;
                    alpha = probe->fade * 17;
                    slot->flags |= MPFDrawSlot::FLAG_FADING;
                } else {
                    nw4r::math::VEC3Sub(diff, probe->pos, sMpfProbeRefVec3);
                    distSq = ml::CVec3::dot(diff, diff);
                    if (rangeSq > distSq) {
                        if (nearRange < distSq) {
                            f32 depth = sColiProbeCoefVec.dot(diff);
                            if (depth <= 0.0f) {
                                probe->fade = 15;
                                continue;
                            }
                            depth *= sBillboardProbeScaleA;
                            f32 radius = depth * sBillboardProbeScaleB + nearRange;
                            nw4r::math::VEC3Scale(side, sColiProbeCoefVec, depth);
                            nw4r::math::VEC3Sub(side, diff, side);
                            if (ml::CVec3::dot(side, side) >= radius * radius) {
                                probe->fade = 15;
                                continue;
                            }
                        }
                        if (probe->fade < 15) {
                            probe->fade++;
                            alpha = probe->fade * 17;
                        } else {
                            alpha = 0xFF;
                        }
                        if (distSq < fadeEndSq) {
                            if (!(distSq > fadeStartSq)) {
                                continue;
                            }
                            alpha = 255.0f * (fadeScale * (nw4r::math::FSqrt(distSq) - fadeStart));
                        }
                    } else {
                        if (probe->fade == 0) {
                            continue;
                        }
                        f32 depth = sColiProbeCoefVec.dot(diff);
                        if (depth <= 0.0f) {
                            probe->fade = 0;
                            continue;
                        }
                        depth *= sBillboardProbeScaleA;
                        f32 radius = depth * sBillboardProbeScaleB + nearRange;
                        nw4r::math::VEC3Scale(side, sColiProbeCoefVec, depth);
                        nw4r::math::VEC3Sub(side, diff, side);
                        if (ml::CVec3::dot(side, side) >= radius * radius) {
                            probe->fade = 0;
                            continue;
                        }
                        probe->fade--;
                        alpha = probe->fade * 17;
                    }
                }

                MPFDispEntry* entry;
                if (alpha == 0xFF && canBeOpaque) {
                    if (opaque == nullptr) {
                        if (limit <= *counter) {
                            if (translucent != nullptr) {
                                continue;
                            }
                            return;
                        }
                        (*counter)++;
                        opaque = entries;
                        startEntry(opaque, slot);
                        entries++;
                    }
                    entry = opaque;
                } else {
                    if (translucent == nullptr) {
                        if (limit <= *counter) {
                            if (opaque != nullptr) {
                                continue;
                            }
                            return;
                        }
                        (*counter)++;
                        translucent = entries;
                        startEntry(translucent, slot);
                        translucent->flags |= MPFDispEntry::FLAG_TRANSLUCENT;
                        entries++;
                    }
                    entry = translucent;
                }

                // GX_RGBA6 colour.
                s32 red = probe->color.r;
                s32 green = probe->color.g;
                s32 blue = probe->color.b;
                // Word-aligned: retail stores the packed word and reads the bytes back.
                nw4r::ut::Color color ALIGN(4) = (((alpha >> 2) << 8) | ((blue >> 2) << 14)) | (((red >> 2) << 26) | ((green >> 2) << 20));
                s32 seed = blue + red + (green + i);
                s32 variant = (variantMask & (seed % variantCount * 2)) + 2;
                if (seed & 1) {
                    nw4r::math::VEC3Add(entry->nextPosition[3], probe->pos, corners[0]);
                    nw4r::math::VEC3Add(entry->nextPosition[0], probe->pos, corners[1]);
                    nw4r::math::VEC3Add(entry->nextPosition[2], probe->pos, (const nw4r::math::VEC3*)&corners[variant]);
                    nw4r::math::VEC3Add(entry->nextPosition[1], probe->pos, (const nw4r::math::VEC3*)&corners[variant + 1]);
                } else {
                    nw4r::math::VEC3Add(entry->nextPosition[0], probe->pos, corners[0]);
                    nw4r::math::VEC3Add(entry->nextPosition[3], probe->pos, corners[1]);
                    nw4r::math::VEC3Add(entry->nextPosition[1], probe->pos, (const nw4r::math::VEC3*)&corners[variant]);
                    nw4r::math::VEC3Add(entry->nextPosition[2], probe->pos, (const nw4r::math::VEC3*)&corners[variant + 1]);
                }
                entry->nextPosition += 4;
                entry->nextColor->r = color.r;
                entry->nextColor->g = color.g;
                entry->nextColor->b = color.b;
                entry->nextColor++;
                entry->vertexCount += 4;
                entry->byteCount += 4 * 3;
                if (entry->vertexCount >= MPFDispEntry::VERTEX_MAX) {
                    setupDrawCmds(entry);
                    if (alpha == 0xFF && canBeOpaque) {
                        opaque = nullptr;
                    } else {
                        translucent = nullptr;
                    }
                }
            }
        }
        slot = slot->chainNext;
    }

    if (opaque != nullptr) {
        setupDrawCmds(opaque);
    }
    if (translucent != nullptr) {
        setupDrawCmds(translucent);
    }
}

void MPFDrawDisplayList::setPlainDrawNode(MPFDrawNode* node) {
    mNode = node;
    if (node->itemCount != 0) {
        drawPlainList();
    }
}

void MPFDrawDisplayList::setColorDrawNode(MPFDrawNode* node) {
    mNode = node;
    if (node->itemCount != 0) {
        drawColoredList();
    }
}

// Draws the opaque entries of the current buffer.
void MPFDrawDisplayList::drawPlainList() {
    MPFDrawCfg* cfg = (MPFDrawCfg*)MpfDrawWalkConfig;
    u32 offset;
    u32 positions;
    u32 colors;
    MPFDrawItem* items = sMpfDrawDataBase->getData<MPFDrawItem>(mNode->itemOffset);
    u8* entries = (u8*)cfg->entries;
    s32 count;
    s32 i;

    if (cfg->flags & MPFDrawCfg::FLAG_FIRST) {
        count = cfg->firstCount;
    } else {
        if (!(cfg->flags & MPFDrawCfg::FLAG_SECOND)) return;
        count = cfg->secondCount;
        entries += cfg->capacity * sizeof(MPFDispEntry);
    }
    if (count == 0) return;

    MpfDrawState::setupGfxMode5();
    MpfDrawState::disableAlphaBlend();
    MpfDrawState::disableZMode();

    for (i = 0, offset = 0; i < count; offset += sizeof(MPFDispEntry), i++) {
        MPFDispEntry* entry = (MPFDispEntry*)(entries + offset);
        // The arrays follow each other on cache lines.
        positions = offset + offsetof(MPFDispEntry, positions);
        colors = positions + ROUND_UP(sizeof(entry->positions), 32);
        if (!(entry->flags & MPFDispEntry::FLAG_TRANSLUCENT)) {
            MpfDrawState::bindTexture(items[entry->item].texIndex, items[entry->item].texScale);
            MpfDrawState::setFogIndex(items[entry->item].texMap);
            if (items[entry->item].flags & MPFDrawItem::FLAG_AMBIENT) {
                MpfDrawState::applyAmbient();
            } else {
                MpfDrawState::resetAmbient();
            }
            GXSetArray(GX_VA_POS, entries + positions, sizeof(Vec));
            GXSetArray(GX_VA_CLR0, entries + colors, sizeof(MPFDrawCol));
            GXCallDisplayList(entry->displayList, entry->displayListSize);
        }
    }
}

// Draws the translucent entries of the current buffer.
void MPFDrawDisplayList::drawColoredList() {
    MPFDrawCfg* cfg = (MPFDrawCfg*)MpfDrawWalkConfig;
    u32 offset;
    u32 positions;
    u32 colors;
    MPFDrawItem* items = sMpfDrawDataBase->getData<MPFDrawItem>(mNode->itemOffset);
    u8* entries = (u8*)cfg->entries;
    s32 count;
    s32 i;

    if (cfg->flags & MPFDrawCfg::FLAG_FIRST) {
        count = cfg->firstCount;
    } else {
        if (!(cfg->flags & MPFDrawCfg::FLAG_SECOND)) return;
        count = cfg->secondCount;
        entries += cfg->capacity * sizeof(MPFDispEntry);
    }
    if (count == 0) return;

    MpfDrawState::setupGfxMode5();
    MpfDrawState::enableAlphaBlend();
    MpfDrawState::enableZMode();
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);

    for (i = 0, offset = 0; i < count; offset += sizeof(MPFDispEntry), i++) {
        MPFDispEntry* entry = (MPFDispEntry*)(entries + offset);
        // The arrays follow each other on cache lines.
        positions = offset + offsetof(MPFDispEntry, positions);
        colors = positions + ROUND_UP(sizeof(entry->positions), 32);
        if (entry->flags & MPFDispEntry::FLAG_TRANSLUCENT) {
            MpfDrawState::bindTexture(items[entry->item].texIndex, items[entry->item].texScale);
            MpfDrawState::setFogIndex(items[entry->item].texMap);
            if (items[entry->item].flags & MPFDrawItem::FLAG_AMBIENT) {
                MpfDrawState::applyAmbient();
            } else {
                MpfDrawState::resetAmbient();
            }
            GXSetArray(GX_VA_POS, entries + positions, sizeof(Vec));
            GXSetArray(GX_VA_CLR0, entries + colors, sizeof(MPFDrawCol));
            GXCallDisplayList(entry->displayList, entry->displayListSize);
        }
    }
}

void MPFDrawDisplayList::drawPaired(void*, void*) {}

void MPFDrawDisplayList::draw(void*, void*) {}

} // namespace mpfsys
