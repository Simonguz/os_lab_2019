#include "common.h"

int main(int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s IP PORT BUFSIZE\n", argv[0]);
        return 1;
    }
    struct sockaddr_in server = address(argv[1], argv[2]);
    size_t size = number(argv[3], 65507, "bufsize");
    char *buf = malloc(size);
    if (!buf) fail("malloc");
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) fail("socket");

    fprintf(stderr, "Enter text (Ctrl+D to finish)\n");
    ssize_t n;
    while ((n = read(STDIN_FILENO, buf, size)) > 0) {
        if (sendto(fd, buf, n, 0, (struct sockaddr *)&server, sizeof server) < 0)
            fail("sendto");
        // Как в исходной программе, ждём ответ без тайм-аута.
        struct sockaddr_in from;
        do {
            socklen_t len = sizeof from;
            n = recvfrom(fd, buf, size, 0, (struct sockaddr *)&from, &len);
            if (n < 0) fail("recvfrom");
        } while (from.sin_addr.s_addr != server.sin_addr.s_addr ||
                 from.sin_port != server.sin_port);
        write_all(STDOUT_FILENO, buf, n);
    }
    if (n < 0) fail("read");
    close(fd);
    free(buf);
    return 0;
}
