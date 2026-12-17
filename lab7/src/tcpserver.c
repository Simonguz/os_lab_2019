#include "common.h"

int main(int argc, char **argv) {
    if (argc != 3) { // проверка аргументов командной строки 
        fprintf(stderr, "Usage: %s PORT BUFSIZE\n", argv[0]);
        return 1; 
    }
    struct sockaddr_in server = address(NULL, argv[1]);
    size_t size = number(argv[2], 1048576, "bufsize"); // преобразуем второй аргумент к нужному типу (размер буффера )
    char *buf = malloc(size); // выделяем буфер для чтения 
    if (!buf) fail("malloc");

    int listener = server_socket(SOCK_STREAM, server); // создаем tcp сокет 
    if (listen(listener, 5) < 0) fail("listen"); // переводим сокет в режим ожидание , работаем до 5-ти подключений 
    fprintf(stderr, "TCP listening on port %s\n", argv[1]);

    // бесконечный цикл обработки клиентов 
    for (;;) {
        // listener остаётся открытым для следующих подключений
        // принимаем новое входящее подключение из очереди
        // accept() блокирует выполнение программы, пока не подключится клиент
        // возвращает НОВЫЙ файловый дескриптор (client) для общения конкретно с этим клиентом
        // NULL, NULL означает, что нам не нужно сохранять IP-адрес и порт клиента
        // при этом listener остаётся открытым для следующих подключений
        int client = accept(listener, NULL, NULL);
        if (client < 0) {
            if (errno == EINTR) continue;
            fail("accept");
        }
        fprintf(stderr, "Connection established\n");

        // чтение данных от клиента и вывод их в терминал (stdout)

        ssize_t n;

        // читаем из сокета client порциями до size байт в буфер buf
        // цикл работает, пока read() возвращает > 0 (количество прочитанных байт)
        // когда клиент закроет соединение, read() вернёт 0 (EOF), и цикл завершится
        while ((n = read(client, buf, size)) > 0)
            write_all(STDOUT_FILENO, buf, n); // записываем все прочитанные байты в stdout 
            // данные выводятся прямо на экран терминала 
        if (n < 0) perror("read client");
        close(client);
        fprintf(stderr, "Connection closed\n");
    }
}
