#ifndef NW4R_G3D_RES_RES_USER_AC_H
#define NW4R_G3D_RES_RES_USER_AC_H
// ResUserData accessors (debug "_ac" header), included at the end of
// g3d_resuser.h. Game code builds without NDEBUG, so these checks are live
// there and report this file name and their line. Retail lines:
//   38  ResUserDataItem resource macro (alignment assert, ref() checks)
//   54  GetValueS32Array type assert
//   61  GetValueF32Array type assert
//   68  GetValueString type assert
//   87  ResUserData ref() check
// The line layout below is kept to those numbers.

namespace nw4r {
namespace g3d {

class ResUserDataItem : public ResCommon<ResUserDataItemData> {
public:




















    NW4R_G3D_RESOURCE_FUNC_DEF_AC(ResUserDataItem, 0x3);

    const char* GetName() const {
        return ofs_to_ptr<char>(ref().toName);
    }

    ResUserDataItemData::ValueType GetValueType() const {
        return ref().type;
    }

    u32 GetNumData() const {
        return ref().numData;
    }

    s32* GetValueS32Array() {

        NW4R_ASSERT(GetValueType() == ResUserDataItemData::S32);
        return ofs_to_ptr<s32>(ref().toData);
    }

    f32* GetValueF32Array() {


        NW4R_ASSERT(GetValueType() == ResUserDataItemData::F32);
        return ofs_to_ptr<f32>(ref().toData);
    }

    const char* GetValueString() const {


        NW4R_ASSERT(GetValueType() == ResUserDataItemData::STRING);
        return ofs_to_ptr<char>(ref().toData);
    }
};

class ResUserData : public ResCommon<ResUserDataData> {
public:
    static const char* ResClassName() { return "ResUserData"; }

    explicit ResUserData(void* p = NULL) : ResCommon<ResUserDataData>(p) {}

    const ResUserDataData& ref() const {







        NW4R_G3D_ASSERT_VALID_OBJ(ResUserData);
        return *ptr();
    }

    u32 GetNumData() const {
        return ResDic(const_cast<ResDicData*>(&ref().dict)).GetNumData();
    }

    ResUserDataItem GetResUserDataItem(int idx) const {
        return ResUserDataItem(
            ResDic(const_cast<ResDicData*>(&ref().dict))[idx]);
    }

    ResUserDataItem GetResUserDataItem(const char* pName) const {
        return ResUserDataItem(
            ResDic(const_cast<ResDicData*>(&ref().dict))[pName]);
    }
};

} // namespace g3d
} // namespace nw4r

#endif
