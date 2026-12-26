#pragma once

#include <types.h>
#include "monolib/math.hpp"
#include "revolution/GX.h"

enum DrawPrim{
    PRIM_INVALID = -1,
    PRIM_REPEAT,
    PRIM_POINTS,
    PRIM_LINES,
    PRIM_LINES_DIRECT_COLOR,
    PRIM_LINESTRIP, // name-guess
    PRIM_LINESTRIP_DIRECT_COLOR,
    PRIM_TRIANGLESTRIP,
    PRIM_TRIANGLEFAN,
    PRIM_TRIANGLESTRIP_DIRECT_COLOR,
    PRIM_QUADS,
    PRIM_RECT_OUTLINES // name-guess: closed strips of 5 points
};

//Unofficial name
class CDrawGX {
public:
    CDrawGX();
    ~CDrawGX();

    void clear();
    void setMatrix(const ml::CMat34& mat);
    void setPerspective(const ml::CMat34& mat, float fovy, float znear, float zfar);
    void setCol(const ml::CCol3& col);
    void setCol(const ml::CCol4& col);
    void setZCompare(int mode);
    void setZWriteEnable(int enable);
    void setTex(GXTexObj* pTexObj, u16 width, u16 height);
    void begin(u32 primType, u32 vertCount);
    void add(const ml::CRect16& posRect, const ml::CRect16& texRect);
    void add(const ml::CRect16& rect);
    void add(s16 x, s16 y, s16 x2, s16 y2);
    void add(const ml::CVec3& vec);
    void add(s16 x, s16 y, const ml::CCol4& col);
    void add(s16 x, s16 y);
    void end();
    void renderRect(const ml::CRect16& rect);
    void renderCube(const ml::CVec3& boxMin, const ml::CVec3& boxMax);
    void renderCircle(const ml::CVec3& pos, int sides, float r);
    void setDepth(u32 id) { mDepth = id; }
    const ml::CCol4& getCol() const { return mCol; }

    void setBlend(bool enable){
        setFlag(FLAG_BLEND, enable);
    }

    void setFlag(u32 flag, bool state){
        if(state == true) mFlags |= flag;
        else mFlags &= ~flag;
    }

    bool checkFlag(u32 flag){
        return mFlags & flag;
    }

private:
    enum Flags{
        FLAG_0 = (1 << 0),
        FLAG_USE_TEX = (1 << 1),
        FLAG_INITIALIZED = (1 << 2), // setupGX has run for the current state
        FLAG_PERSPECTIVE = (1 << 3),
        FLAG_BLEND = (1 << 4),
        FLAG_MODEL_MTX = (1 << 5), // setMatrix was called (name-guess)
        FLAG_6 = (1 << 6),
        FLAG_7 = (1 << 7),
        FLAG_8 = (1 << 8),
        FLAG_9 = (1 << 9),
        FLAG_10 = (1 << 10),
        FLAG_11 = (1 << 11),
        FLAG_12 = (1 << 12),
        FLAG_13 = (1 << 13),
        FLAG_14 = (1 << 14),
        FLAG_15 = (1 << 15),
        FLAG_POINTS = (1 << 16),
        FLAG_LINES = (1 << 17),
        FLAG_DIRECT_COLOR = (1 << 18),
        FLAG_STRIP = (1 << 19), // strips and fans; nothing reads these two (name-guess)
        FLAG_QUADS = (1 << 20)
    };

    inline void setPrimType(u32 primType);
    inline void setupGX();

    u32 mFlags; //0x0
    ml::CCol4 mCol; //0x4
    float mOpacity; //0x14
    u32 mDrawPrim; //0x18
    u32 mDepth; // 0x1C depth layer, see CGXCache::scaleDepth
    u32 mVerts; //0x20
    float mZFar; //0x24
    float mZNear; //0x28
    float mFovy; //0x2C
    ml::CMat34 mCameraMtx; // 0x30 argument of setPerspective
    ml::CMat34 mViewMtx; // 0x60 its inverse
    ml::CMat34 mModelMtx; // 0x90 argument of setMatrix
    u32 mVertCount; //0xC0
    u32 mLineWidth; //0xC4
    u32 mZPos; //0xC8
    u8 mPrimitive; //0xCC

    static const int LINE_WIDTH = 6;
};
