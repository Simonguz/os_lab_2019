#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <pthread.h>

pthread_mutex_t mutex1 = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex2 = PTHREAD_MUTEX_INITIALIZER;
pthread_barrier_t barrier;

void *thread1(void *arg)
{
    (void)arg;
    pthread_mutex_lock(&mutex1);
    puts("Thread 1: locked mutex 1");
    pthread_barrier_wait(&barrier);

    puts("Thread 1: waiting for mutex 2");
    pthread_mutex_lock(&mutex2);

    pthread_mutex_unlock(&mutex2);
    pthread_mutex_unlock(&mutex1);
    return NULL;
}

void *thread2(void *arg)
{
    (void)arg;
    pthread_mutex_lock(&mutex2);
    puts("Thread 2: locked mutex 2");
    pthread_barrier_wait(&barrier);

    puts("Thread 2: waiting for mutex 1");
    pthread_mutex_lock(&mutex1);

    pthread_mutex_unlock(&mutex1);
    pthread_mutex_unlock(&mutex2);
    return NULL;
}

int main(void)
{
    pthread_t t1, t2;
    setvbuf(stdout, NULL, _IONBF, 0);
    if (pthread_barrier_init(&barrier, NULL, 2) != 0) return 1;
    if (pthread_create(&t1, NULL, thread1, NULL) != 0 ||
        pthread_create(&t2, NULL, thread2, NULL) != 0) return 1;

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    pthread_barrier_destroy(&barrier);
    pthread_mutex_destroy(&mutex1);
    pthread_mutex_destroy(&mutex2);
    return 0;
}
