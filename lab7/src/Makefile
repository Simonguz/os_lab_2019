CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
PROGRAMS = tcpserver tcpclient udpserver udpclient

.PHONY: all clean
all: $(PROGRAMS)

$(PROGRAMS): %: %.c common.h
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f $(PROGRAMS)
