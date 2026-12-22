#include <new>
#include <stdlib.h>

// Default allocation functions. They are weak, and monolib's MemManager.cpp
// overrides operator new, delete and delete[]; retail dead-strips the rest.
// What survives of this file is std::exception's typeinfo: std::bad_alloc's
// base list emits the first copy of it in link order, and bad_cast keeps it alive.

DECL_WEAK void* operator new(size_t size) {
    void* p = malloc(size);

    if(p == NULL) throw std::bad_alloc();
    return p;
}

DECL_WEAK void* operator new[](size_t size) {
    return operator new(size);
}

DECL_WEAK void operator delete(void* p) throw() {
    if(p != NULL) free(p);
}

DECL_WEAK void operator delete[](void* p) throw() {
    operator delete(p);
}
