#pragma once

#include <types.h>

// Quicksort mix-in. The derived container supplies the element accessor
// get() and the sort key value(); sort() recurses over [lo, hi].
// Retail RTTI: "QSort<cf::CfObjEnumList::sObjInfo *, float>" (global namespace).
template <typename T, typename K>
class QSort {
public:
    virtual T* get(int idx) = 0;
    virtual K value(int idx) = 0;

    void sort(int lo, int hi) {
        if (lo != hi) {
            int p = findSortPivot(lo, hi);
            if (p != -1) {
                int m = partitionSortList(lo, hi, p);
                sort(lo, m - 1);
                sort(m, hi);
            }
        }
    }

    int findSortPivot(int lo, int hi) {
        int p = lo + 1;
        while (p <= hi && value(lo) == value(p)) {
            p++;
        }
        if (p > hi) {
            return -1;
        }
        if (value(lo) >= value(p)) {
            return lo;
        }
        return p;
    }

    // Hoare partition: scan from both ends against value(pivot) and swap
    // out-of-place elements through get().
    int partitionSortList(int lo, int hi, int pivot) {
        int i = lo;
        int j = hi;
        K pivotValue = value(pivot);
        while (i <= j) {
            while (i <= hi && value(i) < pivotValue) {
                i++;
            }
            while (j >= lo && value(j) >= pivotValue) {
                j--;
            }
            if (i > j) {
                break;
            }
            T saved = *get(i);
            *get(i) = *get(j);
            *get(j) = saved;
            i++;
            j--;
        }
        return i;
    }
};
