#pragma once

#include <types.h>

//Unofficial name
class CStopwatchUtil {
public:
    struct StopwatchEntry{
        enum Flags{
            FLAGS_OCCUPIED = (1 << 0)
        };

        u8 mFlags; //0x0
        char mString[23]; //0x1
        s64 mTime; //0x18 when the stopwatch was started
        float mCostTime; //0x20 in frames of 1/60 second
        u8 pad_24[0x28 - 0x24];
    };

public:
    static void initialize();
    static void entry(const char* pStr);
    static void updateCostTime(const char* pStr);
    static float getCostTime(const char* pStr);

private:
    static inline StopwatchEntry* findEntry(const char* pStr);
    static inline StopwatchEntry* findEmptyEntry();

    static const int MAX_ENTRIES = 16;
    static StopwatchEntry sEntries[MAX_ENTRIES];
};
