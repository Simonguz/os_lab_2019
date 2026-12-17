#include "common.h"

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s PORT BUFSIZE\n", argv[0]);
        return 1;
    }
    struct sockaddr_in server = address(NULL, argv[1]);
    size_t size = number(argv[2], 65507, "bufsize");
    char *buf = malloc(size);
    if (!buf) fail("malloc");
    int fd = server_socket(SOCK_DGRAM, server);
    fprintf(stderr, "UDP listening on port %s\n", argv[1]);

    for (;;) {
        struct sockaddr_in client;
        socklen_t len = sizeof client;
        ssize_t n = recvfrom(fd, buf, size, 0, (struct sockaddr *)&client, &len);
        if (n < 0) {
            if (errno == EINTR) continue;
            fail("recvfrom");
        }
        char ip[INET_ADDRSTRLEN];
        if (!inet_ntop(AF_INET, &client.sin_addr, ip, sizeof ip))
            fail("inet_ntop");
        fprintf(stderr, "From %s:%u (%zd bytes)\n", ip,
                (unsigned)ntohs(client.sin_port), n);
        write_all(STDOUT_FILENO, buf, n);

        // Возвращаем только полученные байты отправителю этой датаграммы.
        if (sendto(fd, buf, n, 0, (struct sockaddr *)&client, len) < 0)
            perror("sendto");
    }
}
