#pragma once

#include <cstring>
#include <cstdarg>
#include <cstdio>
#include <cstdarg>

namespace ml{

    //Unofficial name
    class _FixStr_iterator_base {
    public:
        _FixStr_iterator_base(const char* ptr) : mPtr(ptr){}

        bool operator!=(const _FixStr_iterator_base& rhs) const {
            return mPtr != rhs.mPtr;
        }

    protected:
        const char* mPtr; //0x0
    };

    //Unofficial name. Character position in a FixStr, what rfind walks with.
    class _FixStr_const_iterator : public _FixStr_iterator_base {
    public:
        _FixStr_const_iterator(const char* ptr) : _FixStr_iterator_base(ptr){}

        const char& operator*() const {
            return *mPtr;
        }

        _FixStr_const_iterator& operator--(){
            --mPtr;
            return *this;
        }

        _FixStr_const_iterator& operator+=(int n){
            mPtr += n;
            return *this;
        }
    };

    template <size_t N>
    struct FixStr{
        FixStr();

        //probably fake
        FixStr(bool initialize){
            if(initialize){
                clear();
            }
        }

        FixStr(const FixStr<N>& str){
            *this = str;
        }

        FixStr(const char* str){
            *this = str;
        }

        FixStr(FixStr<N>& str, int pos, int length){
            clear();
            if (str.empty()) return;

            //Copy entire string if length is -1
            if (length == npos) length = str.mLength;
            std::strncpy(mString, str.mString + pos, length);
            //Stop the string after the copied characters, and recalculate the length
            mString[length] = 0;
            mLength = std::strlen(mString);
        }

        void clear(){
            mString[0] = 0;
            mLength = 0;
        }

        FixStr<N>& operator=(const FixStr<N>& str){
            mLength = std::strlen(str.c_str());
            std::strcpy(mString, str.c_str());
            return *this;
        }

        FixStr<N>& operator=(const char* str){
            mLength = std::strlen(str);
            std::strcpy(mString, str);
            return *this;
        }

        void format(const char* format, ...);

        FixStr<N>& operator+=(const char* str);
        FixStr<N>& operator+=(const FixStr<N>& str);

        bool operator==(const char* str) const {
            return std::strcmp(c_str(), str) == 0;
        }

        bool operator!=(const char* str) const {
            return std::strcmp(c_str(), str) != 0;
        }

        FixStr<N> operator+(const FixStr<N>& str) const {
            FixStr<N> result = *this;
            result += str;
            return result;
        }

        FixStr<N> operator+(const char* str) const {
            FixStr<N> result = *this;
            result += str;
            return result;
        }

        char operator[](int index) {
            return mString[index];
        }

        operator const char*() const {
            return mString;
        }

        const char* c_str() const {
            return mString;
        }

        int size() const {
            return mLength;
        }

        bool empty() const {
            return size() == 0;
        }
        
        //Sets the given string to the first characters of this string, up to the specified length.
        //TODO: This might just be substr, but when the start index is 0?
        const char* substr(int pos = 0, int length = npos) {
            FixStr<N> str = FixStr(*this, pos, length);
            return str.c_str();
        }

        //void erase(int, int){}
        //void erase(const char*){}
        //append_int(const int&){}
        //void insert(int r4, char const* str, int r6){}

        //Cuts the string off at the given position. Name known, behavior inferred
        //from CTaskCulling::reloadOccFrustums.
        void slice(int pos){
            if (pos < mLength) {
                mString[pos] = 0;
                mLength = pos;
            }
        }

        //also has version with const char& and const FixStr<64>&
        void append_back(const char* str){
            int strLength = std::strlen(str);
            std::strcat(mString, str);
            mLength += strLength;
        }

        int append_front(const char* str){

        }

        int find(const char* str, int pos = 0) const {
            int strLength = std::strlen(str);
            while (pos < mLength) {
                if (std::strncmp(&mString[pos], str, strLength) == 0) return pos;
                pos++;
            }

            return npos;
        }

        int rfind(const char* str, int pos = npos) const {
            if (size() == 0) return npos;

            int strLength = std::strlen(str);
            _FixStr_const_iterator it(mString + pos);
            it += size();
            _FixStr_const_iterator end(mString + pos);

            for (; it != end; --it) {
                if (!std::strncmp(&*it, str, strLength)) return &*it - mString;
            }

            //Reached start of string without finding the string
            return npos;
        }

        int find_last_of(char c, int pos) const {

        }

        //TODO: this might be a CPathUtil inline?
        void unkInline1(const char* str){
            int index = rfind(str, -1);

            if(index != -1 && index + 1 < mLength){
                mString[index + 1] = 0;
                mLength = index;
            }
        }

    // public for compatibility
    char mString[N];
    int mLength;

    static const int npos = -1;
    };

    // Plain (non-inline) out-of-class definition: -inline auto TUs auto-inline
    // it as the bare stb/stw clear, -inline noauto TUs and static-object
    // __sinit construction call the weak out-of-line copy (retail CfRes,
    // CfGameManager, CGame).
    template <size_t N>
    FixStr<N>::FixStr(){
        clear();
    }

    // Retail inlines this size everywhere, array members included; there is no
    // out-of-line copy as there is for <32> and <64>.
    template <>
    inline FixStr<16>::FixStr(){
        clear();
    }

    // Also defined outside the class: retail emits the copies of these three at the end of the first
    // unit that uses each size, with the other deferred template members (CTaskGame, CfRes, CfScript).
    template <size_t N>
    void FixStr<N>::format(const char* format, ...){
        char buffer[0x100];
        std::va_list args;
        va_start(args, format);
        std::vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
        *this = buffer;
    }

    template <size_t N>
    FixStr<N>& FixStr<N>::operator+=(const char* str){
        int strLength = std::strlen(str);
        std::strcat(mString, str);
        mLength += strLength;
        return *this;
    }

    template <size_t N>
    FixStr<N>& FixStr<N>::operator+=(const FixStr<N>& str){
        return *this += str.c_str();
    }

}
