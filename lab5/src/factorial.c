#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <getopt.h>
#include <errno.h>
#include <limits.h>

typedef unsigned long long ull;

typedef struct {
    ull start;  // начало произведения 
    ull count;  // конец произведения 
} ThreadData;

ull mod, result;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

ull mul_mod(ull a, ull b)
{
    return (ull)((__uint128_t)a * b % mod);
}

void *factorial_part(void *arg)
{
    ThreadData *data = arg;
    ull local = 1 % mod;

    for (ull i = 0; i < data->count; i++) {
        local = mul_mod(local, data->start + i);
    }

    pthread_mutex_lock(&mutex);
    result = mul_mod(result, local);
    pthread_mutex_unlock(&mutex);
    return NULL;
}

int parse_number(const char *s, ull *value)
{
    char *end;
    if (*s < '0' || *s > '9') return 0;
    errno = 0;
    *value = strtoull(s, &end, 10);
    return errno == 0 && *end == '\0';
}

int main(int argc, char *argv[])
{
    ull k = 0, pnum = 0;
    int has_k = 0;
    struct option options[] = {
        {"pnum", required_argument, NULL, 'p'},
        {"mod", required_argument, NULL, 'm'},
        {NULL, 0, NULL, 0}
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "k:", options, NULL)) != -1) {
        switch (opt) {
            case 'k': if (!parse_number(optarg, &k)) goto usage;
                      has_k = 1; break;
            case 'p': if (!parse_number(optarg, &pnum)) goto usage;
                      break;
            case 'm': if (!parse_number(optarg, &mod)) goto usage;
                      break;
            default: goto usage;
        }
    }
    if (!has_k || pnum == 0 || pnum > INT_MAX || mod == 0 || optind != argc)
        goto usage;

    pthread_t *threads = calloc(pnum, sizeof(*threads));
    ThreadData *data = calloc(pnum, sizeof(*data));
    if (!threads || !data) {
        free(threads);
        free(data);
        fprintf(stderr, "Allocation failed\n");
        return 1;
    }

    result = 1 % mod;
    ull base = k / pnum;
    ull extra = k % pnum;
    ull offset = 0;
    ull created = 0;

    for (ull i = 0; i < pnum; i++) {
        data[i].count = base + (i < extra);
        data[i].start = data[i].count ? offset + 1 : 0;
        offset += data[i].count;
        if (pthread_create(&threads[i], NULL, factorial_part, &data[i]) != 0) {
            fprintf(stderr, "pthread_create failed\n");
            break;
        }
        created++;
    }

    for (ull i = 0; i < created; i++)
        pthread_join(threads[i], NULL);

    if (created == pnum)
        printf("%llu! mod %llu = %llu\n", k, mod, result);

    pthread_mutex_destroy(&mutex);
    free(threads);
    free(data);
    return created == pnum ? 0 : 1;

usage:
    fprintf(stderr, "Usage: %s -k 10 --pnum=4 --mod=10\n", argv[0]);
    return 1;
}
