CC = gcc
CFLAGS = -Wall -Wextra -O0 -pthread

all: without_mutex with_mutex factorial deadlock

without_mutex: mutex.c
	$(CC) $(CFLAGS) $< -o $@

with_mutex: mutex.c
	$(CC) $(CFLAGS) -DUSE_MUTEX $< -o $@

factorial: factorial.c
	$(CC) $(CFLAGS) $< -o $@

deadlock: deadlock.c
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f without_mutex with_mutex factorial deadlock

.PHONY: all clean
