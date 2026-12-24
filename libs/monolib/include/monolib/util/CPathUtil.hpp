#pragma once

#include <types.h>
#include "monolib/util/FixStr.hpp"

namespace ml{

    /// Utility class for path and filename string manipulation.
    class CPathUtil {
    public:
        /// Returns a pointer to the filename portion (past the last path separator) of the given path.
        static const char* getFilePtrFromPath(const char* pPath);

        /// Returns a pointer to the file extension portion (past the last '.') of the given filename.
        static const char* getFileExtPtr(const char* pFilename);

        /// Returns the filename portion of the given path without its extension.
        static FixStr<64> getNoPathExtName(const char* pPath);

        /// Converts an integer to a left-padded zero-digit string, stored in outStr.
        static void itoa(FixStr<16>& outStr, int num, int digits);

        /// Removes the file extension from a fixed string in-place. False when there is none
        /// or the string starts with the '.'.
        template <size_t N>
        static inline bool removeExt(FixStr<N>& str){
            int length = str.rfind(".", -1);
            if((u32)length + 1 <= 1) return false;

            str = str.substr(0, length);
            return true;
        }
    };

}
