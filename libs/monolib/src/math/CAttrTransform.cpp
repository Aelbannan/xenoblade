#include "monolib/math.hpp"

namespace ml{

    void CAttrTransform::update(){
        if(!(mFlags & FLAG_USE_MTX)){
            mPrevPos = mPos;

            if(mRot != mPrevRot){
                mPrevRot = mRot;
                if(mFlags & FLAG_USE_ZXY) mLocalQuat.setRotZXY(&mRot);
                else mLocalQuat.setRotXYZ(&mRot);
                mLocalMat.setRotQuat(mLocalQuat);
            }else{
                if(mFlags & FLAG_ADD_QUAT){
                    mLocalQuat *= mQuat;
                    mLocalMat.setRotQuat(mLocalQuat);
                    if (mFlags & FLAG_USE_ZXY) mLocalQuat.getRotZXY(&mPrevRot);
                    else mLocalQuat.getRotXYZ(&mPrevRot);
                    mRot = mPrevRot;
                }else if(mFlags & FLAG_USE_QUAT){
                    mLocalQuat = mQuat;
                    mLocalMat.setRotQuat(mLocalQuat);
                    if (mFlags & FLAG_USE_ZXY) mLocalQuat.getRotZXY(&mPrevRot);
                    else mLocalQuat.getRotXYZ(&mPrevRot);
                    mRot = mPrevRot;
                }
            }

            mLocalMat.replaceTranslation(mPrevPos);
            mLocalMat.invert(&mLocalMatInv);
        }else{
            mLocalMat = mMtx;
            mLocalMat.invert(&mLocalMatInv);
            CVec3 trans = mLocalMat.getTranslation();
            mPrevPos = trans;
            mPos = trans;
            mLocalMat.getRotQuat(mLocalQuat);
            if(mFlags & FLAG_USE_ZXY) mLocalQuat.getRotZXY(&mPrevRot);
            else mLocalQuat.getRotXYZ(&mPrevRot);
            mRot = mPrevRot;
        }

        //Reset flags 0-2
        this->mFlags &= ~(FLAG_USE_MTX | FLAG_ADD_QUAT | FLAG_USE_QUAT);
    }

    void CAttrTransform::clear() {
        mPos = CVec3::zero;
        mRot = CVec3::zero;
        mMtx.setUnit();
        mPrevPos = CVec3::zero;
        mPrevRot = CVec3::zero;
        mLocalMat.setUnit();
        mLocalMatInv.setUnit();
        mLocalQuat.setIdentity();
        mFlags = 0;
    }
} //namespace ml
