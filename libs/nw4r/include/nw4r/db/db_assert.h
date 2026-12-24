#ifndef NW4R_DB_ASSERT_H
#define NW4R_DB_ASSERT_H

#include <nw4r/types_nw4r.h>

namespace nw4r
{
    namespace db
    {
        // Forward declarations
        namespace detail {
            struct ConsoleHead;
        }


        #define NW4R_WARNING(...) nw4r::db::Warning(__FILE__, __LINE__, __VA_ARGS__)
        #define NW4R_PANIC(...) nw4r::db::Panic(__FILE__, __LINE__, __VA_ARGS__)
        // Release libraries (nw4r, SDK) are built with NDEBUG: the header
        // asserts compile out there, while game code keeps them inlined.
        #ifdef NDEBUG
        #define NW4R_DB_ASSERT(exp, ...) ((void)0)
        #define NW4R_DB_ASSERT_WARN(exp, ...) ((void)0)
        #define NW4R_DB_CHECK_WARN(exp, ...) ((void)0)
        #else
        #define NW4R_DB_ASSERT(exp, ...) \
            if(!(exp))                \
            nw4r::db::Panic(__FILE__, __LINE__, __VA_ARGS__)

        #define NW4R_DB_ASSERT_WARN(exp, ...) \
            if(!(exp))                \
            nw4r::db::Warning(__FILE__, __LINE__, __VA_ARGS__)

        // The same warning as an expression. FSqrt uses this form: without the IR
        // optimizer retail still compares its unused 0 (CColiObject::ResolveContacts).
        // AsinRad/AcosRad use the if form above (CMdlLook::aim).
        #define NW4R_DB_CHECK_WARN(exp, ...) \
            (void)((exp) || (nw4r::db::Warning(__FILE__, __LINE__, __VA_ARGS__), 0))
        #endif

        // Release libraries (nw4r, SDK) are built with NDEBUG; game code is not.
        #ifdef NDEBUG
        #define NW4R_ASSERT(exp) ((void)0)
        #else
        #define NW4R_ASSERT(exp) \
            (void)((exp) || (nw4r::db::Panic(__FILE__, __LINE__, "NW4R:Failed assertion " #exp), 0))
        #endif

        // Range assert (retail message "<var> is out of bounds(%d)\n%d <= <var> <= %d not satisfied.").
        #ifdef NDEBUG
        #define NW4R_ASSERT_MINMAX(var, minValue, maxValue) ((void)0)
        #else
            #define NW4R_ASSERT_MINMAX(var, minValue, maxValue) \
    (void)(((minValue) <= (var) && (var) <= (maxValue)) || (nw4r::db::Panic(__FILE__, __LINE__, #var " is out of bounds(%d)\n%d <= " #var " <= %d not satisfied.", (int)(var), (int)(minValue), (int)(maxValue)), 0))
        #endif

        // Pointer assert (retail message "NW4R:Pointer must not be NULL (<p>)").
        #ifdef NDEBUG
        #define NW4R_ASSERT_PTR(p) ((void)0)
        #else
        #define NW4R_ASSERT_PTR(p) \
            (void)((p) != NULL || (nw4r::db::Panic(__FILE__, __LINE__, "NW4R:Pointer must not be NULL (" #p ")"), 0))
        #endif

        // Pointer validity assert (retail message
        // "NW4R:Pointer Error\n<p>(=%p) is not valid pointer."): accepts MEM1
        // (cached/uncached), MEM2 and the locked-cache window.
        #define NW4R_IS_VALID_PTR(p) \
            ((((unsigned long)(p) & 0xFF000000) == 0x80000000) || \
             (((unsigned long)(p) & 0xFF800000) == 0x81000000) || \
             (((unsigned long)(p) & 0xF8000000) == 0x90000000) || \
             (((unsigned long)(p) & 0xFF000000) == 0xC0000000) || \
             (((unsigned long)(p) & 0xFF800000) == 0xC1000000) || \
             (((unsigned long)(p) & 0xF8000000) == 0xD0000000) || \
             (((unsigned long)(p) & 0xFFFFC000) == 0xE0000000))
        #ifdef NDEBUG
        #define NW4R_ASSERT_VALID_PTR(p) ((void)0)
        #else
        #define NW4R_ASSERT_VALID_PTR(p) \
            (void)(NW4R_IS_VALID_PTR(p) || (nw4r::db::Panic(__FILE__, __LINE__, "NW4R:Pointer Error\n" #p "(=%p) is not valid pointer.", (p)), 0))
        #endif

        /* DECL_WEAK */ void VPanic(const char* file, int line, const char* fmt, std::va_list vlist, bool halt);
        /* DECL_WEAK */ void Panic(const char* file, int line, const char* fmt, ...);
        /* DECL_WEAK */ void VWarning(const char* file, int line, const char* fmt, std::va_list vlist);
        /* DECL_WEAK */ void Warning(const char* file, int line, const char* msg, ...);
        
        namespace detail
        {
            void Log(const char* fmt, ...);
        }
        
        detail::ConsoleHead* Assertion_SetConsole(detail::ConsoleHead* console);
        detail::ConsoleHead* Assertion_GetConsole();
        void Assertion_ShowConsole(u32 time);
        void Assertion_HideConsole();
        void Assertion_SetWarningTime(u32 time);
        bool Assertion_SetAutoWarning(bool enable);
    }
}

#endif
