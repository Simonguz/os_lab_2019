#pragma once
#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

static inline void fail(const char *operation) {
    perror(operation);
    exit(EXIT_FAILURE); // немендленно останавливает программу с кодом ошибки 1 
}
// преобразование строки в число 
static inline long number(const char *s, long max, const char *name) {
    char *end;
    errno = 0;
    long value = strtol(s, &end, 10);
    if (errno || *end || value < 1 || value > max) {
        fprintf(stderr, "%s must be in 1..%ld\n", name, max);
        exit(EXIT_FAILURE);
    }
    return value;
}

// У клиента есть адрес назначения, сервер слушает все локальные IPv4-адреса
// эта функция заполняет адресс ip4
static inline struct sockaddr_in address(const char *ip, const char *port) {
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET; // семейство ip 
    addr.sin_port = htons(number(port, 65535, "port")); // htons преобразует число , получаем порт 
    addr.sin_addr.s_addr = htonl(INADDR_ANY); // 0.0.0.0 по умолчанию , принимаем все входящие подключения 
    if (ip && inet_pton(AF_INET, ip, &addr.sin_addr) != 1) {     // inet_pton преобразует строку (например, "127.0.0.1") в бинарный формат
        fprintf(stderr, "Invalid IPv4 address: %s\n", ip);
        exit(EXIT_FAILURE);
    }
    return addr;
}
// функция создания серверного сокета, его настройки и привязки к адресу
// SOCK_STREAM (для TCP) или SOCK_DGRAM (для UDP)
static inline int server_socket(int type, struct sockaddr_in addr) {
    // создаём сокет в домене IPv4 (AF_INET) с нужным типом протокола
    int fd = socket(AF_INET, type, 0);
    if (fd < 0) fail("socket");
    if (type == SOCK_STREAM) { // разрешаем tcp сокету повторно использовать порт , подключаем so_reuseaddr 
        int yes = 1; // разрешаем на уровне сокета SOL_SOCKET повтороное подключение 
        if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes) < 0)
            fail("setsockopt");
    }
    // привязываем конкртеный ip адресс к соекету 
    if (bind(fd, (struct sockaddr *)&addr, sizeof addr) < 0) fail("bind");
    return fd; // возвращаем файловый дескриптор конкретного сокета 
}

// фукнция отправки всех файлов из буфера 
// Один write может записать только часть данных
// пока не убежит весь буфер вызываем запись 
static inline void write_all(int fd, const char *buf, size_t size) {
    while (size > 0) {
        // пытаемся записать остаток из n байтов в файловый дескриптор fd 
        ssize_t n = write(fd, buf, size);
        if (n < 0 && errno == EINTR) continue;  // если не получилось повторяем попытку 
        if (n <= 0) fail("write");
        buf += n; // сдвигаем указатель буфера на число записанных байт 
        size -= n; // уменьшаем счетчик оставшихся байт 
    }
}
