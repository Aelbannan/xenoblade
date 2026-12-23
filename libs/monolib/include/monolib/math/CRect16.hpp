#pragma once

#include <types.h>
#include "monolib/math/CPnt16.hpp"

namespace ml {
    struct CRect16 {
        static CRect16 zero;

        CRect16(){
        }
    
        CRect16(s16 x, s16 y, s16 width, s16 height){
            set(x, y, width, height);
        }

        CRect16(const CPnt16& pos, const CPnt16& size){
            set(pos, size);
        }

        void set(s16 x, s16 y, s16 width, s16 height){
            mPos.x = x;
            mPos.y = y;
            mSize.x = width;
            mSize.y = height;
        }

        void set(const CPnt16& pos, const CPnt16& size){
            mPos.x = pos.x;
            mPos.y = pos.y;
            mSize.x = size.x;
            mSize.y = size.y;
        }
    
        static s16 min(s16 a, s16 b){
            if(a < b) return a;
            return b;
        }

        static s16 max(s16 a, s16 b){
            if(a > b) return a;
            return b;
        }

        s16 getLeft() const { return mPos.x; }
        s16 getTop() const { return mPos.y; }
        s16 getRight() const { return mPos.x + mSize.x; }
        s16 getBottom() const { return mPos.y + mSize.y; }
        s16 getWidth() const { return mSize.x; }
        s16 getHeight() const { return mSize.y; }
        bool isCross(const CRect16& r) const {
            s16 rightA = getRight();
            s16 rightB = r.getRight();
            s16 leftA = getLeft();
            s16 leftB = r.getLeft();
            s16 right = max(rightA, rightB);
            s16 left = min(leftA, leftB);
            bool cross = right - left < getWidth() + r.getWidth();
            if (cross) {
                s16 bottomA = getBottom();
                s16 bottomB = r.getBottom();
                s16 topA = getTop();
                s16 topB = r.getTop();
                s16 bottom = max(bottomA, bottomB);
                s16 top = min(topA, topB);
                cross = bottom - top < getHeight() + r.getHeight();
            }
            return cross;
        }
        CRect16 intersect(const CRect16& r) const {
            if (!isCross(r)) {
                return CRect16(0, 0, 0, 0);
            }
            s16 left = max(getLeft(), r.getLeft());
            s16 top = max(getTop(), r.getTop());
            s16 right = min(getRight(), r.getRight());
            s16 bottom = min(getBottom(), r.getBottom());
            return CRect16(left, top, right - left, bottom - top);
        }
        bool isEmpty() const {
            return mSize.x <= 0 || mSize.y <= 0;
        }

        bool isInside(const CPnt16& point) const;

        struct{
        CPnt16 mPos; //0x0
        CPnt16 mSize; //0x4
        };
    };
} //namespace ml
