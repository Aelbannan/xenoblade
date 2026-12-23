#pragma once

#include <types.h>
#include "monolib/math.hpp"

class CView;
class CDrawGX;

#include "monolib/math/CRect16.hpp"

namespace ml {
// Distinct from CRect16 in MWCC mangling (Q22ml5CRect); same 8-byte layout.
struct CRect : public CRect16 {};
} // namespace ml

// Pointer state handed to the frame's press / drag / shape handlers (name is a guess).
struct CViewPointer {
    ml::CPnt16 mPos; // 0x0
    u8 unk4[0xC]; // 0x4
    int mType; // 0x10 (a press is 1)
};

// size: 0x5C
class CViewFrame {
public:
    // Part of the frame under the pointer.
    enum HitPart {
        HIT_TOP_RIGHT,
        HIT_TOP_LEFT,
        HIT_BOTTOM_RIGHT,
        HIT_BOTTOM_LEFT,
        HIT_LEFT,
        HIT_RIGHT,
        HIT_TOP,
        HIT_BOTTOM,
        HIT_NONE,
        HIT_MOVE,
        HIT_SPLIT_VERTICAL,
        HIT_SPLIT_HORIZONTAL
    };

    static const int TITLE_HEIGHT = 22;
    static const int CORNER_SIZE = 16;

    CViewFrame();
    virtual ~CViewFrame() {}

    void setOwner(CView* owner);
    bool hasOwner() const { return mOwner != nullptr; }
    s16 getBorder() const { return mBorder; }
    ml::CCol4 getColor() const;
    ml::CPnt16 getFrameSize() const;
    ml::CPnt16 getFrame2ViewOffset() const;
    ml::CRect16 getFrameRect() const;
    int CView_UnkVirtualFunc1(const CViewPointer* pointer);
    bool render(CView* pParent);
    void drawTitle(CDrawGX* draw);
    void drawBorder(CDrawGX* draw, const ml::CRect16& rect);
    void drawSplitLine(CDrawGX* draw, const ml::CPnt16& pos);
    int getPointerShape(int hit);
    int hitTestFrame(const CViewPointer* pointer) const;
    int updatePointerShape(const CViewPointer* pointer);
    int CView_UnkVirtualFunc9(const CViewPointer* pointer);
    int CView_UnkVirtualFunc8();
    ml::CRect16 getFrame2ViewRect(const ml::CRect16& frame) const;

    // Screen offset of the client area inside the parent.
    ml::CPnt16 getFrame2ViewPos(const ml::CPnt16& framePos) const {
        return framePos + getFrame2ViewOffset();
    }

    ml::CPnt16 getViewPos() const {
        return getFrame2ViewPos(mContent);
    }


    //0x0: vtable
    CView* mOwner; // 0x4
    ml::CCol4 mFrameColor; // 0x8
    ml::CCol4 mColor18; // 0x18 title text
    ml::CCol4 mColor28; // 0x28 title bar
    int mGrabbed; // 0x38 HitPart being dragged
    float unk3C; // 0x3C pointer distance to the right edge
    float unk40; // 0x40 pointer distance to the left edge
    float unk44; // 0x44 pointer distance to the top edge
    float unk48; // 0x48 pointer distance to the bottom edge
    float unk4C; // 0x4C pointer distance to the split line
    ml::CPnt16 mDragPos; // 0x50 pointer position of the last press or drag
    ml::CPnt16 mContent; // 0x54 position inside the parent
    s16 mBorder; // 0x58 border thickness in pixels

private:
    bool isInsideMoveArea(const ml::CRect16& rect, const ml::CPnt16& pos) const;
    bool isInsideTopRight(const ml::CRect16& rect, const ml::CPnt16& pos) const;
    bool isInsideTopLeft(const ml::CRect16& rect, const ml::CPnt16& pos) const;
    bool isInsideBottomRight(const ml::CRect16& rect, const ml::CPnt16& pos) const;
    bool isInsideBottomLeft(const ml::CRect16& rect, const ml::CPnt16& pos) const;
    bool isInsideLeft(const ml::CRect16& rect, const ml::CPnt16& pos) const;
    bool isInsideRight(const ml::CRect16& rect, const ml::CPnt16& pos) const;
    bool isInsideTop(const ml::CRect16& rect, const ml::CPnt16& pos) const;
    bool isInsideBottom(const ml::CRect16& rect, const ml::CPnt16& pos) const;
    bool isInsideSplitVertical(const ml::CPnt16& pos) const;
    bool isInsideSplitHorizontal(const ml::CPnt16& pos) const;
};
