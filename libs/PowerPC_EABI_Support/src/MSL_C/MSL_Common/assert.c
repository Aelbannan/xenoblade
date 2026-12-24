#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

void __msl_assertion_failed(const char* condition, const char* filename, const char* function, int line) {
    fprintf(stderr, "Assertion (%s) failed in \"%s\", line %d\n", condition, filename, line);
    abort();
}
