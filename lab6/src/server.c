#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <getopt.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/types.h>

#include "pthread.h"

#include "common.h"


struct FactorialArgs {
  uint64_t begin;
  uint64_t end;
  uint64_t mod;
};
/*
при запуске система создает три независимых процесса из одного исполняемого файла servers 
у каждого процесса собсвенные pid
собственное виртуальное адресное пространство
собсвенные listen соккет 
собстввенный порт 
свои вычислительные потоки 
 ./server --port 20001 --tnum 2 --ip 6 &
./server --port 20002 --tnum 2 --ip 6 &
./server --port 20003 --tnum 2 --ip 6 &
*/



uint64_t Factorial(const struct FactorialArgs *args) {
  uint64_t ans = 1; // результат , сначала он всегда один 

  for(uint64_t i = args->begin;i <= args->end; ++i){
    ans = MultModulo(ans,i,args->mod);
  }

  // TODO: your code here

  return ans;
}

void *ThreadFactorial(void *args) {
  struct FactorialArgs *fargs = (struct FactorialArgs *)args;
  return (void *)(uint64_t *)Factorial(fargs);
}

int main(int argc, char **argv) {
  int family = AF_INET; // версия протокала ip 4 или 6
  unsigned int tnum = 0;
  unsigned int port = 0;

  while (true) {

    static struct option options[] = {{"port", required_argument, 0, 0},
                                      {"tnum", required_argument, 0, 0},
                                      {"ip", required_argument, 0,0},
                                      {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "", options, &option_index);

    if (c == -1)
      break;

    switch (c) {
    case 0: {
      switch (option_index) {
      case 0:
        port = atoi(optarg);
        // TODO: your code here
        break;
      case 1:
        tnum = atoi(optarg);
        // TODO: your code here
        break;
      case 2:
        if (strcmp(optarg, "4") == 0) family = AF_INET;
        else if (strcmp(optarg, "6") == 0) family = AF_INET6;
        else {
          printf("invalid") ;
          return 1;
        }
        break;

      default:
        printf("Index %d is out of options\n", option_index);
      }
    } break;

    case '?':
      printf("Unknown argument\n");
      break;
    default:
      fprintf(stderr, "getopt returned character code 0%o?\n", c);
    }
  }

  if (port == 0 || tnum == 0) {
    fprintf(stderr, "Using: %s --port 20001 --tnum 4\n", argv[0]);
    return 1;
  }

  // заменим эту строку для поддержки обоих протоколов 
  // int server_fd = socket(AF_INET, SOCK_STREAM, 0); 

  struct addrinfo hints = {0}; //  hints («подсказки») типа addrinfo -- критерии, по которым система должна подобрать подходящий сетевой адрес
  struct addrinfo *address; //  Сюда функция getaddrinfo запишет результат 


  hints.ai_family = family; // семейство протоколов (версия IP)
  hints.ai_socktype = SOCK_STREAM; //  протокол TCP  этот протокл самый распространенный и надежный (много проверок)
  hints.ai_flags = AI_PASSIVE; // сервер будет принимать входящие подключения (вызывать bind)
  // bind() — это системная функция, которая «привязывает» созданный в программе сокет к конкретному локальному IP-адресу и номеру порта на вашем компьютере

  char port_str[6]; // номер порта

  snprintf(port_str, sizeof(port_str), "%d", port); // делаем из числа строку , getaddrinfo нужна строка порта

  int status = getaddrinfo(NULL, port_str,&hints, &address);

  if (status != 0) {
      fprintf(stderr, "%s\n", gai_strerror(status));
      return 1;
  }
  // • NULL — первый аргумент (имя хоста). В связке с флагом AI_PASSIVE означает «использовать локальный IP-адрес этой машины».
  // • port_str — порт в виде строки.
  // • &hints — указатель на наши настройки/фильтры.
  // • &address — указатель, куда функция запишет готовый результат.

    // структура 
  // (1) socket(...) создание сокета
  // (2) bind(...) привязка адреса и порта
  // (3) listen(...); переключает сокет в режим прослушивания
  // (4) accept(server_fd, ...) ожидает подключения и возвращает новый сокет 
  // (5) pthread_create(...); создается поток в котором происходит вычисление , в основном потоке снова accept (ждем следующего )
  // (6) recv(...); ждем сообщений от клиента и записываем их в буфер (получаем задачу)
  // (7) pthread_join(...); ждем все дочерние потоки и объединяемся с основным (объединяем результат)
  // (8) send(...); отправляем ответ клиенту 
  // (9) shutdown(...); передача данных окончена , запрещаем дальейший обмен 
  // (10) close(...); освобождение ресурсов закрывает файловый дескриптор 

  int server_fd = socket( // (1)
    address->ai_family,
    address->ai_socktype,
    address->ai_protocol
  );

  if (server_fd < 0) {
    fprintf(stderr, "Can not create server socket!");
    return 1;
  }
   // старый код
  // struct sockaddr_in server; 
  // server.sin_family = AF_INET;
  // server.sin_port = htons((uint16_t)port);
  // server.sin_addr.s_addr = htonl(INADDR_ANY); 

  int opt_val = 1;
  setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt_val, sizeof(opt_val));

  // • server_fd — дескриптор вашего сокета, к которому применяются настройки.
  // • SOL_SOCKET — уровень настройки (Socket Level). Означает, что опция относится к самому сокету в целом, а не к конкретному протоколу вроде TCP или IP.
  // • SO_REUSEADDR — сама опция (Reuse Address). Когда вы останавливаете сервер, ОС ещё 30–120 секунд держит порт в состоянии TIME_WAIT (на случай запоздалых пакетов). Без этого флага при мгновенном перезапуске сервера функция bind() выдаст ошибку «Address already in use». С этим флагом система разрешает сразу занять порт заново.
  // • &opt_val — указатель на значение 1 (включаем опцию).
  // • sizeof(opt_val) — размер передаваемой переменной в байтах (обычно 4 байта для int), чтобы ядро ОС знало, сколько памяти прочитать.

  // если выбран IP V6
  if (family == AF_INET6){
    setsockopt(server_fd, IPPROTO_IPV6, IPV6_V6ONLY, &opt_val,sizeof(opt_val)); 
  }
  // IPV6_V6ONLY нужен для явного разделения режимов 

  // старый bind 
  // int err = bind(server_fd, (struct sockaddr *)&server, sizeof(server));

  // новый bind  (он более универсальный)

  int err = bind(server_fd, address-> ai_addr, address->ai_addrlen); // (2)

  // нам больше не нужно самостоятельно вызывать htons() 
  // Функция getaddrinfo() уже сформировала корректную структуру сетевого адреса

  freeaddrinfo(address);
  // freeaddrinfo() освобождает память, выделенную функцией getaddrinfo()
  if (err < 0) {
    fprintf(stderr, "Can not bind to socket!");
    close(server_fd);
    return 1;
  }

  err = listen(server_fd, 128); // (3)
  if (err < 0) {
    fprintf(stderr, "Could not listen on socket\n");
    return 1;
  }

  printf("Server listening at %d\n", port);

  while (true) {
    // struct sockaddr_in client;
    struct sockaddr_storage client; // эта структура позволяет работать с ip4 и ip6 в ней больше места
    socklen_t client_len = sizeof(client);
    int client_fd = accept(server_fd, (struct sockaddr *)&client, &client_len); // (4)

    if (client_fd < 0) {
      fprintf(stderr, "Could not establish new connection\n");
      continue;
    }


    while (true) {
      unsigned int buffer_size = sizeof(uint64_t) * 3;
      char from_client[buffer_size];

      ssize_t read = recv(client_fd, from_client,buffer_size,MSG_WAITALL); // (5)

      if (!read)
        break;
      if (read < 0) {
        fprintf(stderr, "Client read failed\n");
        break;
      }
      if (read != (ssize_t)buffer_size) {
        fprintf(stderr, "Client send wrong data format\n");
        break;
      }

      pthread_t threads[tnum];

      uint64_t begin = 0;
      uint64_t end = 0;
      uint64_t mod = 0;
      memcpy(&begin, from_client, sizeof(uint64_t));
      memcpy(&end, from_client + sizeof(uint64_t), sizeof(uint64_t));
      memcpy(&mod, from_client + 2 * sizeof(uint64_t), sizeof(uint64_t));

      fprintf(stdout, "Receive: %lu %lu %lu\n", begin, end, mod);

      uint64_t count = end - begin + 1; // общее количество чисел
      uint64_t part = count / tnum; // количество чисел на поток 

      // распределение вычислений между потоками
      struct FactorialArgs args[tnum];
      for (unsigned int i = 0; i < tnum; i++) {
        // TODO: parallel somehow
        args[i].begin = begin + i * part;
        args[i].end = begin + (i+1) * part - 1;
        args[i].mod = mod;

        if (i == tnum - 1)
          args[i].end = end; // добавляем хвост в конец если он не добавился 

        if (pthread_create(&threads[i], NULL, ThreadFactorial, // (6)
                           (void *)&args[i])) {
          printf("Error: pthread_create failed!\n"); // каждый поток считает факториал 
          return 1;
        }
      }

      uint64_t total = 1;
      for (unsigned int i = 0; i < tnum; i++) {
        uint64_t result = 0;
        pthread_join(threads[i], (void **)&result); // (7)
        total = MultModulo(total, result, mod);
      }

      printf("Total: %lu\n", total);

      char buffer[sizeof(total)];
      memcpy(buffer, &total, sizeof(total));
      err = send(client_fd, buffer, sizeof(total), 0); // (8)
      if (err < 0) {
        fprintf(stderr, "Can't send data to client\n");
        break;
      }
    }

    shutdown(client_fd, SHUT_RDWR); // (9)
    close(client_fd); // (10)
  }

  return 0;
}
