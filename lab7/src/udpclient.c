#include "common.h"

/*в нашей реализации , tcp из stdin читает сообщения и отправляет их потоком серверу , и тот их пишет в stdout консоль 
а эхо получает пишет не в серверскую консоль а обратно в клиентскую*/
int main(int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s IP PORT BUFSIZE\n", argv[0]);
        return 1;
    }
    // адресс 
    struct sockaddr_in server = address(argv[1], argv[2]);
    size_t size = number(argv[3], 65507, "bufsize");
    // буффер в динамической памяти 
    char *buf = malloc(size);
    if (!buf) fail("malloc");
    // сокет с udp протоколом передачи данных 
    // можно не парится ведь проблем с подключением не будет ведь нет подключения 
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) fail("socket");

    fprintf(stderr, "Enter text (Ctrl+D to finish)\n");
    ssize_t n;
    // получаем данные с консольки (стандартный ввод)
    while ((n = read(STDIN_FILENO, buf, size)) > 0) {
        if (sendto(fd, buf, n, 0, (struct sockaddr *)&server, sizeof server) < 0)
            // получилось ли отпавить датаграмму сетевой карте 
            // сетевая карта это типа промежуточная дверь перед отправкой данных серверу
            fail("sendto");
            // отправляем файловый дискриптор udp сокета , указатель на буфер и n - число байт в буфере 
        // Как в исходной программе, ждём ответ без тайм-аута.
        struct sockaddr_in from;
        do { // udp порт открыт для всех поэтому нужно отфильтровать чтобы данные получил именно наш сервер 
            socklen_t len = sizeof from;
            n = recvfrom(fd, buf, size, 0, (struct sockaddr *)&from, &len); // ждем входящий пакет именно от нашего сервера 
            if (n < 0) fail("recvfrom");
        } while (from.sin_addr.s_addr != server.sin_addr.s_addr ||
                 from.sin_port != server.sin_port); // ip адресс отправителя 
        write_all(STDOUT_FILENO, buf, n);
    }
    if (n < 0) fail("read");
    close(fd);
    free(buf);
    return 0;
}
