#ifndef SUM_H
#define SUM_H

#include <stdint.h>

struct SumArgs {
    const int *array;
    int begin;
    int end;
    int64_t result;
};

void *ThreadSum(void *args);

#endif
