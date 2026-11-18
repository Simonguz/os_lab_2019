.PHONY: all clean

CC=gcc
CFLAGS=-I. -Wall -Wextra

all: sequential_min_max parallel_min_max run_min_max process_memory psum

run_min_max: run_min_max.c sequential_min_max
	$(CC) $(CFLAGS) -o run_min_max run_min_max.c

sequential_min_max: sequential_min_max.c utils.o find_min_max.o utils.h find_min_max.h
	$(CC) $(CFLAGS) -o sequential_min_max find_min_max.o utils.o sequential_min_max.c

parallel_min_max: parallel_min_max.c utils.o find_min_max.o utils.h find_min_max.h
	$(CC) $(CFLAGS) -o parallel_min_max utils.o find_min_max.o parallel_min_max.c

utils.o: utils.c utils.h
	$(CC) $(CFLAGS) -c utils.c -o utils.o

find_min_max.o: find_min_max.c utils.h find_min_max.h
	$(CC) $(CFLAGS) -c find_min_max.c -o find_min_max.o

# Задание 4
process_memory: process_memory.c
	$(CC) $(CFLAGS) -o process_memory process_memory.c

# Задание 6
psum: parallel_sum.c sum.o utils.o sum.h utils.h
	$(CC) $(CFLAGS) -pthread -o psum parallel_sum.c sum.o utils.o

sum.o: sum.c sum.h
	$(CC) $(CFLAGS) -c sum.c -o sum.o

clean:
	rm -f utils.o find_min_max.o sum.o sequential_min_max parallel_min_max run_min_max process_memory psum
