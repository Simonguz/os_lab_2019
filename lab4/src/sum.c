#include <stdint.h>
#include <stddef.h>
#include "sum.h"

static int64_t Sum(const struct SumArgs *args) {
    int64_t sum = 0;

    for (int i = args->begin; i < args->end; i++) {
        sum += args->array[i];
    }

    return sum;
}

void *ThreadSum(void *args) {
    struct SumArgs *sum_args = (struct SumArgs *)args;
    sum_args->result = Sum(sum_args);
    return NULL;
}