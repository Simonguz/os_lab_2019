#include "common.h"
#include <signal.h>

// связь такая , мы через терминал отправляем клиенту сообщения (стандратный ввод) и он отправляет это серверу 
int main(int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s IP PORT BUFSIZE\n", argv[0]);
        return 1;
    }
    struct sockaddr_in server = address(argv[1], argv[2]);
    size_t size = number(argv[3], 1048576, "bufsize");
    char *buf = malloc(size);
    if (!buf) fail("malloc");

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) fail("socket");

    if (connect(fd, (struct sockaddr *)&server, sizeof server) < 0) // подключаемся к сокету и слушаем адресс из структуры server 
        fail("connect");

    signal(SIGPIPE, SIG_IGN); //  защита от аварийного завершения при разрыве связи
    // мы не убъем программу если отправиз сообщение по разорванному соединению 
    // один неудачный клиент может уранить сервер 
    fprintf(stderr, "Enter text (Ctrl+D to finish)\n");
    ssize_t n; // длинна одной введенной строки в консоль 
    // читаем данные из стандартного ввода 
    while ((n = read(STDIN_FILENO, buf, size)) > 0)
        write_all(fd, buf, n); // отправляем все в сокет 
    if (n < 0) fail("read");
    close(fd);
    free(buf);
    return 0;
}
