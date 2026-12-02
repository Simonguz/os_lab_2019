#ifndef SUM_H
#define SUM_H

#include <stdint.h>

struct SumArgs { // струтура с необходимой для потока информацией 
    const int *array; // указатель на начало масссива 
    int begin; // начало диапазона для данного потока 
    int end; // конец 
    int64_t result; // сумма диапазона 
};

void *ThreadSum(void *args);

#endif
