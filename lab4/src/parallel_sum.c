
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sys/time.h>

#include "utils.h"
#include "sum.h"

int main(int argc, char **argv) {

    uint32_t threads_num = 0;
    uint32_t array_size = 0;
    uint32_t seed = 67;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--threads_num") == 0 && i + 1 < argc) {
            threads_num = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--array_size") == 0 && i + 1 < argc) {
            array_size = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            seed = atoi(argv[++i]);
        }
        else {
            printf("322 argument\n");
            return 1;
        }
    }

    int *array = malloc(sizeof(int) * array_size);

    GenerateArray(array, array_size, seed);

    pthread_t threads[threads_num];
    struct SumArgs args[threads_num];

    struct timeval start_time, finish_time;
    //начало измерения времени
    gettimeofday(&start_time, NULL);

    for (uint32_t i = 0; i < threads_num; i++) {

        args[i].array = array;

        // деление  массива между потоками
        args[i].begin = (int)((uint64_t)i * array_size / threads_num);
        args[i].end = (int)((uint64_t)(i + 1) * array_size / threads_num);
        args[i].result = 0;

        pthread_create(
            &threads[i], // индификатор потока
            NULL, // атрибуты потока по умолчанию
            ThreadSum, // функция которую запускает поток 
            &args[i]); // указатель на аргуметы потока 
    }

    // Получение результатов
    int64_t total_sum = 0;

    for (uint32_t i = 0; i < threads_num; i++) {
        pthread_join(threads[i], NULL); // поджидаем потоки и потом объединяем и получаем результат 
        total_sum += args[i].result;
    }

    // конец измерения времени
    gettimeofday(&finish_time, NULL);

    double elapsed_time =
        (finish_time.tv_sec - start_time.tv_sec) * 1000.0 +
        (finish_time.tv_usec - start_time.tv_usec) / 1000.0;

    printf("великая сумма : %lld\n", (long long)total_sum);
    printf("маленькое время : %f ms\n", elapsed_time);

    free(array);

    return 0;
}
