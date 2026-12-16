#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <inttypes.h>
#include <errno.h>
#include <getopt.h>
#include <netdb.h>
#include <stdint.h>
#include <inttypes.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/types.h>

// ai - Adress info 

#include "common.h"


struct Server {
  char ip[255];
  int port;
};


bool ConvertStringToUI64(const char *str, uint64_t *val) {
  char *end = NULL;
  errno = 0;

  if (str[0] < '0' || str[0] > '9')
      return false;

  unsigned long long i = strtoull(str, &end, 10);

  if (end == str || *end != '\0')
    return false;

  if (errno == ERANGE) {
    fprintf(stderr, "Out of uint64_t range: %s\n", str);
    return false;
  }

  if (errno != 0)
    return false;

  *val = i;
  return true;
}

int main(int argc, char **argv) {
  int family = AF_INET; // аргумент отвечающий за версию ip протокола 
  uint64_t k = UINT64_MAX;
  uint64_t mod = UINT64_MAX;
  char servers[255] = {'\0'}; // TODO: explain why 255
   // 254 characters + '\0' путь к файл со списком серверов

  while (true) {

    static struct option options[] = {{"k", required_argument, 0, 0},
                                      {"mod", required_argument, 0, 0},
                                      {"servers", required_argument, 0, 0},
                                      {"ip",required_argument,0,0},
                                      {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "", options, &option_index);

    if (c == -1)
      break;

    switch (c) {
    case 0: {
      switch (option_index) {
      case 0:
        if(!ConvertStringToUI64(optarg, &k)){
          printf("invalid k \n");
          return 1;
        }
        // TODO: your code here
        break;

      case 1:
        if(!ConvertStringToUI64(optarg, &mod) || mod == 0){
          printf("invalid mod \n");
          return 1;
        };
        // TODO: your code here
        break;

      case 2:
        // TODO: your code here
        if(strlen(optarg) >= sizeof(servers)){ // oprint argument  указатель на строку 
          printf("файл слишком длинный ");
          return 1;
        }
        memcpy(servers, optarg, strlen(optarg) + 1);
        break;
      // strcmp сравнивает строки в С оператор == этого сделать не в состоянии , в случае полного совпадения возвращает ноль
      case 3:
        if (strcmp(optarg,"4") == 0) family = AF_INET;
        else if (strcmp(optarg, "6") == 0) family = AF_INET6;
        else {
          printf("shit");
          return 1;
        }
        break;

      default:
        printf("Index %d is out of options\n", option_index);
      }
    } break;

    case '?':
      printf("Arguments error\n");
      break;
    default:
      fprintf(stderr, "getopt returned character code 0%o?\n", c);
    }
  }

  if (k == UINT64_MAX || mod == UINT64_MAX || !strlen(servers)) {
    fprintf(stderr, "Using: %s --k 1000 --mod 5 --servers /path/to/file\n",
            argv[0]);
    return 1;
  }
  // вручную создается один сервер , нам нужно читать их из файла 
  // TODO: for one server here, rewrite with servers from file
  //  unsigned int servers_num = 1;
  //  struct Server *to = malloc(sizeof(struct Server) * servers_num);
  // TODO: delete this and parallel work between servers
  //  to[0].port = 20001;
  //  memcpy(to[0].ip, "127.0.0.1", sizeof("127.0.0.1"));

  FILE *file = fopen(servers, "r"); // читаем сервера 
  // примерно так он выглядит 
  // 127.0.0.1:20001
  // 127.0.0.1:20002
  // 127.0.0.1:20003

  // мы используем адресс 127.0.0.1 это адресс обратной петли (loopback) то есть localhost 
  // он позволяет подключаться компьютеру к самому себе по сети 
  // данные обрабатываются сетевым стеком операционной системы (внутри ядра ос ) но не выходят в внешнюю сеть 

  if (file == NULL){
    perror("fopen");
    return 1;
  }
  unsigned int servers_num = 0;
  char line[255];

  while (fscanf(file, "%254s",line) == 1){ // считываем строки 
    servers_num++;
  }

  if (servers_num == 0 || ferror(file)){
    fclose(file);
    printf("fucking fuck");
    return 1;
  }

  // выделяем память 

  rewind(file); // возвращает к началу файла 

  struct Server *to = malloc(sizeof(struct Server) * servers_num); // массив серверов (to - куда, кому)

  if (to == NULL) {
    fclose(file);
    printf("-vibe");
    return 1;
  }

  int sockets[servers_num];

  // заполнение массива to
  for (unsigned int i = 0; i < servers_num; i++)
  {
    if (fscanf(file,"%254s", line) != 1) // пытаемся прочитать слово до 254 символов
    {
      fclose(file);
      free(to);
      return 1;
    }
    int fields; // сколько элементов удалось достать
    char extra; // дополнительные ненужные символы 

    if (family == AF_INET){
      fields = sscanf(line, "%15[0-9.]:%5d%c", to[i].ip, &to[i].port, &extra); 
      // 255.255.255.255 - 15 символов для ip, 5d - целое число до пяти цифр для порта и %с для остального 
    }
    else{
      fields = sscanf(line, "[%45[0-9a-fA-F:.]]:%5d%c",to[i].ip,&to[i].port,&extra);
      // считает 45 символов для ip 
    }
    if (fields != 2 || to[i].port < 1 || to[i].port > 65535){
      fprintf(stderr, "it is realy bad");
      fclose(file);
      free(to);
      return 1;
    }
    
  }
  fclose(file);  

  // TODO: work continiously, rewrite to make parallel
  for (unsigned int i = 0; i < servers_num; i++) {
    
/*     struct hostent *hostname = gethostbyname(to[i].ip); // сетевой адресс сервера 
    if (hostname == NULL) {
      fprintf(stderr, "gethostbyname failed with %s\n", to[i].ip);
      exit(1);
    } */

    

    // struct sockaddr_in server; // это работает только с ip4 , нужно это поменять 
    // server.sin_family = AF_INET; // семейство IP4
    // server.sin_port = htons(to[i].port); // порт 
    // server.sin_addr.s_addr = *((unsigned long *)hostname->h_addr); // двоичное представления адреса 

    struct addrinfo hints = {0};
    struct addrinfo *address;
    
    hints.ai_family = family;
    hints.ai_socktype = SOCK_STREAM;
    // hostname больше не нужен мы работаем только с числовыми адресами 
    hints.ai_flags = AI_NUMERICHOST | AI_NUMERICSERV; // строго числовой ip адрес и числовой адресс порта в виде строки

    char port_str[6];
    snprintf(port_str, sizeof(port_str), "%d", to[i].port); // числовой порт в строку 

    int status = getaddrinfo(to[i].ip, port_str, // формирует готовый адресс  удаленного сервера 
                            &hints, &address);

    if (status != 0) {
        fprintf(stderr, "%s\n", gai_strerror(status));
        exit(1);
    }
    // например для ip6
    // address
    // ai_family     AF_INET6
    // ai_socktype   SOCK_STREAM
    // ai_protocol   IPPROTO_TCP
    // ai_addr       sockaddr_in6 *
    // ai_addrlen    28 байт

    // старый код 

/*  int sck = socket(AF_INET, SOCK_STREAM, 0); // файловый дискриптор сокета 
    if (sck < 0) {
      fprintf(stderr, "Socket creation failed!\n");
      exit(1);
    } */

    // клиентские сокет 
    int sck = socket(
      address->ai_family,
      address->ai_socktype,
      address->ai_protocol
    );

    if (sck < 0){
      fprintf(stderr,"sad news\n");
      freeaddrinfo(address);
      return 1;
    }
    
    int err = connect(
                  sck, 
                  address->ai_addr, 
                  address->ai_addrlen );

    freeaddrinfo(address);

    if (err < 0){
      printf("no please no \n");
      close(sck);
      return 1;
    }

    // TODO: for one server
    // parallel between servers
    uint64_t part = k / servers_num;
    uint64_t begin = i * part + 1;
    uint64_t end = (i + 1) * part;

    if (i == servers_num - 1) end = k; 

    char task[sizeof(uint64_t) * 3]; // 24 байта 
    memcpy(task, &begin, sizeof(uint64_t)); // копируем begin в начало массива task 
    memcpy(task + sizeof(uint64_t), &end, sizeof(uint64_t)); // копируем end в task после begin 
    memcpy(task + 2 * sizeof(uint64_t), &mod, sizeof(uint64_t)); // копируем mod в task после end 

    if (send(sck, task, sizeof(task), 0) < 0) { // send() передаёт данные в TCP-сокет для отправки серверу 
      fprintf(stderr, "Send failed\n");
      exit(1);
    }
    sockets[i] = sck;
  }

  uint64_t answer = 1 % mod; // проверка на то что mod != 0
  // answer - результат вычислений в целом (накапливает произведение)
  for (unsigned int i = 0; i < servers_num; i++)
  {
    int sck = sockets[i];
    char response[sizeof(uint64_t)];
    if (recv(sck, response, sizeof(response), 0) < 0) {
      fprintf(stderr, "Recieve failed\n");
      exit(1);
    }
    uint64_t result; // результат текущего сервера 

    // TODO: from one server
    // unite results
    memcpy(&result, response, sizeof(uint64_t));
    
    printf("server_%d: %" PRIu64 "\n", i, result);   
     
    answer = MultModulo(result,answer,mod);
    close(sck);
  }
  free(to);
  printf("answer: %" PRIu64 "\n", answer);

  return 0;
}
